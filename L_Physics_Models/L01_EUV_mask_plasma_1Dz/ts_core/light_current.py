"""Illuminated TS electron number flux, positive away from the mask.

Finite-age directional reservoirs match the gas density and whole-metal current.
After two transverse crossings a harmonic extension carries the return current.
"""

from functools import lru_cache
from math import factorial
from pathlib import Path

import numpy as np
from scipy.integrate import cumulative_trapezoid
from scipy.interpolate import PchipInterpolator
from scipy.optimize import brentq
from scipy.special import erf, ndtr, roots_laguerre, roots_legendre
from scipy.stats import qmc

from ..ab_light import BEAM_RADIUS, STRIP, E, ME, EPS, inverse_sheath
from .energy import uncollided
from .gas_moments import material, scatter
from .light_density import light_density, split_profile

METAL_WIDTH = 0.0175
REFERENCE_Z = 0.010


def beam_mean(width, power):
    radius = BEAM_RADIUS / np.sqrt(power)
    return radius * np.sqrt(np.pi) * erf(width / (2 * radius)) / width


def gas_overlap(disp, low, high, age, width, length):
    """Gaussian x illumination and uniform y illumination truncated by walls."""
    dx, dy = disp[:, :2].T * age
    xl = np.maximum(-width / 2, -0.010 + high[:, 0] * age)
    xr = np.minimum(width / 2, 0.010 + low[:, 0] * age)
    ax = np.maximum(erf((xr - dx) / BEAM_RADIUS) - erf((xl - dx) / BEAM_RADIUS), 0)
    ax *= STRIP / (2 * width * erf(STRIP / (2 * BEAM_RADIUS)))
    yl = np.maximum(np.maximum(-length / 2, -0.060 + high[:, 1] * age), dy - 0.055)
    yr = np.minimum(np.minimum(length / 2, 0.060 + low[:, 1] * age), dy + 0.055)
    return ax * np.maximum(yr - yl, 0) / length


class GasCurrent:
    """Retarded gas moments (0–7 collisions) on the diagnostic mesh.

    Integrate the incoming gas flux over the entire metal independently of the
    central-strip moments. Inputs are material and birth distributions.
    """

    def __init__(self, light):
        faces = np.loadtxt(Path(__file__).with_name("diagnostic_faces.csv"), delimiter=",")
        self.z = np.unique(np.r_[0.0, (faces[1:] + faces[:-1]) / 2, REFERENCE_Z, 0.020])
        end = min(light.width, 2 * METAL_WIDTH / light.vt + 1e-9)
        regular = np.arange(0, end, 5e-10)
        self.ages = np.unique(
            np.r_[
                0.0,
                end,
                regular,
                np.geomspace(min(1e-11, end / 100), light.width, 100),
                np.geomspace(min(1e-11, end / 100), light.width, 160),
            ]
        )
        self.ages = self.ages[self.ages <= end]
        n = len(self.z)
        derivatives = np.zeros((len(self.ages), 2 * n + 1))
        d = material()
        weights = light.ng * np.array([light.sig2, light.sigp, 2 * light.sigpp])[d["channel"]]
        weights /= np.bincount(d["channel"])[d["channel"]]
        cdf = np.cumsum(weights) / weights.sum()
        rates = d["rates"] * (light.params.pressure_pa / 5)
        eg = 0.025 * np.arange(len(rates))
        # Independent Sobol ensembles for the central strip and whole metal.
        for seed in (51, 103):
            for order in range(8):
                rnd = qmc.Sobol(7 * order + 1, scramble=True, seed=seed + order).random_base2(14)
                v = d["v"][np.searchsorted(cdf, rnd[:, -1]).clip(0, len(cdf) - 1)]
                velocities = [v]
                frequencies = []
                gain = np.ones(len(v))
                for j in range(order):
                    start = order + 6 * j
                    v, loss, birth = scatter(v, rnd[:, start : start + 6], rates)
                    velocities.append(v)
                    frequencies.append(loss)
                    gain *= birth
                kinetic = (ME / (2 * E)) * np.sum(v * v, axis=1)
                frequencies.append(np.interp(kinetic, eg, rates.sum(axis=1)))
                fraction = np.diff(
                    np.c_[np.zeros(len(v)), np.sort(rnd[:, :order], axis=1), np.ones(len(v))],
                    axis=1,
                )
                path = np.cumsum(fraction[:, :, None] * np.stack(velocities[::-1], axis=1), axis=1)
                disp = path[:, -1, :]
                low, high = np.minimum(0, path.min(axis=1)), np.maximum(0, path.max(axis=1))
                opacity = (fraction * np.stack(frequencies[::-1], axis=1)).sum(axis=1)
                source = gain * light.fw * weights.sum() / (factorial(order) * len(v))
                wall = high[:, 2] <= 0
                ep = np.exp(light.kappa * self.z)
                for j, age in enumerate(self.ages):
                    dz = age * disp[:, 2]
                    base = source * (age**order) * np.exp(-age * opacity)
                    plus, minus = np.exp(-light.kappa * dz), np.exp(light.kappa * dz)
                    if seed == 103:
                        mask = wall & (dz >= -0.040)
                        whole = gas_overlap(
                            disp[mask], low[mask], high[mask], age, METAL_WIDTH, 0.1175
                        )
                        derivatives[j, -1] += np.sum(
                            base[mask] * (plus[mask] + light.R * minus[mask]) * v[mask, 2] * whole
                        )
                        continue
                    core = base * gas_overlap(disp, low, high, age, STRIP, 0.020)
                    first = np.searchsorted(self.z, age * high[:, 2])
                    last = np.maximum(first, np.searchsorted(self.z, 0.040 + dz, side="right"))

                    def span(w):
                        return np.cumsum(
                            np.bincount(first, w, minlength=n + 1)
                            - np.bincount(last, w, minlength=n + 1)
                        )[:-1]

                    for col, weight in ((0, core), (n, core * v[:, 2])):
                        derivatives[j, col : col + n] += ep * span(
                            weight * plus
                        ) + light.R / ep * span(weight * minus)
        values = cumulative_trapezoid(derivatives, x=self.ages, axis=0, initial=0)
        self.curve = PchipInterpolator(self.ages, values, axis=0)

    def moments(self, z, t):
        values = self.curve(np.clip(t, 0, self.ages[-1]))
        n = len(self.z)
        return np.interp(z, self.z, values[:n]), np.interp(z, self.z, values[n : 2 * n]), values[-1]


@lru_cache(maxsize=3)
def gas_current(light):
    return GasCurrent(light)


@lru_cache(maxsize=6)
def clocks(light):
    d = material()
    c = d["channel"]
    weights = np.array([light.sig2, light.sigp, 2 * light.sigpp])[c] / np.bincount(c)[c]
    renewal = np.average(d["beta"], weights=weights) * light.params.pressure_pa / 5
    v, w = roots_laguerre(72)
    rates = d["rates"].sum(axis=1) * (light.params.pressure_pa / 5)
    thermal = np.dot(
        w, 2 * np.sqrt(v / np.pi) * np.interp(light.vs * v, 0.025 * np.arange(len(rates)), rates)
    )

    def response(t):
        return t * np.sqrt(E**2 * light.ion_total([REFERENCE_Z], t)[0][0] / (EPS * ME)) - 1

    onset = brentq(response, 0.0, light.width, xtol=1e-18) if response(light.width) > 0 else np.inf
    if np.isfinite(onset):
        dt = min(5e-10, onset / 4)
        bounds = dt * (np.floor(onset / dt) + np.array([0.0, 1.0]))
        onset = np.interp(0.0, [response(t) for t in bounds], bounds)
    return onset, 2 * METAL_WIDTH / light.vt, renewal, thermal


def directional_kernels(light, z, t, nb):
    """Finite-age density and flux kernels for G and G² illumination."""
    heights = np.unique(np.r_[0.0, z, REFERENCE_Z, np.linspace(0, 0.020, 257)])
    y, _, _ = inverse_sheath(heights, np.log(light.wall_density / nb), nb, light.vs)
    residual, weight = roots_laguerre(48)
    v = light.vt * np.sqrt(2 * (residual[None, :] + y[:, None]))
    ev = light.vs * (1 + residual[None, :] + y[:, None])
    rates = material()["rates"].sum(axis=1) * (light.params.pressure_pa / 5.0)
    nu = np.interp(ev, 0.025 * np.arange(len(rates)), rates)
    ids = np.searchsorted(heights, z)
    dt = cumulative_trapezoid(1 / v, x=heights, axis=0, initial=0)[ids]
    opacity = cumulative_trapezoid(nu / v, x=heights, axis=0, initial=0)[ids]
    travel = np.maximum(light.vt * dt, 1e-25)

    def primitive(x):
        return x * ndtr(x) + np.exp(-0.5 * x * x) / np.sqrt(2 * np.pi)

    ay = np.clip(
        travel / 0.010 * (primitive(0.06875 / travel) - primitive(0.04875 / travel)) - 1, 0, 1
    )
    c = np.sqrt(2 / np.pi) * light.vt
    gx, gw = roots_legendre(18)
    result = []
    for p in (1, 2):
        b = BEAM_RADIUS / np.sqrt(p)
        extent = 4.5 * b - METAL_WIDTH / 2
        outside = METAL_WIDTH / 2 + extent * (gx + 1) / 2
        coeff = extent * gw * np.exp(-((outside / b) ** 2)) / (STRIP * beam_mean(STRIP, p))
        ar = erf(STRIP / (2 * np.sqrt(b * b + 2 * travel * travel))) / erf(STRIP / (2 * b))
        den = np.sqrt(2) * travel[:, :, None]
        tail = (erf((STRIP / 2 - outside) / den) - erf((-STRIP / 2 - outside) / den)) / 2
        ax = ar - tail @ coeff
        kernel = ax * ay * np.exp(-opacity) * (dt <= t) * weight
        result.extend((kernel.sum(axis=1), (kernel * c / v[ids]).sum(axis=1)))
    return result


def growth(light, z, t):
    sample = np.unique(np.r_[z, REFERENCE_Z])
    nb, ji = light.ion_total([REFERENCE_Z, 0], t)
    c = np.sqrt(2 / np.pi) * light.vt
    ng, jg, jmetal = gas_current(light).moments(sample, t)
    k1, h1, k2, h2 = directional_kernels(light, sample, t, nb[0])
    r1 = beam_mean(STRIP, 1) / beam_mean(METAL_WIDTH, 1)
    r2 = beam_mean(STRIP, 2) / beam_mean(METAL_WIDTH, 2)
    ib = np.searchsorted(sample, REFERENCE_Z)
    drive = -jmetal + ji[1] / r1
    capacity = c * max(nb[0] - ng[ib], 0)
    incoming = max(0.0, (capacity - r2 * drive * h2[ib]) / (2 - h1[ib] + h2[ib] * r2 / r1))
    outgoing = r2 * (drive + incoming / r1)
    return (jg + outgoing * k2 - incoming * k1)[np.searchsorted(sample, z)]


def steady(light, z, t):
    """Half-plane Poisson kernel averaged across the central strip."""
    _, _, edge, _, amplitude, _ = split_profile(light, z, t)
    nb = light.ion_total([REFERENCE_Z], t)[0][0]
    ion_wall = light.ion_total([0.0], t)[1][0]
    ion = light.ion_total(z, t)[1]
    c = light.vt * np.sqrt(2 / np.pi)
    q, w = roots_legendre(48)
    zeta = np.maximum(z - edge, 0)
    current = np.zeros_like(z)
    for left, right in (
        (-METAL_WIDTH / 2, -STRIP / 2),
        (-STRIP / 2, STRIP / 2),
        (STRIP / 2, METAL_WIDTH / 2),
    ):
        x = ((right + left) + (right - left) * q) / 2
        g = np.exp(-((x / BEAM_RADIUS) ** 2))
        gj = (
            g
            / beam_mean(STRIP, 1)
            * (c * nb * (amplitude * g - 1) / (amplitude * g + 1) - ion_wall)
        )
        segment = gj * w * (right - left) / 2
        interior = zeta <= 1e-14
        if left == -STRIP / 2:
            current[interior] += segment.sum() / STRIP
        h = zeta[~interior, None]
        angle = np.arctan((STRIP / 2 - x) / h) + np.arctan((STRIP / 2 + x) / h)
        current[~interior] += np.sum(angle * segment, axis=1) / (np.pi * STRIP)
    return current + ion


def initial(light, z, t, ne):
    if t <= light.free_time:
        return uncollided(light, z, t)[:, 3] + light.emission * np.exp(
            -0.5 * (z / (light.vt * t)) ** 2
        )
    n, ion = light.ion_total(z, t)
    density, flux, _, _ = light.electrons(z, t, n, ion)
    return ne * np.divide(flux, density, out=np.zeros_like(z), where=density > 0)


@lru_cache(maxsize=32)
def adjustments(light, heights):
    z = np.asarray(heights)
    onset, cross, renewal, _ = clocks(light)
    # Match the rapid change of the precursor across the 0.5-ns sampling
    # interval by interpolating the pre-existing moments as in the paper.
    dt = min(5e-10, onset / 4)
    start = (np.floor(onset / dt) - 1) * dt
    times = start + np.arange(4) * dt
    match = PchipInterpolator(
        times, [initial(light, z, t, light_density(light, z, t)) for t in times], axis=0
    )(onset)
    raw = PchipInterpolator(times, [growth(light, z, t) for t in times], axis=0)(onset)
    first = match - raw
    if cross >= light.width or onset >= cross:
        return first, None
    later = (
        growth(light, z, cross)
        + first * np.exp(-renewal * (cross - onset))
        - steady(light, z, cross)
    )
    return first, later


def illumination_flux(light, z_m, time, ne):
    """Signed normal electron number flux [m⁻² s⁻¹] on requested heights."""
    z = np.atleast_1d(np.asarray(z_m, dtype=float))
    if time == 0:
        return np.zeros_like(z)
    onset, cross, renewal, thermal = clocks(light)
    if time <= onset:
        return initial(light, z, time, ne)
    first, later = adjustments(light, tuple(z))
    if time <= cross or later is None:
        return growth(light, z, time) + first * np.exp(-renewal * (time - onset))
    return steady(light, z, time) + later * np.exp(-thermal * (time - cross))


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:53 +08:00
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
