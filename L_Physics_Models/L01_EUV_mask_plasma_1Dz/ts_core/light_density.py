"""Electron density of the forming and mature inverse sheath."""

import numpy as np
from scipy.constants import e, epsilon_0
from scipy.integrate import cumulative_trapezoid
from scipy.optimize import brentq
from scipy.special import erf, erfc, roots_legendre

from ..ab_light import BEAM_RADIUS, STRIP
from .energy import uncollided


def split_profile(light, z, t):
    nb = light.ion_total([0.010], t)[0][0]
    ion_flux = light.ion_total([0.0], t)[1][0]
    c = light.vt * np.sqrt(2 / np.pi)
    q, w = roots_legendre(64)
    gm = np.exp(-((0.0175 * q / (2 * BEAM_RADIUS)) ** 2))
    gc = np.exp(-((STRIP * q / (2 * BEAM_RADIUS)) ** 2))
    beta = ion_flux / (c * nb)
    k = brentq(lambda a: np.dot(w, gm * (2 * a * gm / (1 + a * gm) - 1 - beta)), 1e-8, 1e8)
    f = np.dot(w, gc * (k * gc) / (1 + k * gc)) / np.dot(w, gc)
    if not f > 0.5:
        raise ArithmeticError("The two-reservoir inverse sheath has no real edge.")
    B = np.log(light.wall_density / (f * nb))
    if B <= 0:
        raise ArithmeticError("Nonpositive two-reservoir inverse-sheath barrier.")
    h = np.linspace(0, B**0.25, 1025)
    y = h**4
    coeff = 2 * f - 1
    H = np.expm1(y) - y + coeff * (np.exp(y) * erf(h * h) - 2 * h * h / np.sqrt(np.pi))
    small = y < 1e-4
    H[small] = (
        y[small] ** 2 * 0.5
        + y[small] ** 3 / 6
        + coeff
        * (4 / (3 * np.sqrt(np.pi)) * h[small] ** 6 + 8 / (15 * np.sqrt(np.pi)) * h[small] ** 10)
    )
    wgt = np.full_like(h, 4 / np.sqrt(4 * coeff / (3 * np.sqrt(np.pi))))
    wgt[1:] = 4 * h[1:] ** 3 / np.sqrt(H[1:])
    coord = np.sqrt(epsilon_0 * light.vs / (2 * e * nb)) * cumulative_trapezoid(wgt, x=h, initial=0)
    ht = np.interp(np.maximum(coord[-1] - z, 0), coord, h)
    psi = ht**4
    excess = nb * (np.expm1(psi) + coeff * np.exp(psi) * erf(ht**2))
    field = np.sqrt(2 * e * nb * light.vs / epsilon_0 * np.interp(ht, h, H))
    return excess, field, coord[-1], (2 * f - 1) * c * nb, k, f


def light_density(light, z_m, time):
    z = np.atleast_1d(np.asarray(z_m, dtype=float))
    if time <= 0:
        return np.zeros_like(z)
    if time <= light.free_time:
        hot = uncollided(light, z, time)[:, 0]
        return hot + light.wall_density * erfc(z / (np.sqrt(2) * light.vt * time))
    N, Ji = light.ion_total(z, time)
    ne = light.electrons(z, time, N, Ji)[0]
    if time >= 2 * 0.0175 / light.vt:
        excess, Ef, edge, flux, _, _ = split_profile(light, z, time)
        dt = time * 1e-4
        dE = (
            3 * Ef
            - 4 * split_profile(light, z, time - dt)[1]
            + split_profile(light, z, time - 2 * dt)[1]
        ) / (2 * dt)
        use = (epsilon_0 * abs(dE) <= 0.1 * e * abs(flux)) & (z <= edge)
        ne[use] = (N + excess)[use]
    return ne


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 00:49 UTC
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
