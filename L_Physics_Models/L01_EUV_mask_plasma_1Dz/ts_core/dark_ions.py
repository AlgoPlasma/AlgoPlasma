"""Open-ended ion trajectory ensemble, chemical scattering pools and wall matching."""

import numpy as np
from scipy.constants import (
    elementary_charge as E,
    epsilon_0 as EPS,
    electron_mass as ME,
    proton_mass as MP,
)
from scipy.integrate import cumulative_trapezoid
from scipy.special import ndtri, roots_legendre

from ..ab_dark import Clock, Recoil, aperture, M2, M3
from ..ab_light import TG
from .rays import CENTERS, FACES, DZ, light_ions
from .spectral_field import Z
from .switch import negative_shape


SUBFACES = np.unique(np.concatenate([np.linspace(a, b, 9) for a, b in zip(FACES[:-1], FACES[1:])]))
SUB = 0.5 * (SUBFACES[1:] + SUBFACES[:-1])
WIDTH = np.diff(SUBFACES)
MASS = np.array([MP, M2, M3])
NEAR = np.searchsorted(FACES, SUB) - 1


def transitions(c0, c1, e):
    surv = c1[0] / c0[0]
    child = np.clip((c1[1] - c0[1] * e) / c0[0], 0, 1 - surv)
    return np.array([[surv, 0, 0], [child, e, 0], [1 - surv - child, 1 - e, 1]])


def overlap(x, v, lo, hi, mass):
    """Exact zeroth and first moment of each surviving material interval, per subcell."""
    xl = x[:, :-1]
    dx = np.diff(x, axis=1)
    vl = v[:, :-1]
    dv = np.diff(v, axis=1)
    left = (xl + dx * lo).ravel()
    right = (xl + dx * hi).ravel()
    va = (vl + dv * lo).ravel()
    vb = (vl + dv * hi).ravel()
    w = (mass * np.maximum(0, hi - lo)).ravel()
    flip = right < left
    L = np.minimum(left, right)
    R = np.maximum(left, right)
    u = np.where(flip, vb, va)
    v1 = np.where(flip, va, vb)
    ok = (w > 0) & (L < SUBFACES[-1]) & (R > 0) & (R > L)
    L, R, u, v1, w = (a[ok] for a in (L, R, u, v1, w))
    if not len(L):
        return np.zeros((2, len(SUB)))
    den = w / (R - L)
    slope = (v1 - u) / (R - L)
    a = np.maximum(0, L)
    b = np.minimum(R, SUBFACES[-1])
    ia = np.searchsorted(SUBFACES, a, side="right").clip(1, len(SUB)) - 1
    ib = np.searchsorted(SUBFACES, b, side="left").clip(1, len(SUB)) - 1
    size = len(SUB)

    def localized(tleft, tright, idx):
        mass = den * np.maximum(tright - tleft, 0.0)
        flux = mass * (u + slope * (0.5 * (tleft + tright) - L))
        return np.stack([np.bincount(idx, weights=val, minlength=size) for val in (mass, flux)])

    result = localized(a, np.minimum(b, SUBFACES[ia + 1]), ia)
    result += localized(np.where(ia == ib, b, SUBFACES[ib]), b, ib)
    # Complete interior cells integrate a linear velocity exactly at each midpoint.
    long = ib > ia + 1

    def bulk(values):
        return np.cumsum(
            np.bincount(ia[long] + 1, weights=values[long], minlength=size)
            - np.bincount(ib[long], weights=values[long], minlength=size)
        )

    result[0] += WIDTH * bulk(den)
    result[1] += WIDTH * (bulk(den * (u - L * slope)) + SUB * bulk(den * slope))
    return result / WIDTH


def field_reference(light, switch, times, D, axis):
    clock = Clock(light)
    mbar = E / (clock.rate * clock.mobility)
    phi = []
    edges = []
    for i, tau in enumerate(times):
        T = clock.temperature(tau)
        ions = D["n"][i].sum(0)
        ld = np.sqrt(EPS * T / (E * np.maximum(ions, 1)))
        off = CENTERS - 3 * ld
        crossings = np.flatnonzero((off[:-1] < 0) & (off[1:] >= 0))
        zmatch = 0.0
        if len(crossings):
            j = crossings[0]
            zmatch = np.interp(0, off[j : j + 2], CENTERS[j : j + 2])
        # The response node itself seeds the Bohm reference field for feedback.
        if tau < switch.ion_time:
            field = switch.voltage(axis, tau)
        else:
            b = max(0, np.log(np.sqrt(T * mbar / (2 * np.pi * ME * (T + TG)))))
            j = crossings[0] if len(crossings) else np.argmin(abs(off))
            psi = negative_shape(axis, b, ld[j])
            if b > 0:
                dilution = 1 - np.exp(
                    -(tau - switch.ion_time) * np.sqrt(E * T / (2 * np.pi * ME)) / 0.004
                )
                well = np.clip(
                    np.log(
                        np.interp(0.010, CENTERS, ions)
                        / np.maximum(1, np.interp(axis, CENTERS, ions))
                    ),
                    0,
                    b,
                )
                psi += (1 - psi / b) * dilution * well
            field = -T * psi
        phi.append(field - field[-1])
        edges.append(zmatch)
    return np.asarray(phi), np.asarray(edges)


def histories(tau, light):
    from .reference_recoil import EnergyGroup

    rec = Recoil(light)
    mixture = np.zeros((len(tau), 2))
    for idx in np.array_split(np.argsort(rec.energy), 24):
        group = EnergyGroup(rec, idx)
        weight = rec.weight[idx].sum() / rec.weight.sum()
        for j in range(2):
            mixture[:, j] += weight * np.interp(tau, group.time, group.rows[2 + j])
    return mixture


def sample_rays(
    times, voltage, moments, mark, res=64, field_times=None, control=None, base_field=None
):
    q, w = roots_legendre(res)
    eta = ndtri((q + 1) / 2)[:, None, None]
    w = 0.5 * w
    partition = np.concatenate([np.linspace(a, b, 7)[:-1] for a, b in zip(FACES[:-1], FACES[1:])])
    faces = np.unique(np.r_[SUBFACES, partition, np.linspace(0.020, 0.040, 34 * 6 + 1)])
    cells = SUB if control is None else CENTERS
    cell_faces = SUBFACES if control is None else FACES
    idx = (np.searchsorted(cell_faces, 0.5 * (faces[1:] + faces[:-1])) - 1).clip(0, len(cells) - 1)
    masses = moments[:, 0]
    flow = np.divide(moments[:, 1], masses, out=np.zeros_like(masses), where=masses > 0)
    spread = np.sqrt(
        np.maximum(
            0,
            np.divide(moments[:, 2], masses, out=np.zeros_like(masses), where=masses > 0) - flow**2,
        )
    )
    if control is not None:
        masses, flux = control
        flow = np.divide(flux, masses, out=np.zeros_like(flux), where=masses > 0)
    mean, std = [np.stack([np.interp(faces, cells, row) for row in ar]) for ar in (flow, spread)]
    v = mean[None, :, :] + eta * std[None, :, :]
    x = np.broadcast_to(faces, v.shape).copy()
    weight = w[:, None, None] * masses[None, :, idx] * np.diff(faces)
    flags = np.interp(0.5 * (faces[:-1] + faces[1:]), SUB, mark, right=0.0)
    low = np.zeros_like(weight)
    high = np.ones_like(weight)
    field_times = times if field_times is None else field_times
    stop = times[-1]
    sub = np.unique(
        np.r_[
            0,
            np.arange(0, min(220e-9, stop), 0.42e-9),
            np.geomspace(220e-9, max(220e-9, stop), 260),
            times,
        ]
    )
    sub = sub[sub <= stop]
    report = np.searchsorted(sub, times)
    allmom = np.zeros((len(times), 3, 2, len(SUB)))
    inner = allmom.copy()
    hits = np.zeros((len(times), 3))
    last = 0
    it = 1
    old_total = weight.sum(axis=(0, 2))
    # Electric field is defined on faces between voltage nodes and zero beyond L.
    axis = 0.5 * (Z[1:] + Z[:-1])
    fields = -np.diff(voltage, axis=1) / np.diff(Z)
    if base_field is not None:
        axis, basis, potential = base_field
        base_phi = np.stack([np.interp(field_times, times, row) for row in potential.T], axis=1)
        correction = -np.diff(voltage - base_phi, axis=1) / np.diff(Z)
        bins = (np.searchsorted(Z, axis, side="right") - 1).clip(0, len(Z) - 2)
        fields = np.stack([np.interp(field_times, times, row) for row in basis.T], axis=1)
        fields += correction[:, bins] * (axis <= Z[-1])
    for step, now in enumerate(sub[1:], 1):
        mid = 0.5 * (last + now)
        dt = now - last
        right = min(np.searchsorted(field_times, mid), len(field_times) - 1)
        f = (mid - field_times[right - 1]) / (field_times[right] - field_times[right - 1])
        field = fields[right - 1] + f * (fields[right] - fields[right - 1])
        d = -np.expm1(-dt)  # published near-zero drag of 1/s on coherent orbits
        acc = (
            E
            / MASS[None, :, None]
            * np.interp((x + 0.5 * v * dt).ravel(), axis, field, right=0).reshape(x.shape)
        )
        x += d * v + ((0.5 * dt**2 * (1 - dt / 3)) if dt < 1e-5 else dt - d) * acc
        v = v * np.exp(-dt) + d * acc
        a = x[:, :, :-1]
        b = x[:, :, 1:]
        one = a < 0
        two = b < 0
        s = np.divide(-a, b - a, out=np.zeros_like(a), where=one != two)
        high = np.where(one & two, 0, np.where(two, np.minimum(high, s), high))
        low = np.where(one & ~two, np.maximum(low, s), low)
        if it < len(times) and step == report[it]:
            total = (np.maximum(high - low, 0) * weight).sum(axis=(0, 2))
            hits[it] = np.maximum(0, (old_total - total) / (times[it] - times[it - 1]))
            old_total = total
            for j in range(3):
                args = (x[:, j], v[:, j], low[:, j], high[:, j])
                allmom[it, j] = overlap(*args, weight[:, j])
                inner[it, j] = overlap(*args, weight[:, j] * flags)
            it += 1
        last = now
    if control is None:
        allmom[0] = moments[:, :2]
        inner[0] = moments[:, :2] * mark
    return allmom, inner, hits


class IonResponse:
    def __init__(self, light, switch, times, field_table, D, initial, zero):
        self.times = times
        self.light = light
        self.switch = switch
        self.D = D
        self.initial = initial
        axis = np.unique(
            np.r_[np.arange(0.0, 0.004, 8e-6), np.arange(0.004, 0.020, 45e-6), 0.020, 0.040, 0.1]
        )
        base_voltage, self.edges = field_reference(light, switch, times, D, axis)
        full_E = -np.gradient(base_voltage, axis, axis=1)
        for i in np.flatnonzero(times < switch.reversal):
            full_E[i] = light.force(axis, light.width)[1] * (1 - times[i] / switch.reversal)
        integral = -cumulative_trapezoid(full_E, x=axis, axis=1, initial=0.0)
        self.phi = np.stack(
            [np.interp(Z, axis, row) - np.interp(0.020, axis, row) for row in integral]
        )
        self.base_field = (axis, full_E, self.phi)
        # Mark the fraction of the light pulse during which the birth location is in the sheath.
        counts = (field_table.table > 0).sum(axis=1)
        borders = field_table.z[np.maximum(0, counts - 1).clip(0, len(field_table.z) - 1)]
        self.mark = np.mean(SUB[:, None] < borders[None, :], axis=1)
        self.theta = Clock(light).temperature(times)
        clock = Clock(light)
        self.trans = np.array([aperture(clock.values(t)[0]) for t in times])
        self.chem = histories(times, light)
        react = np.array(
            [transitions([1, 0], c, np.exp(-light.nu * s)) for c, s in zip(self.chem, times)]
        )
        rate = (
            np.array([3430642.07730756, 760110.52004288, 1037106.87549335])
            * light.params.pressure_pa
            / 5.0
        )
        # use computed survival over each interval separately for very long high-pressure runs.
        self.prob = np.exp(-times[:, None] * rate) * np.diagonal(react, axis1=1, axis2=2)
        coarse = zero.reshape(3, 3, 64, 8).mean(-1)
        control = (D["n"][0], D["j"][0])
        refmom, _, _ = sample_rays(
            times, self.phi, coarse, self.mark, control=control, base_field=self.base_field
        )
        refmom = np.einsum("tij,tjks,t->tiks", react, refmom, self.trans)
        dens = D["n"] - D["n_post"]
        flux = D["j"] - D["j_post"]
        if np.min(dens) < -1e-6 * np.max(dens):
            raise ArithmeticError("D residual-ion inventory exceeds its total.")
        self.dens = np.maximum(dens, 0.0)
        self.flux = flux
        rd = refmom[:, :, 0].reshape(len(times), 3, 64, 8) @ np.ones(8) / 8
        rj = refmom[:, :, 1].reshape(len(times), 3, 64, 8) @ np.ones(8) / 8
        self.scale = np.divide(self.dens, rd, out=np.ones_like(rd), where=rd > 0)
        self.du = np.divide(
            flux, self.dens, out=np.zeros_like(flux), where=self.dens > 0
        ) - np.divide(rj, rd, out=np.zeros_like(rj), where=rd > 0)
        mass = D["n"][:, :, NEAR] * WIDTH
        N = np.cumsum(mass, axis=-1) - 0.5 * mass
        rate = np.divide(D["wall"][:, :, None], N, out=np.zeros_like(N), where=N > 0)
        rate[times <= switch.reversal] = 0
        self.turn = -np.expm1(-cumulative_trapezoid(rate, x=times, initial=0, axis=0))
        self.turn[:, 0] = 0.0

    def __call__(self, phi, field_times=None):
        T = self.times
        D = self.D
        total, inner, hit = sample_rays(
            T, phi, self.initial, self.mark, field_times=field_times, base_field=self.base_field
        )
        if field_times is not None:
            phi = np.stack([np.interp(T, field_times, row) for row in phi.T], axis=1)
        outer = total - inner
        K = (inner[:, :, 0] + self.scale[:, :, NEAR] * outer[:, :, 0]) * self.trans[:, None, None]
        J = (
            inner[:, :, 1]
            + self.scale[:, :, NEAR] * (outer[:, :, 1] + self.du[:, :, NEAR] * outer[:, :, 0])
        ) * self.trans[:, None, None]
        DM = self.dens @ DZ
        mass = K @ WIDTH
        store = np.zeros_like(mass)
        for i, dt in enumerate(np.diff(T), 1):
            h = self.chem[i - 1]
            g = self.chem[i]
            mid = 0.5 * (g + h)
            ehalf = np.exp(-self.light.nu * dt / 2)
            A = transitions(h, mid, ehalf)
            B = transitions(mid, g, ehalf)
            dmid = 0.5 * (DM[i - 1] + DM[i])
            h1 = np.divide(dmid, A @ DM[i - 1], out=np.zeros(3), where=(A @ DM[i - 1]) > 0)
            h2 = np.divide(DM[i], B @ dmid, out=np.zeros(3), where=(B @ dmid) > 0)
            decay = np.divide(
                self.prob[i], self.prob[i - 1], out=np.zeros(3), where=self.prob[i - 1] > 1e-290
            )
            source = (B @ A - np.diag(decay)) @ (self.prob[i - 1] * 0.5 * (mass[i - 1] + mass[i]))
            store[i] = h2 * (B @ (h1 * (A @ store[i - 1]))) + np.sqrt(h2) * source
        k = np.divide(store, DM, out=np.zeros_like(store), where=DM > 0)
        n = (
            self.prob[:, :, None] * K
            + k[:, :, None] * self.dens[:, :, NEAR]
            + D["n_post"][:, :, NEAR]
        )
        j = (
            self.prob[:, :, None] * J
            + k[:, :, None] * self.flux[:, :, NEAR]
            + D["j_post"][:, :, NEAR]
        )
        drop = np.array(
            [
                np.where(
                    SUB < edge, np.maximum(0, np.interp(edge, Z, row) - np.interp(SUB, Z, row)), 0
                )
                for edge, row in zip(self.edges, phi)
            ]
        )
        W = self.turn * (2 * drop / (self.theta[:, None] + TG + 2 * drop))[:, None, :]
        norm = (n @ WIDTH - (W * D["n"][:, :, NEAR]) @ WIDTH) / (((1 - W) * n) @ WIDTH)
        if np.any(norm[1:] <= 0) or not np.all(np.isfinite(norm[1:])):
            raise ArithmeticError("Negative or undefined TS ion-inventory matching factor.")
        nb = W * D["n"][:, :, NEAR] + (1 - W) * norm[:, :, None] * n
        jb = W * D["j"][:, :, NEAR] + (1 - W) * norm[:, :, None] * j
        nb[0] = self.initial[:, 0]
        jb[0] = self.initial[:, 1]
        wall = (1 - W[:, :, 0]) * norm * (
            hit * self.prob * self.trans[:, None] + k * D["wall"]
        ) + W[:, :, 0] * D["wall"]
        wall[0] = D["wall"][0]
        A = np.zeros((len(SUB), len(CENTERS)))
        hi = np.searchsorted(CENTERS, SUB).clip(1, len(CENTERS) - 1)
        lo = hi - 1
        rat = ((SUB - CENTERS[lo]) / (CENTERS[hi] - CENTERS[lo])).clip(0, 1)
        A[np.arange(len(SUB)), hi] = rat * WIDTH
        A[np.arange(len(SUB)), lo] = (1 - rat) * WIDTH
        return dict(
            n_cell=nb.reshape(len(T), 3, 64, 8).mean(-1),
            j_cell=jb.reshape(len(T), 3, 64, 8).mean(-1),
            n_cic=nb @ A / DZ,
            j_cic=jb @ A / DZ,
            wall=wall,
        )


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 00:47 UTC
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (赵隐剑), Codex-assisted, 2026-12-03 16:18 +0800
