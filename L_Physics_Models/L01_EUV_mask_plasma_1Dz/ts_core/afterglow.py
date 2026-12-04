"""First-pulse waveform iteration for the trajectory-corrected negative sheath."""

import numpy as np
from scipy.interpolate import interp1d

from ..common import PERIOD_S
from .dark_ions import SUB, SUBFACES, WIDTH, IonResponse
from .rays import CENTERS, DZ, light_ions
from .spectral_field import Z, feedback_fields
from .switch import CLOCK_RESOLUTION_S, published_delays


class ZeroAcceleration:
    @staticmethod
    def march(x, v, live, start, end, mass_number):
        xf = x + (end - start) * v
        return xf, v, live & (xf >= 0)


def diagnostic_clock(switch):
    """Canonical ion diagnostic nodes, independent of requested output times."""
    ns = 1e-9
    stop = PERIOD_S - switch.light.width
    archive = (
        np.r_[
            np.arange(0.5, 20, 0.5),
            25.658489,
            40.008305,
            50,
            60,
            80,
            100,
            120,
            140,
            150,
            200,
            250,
            300,
            350,
            400,
            420,
            450,
            500,
            600,
            700,
            800,
            900,
            1100,
            1400,
            1700,
            1900,
            2900,
            3900,
            4900,
            5900,
            7900,
            9900,
            11900,
            14900,
            17900,
            19900,
        ]
        * ns
    )
    # The published discretization contains both elapsed-time landmarks and
    # pulse-onset landmarks. They coincide in part for the 100 ns pulse.
    base = np.r_[0, archive, published_delays(switch.light.width), switch.reversal, switch.ion_time, stop]
    # Preserve switch-off and the terminal node explicitly; appending the
    # terminal node after de-duplication can create a spurious sub-fs step.
    stop = float(switch.snap_ion_time(stop))
    nodes = switch.snap_ion_time(base)
    return bounded_clock(nodes, 0.0, stop)


def bounded_clock(nodes, start, stop):
    """Merge unresolved interior nodes while retaining both physical endpoints."""
    interior = np.sort(nodes[(nodes > start + CLOCK_RESOLUTION_S) &
                             (nodes < stop - CLOCK_RESOLUTION_S)])
    if len(interior):
        interior = interior[np.r_[True, np.diff(interior) > CLOCK_RESOLUTION_S]]
    return np.r_[start, interior, stop]


def field_clock(ions, stop, switch):
    start = switch.ion_time
    nodes = np.r_[
        ions,
        np.arange(start, min(stop, 200e-9), 3e-9),
        np.geomspace(
            200e-9,
            max(200e-9, stop),
            max(
                2,
                int(
                    38 * np.log(max(1, (stop + switch.light.width) / (200e-9 + switch.light.width)))
                ),
            ),
        ),
    ]
    return bounded_clock(nodes, start, stop)


def resample(times, y, out):
    if np.array_equal(times, out):
        return y
    return interp1d(times, y, axis=0, bounds_error=False, fill_value=(y[0], y[-1]))(out)


def afterglow(light, switch, field, spectrum, targets, references):
    """Advance ions from switch-off. Exchange ion inventories and fields to tolerance."""
    t = diagnostic_clock(switch)
    if targets.max() <= switch.ion_time:
        # Fixed frozen-ion prefix including the right interpolation node.
        t = t[:np.searchsorted(t, targets.max()) + 1]
    # Anderson coefficients and stopping residuals depend on the whole waveform.
    # A feedback query therefore resolves the same period, even for one sample.
    D = references(light, switch, CENTERS, t)
    init = light_ions(light, light.width, field, SUB, SUBFACES)
    zero = light_ions(light, light.width, ZeroAcceleration(), SUB, SUBFACES)
    response = IonResponse(light, switch, t, field, D, init, zero)
    prior = response.phi
    stop = t[-1]
    niter = 0
    if stop <= switch.ion_time:
        ions = response(prior)
        return t, ions, None, None, dict(iterations=0), D
    ft = field_clock(t, stop, switch)
    tref = t[t < switch.ion_time]
    drive_t = np.r_[tref, ft]
    reference = resample(t, prior, drive_t)
    phi_initial = reference[len(tref)].copy()
    # The field before the feedback transition belongs to the frozen-ion solution.
    history = []
    dxhistory = []
    drhistory = []
    x = np.zeros((len(ft), len(Z)))
    prev_ni = None
    lastx = None
    lastr = None
    for niter in range(25):
        waveform = reference.copy()
        waveform[len(tref) :] += x
        ions = response(waveform, drive_t)
        feedback = feedback_fields(
            light,
            switch,
            spectrum,
            ft,
            phi_initial,
            {k: resample(t, y, ft) for k, y in ions.items()},
        )
        g = feedback["phi"] - feedback["phi"][:, -1, None] - reference[len(tref) :]
        g[0] = 0
        r = g - x
        scale = np.maximum(feedback["Tscale"][1:], 0.001)
        rphi = np.max(abs(r[1:]) / scale[:, None])
        nsum = ions["n_cell"].sum(axis=1)
        rni = np.inf if prev_ni is None else np.max(abs(nsum - prev_ni) @ DZ / (nsum @ DZ))
        history.append((float(rphi), float(rni) if np.isfinite(rni) else None))
        if rphi < 0.005 and rni < 0.005:
            break
        if niter == 0:
            xp = g.copy()
        else:
            dxhistory = (dxhistory + [x - lastx])[-4:]
            drhistory = (drhistory + [r - lastr])[-4:]
            A = np.array([v[1:] / scale[:, None] for v in drhistory]).reshape(len(drhistory), -1).T
            alpha = np.linalg.lstsq(A, (r[1:] / scale[:, None]).ravel(), rcond=1e-7)[0]
            if np.max(abs(alpha)) > 5:
                alpha *= 5 / np.max(abs(alpha))
            xp = (
                x
                + 0.72 * r
                - np.tensordot(alpha, np.stack(dxhistory) + 0.72 * np.stack(drhistory), axes=1)
            )
        prev_ni = nsum
        lastx = x
        lastr = r
        x = xp
    else:
        raise ArithmeticError(
            f"TS electron-ion waveform failed after 25 evaluations: {history[-1]}"
        )
    report = dict(
        iterations=niter + 1,
        waveform_history=history,
        max_poisson_relative=float(np.nanmax(abs(feedback["residual"][:, 0]))),
        max_wall_current_relative=float(np.nanmax(abs(feedback["residual"][:, 1]))),
    )
    feedback["ji"] = resample(t, ions["j_cell"], ft).sum(axis=1)
    return t, ions, ft, feedback, report, D


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 00:51 UTC
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:04 +0800
