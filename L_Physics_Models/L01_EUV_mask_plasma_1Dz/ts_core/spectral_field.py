"""TS electron energy spectrum, wall charging and finite-volume Poisson balance (SI)."""

from pathlib import Path

import numpy as np
from scipy.constants import elementary_charge as E, electron_mass as ME, epsilon_0 as EPS
from scipy.linalg import solve_banded
from scipy.optimize import brentq
from scipy.special import erf

from ..ab_dark import Clock, MG
from ..ab_light import BEAM_RADIUS, STRIP, TG
from .rays import CENTERS, DZ, FACES

VC = np.sqrt(2 * E / ME)
L = FACES[-1]
Z = np.r_[0, CENTERS, L]


class Spectrum:
    """Angularly truncated electron reservoir on a fixed energy/temperature grid."""

    def __init__(self, light, spectrum):
        self.light = light
        self.clock = Clock(light)
        self.mass = E / (self.clock.mobility * self.clock.rate)
        edges = np.linspace(0, np.sqrt(55), 193) ** 2
        self.x = ((np.sqrt(edges[1:]) + np.sqrt(edges[:-1])) / 2) ** 2
        self.dx = np.diff(edges)
        self.ratio = np.interp(self.x, spectrum["x"], spectrum["ratio"])
        self.temp = float(spectrum["temperature_eV"])
        if not np.all(np.isfinite(self.ratio)) or np.any(self.ratio < 0) or self.temp <= 0:
            raise ValueError("Invalid switch-off electron energy histogram.")
        self.energy0 = self.temp * self.x
        with np.load(Path(__file__).with_name("h2_loss.npz")) as data:
            self.cross = {k: data[k] for k in data}
        self.ell = self.core(0)
        self.expanded = 0.0

    def sigma(self, key, energy):
        return np.interp(energy, self.cross["energy_eV"], self.cross[key])

    def core(self, tau):
        energy = self.energy0
        v = VC * np.sqrt(energy)
        mt = self.light.ng * v * self.sigma("elastic_m2", energy)
        inelastic = self.light.ng * v * self.sigma("inelastic_m2", energy)
        y = mt * tau
        chi = (
            v
            * v
            * tau
            * tau
            / 3
            * np.divide(y + np.expm1(-y), y * y, out=np.full_like(y, 0.5), where=y > 1e-5)
        )
        factor = erf(STRIP / (2 * np.sqrt(BEAM_RADIUS**2 + 4 * chi))) / erf(
            STRIP / (2 * BEAM_RADIUS)
        )
        return -np.log(
            np.maximum(
                np.finfo(float).eps, 1 + (self.ratio - 1) * np.exp(-inelastic * tau) * factor
            )
        )

    def moments(self, b, psi):
        psi = np.atleast_1d(psi)
        x = self.x[:, None]
        w = (
            np.sqrt(x)
            * self.dx[:, None]
            * np.exp(-x - psi - np.interp(x + psi, self.x, self.ell, left=0.0))
        )
        mu = np.minimum(1, np.sqrt(np.maximum(0, b - psi) / x))
        n0 = np.sum(w * (1 + mu) * 0.5, axis=0)
        u = np.sum(w * np.sqrt(x) * (mu**2 - 1) * 0.25, axis=0) / n0
        temp = (2 / 3) * (np.sum(w * x * (1 + mu) * 0.5, axis=0) / n0 - u * u)
        return n0, u, temp

    def edge(self, b, T):
        _, u, f = self.moments(b, [0.0])
        A = float(T / f[0])
        return A, -VC * np.sqrt(A) * u[0]

    def floating(self, T):
        cs = np.sqrt(E * (T + TG) / self.mass)
        return brentq(lambda b: self.edge(b, T)[1] - cs, 0.001, 40.0)

    def attenuation(self, b, A):
        return VC * np.sqrt(A * self.x) * np.maximum(0, 1 - b / self.x) / (4 * L)

    def power(self, b, A, T):
        x = self.x
        frac = np.minimum(1, np.sqrt(b / x))
        w = np.sqrt(x) * self.dx * np.exp(-x - self.ell)
        pdf = w * (1 + frac)
        pdf /= pdf.sum()
        energy = A * x
        elast = (
            2 * ME * MG / (ME + MG) ** 2 * energy * (T - TG) / T * self.sigma("elastic_m2", energy)
        )
        loss = elast + self.sigma("loss_eVm2", energy) + 1.5 * T * self.sigma("ion_m2", energy)
        gas = np.sum(self.light.ng * VC * np.sqrt(energy) * pdf * loss)
        hit = w * np.sqrt(x) * np.maximum(0, 1 - b / x)
        return gas, np.dot(hit, energy) / hit.sum()

    def expansion_rate(self, tau, T):
        H, D = self.clock.values(tau)
        b2 = BEAM_RADIUS**2 + 4 * H
        arg = STRIP / (2 * np.sqrt(b2))
        rate = 2 * D / b2 * (2 * arg / np.sqrt(np.pi) * np.exp(-(arg**2)) / erf(arg))
        speed = np.sqrt(E * (T + TG) / self.mass)
        return rate, speed

    def prefeedback(self, switch, observers=None, sample_nodes=()):
        """Advance the reservoir and depletion through the frozen-ion interval."""
        wanted = {} if observers is None else observers
        queries = np.array(sorted(wanted), dtype=float)
        times = np.unique(
            np.r_[
                0,
                sample_nodes,
                np.geomspace(switch.ion_time * 1e-5, switch.ion_time, 120),
                switch.reversal,
            ]
        )
        prev = 0.0
        T = self.temp

        def charge_barrier(t, T):
            b = self.floating(T)
            if switch.reversal < t < switch.ion_time:
                ratio = switch.b_of_q(switch.solution.sol(t)[0]) / switch.b_of_q(
                    switch.solution.sol(switch.ion_time)[0]
                )
                target = b * self.edge(b, T)[0] * ratio
                return brentq(lambda v: v * self.edge(v, T)[0] - target, 0, max(b + 1, 25))
            return b

        for now in times[1:]:
            samples = queries[(queries > prev) & (queries <= now)]
            if len(samples):
                initial_T = T
                initial_ell = self.ell.copy()
            dt = now - prev
            mid = 0.5 * (now + prev)
            # Midpoint update of the spectrum, then of the thermal reservoir.
            b = charge_barrier(prev, T)
            A, U = self.edge(b, T)
            G, hit = self.power(b, A, T)
            side, cs = self.expansion_rate(prev, T)
            speed = U if switch.reversal < prev < switch.ion_time else cs
            p = G + (hit - 1.5 * T) * speed / L + T * (side + cs / (0.04 + self.expanded))
            Tmid = T - dt * p / 3
            self.ell += self.core(mid) - self.core(prev)
            if mid > switch.reversal:
                self.ell += 0.5 * dt * self.attenuation(b, A)
            b = charge_barrier(mid, Tmid)
            A, U = self.edge(b, Tmid)
            G, hit = self.power(b, A, Tmid)
            side, cs = self.expansion_rate(mid, Tmid)
            speed = U if mid > switch.reversal else cs
            T -= (
                (2 / 3)
                * dt
                * (
                    G
                    + (hit - 1.5 * Tmid) * speed / L
                    + Tmid * (side + cs / (0.04 + self.expanded + 0.5 * dt * cs))
                )
            )
            self.ell += self.core(now) - self.core(mid)
            if mid > switch.reversal:
                self.ell += 0.5 * dt * self.attenuation(b, A)
            self.expanded += dt * cs
            if len(samples):
                # Read the reservoir between solved states. The barrier and its
                # energy scale use the interpolated spectrum at the actual delay.
                end_ell = self.ell
                for t in samples:
                    if t == now:
                        local_T, self.ell = T, end_ell
                    else:
                        f = (t - prev) / dt
                        local_T = initial_T + f * (T - initial_T)
                        self.ell = initial_ell + f * (end_ell - initial_ell)
                    b = charge_barrier(t, local_T)
                    wanted[t] = (b, self.edge(b, local_T)[0], local_T, self.ell.copy())
                self.ell = end_ell
            prev = now
        self.temp = T
        b = self.floating(T)
        return b, self.edge(b, T)[0]


def poisson(ni, ref, spectrum, b, T, guess):
    """Cell-integrated Gauss law; wall potential -b*A, grounded PIC top absent."""
    psi = b * (1 - (1 - np.linspace(0, 1, 128)) ** 2)
    n, _, g = spectrum.moments(b, psi)
    A, uw = spectrum.edge(b, T)
    knots = (-A * psi)[::-1]
    norm = (n / n[0])[::-1]
    temps = (A * g)[::-1]
    wall = knots[0]
    deriv = np.diff(norm) / np.diff(knots)
    left = EPS / E / (DZ * np.diff(Z[:-1]))
    right = np.r_[EPS / E / (DZ[:-1] * np.diff(CENTERS)), 0.0]

    def residual(v):
        y = np.interp(v, knots, norm)
        d = deriv[(np.searchsorted(knots, v, side="right") - 1).clip(0, len(deriv) - 1)]
        pos = v > 0
        low = v < wall
        y[pos] = np.exp(np.minimum(v[pos] / T, 20))
        d[pos] = y[pos] / T
        y[low] = norm[0] * np.exp(np.maximum((v[low] - wall) / T, -40))
        d[low] = y[low] / T
        return (
            (left * (v - np.r_[wall, v[:-1]]) + right * (v - np.r_[v[1:], v[-1]]) + ref * y - ni),
            ref * y,
            ref * d,
        )

    v = np.clip(guess, wall - 0.5 * T, 3 * T)
    for _ in range(45):
        r, dens, slope = residual(v)
        error = np.max(abs(r))
        if error / ref < 2e-9:
            break
        matrix = np.zeros((3, len(v)))
        matrix[1] = left + right + slope
        matrix[0, 1:] = -right[:-1]
        matrix[2, :-1] = -left[1:]
        dv = solve_banded((1, 1), matrix, -r)
        alpha = 1.0
        while alpha >= 1 / 256 and np.max(abs(residual(v + alpha * dv)[0])) > error:
            alpha *= 0.5
        v += alpha * dv
    r, dens, _ = residual(v)
    err = np.max(abs(r)) / ref
    if err > 1e-6:
        raise ArithmeticError("TS finite-volume Poisson solve did not converge.")
    phi = np.r_[wall, v, v[-1]]
    field = np.r_[-np.diff(phi[:-1]) / np.diff(Z[:-1]), 0.0]
    return phi, field, dens, np.interp(v, knots, temps), A, ref * uw, err


def feedback_fields(light, switch, initial_spectrum, times, initial_voltage, ions):
    """Evolve the energy-dependent loss cone and surface charge for given ion moments."""
    spectrum = Spectrum(light, initial_spectrum)
    b, A = spectrum.prefeedback(switch)
    prior = switch.ion_time
    T = spectrum.temp
    ph = initial_voltage.copy()
    field = np.r_[-np.diff(ph[:-1]) / np.diff(Z[:-1]), 0.0]
    nt = len(times)
    nz = len(CENTERS)
    arrays = {
        k: np.full((nt, m), np.nan)
        for k, m in [("phi", nz + 2), ("E", nz + 1), ("ne", nz), ("Te", nz), ("Ge", nz)]
    }
    arrays["phi"][0] = ph
    arrays["E"][0] = field
    arrays["residual"] = np.full((nt, 2), np.nan)
    scale = np.full(nt, np.nan)
    for i, t in enumerate(times):
        if t <= switch.ion_time:
            continue
        ni = ions["n_cell"][i].sum(0)
        ji = ions["j_cell"][i].sum(0)
        ref = np.interp(0.010, CENTERS, ni)
        ion_hit = ions["wall"][i].sum()
        if ref <= 0 or ion_hit <= 0:
            raise ArithmeticError("Nonpositive TS ion supply.")
        dt = t - prior
        mid = t - dt * 0.5
        spectrum.ell += (
            spectrum.core(mid) - spectrum.core(prior) + 0.5 * dt * spectrum.attenuation(b, A)
        )
        old_field = field

        def charged(T, guess, b_old):
            def balance(trial):
                p, Ef, n, te, a, gh, r = poisson(ni, ref, spectrum, trial, T, guess)
                return (gh - ion_hit + EPS / E * (Ef[0] - old_field[0]) / dt) / ion_hit

            lo = 0.05
            hi = max(5.0, 1.4 * b_old)
            while balance(hi) > 0 and hi < 45:
                hi *= 1.4
            if balance(lo) * balance(hi) > 0:
                raise ArithmeticError(
                    f"TS negative-sheath root unavailable at {t:.9g} s after switch-off."
                )
            ans = brentq(balance, lo, hi, xtol=1e-8)
            return ans, poisson(ni, ref, spectrum, ans, T, guess)

        b, (ph, _, _, _, A, G, _) = charged(T, ph[1:-1], b)
        gas, hit = spectrum.power(b, A, T)
        side, cs = spectrum.expansion_rate(mid, T)
        T -= (
            (2 / 3)
            * dt
            * (
                gas
                + (hit - 1.5 * T) * G / (ref * L)
                + T * (side + cs / (0.04 + spectrum.expanded + 0.5 * cs * dt))
            )
        )
        if T <= 0:
            raise ArithmeticError("TS reservoir energy step lost positivity.")
        spectrum.ell += (
            spectrum.core(t) - spectrum.core(mid) + 0.5 * dt * spectrum.attenuation(b, A)
        )
        b, (ph, field, n, te, A, G, resid) = charged(T, ph[1:-1], b)
        arrays["phi"][i] = ph
        arrays["E"][i] = field
        arrays["ne"][i] = n
        arrays["Te"][i] = te
        arrays["Ge"][i] = ji + EPS / E * np.interp(CENTERS, FACES, (field - old_field) / dt)
        arrays["residual"][i] = [
            resid,
            (G - ion_hit + EPS / E * (field[0] - old_field[0]) / dt) / ion_hit,
        ]
        scale[i] = T
        spectrum.expanded += cs * dt
        prior = t
    arrays["Tscale"] = scale
    return arrays


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 00:44 UTC
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:04 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:08 +0800
