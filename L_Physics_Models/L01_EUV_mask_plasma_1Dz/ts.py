"""TS from the first light-on interval through the coupled negative-sheath afterglow."""

import numpy as np

from .ab import proton_temperature
from .ab_light import Illumination
from .common import ModelResult, Z_REF_M, prepare
from .ts_core.afterglow import afterglow
from .ts_core.energy import illuminated_electrons
from .ts_core.light_density import light_density
from .ts_core.rays import Acceleration, CENTERS, FACES, light_ions, light_wall_flux
from .ts_core.reference_ions import reference_ions
from .ts_core.spectral_field import Z
from .ts_core.switch import Switch


def sample_cells(z, y):
    # A CIC field is a cell-center diagnostic. Its values at the physical faces are
    # not independent wall densities or impact fluxes.
    z = np.where(abs(z - CENTERS[0]) < 1e-14, CENTERS[0], z)
    z = np.where(abs(z - CENTERS[-1]) < 1e-14, CENTERS[-1], z)
    return np.interp(z, CENTERS, y, left=np.nan, right=np.nan)


def ion_outputs(fields, row, z, n, j):
    for s, density, flux in zip(("Hp", "H2", "H3"), n, j):
        den = sample_cells(z, density)
        gam = sample_cells(z, flux)
        fields["n" + s][row] = den
        fields["G" + s][row] = gam
        np.divide(gam, den, out=fields["u" + s][row], where=den > 0)
    fields["ni"][row] = sum(fields[k][row] for k in ("nHp", "nH2", "nH3"))


def solve_ts(params, z_m, t_s):
    """Compute trajectory-corrected moments on requested time and height axes.

    Fields use the same SI units, positive-z convention and relative potential as
    solve_ab(). The feedback trajectory is integrated from switch-off even for a
    request containing only one late observation. Illuminated-only queries tabulate
    the driving field through their last sample. Delays within 1 fs of ion response
    map to its frozen-ion endpoint on the diagnostic clock. Diagnostic data are never inputs.
    The waveform and discrete Poisson / surface-charge residuals are returned under
    diagnostics. A failure to obtain a physical root or to converge raises ArithmeticError.
    """
    p, z, t = prepare(params, z_m, t_s)
    result = ModelResult.empty("TS", z, t)
    f = result.fields
    light = Illumination(p)
    lit = t <= np.nextafter(p.pulse_width_s, np.inf)
    dark = np.where(~lit)[0]
    tmax = light.width if len(dark) else min(t.max(), light.width)
    field = Acceleration(light, tmax) if tmax > 0 else None
    result.diagnostics.update(
        feedback_status="outside_feedback_interval",
        z_ref_m=Z_REF_M,
        cell_centers_m=CENTERS.tolist(),
        undefined_closures=dict(
            TH2="No molecular scalar temperature in TS.",
            TH3="No molecular scalar temperature in TS.",
        ),
        wall_flux_convention="Positive one-way wall flux is toward the mask; Ge and ion G fields are net +z.",
    )
    positive = np.flatnonzero(lit & (t > 0))
    if len(positive):
        T, _ = illuminated_electrons(light, z, np.minimum(t[positive], light.width), False)
        f["Te"][positive] = T
    if len(positive):
        from .ts_core.light_current import illumination_flux
    for i in np.where(lit)[0]:
        time = min(t[i], light.width)
        if time == 0:
            for k in ("ni", "ne", "nHp", "nH2", "nH3", "Ge", "GHp", "GH2", "GH3", "phi", "Ez"):
                f[k][i] = 0.0
            continue
        n = light_ions(light, time, field)
        ion_outputs(f, i, z, n[:, 0], n[:, 1])
        f["ne"][i] = light_density(light, z, time)
        f["Ge"][i] = illumination_flux(light, z, time, f["ne"][i])
        np.divide(f["Ge"][i], f["ne"][i], out=f["ue"][i], where=f["ne"][i] > 0)
        potential, ef = light.force(np.r_[z, Z_REF_M], time)
        f["phi"][i] = potential[:-1] - potential[-1]
        f["Ez"][i] = ef[:-1]
        nbirth = light.birth(z, time)[0][0]
        f["THp"][i] = proton_temperature(light, z, time, nbirth)
    if len(dark) == 0:
        return result
    switch = Switch(light)
    delay = switch.snap_ion_time(t[dark] - light.width)
    n_switch = light_density(light, CENTERS, light.width)
    T_switch, spectrum = illuminated_electrons(light, CENTERS, [light.width], True, n_switch)
    times, ions, ft, fb, diag, D = afterglow(light, switch, field, spectrum, delay, reference_ions)
    result.diagnostics.update(
        diag,
        wall_reversal_delay_s=float(switch.reversal),
        ion_response_delay_s=float(switch.ion_time),
        wall_time_s=(times + light.width).tolist(),
        wall_ion_flux_m2_s=ions["wall"].tolist(),
    )
    if diag["iterations"]:
        result.diagnostics["feedback_status"] = "converged"
    early = delay <= switch.ion_time
    if early.any():
        from .ts_core.early_electrons import evaluate

        rows = np.abs(times[None, :] - delay[early, None]).argmin(axis=1)
        en, eg, et = evaluate(
            light,
            switch,
            spectrum,
            delay[early],
            D["n_charge_pre_molecular"][rows],
            D["n"][rows].sum(1),
            T_switch[0],
            n_switch,
        )
        for i, n, j, T in zip(dark[early], en, eg, et):
            f["ne"][i] = sample_cells(z, n)
            f["Ge"][i] = sample_cells(z, j)
            np.divide(f["Ge"][i], f["ne"][i], out=f["ue"][i], where=f["ne"][i] > 0)
            f["Te"][i] = sample_cells(z, T)
    for i, tau, frozen in zip(dark, delay, early):
        k = np.abs(times - tau).argmin()
        ion_outputs(f, i, z, ions["n_cic"][k], ions["j_cic"][k])
        if "THp" in D:
            f["THp"][i] = sample_cells(z, D["THp"][k])
        if frozen:
            pot = switch.voltage(Z, tau)
            f["phi"][i] = np.interp(z, Z, pot) - np.interp(Z_REF_M, Z, pot)
            ef = -np.gradient(pot, Z, edge_order=1)
            f["Ez"][i] = np.interp(z, Z, ef)
            continue
        j = np.abs(ft - tau).argmin()
        f["ne"][i] = sample_cells(z, fb["ne"][j])
        f["Ge"][i] = sample_cells(z, fb["Ge"][j])
        np.divide(f["Ge"][i], f["ne"][i], out=f["ue"][i], where=f["ne"][i] > 0)
        f["Te"][i] = sample_cells(z, fb["Te"][j])
        potential = fb["phi"][j]
        f["phi"][i] = np.interp(z, Z, potential) - np.interp(Z_REF_M, Z, potential)
        f["Ez"][i] = np.interp(z, FACES, fb["E"][j])
    return result


# Contributor: Yinjian Zhao (Codex-assisted), 2026-12-01 00:54 UTC
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
