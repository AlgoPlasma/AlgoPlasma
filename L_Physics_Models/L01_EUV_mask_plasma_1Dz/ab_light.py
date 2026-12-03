"""Illuminated hydrogen column: recoil flight integrals and planar emission sheath (SI)."""

from functools import lru_cache
from pathlib import Path
import numpy as np
from scipy.integrate import cumulative_trapezoid
from scipy.interpolate import PchipInterpolator
from scipy.special import erf, erfc, exp1

E = 1.602176634e-19
EPS = 8.8541878128e-12
ME = 9.1093837139e-31
MP = 1.67262192369e-27
TG = 1.380649e-23 * 300 / E
SOURCE_DEPTH = 0.040
BEAM_RADIUS = 0.010 / (2 * np.sqrt(np.log(2)))
STRIP = 0.020 * 20 / 96


@lru_cache(maxsize=1)
def recoil_inputs():
    """Fixed photo-kinematic quadrature and cross sections, independent of PIC."""
    path = Path(__file__).with_name("ab_core") / "ab_inputs.npz"
    with np.load(path, allow_pickle=False) as data:
        return {k: data[k] for k in ("molecular", "proton", "double", "mt", "cx")}


class FlightSpectrum:
    """Prefix sums give the complete straight-flight velocity average in O(log N)."""

    def __init__(self, v):
        self.count = len(v)
        self.groups = []
        for speeds in (v[v > 0], -v[v < 0]):
            s = np.sort(speeds)
            self.groups.append(
                (s, np.r_[0, np.cumsum(s)], np.r_[np.cumsum((1 / s)[::-1])[::-1], 0])
            )

    def chord(self, distance, t, side):
        speed, first, reciprocal = self.groups[side]
        i = np.searchsorted(speed, distance / t)
        count = len(speed) - i
        return (
            np.array([i * t + distance * reciprocal[i], t * first[i] + distance * count, count])
            / self.count
        )

    def moments(self, z, t):
        up = self.chord(z, t, 0) - self.chord(np.maximum(z - SOURCE_DEPTH, 0), t, 0)
        down = self.chord(np.maximum(SOURCE_DEPTH - z, 0), t, 1)
        # Count difference is the derivative of the net number flux.
        up[2] += np.where(z <= SOURCE_DEPTH, self.chord(np.zeros_like(z), t, 0)[2], 0)
        down[2] = np.where(z <= SOURCE_DEPTH, down[2], 0.0)
        down[1] *= -1
        return up + down


def _sheath_function(h):
    y = h**4
    with np.errstate(divide="ignore", invalid="ignore"):
        integral = np.expm1(y) - y + np.exp(y) * erf(h * h) - 2 * h * h / np.sqrt(np.pi)
        return np.where(
            h < 0.045,
            np.sqrt(4 / (3 * np.sqrt(np.pi)) + h * h / 2 + 8 * h**4 / (15 * np.sqrt(np.pi))),
            np.sqrt(np.maximum(integral, 0)) / h**3,
        )


def inverse_sheath(z, barrier, nb, thermal_v=3.0):
    """Return y, positive E and sheath edge, after the endpoint substitution y=h^4."""
    if barrier <= 0 or not np.isfinite(barrier):
        return np.full_like(z, np.nan), np.full_like(z, np.nan), np.nan
    h = np.linspace(0, barrier**0.25, 513)
    x = cumulative_trapezoid(
        4 * np.sqrt(EPS * thermal_v / (2 * E * nb)) / _sheath_function(h), x=h, initial=0
    )
    u = PchipInterpolator(x, h)(np.maximum(x[-1] - z, 0))
    field = np.sqrt(2 * E * nb * thermal_v / EPS) * _sheath_function(u) * u**3
    return u**4, field, x[-1]


class Illumination:
    sig2, sigp, sigpp = 4.845907132013817e-24, 1.0527976299903068e-24, 2.7921198198941367e-25
    sigma_event = 1.9783743336046113e-20
    b2 = 1.0537834488035838e-20 / sigma_event
    bp = 5.646452478573875e-22 / sigma_event
    vs, R = 3.0, 0.65
    vt = np.sqrt(E * vs / ME)
    vfast = np.sqrt(2 * E * 76.3934200723 / ME)

    def __init__(self, params):
        self.params = params
        self.width = params.pulse_width_s
        self.ng = params.pressure_pa / (E * TG)
        self.kappa = self.ng * (self.sig2 + self.sigp + self.sigpp)
        self.beta = self.ng * self.sigma_event * self.vfast
        self.nu = 2.73054e6 * params.pressure_pa / 5.0
        photons = params.pulse_energy_j * 13.5e-9 / (6.62607015e-34 * 299792458)
        beam_fraction = erf(STRIP / (2 * BEAM_RADIUS)) / erf(0.010 / BEAM_RADIUS)
        self.fw = (
            photons * beam_fraction * np.exp(-self.kappa * 0.020) / (self.width * 0.110 * STRIP)
        )
        self.emission = 0.02 * self.fw
        self.wall_density = np.sqrt(np.pi / 2) * self.emission / self.vt
        self.free_time = np.sqrt(2 * EPS * ME * self.vt / (E**2 * self.emission))
        self.inputs = recoil_inputs()
        self.spectra = [
            FlightSpectrum(self.inputs[k][:, 2]) for k in ("molecular", "proton", "double")
        ]

    def source_factor(self, z):
        a = np.exp(self.kappa * np.minimum(z, SOURCE_DEPTH))
        return self.ng * self.fw * (a + self.R / a)

    def impact(self, z, t, weighted=False):
        """Angular mean first-impact probability, its integrated birth age, or reaction tilt."""
        z = np.asarray(z)
        if t <= 0:
            return np.zeros_like(z), np.zeros_like(z)
        c = np.array([z, abs(SOURCE_DEPTH - z)]) / self.vfast
        beta = self.beta
        k = beta - self.nu if weighted else beta
        u = np.minimum(t, c)
        kc = k * c
        tail = np.zeros_like(c)
        np.multiply(kc, exp1(kc), out=tail, where=kc > 0)
        prob = beta / k * (-np.expm1(-k * u) + np.where(t > c, tail - kc * exp1(k * t), 0))
        x = beta * u
        first = (
            np.where(
                x < 1e-3,
                x * x * (0.5 - x / 3 + x * x / 8 - x**3 / 30),
                -np.expm1(-x) - x * np.exp(-x),
            )
            / beta
        )
        first += np.where(t > c, c * (np.exp(-beta * c) - np.exp(-beta * t)), 0)
        sgn = np.sign(SOURCE_DEPTH - z)
        mean = 0.5 * (prob[0] + sgn * prob[1])
        return mean, t * mean - 0.5 * (first[0] + sgn * first[1])

    def molecular(self, z, t):
        """H2+ straight-flight retention, first velocity moment and flux derivative."""
        vz = self.inputs["molecular"][:, 2]
        edge = max(abs(vz)) * t
        z = np.atleast_1d(z)
        out = np.zeros((3, len(z)))
        middle = (z > edge) & (z < SOURCE_DEPTH - edge)
        age = -np.expm1(-self.nu * t) / self.nu
        out[0, middle] = age
        out[1, middle] = age * vz.mean()
        ix = np.flatnonzero((~middle) & (z < SOURCE_DEPTH + edge))
        for group in np.array_split(ix, max(1, (len(ix) + 23) // 24)):
            if not len(group):
                continue
            pos = z[group, None]
            lo0 = np.where(vz > 0, (pos - SOURCE_DEPTH) / vz, pos / vz)
            hi0 = np.where(vz > 0, pos / vz, (pos - SOURCE_DEPTH) / vz)
            lo, hi = np.clip(lo0, 0, t), np.clip(hi0, 0, t)
            span = np.exp(-self.nu * lo) * (-np.expm1(-self.nu * (hi - lo))) / self.nu
            deriv = ((hi0 >= 0) & (hi0 < t)) * np.exp(-self.nu * hi) - (
                (lo0 > 0) & (lo0 < t)
            ) * np.exp(-self.nu * lo)
            out[:, group] = np.stack([span.mean(1), (vz * span).mean(1), deriv.mean(1)])
        return out

    def ion_total(self, z, t):
        z = np.atleast_1d(np.asarray(z, dtype=float))
        if t <= 0:
            return np.zeros_like(z), np.zeros_like(z)
        coeff = (self.sig2, self.sigp, 2 * self.sigpp)
        sums = sum(s.moments(z, t)[:2] * c for s, c in zip(self.spectra, coeff))
        sums[0] += self.sig2 * (self.b2 + self.bp) * self.impact(z, t)[1]
        return self.source_factor(z) * sums

    def components(self, z, t):
        """(n, flux, -d(flux)/dz), in proton, H2+, H3+ order."""
        z = np.atleast_1d(np.asarray(z, dtype=float))
        if t <= 0:
            return np.zeros((3, 3, len(z)))
        m, p, d = [s.moments(z, t) for s in self.spectra]
        keep = self.molecular(z, t)
        base = np.stack(
            [self.sigp * p + 2 * self.sigpp * d, self.sig2 * keep, self.sig2 * (m - keep)], axis=1
        )
        prob, birth = self.impact(z, t)
        tilted, _ = self.impact(z, t, True)
        retain = (prob - np.exp(-self.nu * t) * tilted) / self.nu
        # At vanishing age the two integrated probabilities approach one another.
        retain = np.clip(retain, 0, np.maximum(birth, 0))
        base[0] += self.sig2 * np.array(
            [self.bp * birth, self.b2 * retain, self.b2 * (birth - retain)]
        )
        q = self.source_factor(z)
        a = np.exp(self.kappa * np.minimum(z, SOURCE_DEPTH))
        dq = np.where(z <= SOURCE_DEPTH, self.kappa * self.ng * self.fw * (a - self.R / a), 0)
        derivative = -(base[2] * q + base[1] * dq)
        return np.stack([base[0] * q, base[1] * q, derivative])

    def birth(self, z, t):
        return self.components(z, t)[:2]

    def force(self, z, t):
        """TS driving potential relative to bulk and outward field; illumination only."""
        z = np.atleast_1d(np.asarray(z, dtype=float))
        if t <= 0:
            return np.zeros_like(z), np.zeros_like(z)
        nb = self.ion_total([0.010], t)[0][0]
        barrier = min(
            np.log(self.wall_density / nb),
            E * self.emission * self.vt / EPS / self.vs * np.sqrt(np.pi / 8) * t * t,
        )
        y, field, _ = inverse_sheath(z, barrier, self.wall_density * np.exp(-barrier))
        return self.vs * y, field

    def electrons(self, z, t, n_total, flux_total):
        nb = self.ion_total([0.010], t)[0][0]
        first = t <= self.free_time
        steady = t * np.sqrt(E**2 * nb / (ME * EPS)) >= 1

        def excess(mesh):
            xi = mesh / (np.sqrt(2) * self.vt * t)
            ball = self.wall_density * erfc(xi)
            ff_flux = self.emission * np.exp(-xi * xi)
            if first:
                return ball, ff_flux
            y, _, _ = inverse_sheath(mesh, np.log(self.wall_density / nb), nb)
            stationary = nb * (np.expm1(y) + np.exp(y) * erf(np.sqrt(y)))
            if steady:
                return stationary, np.zeros_like(mesh)
            return np.minimum(ball, stationary), np.where(ball < stationary, ff_flux, 0)

        if steady and not first:
            y, field, _ = inverse_sheath(z, np.log(self.wall_density / nb), nb)
            dens = nb * (np.expm1(y) + np.exp(y) * erf(np.sqrt(y)))
            return n_total + dens, flux_total, self.vs * y, field
        mesh = np.unique(np.r_[0, np.geomspace(1e-12, 0.12, 2049), z])
        dens, flow = excess(mesh)
        field = -E / EPS * cumulative_trapezoid(dens[::-1], mesh[::-1], initial=0)[::-1]
        phi = -cumulative_trapezoid(field, mesh, initial=0)
        return (
            n_total + np.interp(z, mesh, dens),
            flux_total + np.interp(z, mesh, flow),
            np.interp(z, mesh, phi),
            np.interp(z, mesh, field),
        )


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:44 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
