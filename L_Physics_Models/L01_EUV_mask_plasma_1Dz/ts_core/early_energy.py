"""Temperature during charge reversal and the frozen-ion interval (eV).

The switch-off spectrum sets the mean energy. A decaying spatial memory, the
remaining uncollided births, and the energy-dependent loss cone set the local
temperature until the feedback field takes over.
"""

import numpy as np
from scipy.integrate import cumulative_trapezoid, trapezoid
from scipy.interpolate import PchipInterpolator
from scipy.optimize import brentq
from scipy.special import erf

from ..ab_light import BEAM_RADIUS, STRIP, SOURCE_DEPTH, E, EPS, ME, inverse_sheath
from ..ab_dark import M2
from .energy import early_temperature as birth_temperature, temperature, uncollided
from .gas_moments import material
from .rays import DZ
from .spectral_field import Spectrum
from .switch import published_delays
from .wall_energy import WallOrbits


def _cooling_clock(light):
    """One-ended energy loss closure for the local temperature perturbation."""
    mat = material()
    theta = mat["theta"]
    losses = PchipInterpolator(np.log(theta), mat["loss_terms"].sum(axis=1))
    gamma = 0.5 * (1 + np.log(M2 / (2 * np.pi * ME)))

    def loss(t):
        return (
            losses(np.log(t)) * (light.params.pressure_pa / 5)
            + gamma * t * np.sqrt(E * t / M2) / 0.020
        )

    equilibrium = brentq(loss, theta[0], light.vs)
    delta = np.geomspace(1e-10, max(25.0, theta[-1] * 0.99) - equilibrium, 16000)
    tgrid = equilibrium + delta
    clock = cumulative_trapezoid(1.5 * delta / loss(tgrid), x=np.log(delta), initial=0.0)

    def cool(t, delay):
        return np.interp(np.interp(t, tgrid, clock) - delay, clock, tgrid)

    return cool


def _hot_remnant(light, z, delays, sample_nodes, ion_time):
    """Five uncollided gas moments, with emission ages clipped by both light edges."""
    src = material()
    half = np.arange(0, 4096, 2)
    ids = np.r_[half, 4096 + half, 8192 + (2 * half[:, None] + [0, 1]).ravel()]
    c = src["channel"][ids]
    w = light.ng * np.array([light.sig2, light.sigp, 2 * light.sigpp])[c] / np.bincount(c)[c]
    v = src["v"][ids]
    nu = src["beta"][ids] * light.params.pressure_pa / 5
    end = delays + light.width
    # Preserve the pulse's published age quadrature and extend its logarithmic
    # spacing through ion response. Optical window edges are readouts of the
    # integrated moments and never subdivide an interval for another readout.
    limit = light.width + ion_time
    last = light.width + sample_nodes[-1] if len(sample_nodes) else limit
    base = np.geomspace(min(1e-14, light.width / 1000), last, 901)
    ratio = base[-1] / base[-2]
    extra = np.arange(1, int(np.ceil(np.log(limit / last) / np.log(ratio))) + 1)
    ages = np.unique(np.r_[0.0, base, np.minimum(last * ratio**extra, limit),
                           sample_nodes, light.width + sample_nodes, limit])
    endpoints = np.r_[delays, end]
    hi = np.searchsorted(ages, endpoints).clip(1, len(ages) - 1)
    fraction_at_edge = (endpoints - ages[hi - 1]) / (ages[hi] - ages[hi - 1])
    out = np.zeros((len(delays), len(z), 5))
    for k in range(0, len(v), 256):
        sl = slice(k, k + 256)
        vel = v[sl]
        dx, dy = ages[:, None] * vel[:, 0], ages[:, None] * vel[:, 1]
        xl, xr = np.maximum(-STRIP / 2 - dx, -0.010), np.minimum(STRIP / 2 - dx, 0.010)
        wx = np.maximum(erf(xr / BEAM_RADIUS) - erf(xl / BEAM_RADIUS), 0) / (
            2 * erf(STRIP / (2 * BEAM_RADIUS))
        )
        wy = (
            np.maximum(0.0, np.minimum(0.010 - dy, 0.055) - np.maximum(-0.010 - dy, -0.055)) / 0.020
        )
        acc = cumulative_trapezoid(
            wx * wy * np.exp(-ages[:, None] * nu[sl]), x=ages, axis=0, initial=0
        )
        reach = np.where(vel[:, 2] > 0, z[:, None], SOURCE_DEPTH - z[:, None]) / np.maximum(
            abs(vel[:, 2]), 1e-90
        )
        reach = np.clip(reach, 0, ages[-1])
        ix = np.searchsorted(ages, reach).clip(1, len(ages) - 1)
        fraction = (reach - ages[ix - 1]) / (ages[ix] - ages[ix - 1])
        cols = np.arange(len(vel))
        cut = acc[ix - 1, cols] + fraction * (acc[ix, cols] - acc[ix - 1, cols])
        moments = w[sl, None] * np.column_stack(
            [np.ones(len(vel)), vel, (ME / E) * np.sum(vel * vel, axis=1)]
        )
        edge_values = acc[hi] + (fraction_at_edge[:, None] - 1) * (acc[hi] - acc[hi - 1])
        lower, upper = np.split(edge_values, 2)
        for j, (lo, up) in enumerate(zip(lower, upper)):
            out[j] += (np.minimum(up, cut) - np.minimum(lo, cut)) @ moments
    return (
        out
        * light.fw
        * (np.exp(light.kappa * z) + light.R * np.exp(-light.kappa * z))[None, :, None]
    )


def _switch_reference(light, z, n_switch):
    """Reconstruct the precursor moments whose afterglow ratio is transported."""
    t = light.width
    nb = light.ion_total([0.010], t)[0][0]
    if t * np.sqrt(nb * E**2 / (ME * EPS)) <= 1:
        return birth_temperature(light, WallOrbits(light), z, t)
    ions = light.ion_total(z, t)[0]
    psi, _, _ = inverse_sheath(z, np.log(light.wall_density / nb), nb, light.vs)
    ab_excess = nb * (np.expm1(psi) + np.exp(psi) * erf(np.sqrt(psi)))
    excess = np.maximum(n_switch - ions, 0)
    ratio = np.divide(excess, ab_excess, out=np.zeros_like(excess), where=ab_excess > 0)
    qw = light.vs * (3 * ab_excess - 2 * nb * np.sqrt(psi / np.pi)) * ratio
    qw += np.where(ab_excess == 0, 3 * light.vs * excess, 0)
    moments = uncollided(light, z, t)
    cold = np.maximum(n_switch - excess - moments[:, 0], 0.0)
    moments[:, 0] += excess + cold
    moments[:, 4] += qw + 3 * light.vs * cold
    return temperature(moments)


def _memory(spectrum, tau, T):
    x = np.linspace(0.0001, 8, 1000) ** 2
    w = np.sqrt(x) * np.exp(-x) * (x - 1.5) ** 2
    v = np.sqrt(2 * E * T * x / ME)
    y = spectrum.light.ng * v * spectrum.sigma("elastic_m2", T * x) * tau
    psi = np.where(y < 1e-4, 0.5 * y * y * (1 - y / 3), y + np.expm1(-y))
    h = v * v * tau * tau / 3 * np.divide(psi, y * y, out=np.full_like(y, 0.5), where=y > 0)
    return trapezoid(w * np.exp(-((np.pi / 0.020) ** 2) * h), x) / trapezoid(w, x)


def _matched_shape(spectrum, b, A, ni, z):
    """Composite of the quasineutral presheath and the ion-matrix field."""
    density0, _, temp0 = spectrum.moments(b, [0.0])
    ni0 = np.interp(0.010, z, ni)
    grid = b * np.linspace(0, 1, 401) ** 2
    density = spectrum.moments(b, grid)[0] / density0[0]
    outer = np.interp(np.clip(ni / ni0, density[-1], 1), density[::-1], grid[::-1])
    ld = np.sqrt(EPS * A / (E * np.maximum(ni, 1.0)))
    f = z - 3 * ld
    cross = np.flatnonzero(f[1:] * f[:-1] <= 0)
    i = cross[0] if len(cross) else np.argmin(abs(f))
    prim = cumulative_trapezoid(1 - density, x=grid, initial=0)
    keep = (grid > 0) & (prim > 0)
    potential = grid[keep]
    dist = cumulative_trapezoid(1 / np.sqrt(2 * prim[keep]), x=potential, initial=0)
    inner = np.interp(z / ld[i], dist[-1] - dist[::-1], potential[::-1], right=0.0)
    local = outer + (1 - outer / b) * inner
    return spectrum.moments(b, local)[2] / temp0[0]


def early_temperature(
    light,
    switch,
    spectrum_init,
    z_m,
    tau_s,
    ne_pre_ru,
    core_temperature,
    Te_switch,
    n_switch,
    n_ions,
):
    """Temperature [eV] on canonical cells for delays up to the ion response.

    ne_pre_ru is the electron density before the optional two short-delay
    trajectory diagnostics are applied. The spectral history is local to this
    calculation so sampling it cannot advance the feedback solver twice.
    """
    z = np.asarray(z_m, dtype=float)
    tau = switch.snap_ion_time(np.atleast_1d(np.asarray(tau_s, dtype=float)))
    T0 = np.asarray(Te_switch)
    if not len(tau):
        return np.empty((0, len(z)))
    if np.any(tau < 0) or np.any(tau > switch.ion_time):
        raise ValueError("Early afterglow temperature requires 0 <= delay <= ion response time.")
    cool = _cooling_clock(light)
    spec = Spectrum(light, spectrum_init)
    states = {float(t): None for t in tau if t > 0}
    nominal = switch.snap_ion_time(published_delays(light.width))
    sample_nodes = nominal[(nominal > 0) & (nominal <= switch.ion_time)]
    if states:
        spec.prefeedback(switch, states, sample_nodes)
    average = lambda v: np.average(v, weights=np.asarray(n_switch) * DZ)
    Tbar = average(T0)
    legacy = _switch_reference(light, z, n_switch)
    hot = _hot_remnant(light, z, tau, sample_nodes, switch.ion_time)
    out = np.empty_like(hot[:, :, 0])
    for i, t in enumerate(tau):
        if t == 0:
            out[i] = T0
            continue
        b, A, T, spec.ell = states[float(t)]
        pop = hot[i].copy()
        cold = np.maximum(ne_pre_ru[i] - pop[:, 0], 0.0)
        core = np.where(np.isfinite(core_temperature[i]), core_temperature[i], cool(light.vs, t))
        pop[:, 0] += cold
        pop[:, 4] += 3 * core * cold
        local = cool(T0, t)
        glob = T + (local - average(local)) * _memory(spec, t, Tbar)
        result = temperature(pop) * glob / cool(legacy, t)
        if t > switch.reversal:
            shape = _matched_shape(spec, b, A, n_ions[i], z)
            fraction = -np.expm1(
                -(t - switch.reversal) * np.sqrt(8 * E * glob / (np.pi * ME)) / 0.020
            )
            result += (shape * glob - result) * fraction
        out[i] = result
    return out


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:02 +08:00
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (赵隐剑), Codex-assisted, 2026-12-03 16:18 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:08 +0800
