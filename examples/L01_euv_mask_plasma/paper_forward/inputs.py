"""Physical inputs and ion birth rates for the illuminated central column (SI)."""

from pathlib import Path

import numpy as np
from scipy.special import erf, exp1, roots_legendre

HERE = Path(__file__).resolve().parent
E = 1.602176634e-19
EPS = 8.8541878128e-12
ME = 9.1093837139e-31
MP = 1.67262192369e-27
T = 100e-9
S = 0.040
L = 0.020
P = 5.0
TG = 300.0
KB = 1.380649e-23
NG = P / (KB * TG)
VS = 3.0
VT = np.sqrt(E * VS / ME)
SIG2, SIGP, SIGPP = 4.845907132013817e-24, 1.0527976299903068e-24, 2.7921198198941367e-25
SIG_ETOT, SIG_E2, SIG_EP = 1.9783743336046113e-20, 1.0537834488035838e-20, 5.646452478573875e-22
VG = np.sqrt(2 * E * 76.3934200723 / ME)
BETA = NG * SIG_ETOT * VG
B2, BP = SIG_E2 / SIG_ETOT, SIG_EP / SIG_ETOT
NU = 2.73054e6
R = 0.65
KAPPA = NG * (SIG2 + SIGP + SIGPP)
WIDTH = 0.020 * 20 / 96
B = 0.010 / (2 * np.sqrt(np.log(2)))
PHOTONS = 0.001 * 13.5e-9 / (6.62607015e-34 * 299792458.0)
FW = PHOTONS * erf(WIDTH / (2 * B)) * np.exp(-KAPPA * L) / (T * 0.110 * WIDTH * erf(0.010 / B))
EMISSION = 0.02 * FW
NW = np.sqrt(np.pi / 2) * EMISSION / VT
TFF = np.sqrt(2 * EPS * ME * VT / (E**2 * EMISSION))


def load_inputs():
    with np.load(HERE / "birth-speeds.npz") as f:
        speeds = [f[k] for k in ("proton", "double", "molecular")]
    with np.load(HERE / "mesh.npz") as f:
        return speeds, f["centers_m"], f["faces_m"], f["background_times_ns"] * 1e-9


def source(z):
    return NG * FW * (np.exp(KAPPA * z) + R * np.exp(-KAPPA * z))


def first_collision(z, t, accumulated=False):
    """Integrate the isotropic finite-source kernel in Eq. (2), for 0 <= z <= S."""
    if t <= 0:
        return np.zeros_like(z)
    c = np.array([z, S - z]) / VG
    u = np.minimum(t, c)
    x = BETA * u
    bc = BETA * c
    tail = np.zeros_like(c)
    mask = (c > 0) & (c < t)
    tail[mask] = bc[mask] * (exp1(bc[mask]) - exp1(BETA * t))
    integral = -np.expm1(-x) + tail
    if accumulated:
        age = (
            np.where(
                x < 1.0e-3,
                x**2 * (0.5 - x / 3 + x * x / 8 - x**3 / 30),
                -np.expm1(-x) - x * np.exp(-x),
            )
            / BETA
        )
        age += np.where(t > c, c * (np.exp(-bc) - np.exp(-BETA * t)), 0)
        integral = t * integral - age
    return integral.mean(axis=0)


def baseline(z, t, speeds):
    """AB density and molecular flux from exact empirical birth-speed quadrature."""
    result = np.zeros((len(z), 2))
    if t <= 0:
        return result
    total = SIG2 * (BP + B2) * first_collision(z, t, accumulated=True)
    for v, cross in zip(speeds, (SIGP, 2 * SIGPP, SIG2)):
        age = np.minimum(
            t, np.where(v > 0, z[:, None], (S - z)[:, None]) / np.maximum(abs(v), 1.0e-100)
        )
        total += cross * age.mean(axis=1)
        if cross == SIG2:
            tau = -np.expm1(-NU * age) / NU
            molecular = tau.mean(axis=1)
            flux = (v * tau).mean(axis=1)
    # J_nu = integral P_first(z,s) exp[-nu(t-s)] ds. Split at the geometric knots.
    x, w = roots_legendre(16)
    for i, zz in enumerate(z):
        panels = np.unique(np.clip([0.0, zz / VG, (S - zz) / VG, t], 0.0, t))
        for lo, hi in zip(panels[:-1], panels[1:]):
            nodes = (lo + hi) / 2 + (hi - lo) * x / 2
            probs = np.array([first_collision(z[i : i + 1], ti)[0] for ti in nodes])
            molecular[i] += B2 * (hi - lo) / 2 * np.dot(w, probs * np.exp(-NU * (t - nodes)))
    result[:, 0] = source(z) * total
    result[:, 1] = flux / molecular
    return result


def background_at_times(times, speeds):
    """AB density at the 10 mm matching height used in the sheath first integral."""
    z = np.array([0.01])
    flight_limits = [np.where(v > 0, z[0], S - z[0]) / np.maximum(abs(v), 1.0e-100) for v in speeds]
    cross_sections = (SIGP, 2 * SIGPP, SIG2)
    density = np.empty_like(times)
    for i, time in enumerate(times):
        direct = sum(
            c * np.mean(np.minimum(time, limit)) for c, limit in zip(cross_sections, flight_limits)
        )
        impact = SIG2 * (BP + B2) * first_collision(z, time, accumulated=True)[0]
        density[i] = source(z)[0] * (direct + impact)
    return density


# Manuscript source: supplement/forward/inputs.py
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
