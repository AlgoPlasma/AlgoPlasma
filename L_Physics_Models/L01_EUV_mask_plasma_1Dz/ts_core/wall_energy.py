"""Finite-age wall-emission orbits, including work in the growing sheath."""

from functools import lru_cache

import numpy as np
from scipy.integrate import cumulative_trapezoid
from scipy.optimize import brentq
from scipy.special import erf, erfc, roots_legendre

from ..ab_light import BEAM_RADIUS, STRIP, E, EPS, ME, _sheath_function
from .gas_moments import ENERGY_EDGES, material


@lru_cache(maxsize=8)
def rule(order):
    x, w = roots_legendre(order)
    return (1 + x) / 2, w / 2


def transverse(age, light, half, metal, gaussian, order=30):
    """Split at both tangential-velocity limits of the emitting face."""
    q, w = rule(order)
    travel = np.maximum(age * light.vt, 1e-30)
    edges = [
        np.zeros_like(travel),
        np.minimum((metal - half) / travel, 12.0),
        np.minimum((metal + half) / travel, 12.0),
    ]
    speeds, weights = [], []
    for lo, hi in zip(edges, edges[1:]):
        du = (hi - lo)[:, None]
        u = lo[:, None] + du * q
        dx = travel[:, None] * u
        left, right = np.maximum(-half - dx, -metal), np.minimum(half - dx, metal)
        aperture = (
            (erf(right / BEAM_RADIUS) - erf(left / BEAM_RADIUS)) / (2 * erf(half / BEAM_RADIUS))
            if gaussian
            else (right - left) / (2 * half)
        )
        speeds.append(u * u)
        weights.append(aperture * np.sqrt(2 / np.pi) * np.exp(-u * u / 2) * du * w)
    return np.concatenate(speeds, axis=1), np.concatenate(weights, axis=1)


class WallOrbits:
    def __init__(self, light):
        self.light = light
        self.q = np.linspace(0, 2.4, 3601)
        self.h = _sheath_function(self.q)
        self.length = cumulative_trapezoid(4 / self.h, x=self.q, initial=0)
        self.times = np.r_[0.0, np.geomspace(min(1e-13, light.width / 1000), light.width, 384)]
        nb = np.array([light.ion_total([0.010], t)[0][0] for t in self.times])
        free = E * light.emission * light.vt * np.sqrt(np.pi / 8) * self.times**2 / (EPS * light.vs)
        barrier = np.maximum(0, np.minimum(np.log(light.wall_density / np.maximum(1, nb)), free))
        self.scale = np.sqrt(EPS * light.vs / (2 * E * light.wall_density)) * np.exp(barrier / 2)
        self.length_at_wall = np.interp(barrier**0.25, self.q, self.length)
        self.rate = material()["rates"][:, 0] * light.params.pressure_pa / 5

    def potential(self, z, t):
        scale = np.interp(t, self.times, self.scale)
        x = np.interp(t, self.times, self.length_at_wall) - z / scale
        q = np.interp(x, self.length, self.q)
        return q**4, q**3 * np.interp(q, self.q, self.h) / scale

    def ballistic(self, z, time):
        light = self.light
        u = z / (light.vt * time)
        n = light.wall_density * erfc(u / np.sqrt(2))
        fac = np.exp(-u * u / 2)
        return np.column_stack(
            (
                n,
                n * 0,
                n * 0,
                light.emission * fac,
                light.vs * (3 * n + 2 * light.wall_density * u * fac / np.sqrt(2 * np.pi)),
            )
        )

    def evaluate(self, z, time, histogram=False):
        light = self.light
        out = np.zeros((len(z), 5))
        hist = np.zeros((len(z), len(ENERGY_EDGES) - 1)) if histogram else None
        if time <= 0:
            return out, hist
        if time <= light.free_time and not histogram:
            return self.ballistic(z, time), hist
        q, wg = rule(56)
        barrier = self.potential(0.0, time)[0]
        scale = np.interp(time, self.times, self.scale)
        nb = light.wall_density * np.exp(-barrier)
        edge = scale * np.interp(barrier**0.25, self.q, self.length)
        path_fractions = np.linspace(0, 1, 67) ** 2
        for j, height in enumerate(z):
            psi = self.potential(height, time)[0]
            cap = np.sqrt(2 * psi)
            inside = min(height, edge)
            path = inside * (1 - q * q)
            potential = self.potential(path, time)[0]
            for a, b, sign in ((0.0, cap, 1), (cap, 11.0, 1), (0.0, cap, -1)):
                if b - a < 1e-13:
                    continue
                passing = sign == 1 and a == cap

                def flight(v):
                    v = np.atleast_1d(v)
                    speed = np.sqrt(np.maximum(1e-45, v[:, None] ** 2 + 2 * (potential - psi)))
                    ages = inside / light.vt * np.sum(2 * q * wg / speed, axis=1)
                    if height > edge:
                        ages += (height - edge) / (light.vt * np.maximum(v, 1e-12))
                    if sign < 0:
                        turn = np.maximum(psi - v * v / 2, 0)
                        coord = (turn[:, None] + 0.5 * (v[:, None] * q) ** 2) ** 0.25
                        grad = coord**3 * np.interp(coord, self.q, self.h) / scale
                        ages += 2 * v / light.vt * np.sum(wg / np.maximum(grad, 1e-30), axis=1)
                    return ages

                def lag(v):
                    return flight(v)[0] - time

                if sign > 0:
                    if lag(b) >= 0:
                        continue
                    if lag(a) > 0:
                        a = brentq(lag, a, b)
                else:
                    if lag(a) > 0:
                        continue
                    if lag(b) > 0:
                        b = brentq(lag, a, b)
                v = a + (b - a) * q
                age = flight(v)
                weight = (
                    2
                    * nb
                    * np.exp(psi - v * v / 2)
                    / np.sqrt(2 * np.pi)
                    * (b - a)
                    * wg
                    * (age <= time)
                )
                if passing and height > 0 and time > 2e-9:
                    faces = height * path_fractions
                    ds = np.diff(faces)
                    mids = (faces[:-1] + faces[1:]) / 2
                    p, g = self.potential(mids, time)
                    dt = ds / (
                        light.vt * np.sqrt(np.maximum(1e-25, v[:, None] ** 2 + 2 * (p - psi)))
                    )
                    remaining = np.cumsum(dt[:, ::-1], axis=1)[:, ::-1] - 0.5 * dt
                    retarded = np.maximum(
                        0, time - age[:, None] * remaining / np.maximum(dt.sum(1)[:, None], 1e-30)
                    )
                    work = np.sum((self.potential(mids, retarded)[1] - g) * ds, axis=1)
                    weight *= np.exp(-work)
                vx, wx = transverse(age, light, STRIP / 2, 0.00875, True)
                vy, wy = transverse(age, light, 0.010, 0.05875, False)
                ax, ay = wx.sum(1), wy.sum(1)
                f = ax * ay
                transverse_q = np.sum(wx * vx, axis=1) * ay + np.sum(wy * vy, axis=1) * ax
                q2 = f * v * v + transverse_q
                energy = (
                    0.5
                    * light.vs
                    * (
                        v * v
                        + np.divide(transverse_q, f, out=np.full_like(f, 2.0), where=f > 1e-50)
                    )
                )
                start = energy + light.vs * (barrier - psi)
                grid = 0.025 * np.arange(len(self.rate))
                rate = 0.5 * (
                    np.interp(energy, grid, self.rate) + np.interp(start, grid, self.rate)
                )
                out[j, 0] += weight @ f
                out[j, 3] += sign * light.vt * np.dot(weight, f * v * np.exp(-rate * age))
                out[j, 4] += light.vs * np.dot(weight, q2)
                if histogram:
                    en = 0.5 * light.vs * (v[:, None, None] ** 2 + vx[:, :, None] + vy[:, None, :])
                    mass = weight[:, None, None] * wx[:, :, None] * wy[:, None, :]
                    ids = (
                        np.searchsorted(ENERGY_EDGES, en, side="right").clip(
                            1, len(ENERGY_EDGES) - 1
                        )
                        - 1
                    )
                    hist[j] += np.bincount(
                        ids.ravel(), weights=mass.ravel(), minlength=hist.shape[1]
                    )
        return out, hist


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:45 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
