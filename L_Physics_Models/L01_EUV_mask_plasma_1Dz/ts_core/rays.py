"""Illuminated ion characteristics. Manuscript ion-trajectory sources: prepare.py and Lift.cs."""

from functools import lru_cache, partial
from pathlib import Path

import numpy as np
from scipy.constants import e, proton_mass, electron_mass
from scipy.special import exp1, roots_legendre

from ..ab_light import EPS, _sheath_function

HERE = Path(__file__).parent
FACES = np.loadtxt(HERE / "diagnostic_faces.csv")
CENTERS = (FACES[1:] + FACES[:-1]) / 2
DZ = np.diff(FACES)
SOURCE_END = 0.040
CHANNEL, VZ, WEIGHT = np.loadtxt(HERE / "birth_quadrature.csv", delimiter=",").T
DIRECT_PROTON, DIRECT_MOLECULE, IMPACT_PROTON, IMPACT_MOLECULE = range(4)
STATE_W = np.array(
    [0.0341, 0.0919, 0.1601, 0.2197, 0.2303, 0.1387, 0.0796, 0.0299, 0.0109, 0.0037, 0.001, 0.0001]
)
STATE_E = 0.372 * np.arange(STATE_W.size)
CHILD_PROB = np.cumsum(STATE_W)
CHILD_ENERGY = np.cumsum(STATE_W * STATE_E) / CHILD_PROB


def first_impact(age, z, beta):
    """Integrated first-collision probability inside a finite planar gas source."""
    if age <= 0:
        return np.zeros_like(z)
    primary_speed = np.sqrt(2 * e * 76.3934200723 / electron_mass)
    times = np.stack((z, SOURCE_END - z)) / primary_speed
    x = beta * np.maximum(times, np.finfo(float).eps * 1e-9)
    y = beta * age
    return 0.5 * np.sum(
        -np.expm1(-np.minimum(y, x)) + np.where(y > x, x * (exp1(x) - exp1(y)), 0.0), axis=0
    )


def birth_edges():
    """Original Lagrangian grid includes the opening of the 20–40 mm source."""
    edges = [0.0, 0.0005, 0.0025, 0.006, 0.015, 0.020, SOURCE_END]
    segments = []
    for a, b, factor in zip(edges, edges[1:], (1, 1.5, 2.5, 6, 10, 15)):
        count = int(np.ceil((b - a) / (12e-6 * factor)))
        segments.append(np.linspace(a, b, count + 1)[:-1])
    return np.unique(np.r_[np.concatenate(segments), 0.020, SOURCE_END, FACES])


BIRTH = birth_edges()
SUBFACES = np.unique(np.concatenate([np.linspace(a, b, 9) for a, b in zip(FACES[:-1], FACES[1:])]))
SUBMID = 0.5 * (SUBFACES[1:] + SUBFACES[:-1])
CIC_HIGH = np.searchsorted(CENTERS, SUBMID).clip(1, len(CENTERS) - 1)
CIC_FRACTION = (
    (SUBMID - CENTERS[CIC_HIGH - 1]) / (CENTERS[CIC_HIGH] - CENTERS[CIC_HIGH - 1])
).clip(0, 1)


def _acceleration_profile(light, mesh, t):
    """Outward acceleration on the spatial mesh, or None outside the emitting branch."""
    if t == 0:
        return np.zeros_like(mesh)
    nb = light.ion_total([0.010], t)[0][0]
    ballistic = (
        e * light.emission * light.vt * np.sqrt(np.pi / 8) * t * t / (EPS * light.vs)
    )
    barrier = min(ballistic, np.log(light.wall_density / nb))
    if barrier <= 0:
        return None
    nb = light.wall_density * np.exp(-barrier)
    h = np.linspace(0, barrier**0.25, 801)
    g = _sheath_function(h)
    dx = 4 * np.sqrt(EPS * light.vs / (2 * e * nb)) / g
    # Integrate the quadratic interpolant over both halves of each Simpson panel.
    segment = np.empty(len(h) - 1)
    a, b, c = dx[:-2:2], dx[1::2], dx[2::2]
    segment[::2] = (h[1] / 12) * (5 * a + 8 * b - c)
    segment[1::2] = (h[1] / 12) * (-a + 8 * b + 5 * c)
    distance = np.r_[0, np.cumsum(segment)]
    local_h = np.interp(np.maximum(distance[-1] - mesh, 0.0), distance, h)
    E = np.sqrt(2 * e * nb * light.vs / EPS) * np.interp(local_h, h, g) * local_h**3
    return E * (e / proton_mass)


class Acceleration:
    """Fixed pulse time grid, at least 400 intervals and at most 0.25 ns per step."""

    def __init__(self, light, stop=None):
        self.width = light.width
        self.intervals = max(400, int(np.ceil(self.width / 0.25e-9)))
        self.times = np.linspace(0, self.width, self.intervals + 1)
        self.z = np.arange(0, SOURCE_END + 4e-6, 8e-6)
        # Only the nodes used by a trajectory need a spatial profile. Bound memory
        # for long pulses at the size of the paper's original 401-row field table.
        self._profile = lru_cache(maxsize=401)(partial(_acceleration_profile, light, self.z))
        end = self.width if stop is None else stop
        if not 0 < end <= self.width:
            raise ValueError("Acceleration requires an observation within the pulse.")
        if self._profile(end) is None:
            raise ValueError("the emitting-sheath branch requires a positive barrier")

    def field(self, z, time):
        f = time * self.intervals / self.width
        i = min(int(f), self.intervals - 1)
        left = self._profile(self.times[i])
        right = self._profile(self.times[i + 1])
        if left is None or right is None:
            # A bracketing node may lie beyond the positive-sheath interval.
            # Evaluate the closure at the trajectory time inside that boundary cell.
            row = self._profile(time)
            if row is None:
                raise ValueError("the emitting-sheath branch requires a positive barrier")
        else:
            row = left + (f - i) * (right - left)
        return np.interp(z.ravel(), self.z, row, right=0.0).reshape(z.shape)

    def sheath_fraction(self, z):
        """Fraction of pulse time nodes for which heights lie within the sheath."""
        counts = np.zeros(z.shape, dtype=int)
        for time in self.times:
            field = self._profile(time)
            if field is None:
                raise ValueError("the emitting-sheath branch requires a positive barrier")
            edge = self.z[max(0, np.count_nonzero(field > 0) - 1)]
            counts += z < edge
        return counts / len(self.times)

    def march_minimum(self, x, v, minimum, start, end, mass):
        n = max(1, int(np.ceil((end - start) / 1.8e-9)))
        dt = (end - start) / n
        for i in range(n):
            acc = self.field(x + 0.5 * dt * v, start + (i + 0.5) * dt) / mass
            vf = v + acc * dt
            xf = x + 0.5 * dt * (v + vf)
            low = np.minimum(x, xf)
            turn = (v < 0) & (vf > 0) & (acc > 0)
            low[turn] = x[turn] - 0.5 * v[turn] ** 2 / acc[turn]
            minimum = np.minimum(minimum, low)
            x, v = xf, vf
        return x, v, minimum


def advance(field, x, v, minimum, start, end, mass):
    if hasattr(field, "march_minimum"):
        return field.march_minimum(x, v, minimum, start, end, mass)
    # The independent zero-field control uses ballistic characteristics.
    xf = x + (end - start) * v
    return xf, v, np.minimum(minimum, xf)


def surviving_fraction(minimum):
    """Lagrangian coordinates delimiting the fraction that has never hit the metal."""
    ml, mr = minimum[:, :-1], minimum[:, 1:]
    lo = np.zeros_like(ml)
    hi = np.ones_like(ml)
    np.divide(-ml, mr - ml, out=lo, where=(ml < 0) & (mr >= 0))
    np.divide(ml, ml - mr, out=hi, where=(ml >= 0) & (mr < 0))
    hi[(ml < 0) & (mr < 0)] = 0.0
    return lo, hi


def interval_moments(x, v, minimum, birth, faces):
    """Integrate n, nv and nv² of each surviving affine interval over the diagnostic cells."""
    lo, hi = surviving_fraction(minimum)
    dx, dv = np.diff(x, axis=1), np.diff(v, axis=1)
    left, right = (x[:, :-1] + dx * lo).ravel(), (x[:, :-1] + dx * hi).ravel()
    vl, vr = (v[:, :-1] + dv * lo).ravel(), (v[:, :-1] + dv * hi).ravel()
    weight = (birth * (hi - lo)).ravel()
    flip = right < left
    xl, xr = np.minimum(left, right), np.maximum(left, right)
    ul, ur = np.where(flip, vr, vl), np.where(flip, vl, vr)
    active = (weight > 0) & (xl < faces[-1]) & (xr >= faces[0])
    xl, xr, ul, ur, weight = (a[active] for a in (xl, xr, ul, ur, weight))
    size = len(faces) - 1
    out = np.zeros((3, size))
    if len(weight) == 0:
        return out
    first = np.searchsorted(faces, np.maximum(0, xl), side="right") - 1
    last = np.searchsorted(faces, np.maximum(0, xr), side="right") - 1

    def add(cell, mass, a, b):
        for row, values in zip(
            out, (mass, mass * 0.5 * (a + b), mass * (a * a + a * b + b * b) / 3)
        ):
            row += np.bincount(cell, weights=values, minlength=size)

    single = (first == last) | ((xr - xl) < 1e-18)
    add(first[single], weight[single], ul[single], ur[single])
    # Integrating velocity and its square analytically avoids PIC shot noise in signed flux.
    keep = ~single
    first, last, xl, xr, ul, ur, weight = (a[keep] for a in (first, last, xl, xr, ul, ur, weight))
    slope = (ur - ul) / (xr - xl)
    density = weight / (xr - xl)
    span = np.minimum(last, size - 1) - first
    for offset in range(int(span.max(initial=-1)) + 1):
        use = span >= offset
        cell = first[use] + offset
        a = np.maximum(xl[use], faces[cell])
        b = np.minimum(xr[use], faces[cell + 1])
        ua = ul[use] + (a - xl[use]) * slope[use]
        ub = ul[use] + (b - xl[use]) * slope[use]
        add(cell, density[use] * (b - a), ua, ub)
    return out


def light_ions(light, time, field, centers=CENTERS, faces=FACES, *, wall_counts=False):
    """Propagate [H+,H2+,H3+] and return cell densities of [n,nv,nv²]."""
    to_cic = np.array_equal(faces, FACES) and np.array_equal(centers, CENTERS)
    diagnostic = SUBFACES if to_cic else faces
    moments = np.zeros((3, 3, len(diagnostic) - 1))
    counts = np.zeros(3)
    if time == 0:
        return counts if wall_counts else np.zeros((3, 3, len(centers)))

    def add(species, xf, vf, minimum, birth):
        if wall_counts:
            low, high = surviving_fraction(minimum)
            counts[species] += np.sum(birth * (1.0 - high + low))
        else:
            moments[species] += interval_moments(xf, vf, minimum, birth, diagnostic)
    xi = 0.5 * (BIRTH[1:] + BIRTH[:-1])
    source = light.source_factor(xi) * np.diff(BIRTH)
    nodes, weights = roots_legendre(15)
    c_nodes, c_weights = roots_legendre(2)
    mol = (CHANNEL == DIRECT_MOLECULE) | (CHANNEL == IMPACT_MOLECULE)
    x = np.broadcast_to(BIRTH, (len(VZ), len(BIRTH)))
    v = np.broadcast_to(VZ[:, None], x.shape)
    for u, wu in zip(0.5 * (nodes + 1), 0.5 * weights):
        age = time * u
        born = time - age
        birth = WEIGHT[:, None] * source * (time * wu)
        birth[CHANNEL >= IMPACT_PROTON] *= first_impact(born, xi, light.beta)
        remain, formed = np.exp(-light.nu * age), -np.expm1(-light.nu * age)
        for mask, mass, fraction in ((~mol, 1, 1.0), (mol, 2, remain)):
            xf, vf, mn = advance(field, x[mask], v[mask], x[mask], born, time, mass)
            add(mass - 1, xf, vf, mn, birth[mask] * fraction)
        for r, wr in zip(0.5 * (c_nodes + 1), 0.5 * c_weights):
            tr = born - np.log1p(-r * formed) / light.nu
            xm, vm, mn = advance(field, x[mol], v[mol], x[mol], born, tr, 2)
            budget = 1.73 + 0.5 * proton_mass * vm**2 / e + 0.03878
            i = np.searchsorted(STATE_E, budget, side="right").clip(1, len(STATE_E)) - 1
            recoil = np.sqrt(e * (budget - CHILD_ENERGY[i]) / (6 * proton_mass))
            for mu, wm in zip(c_nodes, 0.5 * c_weights):
                xf, vf, minimum = advance(field, xm, 0.5 * vm + mu * recoil, mn, tr, time, 3)
                add(2, xf, vf, minimum, birth[mol] * wr * wm * formed)
    if wall_counts:
        return counts
    if not to_cic:
        return moments / np.diff(diagnostic)
    projected = np.zeros((3, 3, len(CENTERS)))
    for sp in range(3):
        for k, values in enumerate(moments[sp]):
            left = np.bincount(
                CIC_HIGH - 1, weights=values * (1 - CIC_FRACTION), minlength=len(CENTERS)
            )
            right = np.bincount(CIC_HIGH, weights=values * CIC_FRACTION, minlength=len(CENTERS))
            projected[sp, k] = (left + right) / DZ
    return projected


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 00:36 UTC
# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 01:07 UTC

def light_wall_flux(light, field):
    """Inward wall number flux [H+, H2+, H3+] just before switch-off, in m^-2 s^-1.

    Difference cumulative wall crossings over the last 0.49782636 ns, the
    end interval of the paper's optical diagnostic, or the full pulse when shorter.
    """
    delta = min(light.width, 0.49782636e-9)
    before = light_ions(light, light.width - delta, field, wall_counts=True)
    after = light_ions(light, light.width, field, wall_counts=True)
    return (after - before) / delta

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:15 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:33 +0800
