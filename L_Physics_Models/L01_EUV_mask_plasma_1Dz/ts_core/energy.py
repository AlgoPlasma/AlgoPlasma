"""Illuminated TS energy moments and the spectrum passed across switch-off."""

from functools import lru_cache

import numpy as np
from scipy.integrate import cumulative_trapezoid
from scipy.optimize import brentq
from scipy.special import erf, gammainc, ndtr, roots_genlaguerre

from ..ab_light import E, EPS, ME, STRIP, BEAM_RADIUS
from .gas_moments import GasEnsemble, material, ENERGY_EDGES
from .rays import CENTERS, FACES, DZ
from .wall_energy import WallOrbits


def temperature(moments):
    n = moments[:, 0]
    drift = np.divide(moments[:, 1:4], n[:, None], out=np.zeros((len(n), 3)), where=n[:, None] > 0)
    raw = np.divide(moments[:, 4], n, out=np.full_like(n, np.nan), where=n > 0)
    return (raw - ME / E * np.sum(drift**2, axis=1)) / 3


def uncollided(light, z, t):
    """Free gas birth spectrum in the early C closure (paired optical nodes)."""
    data = material()
    half = np.arange(0, 4096, 2)
    ix = np.r_[half, 4096 + half, 8192 + (2 * half[:, None] + [0, 1]).ravel()]
    channel = data["channel"][ix]
    weight = (
        light.ng
        * np.array([light.sig2, light.sigp, 2 * light.sigpp])[channel]
        / np.bincount(channel)[channel]
    )
    rates = data["beta"][ix] * light.params.pressure_pa / 5.0
    speeds = data["v"][ix]
    ages = np.unique(np.r_[0.0, np.geomspace(min(1e-15, t / 2000), t, 257)])
    result = np.zeros((len(z), 5))
    for start in range(0, len(speeds), 256):
        sl = slice(start, start + 256)
        v = speeds[sl]
        dx = ages[:, None] * v[:, 0]
        dy = ages[:, None] * v[:, 1]
        lo = np.maximum(-STRIP / 2 - dx, -0.010)
        hi = np.minimum(STRIP / 2 - dx, 0.010)
        ax = np.maximum(0, erf(hi / BEAM_RADIUS) - erf(lo / BEAM_RADIUS)) / (
            2 * erf(STRIP / (2 * BEAM_RADIUS))
        )
        ay = np.maximum(0, np.minimum(0.010 - dy, 0.055) - np.maximum(-0.010 - dy, -0.055)) / 0.020
        integ = cumulative_trapezoid(
            ax * ay * np.exp(-ages[:, None] * rates[sl]), x=ages, axis=0, initial=0
        )
        reach = np.where(v[:, 2] > 0, z[:, None], 0.040 - z[:, None]) / np.maximum(
            abs(v[:, 2]), 1e-90
        )
        reach = np.minimum(reach, t)
        i = np.searchsorted(ages, reach).clip(1, len(ages) - 1)
        frac = (reach - ages[i - 1]) / (ages[i] - ages[i - 1])
        ids = np.arange(len(v))
        birth = integ[i - 1, ids] + frac * (integ[i, ids] - integ[i - 1, ids])
        moments = np.column_stack([np.ones(len(v)), v, ME / E * np.sum(v * v, axis=1)])
        result += birth @ (moments * weight[sl, None])
    return (
        light.fw * (np.exp(light.kappa * z) + light.R * np.exp(-light.kappa * z))[:, None] * result
    )


def early_temperature(light, wall, z, t):
    if t <= 0:
        return np.full(len(z), np.nan)
    gas = uncollided(light, z, t)
    ballistic = wall.ballistic(z, t)
    if t <= light.free_time:
        return temperature(gas + ballistic)
    ions, flux = light.ion_total(z, t)
    ne, Ge, _, _ = light.electrons(z, t, ions, flux)
    nb = light.ion_total([0.010], t)[0][0]
    excess = np.maximum(0, ne - ions)
    # Invert the planar excess density to recover the reflected second moment.
    lo = np.zeros_like(excess)
    hi = np.sqrt(np.log1p(excess / nb))
    for _ in range(28):
        root = 0.5 * (lo + hi)
        density = nb * (np.expm1(root**2) + np.exp(root**2) * erf(root))
        high = density >= excess
        lo = np.where(high, lo, root)
        hi = np.where(high, root, hi)
    qwall = light.vs * (3 * excess - 2 * nb * (lo + hi) / 2 / np.sqrt(np.pi))
    at_front = (abs(excess - ballistic[:, 0]) <= 1e-8 * np.maximum(ballistic[:, 0], 1)) & (
        t * t * E**2 * nb < ME * EPS
    )
    cold = np.maximum(ne - gas[:, 0] - excess, 0)
    gas[:, 0] += excess + cold
    gas[:, 3] += Ge - flux
    gas[:, 4] += np.where(at_front, ballistic[:, 4], np.maximum(0, qwall)) + 3 * light.vs * cold
    return temperature(gas)


def initial_ratio(gas, wall, gas_hist, wall_hist, Te, number):
    """Rescale the two local laboratory histograms to the local scalar budget."""
    xf = np.linspace(0, np.sqrt(55.0), 193) ** 2
    x = (0.5 * (np.sqrt(xf[1:]) + np.sqrt(xf[:-1]))) ** 2
    local = number * DZ
    theta = np.average(Te, weights=local)
    energy = (
        1.5 * Te * (gas[:, 0] + wall[:, 0]) / np.maximum(0.5 * (gas[:, 4] + wall[:, 4]), 1e-100)
    )
    density = np.zeros_like(x)
    centers = 0.5 * (ENERGY_EDGES[1:] + ENERGY_EDGES[:-1])
    for pop, hist in ((gas, gas_hist), (wall, wall_hist)):
        for j, h in enumerate(hist):
            if h.sum() <= 0 or pop[j, 0] <= 0:
                continue
            mean = centers @ h / h.sum()
            factor = 0.5 * pop[j, 4] / pop[j, 0] * energy[j] / mean
            frac = local[j] / local.sum() * pop[j, 0] / (gas[j, 0] + wall[j, 0])
            cdf = np.r_[0, np.cumsum(h) / h.sum()]
            density += frac * np.diff(
                np.interp(theta * xf / factor, ENERGY_EDGES, cdf, left=0, right=1)
            )
    base = np.diff(gammainc(1.5, xf))
    tail = x > 15
    base[tail] = (2 / np.sqrt(np.pi)) * np.sqrt(x[tail]) * np.exp(-x[tail]) * np.diff(xf)[tail]
    return dict(x=x, ratio=np.maximum(density / base, np.finfo(float).eps), temperature_eV=theta)


class IlluminatedEnergy:
    def __init__(self, light):
        self.light = light
        self.wall = WallOrbits(light)
        self.gas = GasEnsemble(light)

        def collective(t):
            nb = light.ion_total([0.010], t)[0][0]
            return t * np.sqrt(nb * E**2 / (EPS * ME)) - 1

        self.tc = (
            brentq(collective, 0, light.width, xtol=1e-18)
            if collective(light.width) > 0
            else light.width
        )
        self.K = None

    def residual(self, z, t):
        light = self.light
        if self.K is None:
            zero = self.gas.evaluate(CENTERS, self.tc)[0] + self.wall.evaluate(CENTERS, self.tc)[0]
            self.K = zero[:, 0] * (
                early_temperature(light, self.wall, CENTERS, self.tc) - temperature(zero)
            )
        data = material()
        nodes, weights = roots_genlaguerre(40, 0.5)
        freq = np.interp(
            light.vs * nodes, 0.025 * np.arange(len(data["rates"])), data["rates"][:, 0]
        )
        rate = (weights @ freq) / weights.sum() * light.params.pressure_pa / 5
        loss = (
            np.interp(light.vs, data["theta"], data["loss_terms"].sum(axis=1))
            * light.params.pressure_pa
            / 5
            / (1.5 * light.vs)
        )
        dt = t - self.tc
        u = rate * dt
        sigma = np.sqrt(
            2 * light.vt**2 / rate**2 * (u + np.expm1(-u) if u > 1e-4 else u * u * (0.5 - u / 6))
        )
        edges = np.r_[FACES, 0.040]
        width = max(sigma, 1e-30)
        kernel = np.diff(
            ndtr((edges - z[:, None]) / width) - ndtr((edges + z[:, None]) / width), axis=1
        )
        lateral = erf(STRIP / (2 * np.sqrt(BEAM_RADIUS**2 + 2 * sigma**2))) / erf(
            STRIP / (2 * BEAM_RADIUS)
        )
        return lateral * np.exp(-loss * dt) * (kernel @ np.r_[self.K, self.K[-1]])

    def evaluate(self, z, t, histogram=False, switch_density=None):
        if t <= self.tc and not histogram:
            return early_temperature(self.light, self.wall, z, t), None
        g, gh = self.gas.evaluate(z, t, histogram=histogram)
        w, wh = self.wall.evaluate(z, t, histogram=histogram)
        n = (g + w)[:, 0]
        Te = (
            early_temperature(self.light, self.wall, z, t)
            if t <= self.tc
            else temperature(g + w)
            + np.divide(self.residual(z, t), n, out=np.zeros_like(n), where=n > 0)
        )
        spec = None
        if histogram:
            if switch_density is None:
                ion, flux = self.light.ion_total(z, t)
                switch_density = self.light.electrons(z, t, ion, flux)[0]
            spec = initial_ratio(g, w, gh, wh, Te, switch_density)
        return Te, spec


@lru_cache(maxsize=3)
def _model(light):
    return IlluminatedEnergy(light)


def illuminated_electrons(light, z_m, t_s, initial_spectrum=True, switch_density=None):
    """Evaluate temperatures at requested samples; optionally also at switch-off on the fixed diagnostic grid."""
    z = np.atleast_1d(np.asarray(z_m, float))
    times = np.atleast_1d(np.asarray(t_s, float))
    if np.any(times < 0) or np.any(times > light.width * (1 + 1e-12)):
        raise ValueError("Illuminated moments require times between onset and switch-off.")
    solver = _model(light)
    out = np.empty((len(times), len(z)))
    init = None
    for i, t in enumerate(times):
        endpoint = np.isclose(t, light.width, rtol=1e-12, atol=0)
        sample = initial_spectrum and endpoint and np.array_equal(z, CENTERS)
        out[i], state = solver.evaluate(
            z, min(t, light.width), histogram=sample, switch_density=switch_density
        )
        if state is not None:
            init = state
    if initial_spectrum and init is None:
        _, init = solver.evaluate(
            CENTERS, light.width, histogram=True, switch_density=switch_density
        )
    return out, init


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:47 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
