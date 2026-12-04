"""Finite molecular wall supply: the transverse Fourier and time-domain Abel integrals."""

import numpy as np
from scipy.special import erf, erfc, expi, roots_legendre
from scipy.interpolate import RegularGridInterpolator
from ..ab_light import E, ME, MP, TG, STRIP, BEAM_RADIUS
from ..ab_dark import M2, M3, quad
from ..common import PERIOD_S


class HeatHistory:
    def __init__(self, dark):
        self.clock = dark.clock
        self.rate = self.clock.rate
        self.mu = self.clock.mobility
        self.tc = self.clock.th
        l = dark.light
        f = (l.sigp + 2 * l.sigpp) / (l.sig2 + l.sigp + 2 * l.sigpp)
        self.mass = f * MP + (1 - f) * M3

    def __call__(self, t):
        t = np.asarray(t, dtype=float)
        a = self.rate * self.tc
        x = self.rate * (self.tc + t)
        decay = -np.expm1(-self.rate * t)
        if np.max(x) > 680:
            return np.asarray([self.clock.values(s)[0] for s in t.ravel()]).reshape(t.shape)
        h = self.mu * (
            TG * (t - decay / self.rate)
            + 3 * (self.tc * decay - self.rate * self.tc**2 * np.exp(-x) * (expi(x) - expi(a)))
        )
        return np.maximum(0, np.where(t < 1e-12, E * (3 + TG) / (2 * self.mass) * t * t, h))

    def D(self, t):
        return self.rate * (self.mu * (TG * t + 3 * self.tc * t / (self.tc + t)) - self(t))


class MolecularWall:
    """Total-parent and H2+-tagged Robin traces, both with and without inherited inventory."""

    def __init__(self, dark, heat, times):
        self.light = dark.light
        self.heat = heat
        self.t = np.unique(np.r_[0, np.geomspace(1e-13, 20.01e-6, 1400), times])
        self.t = self.t[self.t <= times[-1]]
        self.h = heat(self.t)
        self.k, self.w = roots_legendre(48)
        v = 4.75 * (self.k + 1) / 2
        self.k = 2 * v / BEAM_RADIUS
        self.w *= 4.75 / np.sqrt(np.pi) * np.exp(-v * v) * np.sinc(self.k * STRIP / (2 * np.pi))
        self.w /= self.w.sum()
        mesh = dark.mesh
        # Use the same diffusion-width table for a frozen-prefix or full-period solve.
        h_end = heat(PERIOD_S - self.light.width)
        sigma = np.r_[0, np.geomspace(1e-10, max(1.01 * 2 * np.sqrt(h_end), 1e-9), 1000)]
        x = mesh[None, :] / sigma[1:, None]
        mass = -np.diff(erfc(x), axis=1)
        mom = -np.diff(np.exp(-x * x), axis=1) * sigma[1:, None] / np.sqrt(np.pi)
        f = np.clip((mom - mesh[:-1] * mass) / np.diff(mesh), 0, mass)
        kernel = np.zeros((len(sigma), len(mesh)))
        kernel[0, 0] = 1
        kernel[1:, :-1] = mass - f
        kernel[1:, 1:] += f
        histories = np.stack([dark.n[1:].sum(0), dark.n[1], dark.d[1:].sum(0), dark.d[1]])
        self.initial = np.einsum("ik,jk->ij", histories, kernel)
        self.sigma = sigma
        self.cutoff = 40 / self.light.beta
        ages = np.r_[0, np.geomspace(1e-13, max(self.cutoff, 2e-13), 550)]
        projected = np.array(
            [self.light.b2 * (np.einsum("ik,k->i", kernel, dark.source(t))) for t in ages]
        )
        self.source = RegularGridInterpolator((ages, sigma), projected)
        self.trace = self.solve(dark)

    def solve(self, dark):
        time = self.t
        ntime = len(time)
        l = self.light
        heat = self.heat
        freqs = self.k**2
        trace = np.zeros((ntime, 2, 2, len(freqs)))
        flux = np.zeros_like(trace)
        j = dark.light.birth([0.0], l.width)[1][:, 0]
        te = dark.clock.temperature(time)
        barrier = te * np.maximum(0, 0.5 * np.log(te * heat.mass / (2 * np.pi * ME * (te + TG))))
        self.speed = np.sqrt(E * (te[:, None] + TG + 2 * barrier[:, None]) / np.array([M2, M3]))
        for i, t in enumerate(time):
            h = self.h[i]
            s0 = 2 * np.sqrt(h)
            a, b = [np.interp(s0, self.sigma, row) for row in self.initial[:2]]
            base = np.array([a, b * np.exp(-l.nu * t)])[:, None] * np.exp(-freqs * h)
            src = np.zeros_like(base)
            if i:
                ma = min(self.cutoff, t)
                xs, w = quad(
                    np.clip(
                        np.r_[
                            0,
                            ma,
                            0.1 / l.beta,
                            1 / l.beta,
                            5 / l.beta,
                            20 / l.beta,
                            t - 0.1e-9,
                            t - 2e-9,
                        ],
                        0,
                        ma,
                    ),
                    16,
                )
                dh = np.maximum(0, h - heat(xs))
                s = self.source(np.column_stack([xs, 2 * np.sqrt(dh)])) * w
                modes = np.exp(-dh[:, None] * freqs)
                src = np.array(
                    [
                        np.einsum("i,ij->j", s, modes),
                        np.einsum("i,ij->j", s * np.exp(-l.nu * (t - xs)), modes),
                    ]
                )
                xs, w = quad(
                    np.clip(
                        np.r_[0, t, np.array([0.2, 1, 5, 20]) / heat.rate, t - 0.1e-9, t - 6e-9],
                        0,
                        t,
                    ),
                    16,
                )
                dh = np.maximum(0, h - heat(xs))
                modes = np.exp(-dh[:, None] * freqs)
                s = w * np.exp(-heat.rate * xs)
                d2, d3 = [np.interp(2 * np.sqrt(dh), self.sigma, row) for row in self.initial[2:]]
                base += np.array(
                    [
                        np.einsum("i,ij->j", s * d2, modes),
                        np.einsum("i,ij->j", s * d3, modes) * np.exp(-l.nu * t),
                    ]
                )
            normal = np.stack([base + src, src])
            if i == 0:
                trace[i] = normal
                continue
            dt = np.diff(time[: i + 1])
            dh = np.maximum(0, h - self.h[: i + 1])
            age = t - time[1 : i + 1] + dt / 2
            abel = 2 * dt / (np.sqrt(np.pi) * (np.sqrt(dh[:-1]) + np.sqrt(dh[1:])))
            K = abel[:, None] * np.exp(-0.5 * (dh[:-1] + dh[1:])[:, None] * freqs)
            K2 = K * np.exp(-l.nu * age[:, None])
            total = normal[:, 0] - np.einsum("ij,imj->mj", K[:-1], flux[1:i, :, 0])
            mol = normal[:, 1] - np.einsum("ij,imj->mj", K2[:-1], flux[1:i, :, 1])
            jtot = np.array([j[1:].sum() * np.exp(-heat.rate * t), 0.0])[:, None]
            j2 = np.array([j[1] * np.exp(-(heat.rate + l.nu) * t), 0.0])[:, None]
            c2, c3 = self.speed[i]
            mol = (mol - K2[-1] * j2) / (1 + c2 * K2[-1])
            total = (total - K[-1] * ((c2 - c3) * mol + jtot)) / (1 + c3 * K[-1])
            trace[i, :, 0] = total
            trace[i, :, 1] = mol
            flux[i, :, 0] = c3 * total + (c2 - c3) * mol + jtot
            flux[i, :, 1] = c2 * mol + j2
        return trace

    def correction(self, z, t):
        """Image-kernel boundary correction [both/post, H2/H3, z] and its derivative."""
        k = np.searchsorted(self.t, t)
        dh = np.maximum(0, self.h[k] - self.h[: k + 1])
        dt = t - self.t[: k + 1]
        weights = np.exp(-dh[:, None] * self.k**2) * self.w
        c = np.einsum("ijkm,im->jki", self.trace[: k + 1], weights)
        c[:, 1] *= np.exp(-self.light.nu * dt)
        s = np.sqrt(np.maximum(dh, 1e-100))
        x = z[:, None]
        g = np.exp(-((x / (2 * s)) ** 2))
        val = erfc(x / (2 * s))
        primitive = (dh + x * x / 2) * val - x * s * g / np.sqrt(np.pi)
        derivative = x * val - 2 * s * g / np.sqrt(np.pi)
        interval = -np.diff(dh)
        wide = interval > 1e-4 * np.maximum(dh[:-1], 1e-40)

        def interp(f, F, clamp):
            jump = -np.diff(f, axis=1)
            ratio = jump / 2
            ratio[:, wide] = (F[:, :-1][:, wide] - F[:, 1:][:, wide]) / interval[wide] - f[:, 1:][
                :, wide
            ]
            if clamp:
                ratio = np.clip(ratio, 0, jump)
            v = np.einsum("jki,zi->jkz", c[:, :, :-1], jump - ratio) + np.einsum(
                "jki,zi->jkz", c[:, :, 1:], ratio
            )
            return np.stack([v[:, 1], v[:, 0] - v[:, 1]], axis=1)

        density = interp(val, primitive, True)
        derivative = interp(-g / (s * np.sqrt(np.pi)), derivative, False)
        trace = self.trace[k, 0] @ self.w
        wall = self.speed[k] * np.array([trace[1], trace[0] - trace[1]])
        return density, derivative, wall


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:49 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:05 +0800
