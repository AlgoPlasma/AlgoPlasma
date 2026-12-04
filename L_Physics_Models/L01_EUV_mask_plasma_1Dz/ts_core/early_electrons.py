"""Conditional electron moments between optical switch-off and ion response."""

import numpy as np
from scipy.constants import elementary_charge as E, epsilon_0 as EPS, electron_mass as ME
from scipy.interpolate import PchipInterpolator
from scipy.optimize import brentq
from scipy.special import erf, ndtr, roots_legendre

from ..ab_dark import Clock
from .early_energy import early_temperature
from .light_current import clocks, illumination_flux
from .light_density import light_density, split_profile
from .rays import CENTERS
from .ru_switch import near_wall
from .switch import negative_shape


def split_state(light):
    """Equilibrium branches and finite-flight integrals of the two hemispheres."""
    z = CENTERS
    t = light.width
    nb = light.ion_total([0.010], t)[0][0]
    n, ji = light.ion_total(z, t)
    excess, field, edge, j0, _, fraction = split_profile(light, z, t)
    coeff = 2 * fraction - 1
    B = np.log(light.wall_density / (fraction * nb))

    def integral(y):
        r = np.sqrt(y)
        regular = np.expm1(y) - y + coeff * (np.exp(y) * erf(r) - 2 * r / np.sqrt(np.pi))
        series = (
            0.5 * y * y
            + y**3 / 6
            + coeff * (4 / (3 * np.sqrt(np.pi)) * y * r + 8 / (15 * np.sqrt(np.pi)) * y * y * r)
        )
        return np.where(y < 1e-4, series, regular)

    def ef(y):
        return np.sqrt(2 * E * nb * light.vs / EPS * np.maximum(integral(y), 1e-100))

    axis = np.linspace(0, B**0.25, 2049) ** 4
    ratio = np.expm1(axis) + coeff * np.exp(axis) * erf(np.sqrt(axis))
    psi = np.interp(excess / nb, ratio, axis)
    u, w = roots_legendre(96)
    u = 0.5 * (1 + u)
    w *= 0.5

    def flight(Y, r):
        rmax = np.sqrt(Y)
        argument = B - Y + (r + (rmax - r) * u) ** 2
        return (
            np.sqrt(2)
            * light.vs
            / light.vt
            * (rmax - r)
            * np.dot(w, 1 / ef(np.maximum(0, argument)))
        )

    def missing(tau):
        den = np.full(len(z), np.nan)
        current = den.copy()
        for k in np.flatnonzero(z < edge):
            y = psi[k]
            cap = np.sqrt(y)
            h = B - y

            def up(r):
                return flight(h + r * r, r)

            t0 = up(0.0)
            if t0 <= tau:
                lo = 0.0
            elif up(10) >= tau:
                lo = 10.0
            else:
                lo = brentq(lambda r: up(r) / tau - 1, 0, 10)
            if t0 >= tau:
                hi = 0.0
            else:

                def back(r):
                    return 2 * flight(h + r * r, 0.0) - up(r)

                hi = brentq(lambda r: back(r) / tau - 1, 0, np.nextafter(cap, 0))
            removed_n = light.wall_density * np.exp(-h) * (1 - erf(lo) + erf(hi))
            removed_j = light.emission * np.exp(-h) * (np.exp(-(lo**2)) - 1 + np.exp(-(hi**2)))
            den[k] = n[k] + excess[k] - removed_n
            current[k] = j0 - removed_j
        return den, current

    baseline = light.electrons(z, t, n, ji)[1]
    if t >= 2 * 0.0175 / light.vt:
        dt = t * 1e-4
        derivative = (
            3 * field
            - 4 * split_profile(light, z, t - dt)[1]
            + split_profile(light, z, t - 2 * dt)[1]
        ) / (2 * dt)
        mature = (EPS * abs(derivative) <= 0.1 * E * abs(j0)) & (z <= edge)
        baseline = np.where(mature, j0, baseline)
    return missing, baseline, ji


def evaluate(light, switch, spectrum, delays, n_charge, n_ions, Te_switch, n_switch):
    """Canonical CIC arrays [time,height] plus conditional switch branch diagnostics."""
    z = CENTERS
    clock = Clock(light)
    missing, j_c_start, j_ions = split_state(light)
    carried = illumination_flux(light, z, light.width, n_switch) - j_c_start
    rate = clocks(light)[-1]
    ne = np.empty_like(n_charge)
    flux = np.empty_like(n_charge)
    core = np.full_like(n_charge, np.nan)
    for i, tau in enumerate(delays):
        n = n_charge[i]
        H, D = clock.values(tau)
        ji = -D * PchipInterpolator(z, n).derivative()(z) + j_ions * np.exp(-clock.rate * tau)
        u = ji / np.maximum(n, 1.0)
        if tau <= switch.reversal:
            sheet, j = missing(tau)
            valid = np.isfinite(sheet) & (sheet > 0)
            ne[i] = np.where(valid, sheet, n)
            flux[i] = np.where(valid, j, ji)
        else:
            b = switch.b_of_q(switch.solution.sol(tau)[0])
            psi = negative_shape(z, b, switch.ld)
            a = np.sqrt(2 * np.maximum(0, b - psi))
            a0 = np.sqrt(2 * b)
            lam = np.exp(-0.5 * a * a) / (np.sqrt(2 * np.pi) * ndtr(a))
            lam0 = np.exp(-b) / (np.sqrt(2 * np.pi) * ndtr(a0))
            ne[i] = n * switch.frozen_ratio(z, tau)
            flux[i] = ne[i] * (u - light.vt * (lam - lam0))
            core[i] = light.vs * (1 - (a * lam + lam * lam) / 3)
    temperatures = early_temperature(
        light, switch, spectrum, z, delays, ne, core, Te_switch, n_switch, n_ions
    )
    for i, tau in enumerate(delays):
        n_ru, j_ru = near_wall(light, z, tau)
        measured = np.isfinite(n_ru)
        ne[i, measured] = n_ru[measured]
        flux[i, measured] = j_ru[measured]
        flux[i] += carried * np.exp(-rate * tau)
    return ne, flux, temperatures


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 01:05 UTC
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
