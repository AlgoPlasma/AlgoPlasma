"""Finite-beam proton donor-coordinate characteristics for the afterglow D reference."""

import numpy as np
from scipy.integrate import cumulative_trapezoid, trapezoid
from scipy.special import erf, erfc, ndtr, roots_hermitenorm
from ..ab_light import E, EPS, ME, MP, TG, SOURCE_DEPTH, STRIP, BEAM_RADIUS
from ..ab_dark import MG, quad, legendre
from ..common import PERIOD_S
from .switch import negative_shape


class Donor:
    def __init__(self, heat, stop, afterglow_duration):
        self.heat = heat
        # All calls use the paper's full-period donor mesh. Advance only through
        # the first node at or beyond stop so edge() and map() can interpolate.
        grid = np.geomspace(1e-12, max(afterglow_duration * 1.001, 2e-12), 1200)
        end = grid.searchsorted(stop) + 1
        self.t = np.r_[0, grid[:end]]
        self.h = heat(self.t)
        t = self.t
        cs = np.sqrt(E * heat.clock.temperature(t) / heat.mass)
        self.speed = np.zeros_like(t)
        self.removed = np.zeros_like(t)
        for k in range(1, len(t)):
            dt = np.diff(t[: k + 1])
            delta = np.sqrt(np.maximum(0, self.h[k] - self.h[: k + 1]))
            kappa = 2 * dt / (np.sqrt(np.pi) * (delta[:-1] + delta[1:]))
            density = (1 - np.dot(kappa[:-1], self.speed[1:k])) / (1 + kappa[-1] * cs[k])
            self.speed[k] = density * cs[k]
            self.removed[k] = self.removed[k - 1] + dt[-1] * self.speed[k]
        self.rate = self.speed[1:] * np.diff(t) / np.diff(self.h)

    def edge(self, t):
        h = self.heat(t)
        k = np.clip(np.searchsorted(self.h, h) - 1, 0, len(self.rate) - 1)
        return self.removed[k] + self.rate[k] * (h - self.h[k]), self.rate[k] * self.heat.D(t)

    def map(self, t, z):
        k = np.searchsorted(self.t, t)
        history = np.r_[self.t[:k], t]
        dh = self.heat(t) - self.heat(history)
        s = np.sqrt(np.maximum(dh, 0))
        zz = z[:, None]
        u = np.divide(zz, 2 * s, out=np.full((len(z), len(s)), np.inf), where=s > 0)
        er = erfc(u)
        g = np.exp(-u * u)
        prim = (dh + 0.5 * zz**2) * er - zz * s * g / np.sqrt(np.pi)
        der = 2 * s * g / np.sqrt(np.pi) - zz * er
        rate = self.rate[:k]
        mapped = z - np.diff(prim) @ rate
        jacobian = 1 + np.diff(der) @ rate
        velocity = -self.heat.D(t) * np.diff(er) @ rate
        if np.any(z == 0):
            mapped[z == 0], velocity[z == 0] = self.edge(t)
        return mapped, jacobian, velocity


class EnergyGroup:
    def __init__(self, recoil, indices):
        self.v = recoil.v[indices]
        self.w = recoil.weight[indices]
        en = np.average(recoil.energy[indices], weights=self.w)
        relax = np.unique(np.r_[0, np.geomspace(1e-6, 1, 512), np.linspace(1, 160, 3501)])
        am = MP / (MP + MG)
        ratio = np.exp(-relax)
        energy = 1.5 * TG + (en - 1.5 * TG) * np.exp(-2 * am * relax)
        dt = 1 / recoil.mt(energy)

        def integral(f):
            return cumulative_trapezoid(f, relax, initial=0)

        time = integral(dt)
        prob = np.exp(-integral(recoil.cx(energy) * dt))
        conv = np.zeros_like(time)
        d = np.diff(time) * recoil.light.nu
        source = -np.diff(prob) * (-np.expm1(-d) / d)
        steps = np.exp(-d)
        for i in range(len(d)):
            conv[i + 1] = conv[i] * steps[i] + source[i]
        variance = (
            2 * E * en / (3 * MP) * np.exp(-2 * am * relax) * (-np.expm1(-2 * (1 - am) * relax))
        )
        D = ratio * integral(np.exp(relax) * variance * dt)
        self.time = time
        self.rows = np.array([integral(ratio * dt), ratio, prob, conv, integral(D * dt), D])

    def at(self, t):
        return np.stack([np.interp(t, self.time, row) for row in self.rows])


def bounds(x, v, dis, sigma, prev_d, prev_s, edges, ends, scaled_speed, wall_velocity):
    """Truncate the shared normal variate by all prior material-boundary crossings."""
    v = v[None, :]
    x = x[:, None]
    low = np.full((len(x), v.size), -np.inf)
    high = -low.copy()
    for ds, da, (left, right) in zip(sigma - prev_s, dis - prev_d, edges):
        if ds == 0:
            prev = x - v * da
            high[(prev < left) | (prev > right)] = -np.inf
            continue
        if np.isfinite(right):
            np.maximum(low, (x - right - v * da) / ds, out=low)
        np.minimum(high, (x - left - v * da) / ds, out=high)
    for left, wall, vel in zip((True, False), ends, wall_velocity):
        if np.isfinite(wall):
            sel = x.ravel() == wall
            if left:
                high[sel] = np.minimum(high[sel], -v * scaled_speed + vel)
            else:
                low[sel] = np.maximum(low[sel], -v * scaled_speed + vel)
    return low, high


def truncated(low, high, mean, sd):
    a = (low - mean) / sd
    b = (np.maximum(low, high) - mean) / sd
    p = np.where(a > 0, ndtr(-a) - ndtr(-b), ndtr(b) - ndtr(a))
    pa = np.exp(-0.5 * a * a) / np.sqrt(2 * np.pi)
    pb = np.exp(-0.5 * b * b) / np.sqrt(2 * np.pi)
    aphi = np.multiply(a, pa, out=np.zeros_like(a), where=np.isfinite(a))
    bphi = np.multiply(b, pb, out=np.zeros_like(b), where=np.isfinite(b))
    first = mean * p + sd * (pa - pb)
    second = (mean**2 + sd**2) * p + 2 * mean * sd * (pa - pb) + sd**2 * (aphi - bphi)
    return p, first, second


def axis(x, v, age, dis, sigma, mu, sd, edges, source, limits, kind, light):
    x = x[:, None]
    v = v[None, :]
    disp = v * (dis + age)
    lo = np.maximum(
        limits[0], (x - disp - np.minimum(source[1], edges[1] - np.maximum(0, v * age))) / sigma
    )
    hi = np.minimum(
        limits[1], (x - disp - np.maximum(source[0], edges[0] - np.minimum(0, v * age))) / sigma
    )

    def moments(mean, spread, norm):
        p, j, q = truncated(lo, hi, mean, spread)
        return np.array(
            [
                norm * p,
                norm * (v * mu * p + sd * j),
                norm * ((v * mu) ** 2 * p + 2 * v * mu * sd * j + sd**2 * q),
            ]
        )

    if kind == "z":
        result = 0
        for k, fac in ((light.kappa, 1.0), (-light.kappa, light.R)):
            result += moments(
                -k * sigma, 1.0, fac * np.exp(k * (x - disp) + 0.5 * (k * sigma) ** 2)
            )
        return result
    if kind == "y":
        return moments(0, 1, 1)
    b = BEAM_RADIUS**2 + 2 * sigma * sigma
    qbeam = BEAM_RADIUS * np.sqrt(np.pi) * erf(STRIP / (2 * BEAM_RADIUS)) / STRIP
    return moments(
        2 * sigma * (x - disp) / b,
        BEAM_RADIUS / np.sqrt(b),
        BEAM_RADIUS / np.sqrt(b) * np.exp(-((x - disp) ** 2) / b) / qbeam,
    )


class ReferenceProtons:
    def __init__(self, dark, heat, stop):
        self.light = dark.light
        self.heat = heat
        recoil = dark.recoil
        self.rate = recoil.mt
        self.groups = [
            EnergyGroup(recoil, ix) for ix in np.array_split(np.argsort(recoil.energy), 24)
        ]
        self.donor = Donor(heat, stop, PERIOD_S - self.light.width)

    def moments(self, z, t, slow_n, slow_j):
        """Return D reference density/flux, zonal temperatures and two CX daughter moments."""
        l = self.light
        H = self.heat(t)
        D = self.heat.D(t)
        hist = (1 - np.cos(np.pi * np.arange(32) / 32)) * t / 2
        hx = self.heat(hist)
        kx = BEAM_RADIUS / np.sqrt(BEAM_RADIUS**2 + 4 * H)
        dk = -2 * D * kx / (BEAM_RADIUS**2 + 4 * H)
        kxs = BEAM_RADIUS / np.sqrt(BEAM_RADIUS**2 + 4 * hx)
        a, w = legendre(4)
        x = w / 2
        xx = np.r_[-0.5, a / 2, 0.5] * STRIP
        yy = np.r_[-1, a, 1] * 0.01
        z0, kz, wz = self.donor.map(t, z)
        end, qwall = self.donor.edge(t)
        ends, _ = self.donor.edge(hist)
        ages = (1 + a) * l.width / 2
        edges = [(-0.01, 0.01), (-0.06, 0.06), (0.0, np.inf)]
        birth = [edges[0], (-0.055, 0.055), (0, SOURCE_DEPTH)]
        bh = [
            np.stack([-0.01 * kxs, 0.01 * kxs], axis=1),
            np.tile(edges[1], (len(hist), 1)),
            np.column_stack([ends, np.full(len(hist), np.inf)]),
        ]
        coords = (kx * xx, yy, z0)
        walls = ([-0.01 * kx, 0.01 * kx], edges[1], (end, np.inf))
        wall_v = ([-0.01 * dk, 0.01 * dk], (0, 0), (qwall, 0))
        result = np.zeros((10, len(z)))
        for group in self.groups:
            A, mu, prob, p2, hs, ds = group.at(t)
            past = group.at(hist)
            sigma = np.sqrt(2 * hs)
            vel = ds / sigma
            limits = [
                bounds(
                    pos,
                    v,
                    A,
                    sigma,
                    past[0],
                    np.sqrt(2 * past[4]),
                    history,
                    wall,
                    mu / vel,
                    np.asarray(wv) / vel,
                )
                for pos, v, history, wall, wv in zip(coords, group.v.T, bh, walls, wall_v)
            ]
            for age, weight in zip(ages, x):
                X, Y, Z = [
                    axis(pos, v, age, A, sigma, mu, vel, edge, source, limit, kind, l)
                    for pos, v, edge, source, limit, kind in zip(
                        coords, group.v.T, edges, birth, limits, "xyz"
                    )
                ]
                X0, Xj, X2 = X
                Y0, Yj, Y2 = Y
                Z0, Zj, Z2 = Z
                X2 = (X2 - 2 * dk * xx[:, None] * Xj + (dk * xx[:, None]) ** 2 * X0) / kx
                Z2 = (Z2 - 2 * wz[:, None] * Zj + wz[:, None] ** 2 * Z0) / kz[:, None]
                Xj = Xj - dk * xx[:, None] * X0
                Zj = Zj - wz[:, None] * Z0
                Z0 = Z0 * kz[:, None]
                wx = x @ X0[1:-1] * kx
                wy = x @ Y0[1:-1]
                weight0 = group.w * (l.ng * l.fw * l.width * weight)
                birth_w = wx * wy * weight0
                raw = Z0 @ birth_w
                flux = Zj @ birth_w
                result[0] += prob * raw
                result[1] += prob * flux
                result[2] += p2 * raw
                result[3] += p2 * flux
                result[4] += max(0, 1 - prob - p2) * raw
                result[5] += max(0, 1 - prob - p2) * flux
                result[6] += Z2 @ (prob * birth_w)
                result[7] += Z0 @ (prob * weight0 * ((x @ X2[1:-1]) * wy + wx * (x @ Y2[1:-1])))
                result[8] += Z0 @ (prob * weight0 * (x @ Xj[1:-1]) * wy)
                result[9] += Z0 @ (prob * weight0 * wx * (x @ Yj[1:-1]))
        result[0] += slow_n
        result[1] += slow_j
        result[6] += (
            np.divide(slow_j**2, slow_n, out=np.zeros_like(slow_j), where=slow_n > 0)
            + slow_n * E * TG / MP
        )
        result[7] += 2 * slow_n * E * TG / MP
        return result

    def sheath(self, z, t, r, background, ion_time):
        uz = r[1] / r[0]
        longitudinal = (r[6] / r[0] - uz**2) * MP / E
        transverse = (r[7] / r[0] - (r[8] / r[0]) ** 2 - (r[9] / r[0]) ** 2) * MP / (2 * E)
        temperature = (longitudinal + 2 * transverse) / 3
        if t <= ion_time:
            return temperature
        te = self.heat.clock.temperature(t)
        B = max(0, 0.5 * np.log(te * self.heat.mass / (2 * np.pi * ME * (te + TG))))
        d = z - 3 * np.sqrt(EPS * te / (E * np.maximum(background, 1.0)))
        cross = np.flatnonzero((d[:-1] < 0) & (d[1:] >= 0))
        if not len(cross) or B <= 0:
            return temperature
        k = cross[0]
        zb = np.interp(0, d[k : k + 2], z[k : k + 2])
        near = z < zb
        ld = np.sqrt(EPS * te / (E * np.interp(zb, z, background)))
        n, u, tz, tp = [np.interp(zb, z, arr) for arr in (r[0], uz, longitudinal, transverse)]
        if u >= 0:
            return temperature
        # Preserve the incoming flux while the lognormal entrance beam accelerates.
        q, w = roots_hermitenorm(64)
        w /= np.sqrt(2 * np.pi)
        var = np.log1p(max(0, tz) * E / (MP * u * u))
        speed = -u * np.exp(-var / 2 + np.sqrt(var) * q)
        axis = np.unique(np.r_[0, z[near], zb])
        shape = negative_shape(axis, B, ld)
        drop = B * te * (shape - shape[-1]) / (shape[0] - shape[-1])
        nodes = np.unique(np.r_[axis, np.linspace(0, zb, 97)])
        fall = np.interp(nodes, axis, drop)[::-1]
        v0 = np.sqrt(speed**2 + 2 * E * fall[:, None] / MP)
        avg = (v0[1:] + v0[:-1]) / 2
        rate = self.rate(MP / (2 * E) * avg**2 + tp)
        drag = rate * (np.diff(nodes)[::-1, None] / avg)
        work = 2 * np.diff(fall)
        beam = speed**2 * MP / E
        total = beam + 2 * tp
        thermal = [total]
        alpha = MP / (MG + MP)
        result = [beam]
        for gain, gamma in zip(work, drag):
            g = 2 * gamma
            beam = beam * np.exp(-g) + gain * np.divide(
                -np.expm1(-g), g, out=np.ones_like(g), where=g > 0
            )
            result.append(beam)
            heat_loss = alpha * g
            total = (
                3 * TG
                + (total - 3 * TG) * np.exp(-heat_loss)
                + gain
                * np.divide(
                    -np.expm1(-heat_loss),
                    heat_loss,
                    out=np.ones_like(heat_loss),
                    where=heat_loss > 0,
                )
            )
            thermal.append(total)
        velocity = np.sqrt(E / MP * np.array(result)[::-1][np.searchsorted(nodes, axis)])
        den = n * ((speed / velocity) @ w)
        crossing = trapezoid(den / (-n * u), axis)
        if crossing <= t:
            r[0, near] = np.interp(z[near], axis, den)
            r[1, near] = n * u
            normalized = speed / velocity
            weight = normalized @ w
            Tz = ((normalized * (velocity + n * u / den[:, None]) ** 2) @ w) / weight * MP / E
            loc = np.searchsorted(nodes, axis)
            excess = (np.array(thermal) - np.array(result))[::-1][loc]
            temperature[near] = np.interp(
                z[near], axis, (Tz + (normalized * excess) @ w / weight) / 3
            )
        return temperature


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:49 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:45 +0800
