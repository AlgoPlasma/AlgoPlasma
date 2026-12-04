"""AB afterglow: ambipolar image kernels, collisional recoil and chemical birth histories."""

import numpy as np
from scipy.integrate import cumulative_trapezoid
from scipy.interpolate import RegularGridInterpolator
from scipy.special import erf, ndtr, roots_legendre
from functools import lru_cache
from .ab_light import BEAM_RADIUS, E, ME, MP, SOURCE_DEPTH, STRIP, TG

MG = 2 * (MP + ME)
M2 = 2 * MP + ME
M3 = 3 * MP + 2 * ME


@lru_cache(maxsize=8)
def legendre(order):
    return roots_legendre(order)


def quad(stops, order):
    edges = np.unique(stops)
    lo, hi = edges[:-1, None], edges[1:, None]
    x, w = legendre(order)
    return ((lo + hi + (hi - lo) * x) / 2).ravel(), ((hi - lo) * w / 2).ravel()


def aperture(h, d=0):
    b = np.sqrt(BEAM_RADIUS**2 + 4 * h)
    return (erf((STRIP / 2 + d) / b) + erf((STRIP / 2 - d) / b)) / (
        2 * erf(STRIP / (2 * BEAM_RADIUS))
    )


class Clock:
    """Integrate the causal pressure kernel at physical times; no cancellation of H'."""

    def __init__(self, light):
        fp = (light.sigp + 2 * light.sigpp) / (light.sig2 + light.sigp + 2 * light.sigpp)
        ratep = light.ng * MG / (MG + MP) * 9.73758124622e-19 * np.sqrt(2 * E * 0.1 / MP)
        rate3 = light.ng * MG / (MG + M3) * 8.5e-19 * np.sqrt(2 * E * 0.1 / M3)
        drag = fp * MP * ratep + (1 - fp) * M3 * rate3
        self.mobility = E / drag
        self.rate = drag / (fp * MP + (1 - fp) * M3)
        self.th = 3 * 0.020 / ((1 + np.log(M2 / (2 * np.pi * ME))) * np.sqrt(3 * E / M2))

    def temperature(self, t):
        return 3 / (1 + t / self.th) ** 2

    def values(self, t):
        if t <= 0:
            return 0.0, 0.0
        stops = np.clip(
            np.r_[
                0,
                t,
                self.th * np.array([0.1, 1, 4, 16, 64]),
                t - np.array([1.0, 4, 16]) / self.rate,
            ],
            0,
            t,
        )
        s, w = quad(stops, 12)
        y = self.rate * (t - s)
        f = self.mobility * (TG + self.temperature(s))
        return np.dot(w, f * (-np.expm1(-y))), np.dot(w, f * self.rate * np.exp(-y))


class Recoil:
    def __init__(self, light):
        self.light = light
        self.v = np.vstack([light.inputs["proton"], light.inputs["double"]])
        self.weight = np.repeat([light.sigp / 4096, 2 * light.sigpp / 8192], [4096, 8192])
        self.energy = np.sum(self.v**2, axis=1) * MP / (2 * E)
        self.drag = self.mt(self.energy)
        self.chemistry = self.build_chemistry()

    def mt(self, en):
        a, sigma = self.light.inputs["mt"]
        effective = np.maximum(en, a[0])
        cross = np.exp(np.interp(np.log(effective), np.log(a), np.log(sigma)))
        return self.light.ng * MG / (MG + MP) * cross * np.sqrt(2 * E * effective / MP)

    def cx(self, en):
        a, sigma = self.light.inputs["cx"]
        cross = np.zeros_like(en)
        take = (en > 1.8275 * (1 + MP / MG)) & (en < 3.16)
        x = en[take]
        cross[take] = 1e-20 * (
            18.60 * x**-1.66 * (1 - (2.67 / x) ** 2.53) ** 1.93
            + 17.3
            * np.exp(-105 / x**2)
            / (1e4 * x**-1.12 + 3.64e-4 * x**0.9 + 5.03e-19 * x**4 + 5.87e-28 * x**5.5)
        )
        sel = en >= 3.16
        cross[sel] = np.exp(np.interp(np.log(en[sel]), np.log(a), np.log(sigma)))
        return self.light.ng * np.sqrt(2 * E * en / MP) * cross

    def build_chemistry(self):
        # Tabulate probabilities over birth energy and age, never profile values.
        en = np.linspace(0, self.energy.max() * 1.001, 370)
        times = np.r_[0, np.geomspace(1e-12, 20e-6, 1051)]
        rate = self.cx(en[None, :] * np.exp(-2 * self.mt(en)[None, :] * times[:, None]))
        survival = np.exp(-cumulative_trapezoid(rate, times, axis=0, initial=0))
        middle = np.zeros_like(rate)
        for i, dt in enumerate(np.diff(times)):
            a = self.light.nu * dt
            middle[i + 1] = middle[i] * np.exp(-a) + (survival[i] - survival[i + 1]) * (
                -np.expm1(-a) / a
            )
        return [RegularGridInterpolator((times, en), arr) for arr in (survival, middle)]

    def values(self, positions, t, h):
        u = positions.ravel()
        vx, vy, vz = self.v.T
        decay = np.exp(-self.drag * t)
        flight = -np.expm1(-self.drag * t) / self.drag
        lo = vz * flight + np.minimum(0, vz * self.light.width)
        hi = vz * flight + np.maximum(0, vz * self.light.width)
        point = np.column_stack([np.full_like(self.energy, t), self.energy])
        pro, mid = [f(point) for f in self.chemistry]
        prob = np.stack([pro, mid, np.maximum((1 - pro) - mid, 0)], axis=1)
        weight = self.weight * aperture(h, vx * flight) / abs(vz)
        thermal = 2 * self.energy * decay**2 / 3 + TG * (1 - decay**2)
        base = np.column_stack(
            [prob, prob * (vz * decay)[:, None], pro * vx * decay, pro * vy * decay, pro * thermal]
        )
        a = np.exp(self.light.kappa * vz * flight)
        w = np.hstack([base / a[:, None], base * a[:, None]]) * weight[:, None]

        def ramp(edge):
            order = np.argsort(edge)
            edge = edge[order]
            sw = np.vstack([np.zeros(w.shape[1]), np.cumsum(w[order], axis=0)])
            mw = np.vstack([np.zeros(w.shape[1]), np.cumsum(w[order] * edge[:, None], axis=0)])

            def integral(x):
                i = np.searchsorted(edge, x)
                return x[:, None] * sw[i] - mw[i]

            return integral(u) - integral(u - SOURCE_DEPTH)

        terms = ramp(lo) - ramp(hi)
        b = np.exp(self.light.kappa * np.minimum(u, 1.0))[:, None]
        return (
            self.light.ng * self.light.fw * (terms[:, :9] * b + self.light.R * terms[:, 9:] / b)
        ).reshape(*positions.shape, 9)

    def propagate(self, z, t, h):
        # Gaussian-coordinate quadrature split at the mask; the even kernel carries directed flux.
        sd = 2 * np.sqrt(h)
        bounds = np.array([-8, -4, -2, -1, 0, 1, 2, 4, 8])
        lo = np.maximum(bounds[:-1], -z[:, None] / sd)
        hi = np.maximum(bounds[1:], lo)
        a, w = legendre(6)
        u = (lo[:, :, None] + hi[:, :, None] + (hi - lo)[:, :, None] * a) / 2
        weight = ((hi - lo)[:, :, None] * w / 2 * np.exp(-u * u) / np.sqrt(np.pi)).reshape(
            len(z), -1
        )
        u = u.reshape(len(z), -1)
        pos = z[:, None] + sd * u
        prod = z[:, None] * pos / h
        odd = -np.expm1(-prod)
        image = np.exp(-prod)
        grad = weight * (2 * u / sd * odd + pos * image / h)
        data = self.values(pos, t, h)

        def integrate(values, kernel):
            return np.einsum("zk,zkj->jz", kernel, values)

        moment = integrate(data, weight * odd)
        directed = integrate(data[:, :, 3:6], weight * (1 + image))
        return moment[:3], directed, integrate(data[:, :, :3], grad), moment


def molecular_conversion(fields, t, nu):
    p, m, d = fields
    conv = -np.expm1(-nu * t)
    return np.stack([p, m * np.exp(-nu * t), d + m * conv])


class Afterglow:
    def __init__(self, light, z):
        self.light = light
        self.z = z
        self.clock = Clock(light)
        self.recoil = Recoil(light)
        # Resolve both optical edges and the molecular-recoil cusp.
        inner = np.unique(np.r_[0, np.geomspace(1e-10, 0.001, 400), np.linspace(0.001, 0.01, 151)])
        self.mesh = np.unique(
            np.r_[
                inner,
                np.linspace(0.01, 0.03, 105),
                SOURCE_DEPTH - inner,
                SOURCE_DEPTH + inner,
                np.linspace(0.05, 0.16, 201),
            ]
        )
        pos = self.mesh
        n, j, d = light.components(pos, light.width)
        # Separate the slow impact proton source; direct proton cohorts use the
        # displacement and charge-exchange operator, not the ambipolar initial operator.
        n[0] = light.sig2 * light.bp * light.impact(pos, light.width)[1] * light.source_factor(pos)
        d[0] = 0.0
        self.n, self.d = n, d
        self.initial_flux = light.birth(z, light.width)[1]
        self.age_cache = {}

    def source(self, s):
        if s not in self.age_cache:
            l = self.light
            pr = np.maximum(0, l.impact(self.mesh, s + l.width)[0] - l.impact(self.mesh, s)[0])
            self.age_cache[s] = l.sig2 * l.source_factor(self.mesh) * pr
        return self.age_cache[s]

    def convolve(self, h, fields):
        """Exact image integral of each linearly interpolated source segment and derivative."""
        sd = np.sqrt(2 * h)
        x = self.mesh
        f = np.atleast_2d(fields)
        slope = np.diff(f, axis=1) / np.diff(x)

        def gaussian(z):
            u = (x[None, :] - z[:, None]) / sd
            cdf = ndtr(u)
            # Difference of survival probabilities preserves the small positive tails.
            mass = np.where(
                u[:, :-1] >= 0, ndtr(-u[:, :-1]) - ndtr(-u[:, 1:]), np.diff(cdf, axis=1)
            )
            g = np.exp(-0.5 * u * u) / np.sqrt(2 * np.pi)
            first = (z[:, None] - x[:-1]) * mass + sd * (g[:, :-1] - g[:, 1:])
            value = np.einsum("ij,kj->ki", mass, f[:, :-1]) + np.einsum("ij,kj->ki", first, slope)
            derivative = (
                np.einsum("ij,kj->ki", mass, slope)
                + (f[:, 0, None] * g[:, 0] - f[:, -1, None] * g[:, -1]) / sd
            )
            return value, derivative

        plus, dp = gaussian(self.z)
        minus, dm = gaussian(-self.z)
        return np.stack([plus - minus, dp + dm])

    def parent(self, t):
        """Molecular-origin & impact moments with post-pulse impact sources kept separate."""
        l = self.light
        h, diff = self.clock.values(t)
        n, grad = self.convolve(h, molecular_conversion(self.n, t, l.nu)) * aperture(h)
        npost = np.zeros_like(n)
        gpost = np.zeros_like(n)
        drift = molecular_conversion(self.d, t, l.nu)
        # Damped inherited flux and residual first collisions have independent physical clocks.
        for sources in (True, False):
            freq = l.beta if sources else self.clock.rate
            upper = min(t, 40 / freq)
            stops = np.clip(
                np.r_[
                    0,
                    upper,
                    np.array([0.03, 0.2, 1, 4, 12, 28]) / freq,
                    t - np.array([0.01, 0.2, 2, 10]) * 1e-9,
                ],
                0,
                upper,
            )
            xs, ws = quad(stops, 5)
            for s, w in zip(xs, ws):
                q = max(h - self.clock.values(s)[0], np.finfo(float).tiny)
                if sources:
                    rates = molecular_conversion([l.bp, l.b2, 0], t - s, l.nu)
                    input_field = rates[:, None] * self.source(s)
                else:
                    input_field = drift * np.exp(-self.clock.rate * s)
                v, g = self.convolve(q, input_field) * (w * aperture(q))
                n += v
                grad += g
                if sources:
                    npost += v
                    gpost += g
        return n, grad, npost, gpost

    def evaluate(self, t):
        l = self.light
        h, diff = self.clock.values(t)
        n, grad, _, _ = self.parent(t)
        nr, jr, gr, thermal = self.recoil.propagate(self.z, t, h)
        flux = molecular_conversion(self.initial_flux, t, l.nu) * np.exp(-self.clock.rate * t)
        flux[0] = 0
        flux += jr - diff * (gr + grad)
        density = n + nr
        energy = thermal[8] + TG * n[0]
        mean_sq = thermal[3] ** 2 + thermal[6] ** 2 + thermal[7] ** 2
        with np.errstate(divide="ignore", invalid="ignore"):
            tp = energy / density[0] - MP / (3 * E) * mean_sq / density[0] ** 2
        eflux = -diff * (gr + grad).sum(0) + np.exp(-self.clock.rate * t) * self.initial_flux.sum(0)
        return density, flux, tp, eflux, grad.sum(0) + gr.sum(0)


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:42 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
