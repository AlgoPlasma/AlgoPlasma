"""TS from the first light-on interval through the coupled negative-sheath afterglow."""

import numpy as np

from .ab import proton_temperature
from .ab_light import Illumination
from .common import ModelResult, Z_REF_M, prepare
from .ts_core.afterglow import afterglow
from .ts_core.energy import illuminated_electrons
from .ts_core.light_density import light_density
from .ts_core.rays import Acceleration, CENTERS, FACES, light_ions, light_wall_flux
from .ts_core.reference_ions import reference_ions
from .ts_core.spectral_field import Z
from .ts_core.switch import CLOCK_RESOLUTION_S, Switch


def sample_cells(z, y):
    # A CIC field is a cell-center diagnostic. Its values at the physical faces are
    # not independent wall densities or impact fluxes.
    z = np.where(abs(z - CENTERS[0]) < 1e-14, CENTERS[0], z)
    z = np.where(abs(z - CENTERS[-1]) < 1e-14, CENTERS[-1], z)
    return np.interp(z, CENTERS, y, left=np.nan, right=np.nan)


def ion_outputs(fields, row, z, n, j):
    for s, density, flux in zip(("Hp", "H2", "H3"), n, j):
        den = sample_cells(z, density)
        gam = sample_cells(z, flux)
        fields["n" + s][row] = den
        fields["G" + s][row] = gam
        np.divide(gam, den, out=fields["u" + s][row], where=den > 0)
    fields["ni"][row] = sum(fields[k][row] for k in ("nHp", "nH2", "nH3"))


def clock_bracket(times, time):
    """Linear sample on a fixed clock; a node owns the interval ending there."""
    right = int(np.searchsorted(times, time))
    if right < len(times) and abs(times[right] - time) <= CLOCK_RESOLUTION_S:
        return right, right, 0.0
    if right and abs(times[right - 1] - time) <= CLOCK_RESOLUTION_S:
        return right - 1, right - 1, 0.0
    if right == 0 or right == len(times):
        raise ValueError("Sample outside the internal TS time grid.")
    left = right - 1
    return left, right, (time - times[left]) / (times[right] - times[left])


def at_time(rows, bracket):
    left, right, w = bracket
    if left == right:
        return rows[right]
    return (1 - w) * rows[left] + w * rows[right]


def solve_ts(params, z_m, t_s):
    """Compute trajectory-corrected moments on requested time and height axes.

    Fields use the same SI units, positive-z convention and relative potential as
    solve_ab(). Feedback queries resolve the coupled waveform on the fixed first-period
    clock before sampling it. Illuminated-only queries evaluate the neighboring
    field nodes needed by the ion trajectories. Delays within 1 fs of ion response
    map to its frozen-ion endpoint on the diagnostic clock. Diagnostic data are never inputs.
    The waveform and discrete Poisson / surface-charge residuals are returned under
    diagnostics. A failure to obtain a physical root or to converge raises ArithmeticError.
    """
    p, z, t = prepare(params, z_m, t_s)
    result = ModelResult.empty("TS", z, t)
    f = result.fields
    light = Illumination(p)
    lit = t <= np.nextafter(p.pulse_width_s, np.inf)
    dark = np.where(~lit)[0]
    tmax = light.width if len(dark) else min(t.max(), light.width)
    field = Acceleration(light, tmax) if tmax > 0 else None
    result.diagnostics.update(
        feedback_status="outside_feedback_interval",
        z_ref_m=Z_REF_M,
        cell_centers_m=CENTERS.tolist(),
        undefined_closures=dict(
            TH2="No molecular scalar temperature in TS.",
            TH3="No molecular scalar temperature in TS.",
        ),
        wall_flux_convention="Positive one-way wall flux is toward the mask; Ge and ion G fields are net +z.",
    )
    positive = np.flatnonzero(lit & (t > 0))
    if len(positive):
        T, _ = illuminated_electrons(light, z, np.minimum(t[positive], light.width), False)
        f["Te"][positive] = T
    if len(positive):
        from .ts_core.light_current import illumination_flux
    for i in np.where(lit)[0]:
        time = min(t[i], light.width)
        if time == 0:
            for k in ("ni", "ne", "nHp", "nH2", "nH3", "Ge", "GHp", "GH2", "GH3", "phi", "Ez"):
                f[k][i] = 0.0
            continue
        n = light_ions(light, time, field)
        ion_outputs(f, i, z, n[:, 0], n[:, 1])
        f["ne"][i] = light_density(light, z, time)
        f["Ge"][i] = illumination_flux(light, z, time, f["ne"][i])
        np.divide(f["Ge"][i], f["ne"][i], out=f["ue"][i], where=f["ne"][i] > 0)
        potential, ef = light.force(np.r_[z, Z_REF_M], time)
        f["phi"][i] = potential[:-1] - potential[-1]
        f["Ez"][i] = ef[:-1]
        nbirth = light.birth(z, time)[0][0]
        f["THp"][i] = proton_temperature(light, z, time, nbirth)
    if len(dark) == 0:
        return result
    switch = Switch(light)
    delay = switch.snap_ion_time(t[dark] - light.width)
    n_switch = light_density(light, CENTERS, light.width)
    T_switch, spectrum = illuminated_electrons(light, CENTERS, [light.width], True, n_switch)
    times, ions, ft, fb, diag, D = afterglow(light, switch, field, spectrum, delay, reference_ions)
    result.diagnostics.update(
        diag,
        wall_reversal_delay_s=float(switch.reversal),
        ion_response_delay_s=float(switch.ion_time),
        wall_time_s=(times + light.width).tolist(),
        wall_ion_flux_m2_s=ions["wall"].tolist(),
    )
    if diag["iterations"]:
        result.diagnostics["feedback_status"] = "converged"
    early = delay <= switch.ion_time
    # Use the inherited frozen electron state at the left edge of the first
    # feedback step if the caller samples strictly inside that step.
    late = delay[~early]
    first_step = len(late) > 0 and np.any(late < ft[1])
    frozen_times = delay[early]
    if first_step and (not len(frozen_times) or frozen_times[-1] != switch.ion_time):
        frozen_times = np.r_[frozen_times, switch.ion_time]
    if len(frozen_times):
        from .ts_core.early_electrons import evaluate

        brackets = [clock_bracket(times, tau) for tau in frozen_times]
        charge = np.stack([at_time(D["n_charge_pre_molecular"], b) for b in brackets])
        density = np.stack([at_time(D["n"], b).sum(0) for b in brackets])
        en, eg, et = evaluate(
            light, switch, spectrum, frozen_times, charge, density, T_switch[0], n_switch
        )
        for i, n, j, T in zip(dark[early], en, eg, et):
            f["ne"][i] = sample_cells(z, n)
            f["Ge"][i] = sample_cells(z, j)
            np.divide(f["Ge"][i], f["ne"][i], out=f["ue"][i], where=f["ne"][i] > 0)
            f["Te"][i] = sample_cells(z, T)
        if first_step:
            fb["ne"][0], fb["Te"][0] = en[-1], et[-1]
    for i, tau, frozen in zip(dark, delay, early):
        at = clock_bracket(times, tau)
        ion_outputs(f, i, z, at_time(ions["n_cic"], at), at_time(ions["j_cic"], at))
        if "THp" in D:
            f["THp"][i] = sample_cells(z, at_time(D["THp"], at))
        if frozen:
            pot = switch.voltage(Z, tau)
            f["phi"][i] = np.interp(z, Z, pot) - np.interp(Z_REF_M, Z, pot)
            ef = -np.gradient(pot, Z, edge_order=1)
            f["Ez"][i] = np.interp(z, Z, ef)
            continue
        at = clock_bracket(ft, tau)
        left, right, _ = at
        flux = fb["Ge"][right]
        if left != right:
            # Keep the backward field difference on its own interval. Only the
            # center ion flux varies linearly between its two nodal values.
            flux = flux + (at_time(fb["ji"], at) - fb["ji"][right])
        f["ne"][i] = sample_cells(z, at_time(fb["ne"], at))
        f["Ge"][i] = sample_cells(z, flux)
        np.divide(f["Ge"][i], f["ne"][i], out=f["ue"][i], where=f["ne"][i] > 0)
        f["Te"][i] = sample_cells(z, at_time(fb["Te"], at))
        potential = at_time(fb["phi"], at)
        f["phi"][i] = np.interp(z, Z, potential) - np.interp(Z_REF_M, Z, potential)
        f["Ez"][i] = np.interp(z, FACES, at_time(fb["E"], at))
    return result


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 00:54 UTC
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:04 +0800
