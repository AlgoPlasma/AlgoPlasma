"""Forward ion trajectories and conservative projection. Inputs are SI throughout."""

import numpy as np
from scipy.special import erf, erfc, ndtri, roots_legendre

import inputs as inp


def quadrature(order, lo=0.0, hi=1.0):
    nodes, weights = roots_legendre(order)
    return (lo + hi) / 2 + (hi - lo) * nodes / 2, weights * (hi - lo) / 2


class Field:
    """Tabulate the ion-driving branch. For controls, resolve the short startup interval."""

    def __init__(self, times, speeds, fine, split_start):
        self.dt = (0.125 if fine else 0.25) * 1e-9
        self.dz = (4 if fine else 8) * 1e-6
        ticks = np.arange(round(inp.T / self.dt) + 1) * self.dt
        if split_start:
            ticks = np.unique(np.r_[ticks, np.linspace(0, inp.TFF, 33)])
        self.times = ticks
        self.z = np.arange(0, inp.S + self.dz / 2, self.dz)
        nb = np.interp(ticks, times, inp.background_at_times(times, speeds))
        self.fields = np.zeros((len(ticks), len(self.z)))
        for i, t in enumerate(ticks[1:], 1):
            barrier = min(
                np.log(inp.NW / nb[i]),
                inp.E * inp.EMISSION * inp.VT * np.sqrt(np.pi / 8) * t * t / (inp.EPS * inp.VS),
            )
            density = inp.NW * np.exp(-barrier)
            h = np.linspace(0, barrier**0.25, 801)
            y = h**4
            g = np.empty_like(h)
            small = h < 0.045
            g[small] = np.sqrt(
                4 / (3 * np.sqrt(np.pi))
                + 0.5 * h[small] ** 2
                + 8 * h[small] ** 4 / (15 * np.sqrt(np.pi))
            )
            yy = y[~small]
            g[~small] = (
                np.sqrt(np.expm1(yy) - yy + np.exp(yy) * erf(np.sqrt(yy)) - 2 * np.sqrt(yy / np.pi))
                / h[~small] ** 3
            )
            # Integral of the quadratic interpolant on each half of a uniform Simpson panel.
            integrand = 4 * np.sqrt(inp.EPS * inp.VS / (2 * inp.E * density)) / g
            left, middle, right = integrand[:-2:2], integrand[1::2], integrand[2::2]
            increments = np.empty(h.size - 1)
            increments[::2] = (5 * left + 8 * middle - right) * h[1] / 12
            increments[1::2] = (-left + 8 * middle + 5 * right) * h[1] / 12
            d = np.r_[0.0, np.cumsum(increments)]
            u = np.interp(np.maximum(d[-1] - self.z, 0.0), d, h)
            self.fields[i] = (
                np.sqrt(2 * inp.E * density * inp.VS / inp.EPS) * np.interp(u, h, g) * u**3
            )

    def at(self, z, time, mode):
        if mode == "ballistic" and time <= inp.TFF:
            eta = np.maximum(z, 0.0) / (np.sqrt(2) * inp.VT * time)
            return (inp.E * inp.EMISSION * time / inp.EPS) * (
                np.exp(-(eta**2)) - np.sqrt(np.pi) * eta * erfc(eta)
            )
        lo = min(max(np.searchsorted(self.times, time) - 1, 0), len(self.times) - 2)
        weight = (time - self.times[lo]) / (self.times[lo + 1] - self.times[lo])
        coord = np.clip(z / self.dz, 0.0, len(self.z) - 1.0)
        j = np.minimum(coord.astype(int), len(self.z) - 2)
        frac = coord - j
        a = self.fields[lo, j] * (1 - frac) + self.fields[lo, j + 1] * frac
        b = self.fields[lo + 1, j] * (1 - frac) + self.fields[lo + 1, j + 1] * frac
        return a + weight * (b - a)


def march(field, x, v, low, t0, t1, mass, step, mode):
    if mode == "off":
        x = x + (t1 - t0) * v
        return x, v, np.minimum(x, low)
    breaks = [t0, t1]
    resolved = mode in ("matched", "ballistic")
    if resolved and t0 < inp.TFF < t1:
        breaks.insert(1, inp.TFF)
    for a, b in zip(breaks[:-1], breaks[1:]):
        limit = min(step, inp.TFF / 24) if resolved and b <= inp.TFF else step
        nsteps = max(1, int(np.ceil((b - a) / limit)))
        dt = (b - a) / nsteps
        for j in range(nsteps):
            time = (t0 + t1) / 2 if mode == "frozen" else a + (j + 0.5) * dt
            accel = field.at(x + 0.5 * dt * v, time, mode) * inp.E / (mass * inp.MP)
            vn = v + accel * dt
            xn = x + 0.5 * dt * (v + vn)
            turn = (v < 0) & (vn > 0) & (accel > 0)
            near = np.minimum(x, xn)
            near[turn] = x[turn] - v[turn] ** 2 / (2 * accel[turn])
            low = np.minimum(near, low)
            x, v = xn, vn
    return x, v, low


def deposit(subfaces, x, v, low, birth, accumulator):
    """Deposit the surviving fraction of each linear source slab onto subcells."""
    left, right = low[:-1], low[1:]
    valid = (left >= 0) | (right >= 0)
    a = np.zeros_like(left)
    b = np.ones_like(right)
    left_cut = valid & (left < 0)
    right_cut = valid & (right < 0)
    a[left_cut] = -left[left_cut] / (right[left_cut] - left[left_cut])
    b[right_cut] = left[right_cut] / (left[right_cut] - right[right_cut])
    dx = np.diff(x)
    dv = np.diff(v)
    left, right = x[:-1] + dx * a, x[:-1] + dx * b
    vl, vr = v[:-1] + dv * a, v[:-1] + dv * b
    rev = right < left
    lo = np.minimum(left, right)
    hi = np.maximum(left, right)
    vl, vr = np.where(rev, vr, vl), np.where(rev, vl, vr)
    end = len(subfaces) - 1
    valid &= (lo < subfaces[-1]) & (hi >= subfaces[0]) & (b > a)
    lo, hi, vl, vr, weight = (arr[valid] for arr in (lo, hi, vl, vr, birth * (b - a)))
    first = np.maximum(np.searchsorted(subfaces, lo, "right") - 1, 0)
    last = np.minimum(np.searchsorted(subfaces, hi, "right") - 1, end - 1)
    same = (first == last) & (hi <= subfaces[-1]) & (lo >= subfaces[0])
    accumulator[0] += np.bincount(first[same], weights=weight[same], minlength=end)
    accumulator[1] += np.bincount(
        first[same], weights=weight[same] * (vl[same] + vr[same]) / 2, minlength=end
    )
    multi = (~same) & (hi > lo)
    first, last, lo, hi, vl, vr, weight = (
        arr[multi] for arr in (first, last, lo, hi, vl, vr, weight)
    )
    for shift in range(np.max(last - first + 1, initial=0)):
        take = first + shift <= last
        idx = first[take] + shift
        za = np.maximum(lo[take], subfaces[idx])
        zb = np.minimum(hi[take], subfaces[idx + 1])
        span = hi[take] - lo[take]
        part = weight[take] * (zb - za) / span
        velocity = vl[take] + (vr[take] - vl[take]) * ((za + zb) / 2 - lo[take]) / span
        accumulator[0] += np.bincount(idx, weights=part, minlength=end)
        accumulator[1] += np.bincount(idx, weights=part * velocity, minlength=end)


def channel_quadrature(speeds, fine):
    slow = ndtri((np.arange(4096) + 0.5) / 4096) * np.sqrt(inp.KB * inp.TG / (2 * inp.MP))
    arrs = [*speeds, slow, [0.0]]
    counts = (27, 27, 10, 10, 1) if fine else (19, 19, 7, 7, 1)
    crosses = (inp.SIGP, 2 * inp.SIGPP, inp.SIG2, inp.SIG2 * inp.B2, inp.SIG2 * inp.BP)
    for ch, (arr, n, cross) in enumerate(zip(arrs, counts, crosses)):
        for part in np.array_split(np.sort(arr), n):
            yield ch, part.mean(), cross * len(part) / len(arr)


def compute(field, geometry, speeds, mode, fine):
    centers, faces = geometry
    minstep = 7e-6 if fine else 12e-6
    step = (1.0 if fine else 1.8) * 1e-9
    edges = [0.0, 0.0005, 0.0025, 0.006, 0.015, inp.L, inp.S]
    spans = [
        np.linspace(a, b, int(np.ceil((b - a) / (minstep * factor))) + 1)[:-1]
        for a, b, factor in zip(edges[:-1], edges[1:], [1, 1.5, 2.5, 6, 10, 15])
    ]
    grid = np.unique(np.concatenate([*spans, faces, [inp.S]]))
    mids = (grid[1:] + grid[:-1]) / 2
    source = np.diff(grid) * inp.source(mids)
    nsub = 16 if fine else 8
    subfaces = np.unique(
        np.r_[
            np.concatenate([np.linspace(a, b, nsub + 1) for a, b in zip(faces[:-1], faces[1:])]),
            centers,
        ]
    )
    result = np.zeros((3, 2, len(subfaces) - 1))
    age_count = 22 if fine else 15
    ages, aw = quadrature(age_count, 0.0, inp.T)
    if mode in ("matched", "ballistic"):
        ages1, aw1 = quadrature(age_count, 0.0, inp.T - inp.TFF)
        ages2, aw2 = quadrature(age_count, inp.T - inp.TFF, inp.T)
        ages, aw = np.r_[ages1, ages2], np.r_[aw1, aw2]
    rc, rw = quadrature(3 if fine else 2)
    muc, mw = quadrature(3 if fine else 2, -1.0, 1.0)
    mw = mw / 2
    state_p = np.array(
        [
            0.0341,
            0.0919,
            0.1601,
            0.2197,
            0.2303,
            0.1387,
            0.0796,
            0.0299,
            0.0109,
            0.0037,
            0.001,
            0.0001,
        ]
    )
    state_e = 0.372 * np.arange(len(state_p))
    mean_state_energy = np.cumsum(state_p * state_e) / np.cumsum(state_p)
    channels = list(channel_quadrature(speeds, fine))
    for age, weight_age in zip(ages, aw):
        born = inp.T - age
        first = inp.first_collision(mids, born)
        survive = np.exp(-inp.NU * age)
        for ch, v0, rate in channels:
            molecular = ch in (2, 3)
            birth = source * weight_age * rate * (first if ch >= 3 else 1.0)
            velocity = np.full_like(grid, v0)
            x, v, m = march(
                field, grid, velocity, grid, born, inp.T, 2 if molecular else 1, step, mode
            )
            deposit(
                subfaces, x, v, m, birth * (survive if molecular else 1.0), result[int(molecular)]
            )
            if not molecular:
                continue
            for alpha, wreact in zip(rc, rw):
                react = born - np.log1p(-alpha * (1 - survive)) / inp.NU
                xr, vr, mr = march(field, grid, velocity, grid, born, react, 2, step, mode)
                energy = 1.73 + 0.5 * inp.MP * vr**2 / inp.E + 0.03878
                state = np.searchsorted(state_e, energy, side="right") - 1
                average_energy = mean_state_energy[state]
                recoil = np.sqrt(inp.E * (energy - average_energy) / (6 * inp.MP))
                for mu, wmu in zip(muc, mw):
                    x, v, m = march(
                        field, xr, 0.5 * vr + mu * recoil, mr, react, inp.T, 3, step, mode
                    )
                    deposit(subfaces, x, v, m, birth * (1 - survive) * wreact * wmu, result[2])
    mid = 0.5 * (subfaces[:-1] + subfaces[1:])
    upper = np.clip(np.searchsorted(centers, mid), 1, len(centers) - 1)
    frac = np.clip((mid - centers[upper - 1]) / (centers[upper] - centers[upper - 1]), 0, 1)
    proj = np.zeros((len(mid), len(centers)))
    proj[np.arange(len(mid)), upper] = frac
    proj[np.arange(len(mid)), upper - 1] = 1 - frac
    return result @ proj / np.diff(faces)


# Manuscript source: supplement/forward/transport.py
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
