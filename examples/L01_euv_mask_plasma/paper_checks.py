"""Recompute the diagnostics of Zhao and Liu (arXiv:2612.01003v1) from the archived benchmark and physical-cell data."""

from math import erf, pi
from pathlib import Path

import numpy as np


REFERENCE = Path(__file__).resolve().parents[2] / "tests/013_l01_euv/reference"
E = 1.602176634e-19
EPS = 8.8541878128e-12


def matched_profiles(data, field, ns):
    (i,) = np.flatnonzero(np.isclose(data["full_t_ns"], ns))
    prefix = f"full_{field}_"
    values = np.stack([data[prefix + name][i] for name in ("AB", "TS", "pic")])
    valid = data[prefix + "pic_valid"][i].astype(bool) & np.isfinite(values).all(axis=0)
    for name in ("AB", "TS"):
        valid &= data[prefix + name + "_status"][i] > 0
    return values, valid


def density_score(predicted, reference, width):
    return 100 * np.sum(width * np.abs(predicted - reference), axis=-1) / np.dot(width, reference)


def benchmark_table(data):
    faces = data["z_faces_mm"]
    dz = np.diff(faces)
    result = []
    for ns in (10, 100, 150, 500, 1000, 5000, 20000):
        n, valid = matched_profiles(data, "ni", ns)
        row = [ns]
        for upper in (3.0, 20.0):
            width = np.clip(upper - faces[:-1], 0, dz)[valid]
            row.extend(density_score(n[:2, valid], n[2, valid], width))
        temp, valid = matched_profiles(data, "Te", ns)
        (i,) = np.flatnonzero(np.isclose(data["full_t_ns"], ns))
        weight = (dz * data["full_Te_weight"][i])[valid]
        row.extend(np.average(abs(temp[:2, valid] - temp[2, valid]), weights=weight, axis=1))
        result.append(row)
    return np.array(result)


def temperature_estimators(data, checks):
    n = checks["n"]
    scale = checks["m_e_kg"] / (3 * E * n)
    pooled = (checks["nv2"] - (checks["nu_xyz"] ** 2).sum(axis=1) / n) * scale
    local = checks["n_internal_v2"] * scale
    temp, valid = matched_profiles(data, "Te", 10.0)
    valid &= checks["neff"] >= 10
    np.testing.assert_allclose(pooled[valid], temp[2, valid], rtol=1.0e-10)
    dz = np.diff(checks["z_faces_m"])
    return np.array(
        [
            np.average(abs(temp[:2, valid] - target[valid]), axis=1, weights=w[valid])
            for target in (pooled, local)
            for w in (n * dz, dz)
        ]
    )


def force_controls(data, checks):
    n, valid = matched_profiles(data, "ni", 100.0)
    dz = np.diff(data["z_faces_mm"])[valid]
    cell = np.argmin(abs(data["z_mm"] - 1.335))
    rows = []
    for moments in checks["force_controls"]:
        density = moments[:, 0].sum(axis=0) / 1e15
        speed = moments[1, 1, cell] / moments[1, 0, cell] / 1000.0
        rows.append((density_score(density[valid], n[2, valid], dz), speed))
    return np.array(rows)


def wall_fluxes(checks):
    """Return [50 ns bin, H+/H2+/H3+] incident flux, positive into the metal."""
    bins = checks["wall_bins_ns"]
    pic = checks["pic_hit_weight"] / (checks["wall_area_m2"] * np.diff(bins) * 1e-9)
    t = checks["wall_t_ns"]
    predicted = []
    for lo, hi in bins:
        window = np.r_[lo, t[(t > lo) & (t < hi)], hi]
        sample = np.stack([np.interp(window, t, col) for col in checks["wall_flux_m2s"].T])
        predicted.append(
            ((sample[:, :-1] + sample[:, 1:]) * np.diff(window) / 2).sum(axis=1) / (hi - lo)
        )
    return pic, np.array(predicted)


def inventory_residuals(checks):
    faces = checks["z_faces_m"]
    crossings = checks["integrated_crossings_per_m2"]
    residuals = []
    for height in (0.001, 0.003, 0.020):
        j = np.argmin(abs(faces - height))
        births = checks["formed_label_birth_per_m2"][:j].sum()
        ions = checks["cell_content_per_m2"][:j].sum()
        residuals.append((ions - births + crossings[j] - crossings[0]) / births)
    return np.array(residuals)


def optical_face_field(fraction, faces):
    """Evaluate the paper's saturated inverse-sheath first integral at physical faces."""
    n_bulk, thermal_volts, wall_barrier = 9.13163738454619e14, 3.0, 3.067084
    c = 2 * fraction - 1
    h = np.linspace(0, (wall_barrier - np.log(fraction)) ** 0.25, 12001)
    y = h**4

    def scaled_integral(y):
        # H_f(y)/y^(3/2) stays finite at the sheath edge.
        small = y < 1e-4
        t = y[~small]
        result = np.empty_like(y)
        result[~small] = (
            np.expm1(t)
            - t
            + c * (np.exp(t) * np.array([erf(v) for v in np.sqrt(t)]) - 2 * np.sqrt(t / pi))
        ) / t**1.5
        t = y[small]
        result[small] = np.sqrt(t) * (0.5 + t / 6) + c / np.sqrt(pi) * (
            4 / 3 + 8 * t / 15 + 16 * t**2 / 105
        )
        return result

    kernel = 4 / np.sqrt(scaled_integral(y))
    primitive = np.r_[0.0, np.cumsum((kernel[1:] + kernel[:-1]) * np.diff(h) / 2)]
    position = np.sqrt(EPS * thermal_volts / (2 * E * n_bulk)) * (primitive[-1] - primitive[::-1])
    face_y = np.interp(faces, position, y[::-1], right=0.0)
    return np.sqrt(2 * E * n_bulk * thermal_volts / EPS * scaled_integral(face_y) * face_y**1.5)


def illuminated_gauss(data, checks):
    faces, z = checks["z_faces_m"], checks["z_m"]
    dz = np.diff(faces)
    n, _ = matched_profiles(data, "ni", 100.0)
    gas = n[0] * 1e15
    face_gas = np.interp(faces, z, gas)
    mean = ((gas + face_gas[:-1]) * (z - faces[:-1]) + (gas + face_gas[1:]) * (faces[1:] - z)) / (
        2 * dz
    )
    electrons = mean - EPS / E * np.diff(optical_face_field(0.58403126485, faces)) / dz
    ions = checks["cell_content_per_m2"] / dz
    drive_div = np.diff(optical_face_field(1.0, faces)) / dz
    charge = E / EPS * (ions - electrons)
    return np.column_stack([z, drive_div, charge, drive_div - charge, ions, electrons])


def feedback_residuals(data):
    dz = np.diff(data["z_faces_m"])
    dt = np.diff(data["time_ns"]) * 1e-9
    field = data["field_faces_V_m"]
    predicted_charge = EPS / E * np.diff(field[1:], axis=1) / dz
    charge = data["ion_density_m3"][1:] - data["electron_density_m3"][1:]
    gauss = (predicted_charge - charge) / data["reference_density_m3"][1:, None]
    ion_wall = data["ion_wall_m2s"][1:]
    current = (
        EPS / E * np.diff(field[:, 0]) / dt - ion_wall + data["electron_wall_m2s"][1:]
    ) / ion_wall
    return np.max(abs(gauss)), np.max(abs(current))


def refinement(data):
    dz = np.diff(data["z_faces_m"])
    rows = []
    for name, unit in (("density", "m3"), ("temperature", "V")):
        coarse = data[f"{name}_coarse_{unit}"]
        fine = data[f"{name}_fine_{unit}"]
        rows.append(100 * (abs(fine - coarse) @ dz) / (abs(coarse) @ dz))
    return np.stack(rows, axis=1)


def main():
    with (
        np.load(REFERENCE / "benchmarks.npz") as data,
        np.load(REFERENCE / "benchmark-checks.npz") as checks,
    ):
        print("ns  density error (%) AB, TS (0–3 then 0–20 mm); Te error (eV) AB, TS")
        print(benchmark_table(data))
        print("10 ns Te errors (eV) AB, TS; pooled then cell-local, density then thickness weights")
        print(temperature_estimators(data, checks))
        print(
            "100 ns force controls (off, frozen, time-dependent): full-column error %, H2+ drift km/s"
        )
        print(force_controls(data, checks))
        pic, ts = wall_fluxes(checks)
        print(
            "Wall flux totals (1e18 m^-2 s^-1): PIC, TS; last three columns: species ratios TS/PIC"
        )
        print(np.column_stack([pic.sum(axis=1) / 1e18, ts.sum(axis=1) / 1e18, ts / pic]))
        print("Weighted effective hits, H+/H2+/H3+ (NaN = squared weights unavailable)")
        print(checks["pic_hit_weight"] ** 2 / checks["pic_hit_weight_squared"])
        print(
            "100 ns ion-number residual / births at faces nearest 1, 3 and 20 mm:",
            inventory_residuals(checks),
        )
        gauss = illuminated_gauss(data, checks)
        print(
            "Illuminated cell: z (m), drive gradient, charge/eps0, residual (V/m^2), ni, ne (m^-3)"
        )
        print(gauss[np.argmin(abs(gauss[:, 0] - 0.001624))])
    with np.load(REFERENCE / "feedback-checks.npz") as data:
        print(
            "Afterglow maximum dimensionless residuals (Gauss, current):", feedback_residuals(data)
        )
        print("Fixed-ion refinement: ns, density change (%), temperature change (%)")
        print(np.column_stack([data["sample_ns"], refinement(data)]))


if __name__ == "__main__":
    main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:31 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:41 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
