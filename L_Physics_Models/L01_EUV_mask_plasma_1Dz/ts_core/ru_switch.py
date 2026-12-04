"""Transient Ru wall re-emission during the first nanosecond after light-off.

A deterministic electron-sheet flight and self-consistent field iteration.
All energies in the surface kernel are eV. Positions, times and fluxes are SI.
"""

from functools import lru_cache
import numpy as np
from scipy.integrate import cumulative_trapezoid
from scipy.optimize import brentq
from scipy.special import (
    roots_legendre,
    roots_laguerre,
    erf,
    gammainc,
    gammaincinv,
    betaincinv,
    factorial,
)
from ..ab_light import Illumination, E, ME, EPS, BEAM_RADIUS, STRIP
from .rays import FACES, CENTERS

# Clean Ru total yield from the PIC benchmark input electron/surface.json.
# Only knots bracketing the impact-energy quadrature (0--240 eV) are needed.
RU_POINTS = np.array(
    [
        [0.0, 0.0],
        [87.04735376, 1.108949416],
        [170.61281337, 1.338521401],
        [275.069637883, 1.486381323],
    ]
)


def initial_profile(light, x):
    nb, _ = light.ion_total([0.010], light.width)
    nb = nb[0]
    wall_flux = light.ion_total([0.0], light.width)[1][0]
    beta = wall_flux / (light.vt * np.sqrt(2 / np.pi) * nb)
    u, w = roots_legendre(72)

    def average(width, k):
        g = np.exp(-((0.5 * width * u / BEAM_RADIUS) ** 2))
        return np.dot(w, g * k * g / (1 + k * g)) / np.dot(w, g)

    k = brentq(lambda k: 2 * average(0.0175, k) - 1 - beta, 1e-6, 1e6)
    f = average(STRIP, k)
    B = np.log(light.wall_density / (nb * f))
    if f <= 0.5 or B <= 0:
        raise ValueError("The two-reservoir emitting branch is unavailable for these parameters.")
    c = 2 * f - 1
    h = np.linspace(0, B**0.25, 2049)

    def energy(y):
        return np.where(
            y < 1e-4,
            y * y * 0.5
            + y**3 / 6
            + c * (4 / (3 * np.sqrt(np.pi)) * y**1.5 + 8 / (15 * np.sqrt(np.pi)) * y**2.5),
            np.expm1(y) - y + c * (np.exp(y) * erf(np.sqrt(y)) - 2 * np.sqrt(y / np.pi)),
        )

    integrand = np.full_like(h, 4 / np.sqrt(4 * c / (3 * np.sqrt(np.pi))))
    integrand[1:] = 4 * h[1:] ** 3 / np.sqrt(energy(h[1:] ** 4))
    depth = np.sqrt(EPS * light.vs / (2 * E * nb)) * cumulative_trapezoid(integrand, h, initial=0)
    y = np.interp(np.maximum(0, depth[-1] - x), depth, h) ** 4
    field = np.sqrt(2 * E * nb * light.vs / EPS) * np.sqrt(np.maximum(energy(y), 0))
    return nb, f, B, y, field, depth[-1]


class Flight:
    def __init__(self, light, tspan, spec):
        nx, nt, ng, level = spec
        self.nt = nt
        self.ts = np.linspace(0, tspan, nt + 1)
        self.dt = tspan / nt
        self.x = np.linspace(0, 0.008, nx + 1)
        extent = 0.008 + 8.5 * light.vt * tspan
        xx = np.linspace(0, extent, int(np.ceil(extent / (0.008 / nx))) + 1)
        self.xx = xx
        self.light = light
        self.nb, self.f, self.B, self.y, field, self.edge = initial_profile(light, xx)
        self.E0 = np.interp(self.x, xx, field)
        self.J0 = (2 * self.f - 1) * light.vt * np.sqrt(2 / np.pi) * self.nb
        g, w = roots_legendre(ng)
        speed = []
        weight = []
        b = np.sqrt(2 * self.B)
        intervals = np.unique([-8.0, -b, -2.0, -1.0, 0.0, 1.0, 2.0, 8.0])
        for lo, hi in zip(intervals[:-1], intervals[1:]):
            v = (hi + lo + (hi - lo) * g) / 2
            speed.extend(v * light.vt)
            weight.extend((hi - lo) * w * self.nb * np.exp(-v * v / 2) / np.sqrt(2 * np.pi))
        self.V, self.W = np.array(speed), np.array(weight)
        centers = CENTERS[CENTERS <= 0.0035]
        self.faces = np.unique(
            np.r_[
                0,
                np.linspace(0, 0.0016, 321),
                np.linspace(0.0016, 0.0035, 96),
                FACES[FACES <= 0.0035],
                centers - 0.5e-5,
                centers + 0.5e-5,
            ]
        )
        self.ionoffset = (
            light.ion_total((self.faces[:-1] + self.faces[1:]) / 2, light.width)[0] - self.nb
        )
        self.prepare(level)

    def calc(self, field):
        x = self.x
        xx = self.xx
        Q = np.zeros_like(field)
        N = np.zeros((len(self.ts), len(self.faces) - 1))
        J = N.copy()
        absorb = np.zeros(self.nt + 1)
        minJ = 10.0
        self.primary = []
        for vv, ww in zip(self.V, self.W):
            hitcount = []
            hitv = []
            if vv < 0:
                rad = vv**2 / (2 * self.light.vt**2)
                cut = np.interp(rad, self.y[::-1], xx[::-1], left=self.edge, right=0)
                c0 = 1 - self.f
                c1 = 2 * self.f - 1
            else:
                c0 = self.f
                c1 = 0.0
                cut = 0.0
            # Insert exact initial loss-cone discontinuity. Cell densities never span that discontinuity.
            xp = np.unique(np.r_[xx, cut])
            yp = np.interp(xp, xx, self.y)
            wpos = np.exp(yp)
            dx = np.diff(xp)
            co = c0 + c1 * ((xp[:-1] + xp[1:]) * 0.5 < cut)
            mass = ww * co * dx * (wpos[:-1] + wpos[1:]) * 0.5
            cum = np.r_[0, np.cumsum(mass)]
            qi = np.interp(x, xp, cum)
            R = xp.copy()
            v = np.full_like(R, vv)
            d0 = 0.0
            alive = np.ones(len(xp), bool)
            for i, t in enumerate(self.ts):
                if i:
                    # Continue beneath an absorbing wall only to locate the fractional initial interval which has already hit.
                    force0 = -E / ME * np.interp(R, x, field[i - 1], right=0.0)
                    vh = v + force0 * self.dt * 0.5
                    new = R + vh * self.dt
                    force1 = -E / ME * np.interp(new, x, field[i], right=0.0)
                    v = vh + force1 * self.dt * 0.5
                    alive &= new > 0.0
                    R = new
                ka = np.flatnonzero(alive)
                if not ka.size:
                    continue
                first = ka[0]
                start = max(0, first - 1)
                rr = R[start:]
                xp0 = xp[start:]
                rr = rr.copy()
                if start < first:
                    rr[0] = min(0, rr[0])
                dv = np.diff(rr)
                minJ = min(minJ, np.min(dv / np.diff(xp0), initial=5.0))
                if np.any(dv < -1e-12) or not np.all(alive[first:]):
                    raise ArithmeticError(
                        "Electron sheet folded; Ru switch closure outside supported regime."
                    )
                else:
                    Q[i] += qi - np.interp(x, rr, cum[start:])
                    cum_faces = np.interp(self.faces, rr, cum[start:])
                    N[i] += np.diff(cum_faces)
                    CJ = np.r_[
                        0, np.cumsum(ww * co * dx * (v[:-1] * wpos[:-1] + v[1:] * wpos[1:]) * 0.5)
                    ]
                    J[i] += np.diff(np.interp(self.faces, rr, CJ[start:]))
                    absorb[i] += cum_faces[0]
                    hitcount.append(cum_faces[0])
                    hitv.append(np.interp(0.0, rr, v[start:]))
            self.primary.append((np.diff(hitcount), np.array(hitv)))
        new = self.E0[None, :] + E / EPS * (Q - self.ts[:, None] * self.J0)
        N /= np.diff(self.faces)
        N += self.ionoffset
        J /= np.diff(self.faces)
        self.last = {"Q": Q, "N": N, "J": J, "E": new, "absorb": absorb}
        return new

    def prepare(self, lev):
        self.en = np.unique(
            np.r_[
                np.linspace(0.005, 10, lev * 2),
                np.linspace(10, 40, lev * 2),
                np.linspace(40, 105, lev),
                140,
                185,
                240,
            ]
        )
        self.ang, self.aw = roots_legendre(lev)
        self.ang = np.sqrt((self.ang + 1) / 2)
        self.aw /= 2
        self.inc = np.linspace(0, 240, 481)
        self.K = kernel(self.inc, self.en, 16)
        self.sub = 3 if lev < 20 else 4
        self.enroll = np.repeat(self.en[:, None], len(self.aw), axis=1)

    def primary_energy(self):
        # Two Maxwell transverse degrees of freedom yield exponential transverse energy with mean Vs eV.
        la, lw = roots_laguerre(16)
        ev = np.array([p[1] for p in self.primary])
        c = np.array([p[0] for p in self.primary])
        en = 0.5 * ME / E * ((ev[:, :-1] + ev[:, 1:]) / 2) ** 2
        res = []
        for i in range(self.nt):
            res.append(
                deposit(
                    self.inc,
                    (en[:, i, None] + self.light.vs * la).ravel(),
                    (c[:, i, None] * lw).ravel(),
                )
            )
        return np.array(res)

    def daughters(self, Ein, inc):
        q = E / EPS
        x = self.x
        dt = self.dt
        ts = self.ts
        B = self.faces
        eout = inc @ self.K
        R = np.empty(0)
        v = R.copy()
        w = R.copy()
        ep = R.copy()
        N = np.zeros((len(ts), len(B) - 1))
        J = N.copy()
        Q = np.zeros_like(Ein)
        hits = np.zeros_like(inc)
        efac = -E / ME
        vz0 = np.sqrt(2 * E / ME * self.en[:, None]) * self.ang
        for i in range(self.nt):
            start = 0.0
            h = dt / self.sub
            emitw = eout[i, :, None] * self.aw / self.sub
            keep = emitw > max(1e-20, emitw.max() * 1e-11)
            vv = vz0[keep]
            enp = self.enroll[keep] - 0.5 * ME / E * vv * vv
            for j in range(self.sub):
                frac = (j + 0.5) / self.sub
                field = Ein[i] * (1 - frac) + Ein[i + 1] * frac

                # A representative packet occupies the middle of its emission-time panel.
                def fly(r, v, dt0):
                    a1 = efac * np.interp(r, x, field, right=0.0)
                    vh = v + a1 * dt0 / 2
                    rr = r + vh * dt0
                    uf = vh + efac * np.interp(rr, x, field, right=0.0) * dt0 / 2
                    return rr, uf

                R, v = fly(R, v, h)
                if len(vv):
                    rr, ff = fly(np.zeros_like(vv), vv, h / 2)
                    R = np.r_[R, rr]
                    v = np.r_[v, ff]
                    w = np.r_[w, emitw[keep]]
                    ep = np.r_[ep, enp]
                dead = R <= 0
                if dead.any():
                    hits[i] += deposit(self.inc, ep[dead] + 0.5 * ME / E * v[dead] ** 2, w[dead])
                    al = ~dead
                    R = R[al]
                    v = v[al]
                    w = w[al]
                    ep = ep[al]
            # charge assignment to mesh faces by integrated linear-position weighting, fixes global packet number
            ind = np.floor(R / (x[1] - x[0])).astype(int)
            mask = ind < len(x) - 1
            ix = ind[mask]
            rf = R[mask] / (x[1] - x[0]) - ix
            count = np.bincount(ix, weights=w[mask] * (1 - rf), minlength=len(x)) + np.bincount(
                ix + 1, weights=w[mask] * rf, minlength=len(x)
            )
            Q[i + 1] = np.cumsum(count[::-1])[::-1] - 0.5 * count
            Q[i + 1, 0] = w.sum()
            ii = np.searchsorted(B, R, side="right") - 1
            ok = (ii >= 0) & (ii < len(B) - 1)
            N[i + 1] = np.bincount(ii[ok], weights=w[ok], minlength=len(B) - 1) / np.diff(B)
            J[i + 1] = np.bincount(ii[ok], weights=w[ok] * v[ok], minlength=len(B) - 1) / np.diff(B)
        return Q, N, J, hits, eout

    def run(self):
        field = np.broadcast_to(self.E0, (self.nt + 1, len(self.x))).copy()
        secondary = np.zeros((self.nt, len(self.inc)))
        for i in range(9):
            new = self.calc(field)
            primary = self.primary_energy()
            Q, n, j, secondary, _ = self.daughters(field, primary + secondary)
            updated = new + E / EPS * Q
            error = np.max(abs(field - updated)) / self.E0[0]
            field = updated
            if i >= 5 and error < 2e-5:
                return self.project(self.last["N"][-1] + n[-1], self.last["J"][-1] + j[-1])
        raise ArithmeticError("Ru sheath charge iteration failed to converge in nine iterations.")

    def project(self, n, j):
        centers = CENTERS[:23]
        K = np.zeros((len(self.faces) - 1, len(centers)))
        for i, z in enumerate(centers):
            knots = [0, z, CENTERS[i + 1]] if i == 0 else CENTERS[i - 1 : i + 2]
            shape = [1, 1, 0] if i == 0 else [0, 1, 0]
            for k, (a, b) in enumerate(zip(knots[:-1], knots[1:])):
                lo = np.maximum(a, self.faces[:-1])
                hi = np.minimum(b, self.faces[1:])
                K[:, i] += np.maximum(hi - lo, 0) * (
                    shape[k] + (shape[k + 1] - shape[k]) * ((lo + hi) * 0.5 - a) / (b - a)
                )
        return (np.vstack([n, j]) @ K) / np.diff(FACES)[: len(centers)]


def kernel(U, eg, order):
    # Each row gives expected daughter counts per incident electron, by daughter total energy.
    tot = np.interp(U, RU_POINTS[:, 0], RU_POINTS[:, 1])
    el = 0.07 + 0.43 * np.exp(-((U / 100) ** 0.9) / 0.9)
    red = 0.74 * (1 - np.exp(-U / 40))
    x = U / 310
    tru = 1.22 * 1.813 * x / (0.813 + x**1.813)
    den = el + red + tru
    pe, pr, pt = [tot * s / den for s in [el, red, tru]]
    Ga, Wa = roots_legendre(order)
    q = (Ga + 1) / 2
    w = Wa / 2
    mat = np.zeros((len(U), len(eg)))

    def put(row, value, weight):
        ix = np.searchsorted(eg, value, side="right").clip(1, len(eg) - 1)
        a = ((value - eg[ix - 1]) / (eg[ix] - eg[ix - 1])).clip(0, 1)
        np.add.at(mat[row], ix, weight * a)
        np.add.at(mat[row], ix - 1, weight * (1 - a))

    for i, en in enumerate(U):
        put(i, np.array([en]), np.array([pe[i]]))
        put(i, en * q ** (1 / 1.4), pr[i] * w)
        mu = pt[i] / max(1 - pe[i] - pr[i], 1e-6)
        for k in range(1, 6):
            pct = np.exp(-mu) * mu ** (k - 1) / factorial(k - 1)
            if pct * pt[i] < 1e-10:
                continue
            E = 3 * gammaincinv(2 * k, gammainc(2 * k, en / 3) * q)
            if k == 1:
                put(i, E, w * pct * pt[i])
            else:
                put(
                    i,
                    (E[:, None] * betaincinv(2, 2 * k - 2, q)).ravel(),
                    (w[:, None] * w * pct * pt[i]).ravel(),
                )
    return mat


def deposit(grid, y, w):
    i = np.searchsorted(grid, y, side="right").clip(1, len(grid) - 1)
    f = ((y - grid[i - 1]) / (grid[i] - grid[i - 1])).clip(0, 1)
    return np.bincount(i, weights=w * f, minlength=len(grid)) + np.bincount(
        i - 1, weights=w * (1 - f), minlength=len(grid)
    )


@lru_cache(maxsize=4)
def _snapshot(params, tau, kind):
    light = Illumination(params)
    spec = (1500, 56, 32, 22) if kind == 1 else (1800, 100, 38, 24)
    return Flight(light, tau, spec).run()


def near_wall(light, z_m, tau_s):
    """Return (ne,Ge) from primary and Ru wall electrons over the sampled 23-cell window.

    The paper evaluates two light-off delays only. Between the diagnostic cell
    centers, interpolate their separately deposited density and number flux.
    """
    z = np.asarray(z_m, dtype=float)
    kind = int(np.rint(tau_s / 0.5e-9))
    blank = np.full((2, z.size), np.nan)
    if kind not in (1, 2) or abs(tau_s - kind * 0.5e-9) > 0.0002e-9:
        return blank
    sel = (z >= 0) & (z <= CENTERS[22])
    if not sel.any():
        return blank
    values = _snapshot(light.params, float(tau_s), kind)
    for out, row in zip(blank, values):
        out[sel] = np.interp(z[sel], CENTERS[:23], row)
    return blank


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:58 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:47 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
