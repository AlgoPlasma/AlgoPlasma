"""Evaluate the analytical baseline of the EUV first-pulse theory."""

import numpy as np
from .common import ModelResult, Z_REF_M, prepare
from .ab_light import E, EPS, ME, MP, SOURCE_DEPTH, TG, Illumination
from .ab_dark import Afterglow


def proton_temperature(light, z, t, n):
    """Central three-dimensional recoil energy moment with the slow impact birth population."""
    slow = light.source_factor(z) * light.sig2 * light.bp * light.impact(z, t)[1]
    raw = slow * TG
    momentum = np.zeros((len(z), 3))
    for name, cross in (("proton", light.sigp), ("double", 2 * light.sigpp)):
        v = light.inputs[name]
        vz = v[:, 2]
        q = light.source_factor(z) * cross / len(v)
        # Chunk heights to bound allocation for a long user-specified grid.
        for ix in np.array_split(np.arange(len(z)), max(1, (len(z) + 31) // 32)):
            age = np.minimum(t, np.where(vz > 0, z[ix, None], SOURCE_DEPTH - z[ix, None]) / abs(vz))
            momentum[ix] += np.einsum("ij,jk->ik", age, v) * q[ix, None]
            raw[ix] += np.einsum("ij,j->i", age, (v * v).sum(1)) * MP / (3 * E) * q[ix]
    with np.errstate(invalid="ignore", divide="ignore"):
        return raw / n - MP / (3 * E) * (momentum**2).sum(1) / n**2


def solve_ab(params, z_m, t_s):
    """Evaluate the first illuminated pulse and its open half-space afterglow.

    Parameters are ModelParams, an SI parameter mapping, or None. Heights and times
    are one-dimensional increasing SI axes. Result fields are indexed [time,height].
    A missing closure or undefined zero-density ratio is represented by NaN.
    """
    params, z, t = prepare(params, z_m, t_s)
    result = ModelResult.empty("AB", z, t)
    f = result.fields
    light = Illumination(params)
    # The reference potential is independent of the caller's observation grid.
    z_work = np.unique(np.r_[z, Z_REF_M])
    ix = np.searchsorted(z_work, z)
    iref = np.searchsorted(z_work, Z_REF_M)
    dark = None
    for i, time in enumerate(t):
        if time == 0:
            for k in ("ne", "ni", "nHp", "nH2", "nH3", "Ge", "GHp", "GH2", "GH3", "phi", "Ez"):
                f[k][i] = 0
            continue
        if time <= light.width + 8 * np.spacing(light.width):
            time = min(light.width, time)
            n, j = light.birth(z_work, time)
            ne, ge, potential, field = light.electrons(z_work, time, n.sum(0), j.sum(0))
            f["Te"][i] = light.vs
            f["phi"][i] = (potential - potential[iref])[ix]
            f["Ez"][i] = field[ix]
            tp = proton_temperature(light, z_work, time, n[0])
        else:
            if dark is None:
                dark = Afterglow(light, z_work)
            delay = time - light.width
            n, j, tp, ge, _ = dark.evaluate(delay)
            ne = n.sum(0)
            f["Te"][i] = dark.clock.temperature(delay)
        f["ni"][i] = n[:, ix].sum(0)
        for species, density, flux in zip(("Hp", "H2", "H3"), n[:, ix], j[:, ix]):
            f["n" + species][i] = density
            f["G" + species][i] = flux
            np.divide(flux, density, out=f["u" + species][i], where=density > 0)
        f["ne"][i] = ne[ix]
        f["Ge"][i] = ge[ix]
        np.divide(ge[ix], ne[ix], out=f["ue"][i], where=ne[ix] > 0)
        f["THp"][i] = tp[ix]
    result.diagnostics.update(
        free_flight_time_s=light.free_time,
        wall_photon_flux_m2_s=light.fw,
        conversion_frequency_s=light.nu,
        z_ref_m=Z_REF_M,
        undefined_closures={
            "TH2": "separate finite-slab study",
            "TH3": "separate finite-slab study",
            "afterglow_phi_Ez": "no resolved negative sheath in AB",
        },
    )
    return result


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:43 +0800


def bulk_pressure_diagnostic(params, z_m, t_s, *, minimum_scale_ratio):
    """Isothermal afterglow pressure estimate; separate from the paper's sheath field.

    Solve 0 = -enE - dp_e/dz with uniform electron temperature for each
    afterglow time. Both z/lambda_D and omega_pe*(t-t_L) must be large.
    The study specifies no quantitative cutoff: choose minimum_scale_ratio > 1
    explicitly and inspect the returned ratios. Both the sample and the common
    reference must pass these criteria to give a potential. An interval field
    is a signed potential difference divided by its width (SI), and requires
    two accepted endpoints. Near the metal, density can vanish and the
    isothermal force balance cannot determine the sheath barrier.
    """
    if (
        isinstance(minimum_scale_ratio, (bool, np.bool_))
        or not isinstance(minimum_scale_ratio, (int, float, np.integer, np.floating))
        or not np.isfinite(minimum_scale_ratio)
        or minimum_scale_ratio <= 1
    ):
        raise ValueError("minimum_scale_ratio must be a finite number greater than one")
    params, z, t = prepare(params, z_m, t_s)
    mesh = np.unique(np.r_[z, Z_REF_M])
    selected = np.searchsorted(mesh, z)
    reference = np.searchsorted(mesh, Z_REF_M)
    shape = (len(t), len(mesh))
    phi = np.full(shape, np.nan)
    z_over_debye = np.full(shape, np.nan)
    omega_tau = np.full(shape, np.nan)
    delay = t - params.pulse_width_s
    dark = np.flatnonzero(delay > 8 * np.spacing(params.pulse_width_s))
    if dark.size:
        result = solve_ab(params, mesh, t[dark])
        density = result.fields["ne"]
        temperature = result.fields["Te"]
        z_over_debye[dark] = mesh * np.sqrt(E * density / (EPS * temperature))
        omega_tau[dark] = delay[dark, None] * np.sqrt(density * E**2 / (EPS * ME))
        local = (
            (z_over_debye[dark] >= minimum_scale_ratio)
            & (omega_tau[dark] >= minimum_scale_ratio)
            & (density > 0)
        )
        accepted = local & local[:, reference, None]
        ratio = np.divide(
            density, density[:, reference, None], out=np.ones_like(density), where=accepted
        )
        phi[dark] = np.where(accepted, temperature * np.log(ratio), np.nan)
    potential = phi[:, selected]
    return dict(
        z_m=z,
        t_s=t,
        z_interval_m=0.5 * (z[1:] + z[:-1]),
        z_ref_m=Z_REF_M,
        minimum_scale_ratio=float(minimum_scale_ratio),
        z_over_debye=z_over_debye[:, selected],
        omega_tau=omega_tau[:, selected],
        phi_bulk_v=potential,
        Ez_interval_v_m=-np.diff(potential, axis=1) / np.diff(z),
    )


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:11 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
