"""Finite-beam gas electrons with zero to seven hydrogen collisions.

The original F birth velocities, nine-channel collision table and energy-sharing
laws define each path. Scrambled Sobol integration covers ordered collision and
birth times. Accumulating intervals in height gives moments and energy bins
from the same paths, including energy-dependent lateral escape.
"""

from functools import lru_cache
from math import factorial
from pathlib import Path

import numpy as np
from scipy.special import erf, erfinv
from scipy.stats import qmc

from ..ab_light import BEAM_RADIUS, STRIP, E, ME

ENERGY_EDGES = np.unique(
    np.r_[np.linspace(0, 2, 41), np.linspace(2, 20, 145), np.linspace(20, 86, 265), 90.0]
)


@lru_cache(maxsize=1)
def material():
    with np.load(Path(__file__).with_name("electron_material.npz"), allow_pickle=False) as data:
        return dict(data)


def scatter(v, randoms, rates):
    """Sample one daughter. The rate weight counts both ionization electrons."""
    energy = (ME / (2 * E)) * np.sum(v * v, axis=1)
    row = rates[np.minimum(np.rint(energy * 40).astype(int), len(rates) - 1)].copy()
    loss = row.sum(axis=1)
    row[:, 6:] *= 2
    birth = row.sum(axis=1)
    channel = (randoms[:, :1] * birth[:, None] > np.cumsum(row, axis=1)).sum(axis=1).clip(0, 8)
    cosine, azimuth = 2 * randoms[:, 1] - 1, 2 * np.pi * randoms[:, 2]
    sine = np.sqrt(1 - cosine * cosine)
    direction = np.column_stack((sine * np.cos(azimuth), sine * np.sin(azimuth), cosine))
    thresholds = np.array([0, 0.516, 11.18, 12.29, 12.30, 4.477, 15.42593, 18.076, 18.076])
    available = np.maximum(0.0, energy - thresholds[channel])
    daughter = available.copy()
    data = material()
    elastic_ion = channel == 6
    if elastic_ion.any():
        mask = elastic_ion
        fraction = data["bed"][
            np.rint(2 * available[mask]).astype(int).clip(0, 600),
            (257 * randoms[mask, 3]).astype(int).clip(0, 256),
        ]
        daughter[mask] *= np.where(randoms[mask, 4] < 0.5, fraction, 1 - fraction)
    diss = channel == 5
    probability, recoil = data["fragments"].T
    cap = np.interp(0.5 * available[diss], recoil, probability)
    daughter[diss] -= np.minimum(
        available[diss],
        2
        * np.interp(
            probability[0] + (cap - probability[0]) * randoms[diss, 5], probability, recoil
        ),
    )
    mask = channel >= 7
    if mask.any():
        pair = available[mask]
        sec = 8.3 * np.tan(randoms[mask, 3] * np.arctan(pair / 16.6))
        daughter[mask] = np.where(randoms[mask, 4] < 0.5, sec, pair - sec)
        co = np.sqrt(np.divide(daughter[mask], pair, out=np.zeros_like(pair), where=pair > 0))
        axis = v[mask] / np.linalg.norm(v[mask], axis=1)[:, None]
        side = np.cross(axis, np.eye(3)[np.argmin(abs(axis), axis=1)])
        side /= np.linalg.norm(side, axis=1)[:, None]
        transverse = np.cos(azimuth[mask, None]) * side + np.sin(azimuth[mask, None]) * np.cross(
            axis, side
        )
        direction[mask] = co[:, None] * axis + np.sqrt(1 - co * co)[:, None] * transverse
    return direction * np.sqrt(2 * E * np.maximum(daughter, 0) / ME)[:, None], loss, birth


def harmonic_aperture(vx, age, draw, vt):
    """Integrate Gaussian birth positions that stay inside the short-axis walls."""
    aperture, halfwidth = 0.010, STRIP / 2
    omega = np.sqrt(2) * vt / BEAM_RADIUS
    phase = omega * age
    sine, cosine = np.sin(phase), np.cos(phase)
    k = vx / omega
    denom = np.where(abs(cosine) < 1e-14, 1e-14, cosine)
    left, right = (-halfwidth - k * sine) / denom, (halfwidth - k * sine) / denom
    lo = np.maximum(-aperture, np.minimum(left, right))
    hi = np.minimum(aperture, np.maximum(left, right))
    angle = np.arcsin(np.clip(abs(k) / aperture, 0, 1))
    radius = np.sqrt(np.maximum(0, aperture**2 - k**2))
    hi = np.where(
        ((k >= 0) & (phase >= angle)) | ((k < 0) & (phase >= np.pi - angle)),
        np.minimum(hi, radius),
        hi,
    )
    lo = np.where(
        ((k < 0) & (phase >= angle)) | ((k >= 0) & (phase >= np.pi - angle)),
        np.maximum(lo, -radius),
        lo,
    )
    hi = np.where((abs(k) >= aperture) & (phase >= np.pi / 2), lo, hi)
    allowed = hi > lo
    lo, hi = np.where(allowed, lo, 0), np.where(allowed, hi, 0)
    el = erf(lo / BEAM_RADIUS)
    span = np.maximum(0, erf(hi / BEAM_RADIUS) - el)
    x0 = BEAM_RADIUS * erfinv(el + draw * span)
    return span / (2 * erf(halfwidth / BEAM_RADIUS)), vx * cosine - omega * x0 * sine


class GasEnsemble:
    def __init__(self, light, power=15):
        self.light = light
        a = material()
        weights = np.array([light.sig2, light.sigp, 2 * light.sigpp]) * light.ng
        self.strength = light.fw * weights.sum()
        wt = weights[a["channel"]] / np.bincount(a["channel"])[a["channel"]]
        cdf = np.cumsum(wt) / wt.sum()
        rates = a["rates"] * (light.params.pressure_pa / 5.0)
        self.orders = []
        for order in range(8):
            randoms = qmc.Sobol(7 * order + 3, scramble=True, seed=71 + order).random_base2(power)
            velocity = a["v"][np.searchsorted(cdf, randoms[:, -1]).clip(0, len(cdf) - 1)]
            velocities = [velocity]
            rates_path = []
            mass = np.ones(len(velocity))
            for j in range(order):
                start = order + 1 + 6 * j
                velocity, loss, born = scatter(velocity, randoms[:, start : start + 6], rates)
                rates_path.append(loss)
                velocities.append(velocity)
                mass *= born
            energy = ME / (2 * E) * np.sum(velocity**2, axis=1)
            rates_path.append(np.interp(energy, np.arange(len(rates)) * 0.025, rates.sum(axis=1)))
            segments = np.diff(
                np.c_[np.zeros(len(velocity)), np.sort(randoms[:, : order + 1], axis=1)], axis=1
            )
            paths = np.cumsum(np.stack(velocities[::-1], axis=1) * segments[:, :, None], axis=1)
            self.orders.append(
                (
                    order,
                    velocity,
                    segments.sum(axis=1),
                    paths[:, -1, :].copy(),
                    np.minimum(paths.min(axis=1), 0),
                    np.maximum(paths.max(axis=1), 0),
                    np.sum(segments * np.stack(rates_path[::-1], axis=1), axis=1),
                    mass / factorial(order + 1) / len(mass),
                    randoms[:, -2].copy(),
                )
            )

    def evaluate(self, z, time, histogram=False, ballistic_only=False):
        nz, bins = len(z), len(ENERGY_EDGES) - 1
        sums = np.zeros((nz, 5))
        hist = np.zeros((nz, bins)) if histogram else None
        for k, vel, age, endpoint, lower, upper, opacity, mass, draw in self.orders:
            if ballistic_only and k:
                break
            dx, dy, dz = (endpoint * time).T
            vy, vz = vel[:, 1], vel[:, 2]
            if k == 0 and not ballistic_only:
                ax, vx = harmonic_aperture(vel[:, 0], age * time, draw, self.light.vt)
            else:
                xl = np.maximum(-STRIP / 2, -0.010 + time * upper[:, 0])
                xr = np.minimum(STRIP / 2, 0.010 + time * lower[:, 0])
                ax = np.maximum(0, erf((xr - dx) / BEAM_RADIUS) - erf((xl - dx) / BEAM_RADIUS)) / (
                    2 * erf(STRIP / (2 * BEAM_RADIUS))
                )
                vx = vel[:, 0]
            yl = np.maximum(np.maximum(-0.010, -0.060 + time * upper[:, 1]), dy - 0.055)
            yr = np.minimum(np.minimum(0.010, 0.060 + time * lower[:, 1]), dy + 0.055)
            volume = ax * np.maximum(0, yr - yl) / 0.020
            weight = self.strength * mass * time ** (k + 1) * np.exp(-time * opacity) * volume
            first = np.searchsorted(z, time * upper[:, 2])
            last = np.maximum(first, np.searchsorted(z, 0.040 + dz, side="right"))
            energy = ME / (2 * E) * (vx**2 + vy**2 + vz**2)
            for sign, reflection in ((1, 1.0), (-1, self.light.R)):
                scale = np.exp(sign * self.light.kappa * z) * reflection
                w = weight * np.exp(-sign * self.light.kappa * dz)

                def span(v):
                    return np.cumsum(
                        np.bincount(first, v, minlength=nz + 1)
                        - np.bincount(last, v, minlength=nz + 1)
                    )[:-1]

                for j, v in enumerate((w, w * vx, w * vy, w * vz, w * 2 * energy)):
                    sums[:, j] += scale * span(v)
                if histogram:
                    idx = np.searchsorted(ENERGY_EDGES, energy, side="right").clip(1, bins) - 1
                    size = (nz + 1) * bins
                    counts = np.bincount(first * bins + idx, w, minlength=size) - np.bincount(
                        last * bins + idx, w, minlength=size
                    )
                    hist += scale[:, None] * np.cumsum(counts.reshape(-1, bins), axis=0)[:-1]
        return sums, None if hist is None else np.maximum(0, hist)


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:44 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
