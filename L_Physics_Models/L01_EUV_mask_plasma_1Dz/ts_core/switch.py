"""Planar positive-to-negative sheath reversal, using the emitted-electron return times."""

import numpy as np
from scipy.constants import elementary_charge as E, epsilon_0 as EPS, proton_mass as MP
from scipy.integrate import cumulative_trapezoid, solve_ivp
from scipy.optimize import brentq
from scipy.special import erf, roots_legendre

from ..ab_light import _sheath_function


# Time nodes closer than this on the afterglow diagnostic clock are indistinguishable.
CLOCK_RESOLUTION_S = 1e-15


def published_delays(width):
    """Nominal pulse-onset and switch-off observation landmarks, in seconds."""
    onset_ns = [
        0.1, 0.2, 1, 3.5, 5, 10, 25, 50, 75, 100, 150, 200, 220, 250,
        300, 350, 400, 450, 500, 520, 550, 600, 700, 800, 900, 1000,
        1200, 1500, 1800, 2000, 3000, 4000, 5000, 6000, 8000, 10000,
        12000, 15000, 18000, 20000,
    ]
    switch_ns = width * 1e9 + np.array([0.0, 0.5, 5.0, 20.0])
    onset = np.unique(np.round(np.r_[onset_ns, switch_ns], 7)) * 1e-9
    return onset[onset > np.nextafter(width, np.inf)] - width


def matrix_sag(barrier, psi):
    """First integral of 1 - n_e/n_b for frozen ions (paper's matrix sheath)."""
    root = np.sqrt(barrier)
    a = np.sqrt(np.maximum(barrier - psi, 0))
    norm = 1 + erf(root)
    integ = (
        norm - np.exp(-psi) * (1 + erf(a)) - 2 * np.exp(-barrier) / np.sqrt(np.pi) * (root - a)
    ) / norm
    quadratic = 0.5 * (1 + np.exp(-barrier) / (np.sqrt(np.pi) * root * norm)) * psi**2
    return np.maximum(
        np.where(psi < 4e-5 * np.minimum(barrier, 1.0), quadratic, psi - integ),
        np.finfo(float).tiny,
    )


def negative_shape(z, barrier, debye):
    if barrier <= 0:
        return np.zeros_like(z)
    s = np.linspace(0, 4.5, 1025)
    psi = barrier * np.exp(-(s**2))
    distance = (
        debye
        / np.sqrt(2)
        * cumulative_trapezoid(2 * s * psi / np.sqrt(matrix_sag(barrier, psi)), x=s, initial=0)
    )
    return np.interp(z, distance, psi, right=0.0)


class Switch:
    def __init__(self, light):
        self.light = light
        n_at = lambda x: light.ion_total(np.atleast_1d(x), light.width)[0][0]
        self.zb = brentq(lambda x: x - 3 * np.sqrt(EPS * light.vs / (E * n_at(x))), 1e-11, 0.020)
        self.nb = n_at(self.zb)
        self.mid = n_at(0.010)
        self.ld = np.sqrt(EPS * light.vs / (E * self.nb))
        self.ion_time = np.sqrt(EPS * MP / (E**2 * self.nb))
        self.gamma_i = -light.ion_total([0.0], light.width)[1][0]
        self.gamma_e = self.nb * light.vt * np.sqrt(2 / np.pi)
        self.barrier = np.log(light.wall_density / self.mid)
        if self.barrier <= 0:
            raise ValueError("Inverse-sheath light-end branch requires a positive barrier.")
        self.sigma = EPS * light.force([0.0], light.width)[1][0]
        # At Y=B the round trip diverges. The fourth-power quadrature resolves its tail.
        x, w = roots_legendre(120)
        x = 0.5 * (x + 1)
        w *= 0.5
        energy = self.barrier * (1 - x**4)
        rw = 4 * self.barrier * x**3 * w * np.exp(-energy)
        q = np.sqrt(energy)
        y = self.barrier - energy[:, None] + (q[:, None] * x) ** 2
        h = y**0.25
        field = np.sqrt(2 * E * self.mid * light.vs / EPS) * _sheath_function(h) * h**3
        trip = 2 * np.sqrt(2) * light.vs * q / light.vt * np.sum(w / field, axis=1)

        def charge(t):
            arrivals = light.emission * np.dot(
                rw, np.clip(t - np.maximum(trip - light.width, 0), 0, np.minimum(trip, light.width))
            )
            return self.sigma + E * ((self.gamma_i - self.gamma_e) * t - arrivals)

        self.reversal = brentq(charge, 0, 8 * self.ion_time, xtol=1e-20)
        if self.reversal >= self.ion_time:
            raise ValueError("The frozen-ion interval ends before the computed reversal.")
        bounds = np.linspace(0, np.sqrt(40), 4001)[1:] ** 2
        charge_nodes = np.sqrt(2 * EPS * E * self.nb * light.vs * matrix_sag(bounds, bounds))
        self.b_of_q = lambda v: np.interp(v, np.r_[0, charge_nodes], np.r_[0, bounds])
        times = np.r_[0, trip[::-1], np.inf]
        energies = np.r_[0, energy[::-1], self.barrier]

        def rhs(t, q):
            b = self.b_of_q(q[0])
            low = max(b, np.interp(t, times, energies))
            high = np.interp(t + light.width, times, energies)
            returning = light.emission * max(0, np.exp(-low) - np.exp(-high))
            return [
                E * (self.gamma_e * np.exp(-b) / (1 + erf(np.sqrt(b))) - self.gamma_i + returning)
            ]

        self.solution = solve_ivp(
            rhs,
            (self.reversal, self.ion_time),
            [0.0],
            # Resolve the charge-dependent return current through its piecewise-linear
            # interpolation knots. Near-wall net flux is sensitive to errors in this charge.
            rtol=1e-10,
            atol=5e-18,  # wall charge density, C/m²
            max_step=self.ion_time / 800,
            dense_output=True,
        )
        if not self.solution.success:
            raise ArithmeticError(self.solution.message)

    def snap_ion_time(self, delay):
        """Map observations within one clock resolution of ion response to its frozen endpoint."""
        delay = np.asarray(delay)
        return np.where(abs(delay - self.ion_time) <= CLOCK_RESOLUTION_S, self.ion_time, delay)

    def voltage(self, z, tau):
        """Ion-driving potential relative to bulk (V)."""
        tau = float(self.snap_ion_time(tau))
        if tau <= self.reversal:
            return self.light.force(z, self.light.width)[0] * max(0, 1 - tau / self.reversal)
        if tau > self.ion_time:
            raise ValueError("Frozen-ion potential requested after ion response.")
        b = self.b_of_q(self.solution.sol(tau)[0])
        return -self.light.vs * negative_shape(z, b, self.ld)

    def frozen_ratio(self, z, tau):
        b = self.b_of_q(self.solution.sol(tau)[0])
        psi = negative_shape(z, b, self.ld)
        return np.exp(-psi) * (1 + erf(np.sqrt(np.maximum(b - psi, 0)))) / (1 + erf(np.sqrt(b)))


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 00:40 UTC
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:34 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:05 +0800
