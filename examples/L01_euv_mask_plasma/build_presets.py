"""Compute portable, offline plot data from the public AB and TS functions.

Run from any directory. Use --case paper, pressure or short to rebuild one
case, and --check to compare freshly calculated data to the shipped files.
"""

import argparse
from dataclasses import asdict
import json
from math import isfinite
from pathlib import Path
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz import ModelParams, solve_ab, solve_ts
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import UNITS, Z_REF_M

REFERENCE = ROOT / "tests/013_l01_euv/reference"
TARGET = ROOT / "docs/source/_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz"
CASES = {
    "paper": ModelParams(),
    "pressure": ModelParams(pressure_pa=7.5),
    "short": ModelParams(pulse_width_s=50e-9),
}
PIC_KEYS = ("ne", "ni", "nHp", "nH2", "nH3", "Te", "ue", "uHp", "uH2", "uH3", "THp")


def serial(values):
    """Seven significant digits; encode undefined scientific values as JS null."""
    return [[float(f"{v:.7g}") if np.isfinite(v) else None for v in row] for row in values]


def pic_samples(z_mm, t_ns, ref):
    indices = []
    for i, ns in enumerate(t_ns):
        matches = np.flatnonzero(np.isclose(ref["full_t_ns"], ns, rtol=1e-8, atol=1e-8))
        if len(matches) == 1:
            indices.append((i, matches[0]))
    dest, source = np.array(indices).T

    def blank():
        return np.full((len(t_ns), len(z_mm)), np.nan)

    fields = {}
    for field in PIC_KEYS:
        key = "full_" + ("Tp" if field == "THp" else field) + "_pic"
        values = blank()
        multiplier = 1e15 if field.startswith("n") else 1e3 if field.startswith("u") else 1.0
        valid = ref[key + "_valid"][source].astype(bool)
        values[dest] = np.where(valid, ref[key][source] * multiplier, np.nan)
        fields[field] = values
    for name, density, velocity in (
        ("Ge", "ne", "ue"),
        ("GHp", "nHp", "uHp"),
        ("GH2", "nH2", "uH2"),
        ("GH3", "nH3", "uH3"),
    ):
        fields[name] = fields[density] * fields[velocity]
    phi = blank()
    for i, ns in enumerate(t_ns):
        match = np.flatnonzero(np.isclose(ref["diag_pic_full_t_ns"], ns, rtol=1e-8, atol=1e-8))
        if len(match) == 1:
            row = ref["diag_pic_full_phi"][match[0]]
            phi[i] = row - np.interp(Z_REF_M * 1e3, z_mm, row)
    fields["phi"] = phi
    return {key: serial(val) for key, val in fields.items()}


def calculate(case):
    p = CASES[case]
    with np.load(REFERENCE / "benchmarks.npz", allow_pickle=False) as data:
        z_mm = data["z_mm"]
        t_ns = np.unique(
            np.r_[
                data["full_t_ns"],
                1.0,
                3.5,
                5.0,
                25.0,
                50.0,
                75.0,
                p.pulse_width_s * 1e9 + np.array([0.0, 0.5, 5.0, 20.0]),
            ].round(7)
        )
        result = {"params": asdict(p), "z_mm": z_mm.tolist(), "t_ns": t_ns.tolist()}
        if case == "paper":
            result["z_faces_mm"] = data["z_faces_mm"].tolist()
            with np.load(REFERENCE / "additional-moments.npz", allow_pickle=False) as extra:
                result["PIC"] = pic_samples(z_mm, t_ns, {**dict(data), **dict(extra)})
    t_s = t_ns * 1e-9
    t_s[np.isclose(t_s, p.pulse_width_s, rtol=1e-13, atol=0)] = p.pulse_width_s
    for solver in (solve_ab, solve_ts):
        calc = solver(p, z_mm * 0.001, t_s)
        if calc.model == "TS":
            result["ts_feedback"] = {
                key: calc.diagnostics[key]
                for key in ("feedback_status", "iterations", "max_wall_current_relative")
                if key in calc.diagnostics
            }
        result[calc.model] = {
            key: serial(array) for key, array in calc.fields.items() if np.isfinite(array).any()
        }
    return result


# The serialized curves use seven significant digits. For TS, also allow
# the library-dependent spread of the coupled numerical field and moments.
AB_RTOL = 2e-6
TS_RTOL = 5e-5
TS_ATOL = {"m^-3": 1e-10, "eV": 1e-8, "V": 1e-6, "V m^-1": 1e-3}
DRIFT_ATOL = {"ue": 5.0, "uHp": 0.05, "uH2": 0.05, "uH3": 0.05}  # m/s
FLUX_MOMENTS = {
    "Ge": ("ne", "ue"), "GHp": ("nHp", "uHp"),
    "GH2": ("nH2", "uH2"), "GH3": ("nH3", "uH3"),
}


def read_preset(path, case):
    """Read the generated data assignment without executing JavaScript."""
    script = "\n".join(line for line in path.read_text(encoding="utf-8").splitlines()
                       if not line.startswith("//")).strip()
    prefix = f'globalThis.L01_CASES ??= {{}};\nglobalThis.L01_CASES["{case}"]='
    if not script.startswith(prefix) or not script.endswith(";"):
        raise ValueError(f"{path}: invalid L01 preset assignment for {case}")

    def reject_nonfinite(token):
        raise ValueError(f"{path}: expected a finite number or null, found {token}")

    return json.loads(script[len(prefix):-1], parse_constant=reject_nonfinite)


def compare_preset(case, fresh, archive):
    """Compare model values cell by cell, retaining exact coordinates and masks."""
    if fresh.keys() != archive.keys():
        raise ValueError(f"{case}: preset sections differ")
    for key in fresh.keys() - {"AB", "TS", "ts_feedback"}:
        # Inputs, sampling grids and the independent PIC observations are fixed.
        if fresh[key] != archive[key]:
            raise ValueError(f"{case}: {key} differs")

    feedback = fresh["ts_feedback"]
    previous = archive["ts_feedback"]
    if feedback.keys() != previous.keys():
        raise ValueError(f"{case}: TS diagnostic fields differ")
    for key, value in feedback.items():
        if key == "max_wall_current_relative":
            matches = np.isclose(value, previous[key], rtol=0, atol=5e-9)
        else:
            matches = value == previous[key]
        if not matches:
            raise ValueError(f"{case}: TS {key}: recomputed {value!r}, archived {previous[key]!r}")

    shape = (len(fresh["t_ns"]), len(fresh["z_mm"]))
    for model in ("AB", "TS"):
        if fresh[model].keys() != archive[model].keys():
            raise ValueError(f"{case}: {model} field names differ")
        for field, values in fresh[model].items():
            calculated = np.asarray(values, dtype=float)
            rows = archive[model][field]
            if any(value is not None and (type(value) not in (float, int) or not isfinite(value))
                   for row in rows for value in row):
                raise ValueError(f"{case}: {model}.{field}: expected numbers or null")
            archived = np.asarray(rows, dtype=float)
            if calculated.shape != shape or archived.shape != shape:
                raise ValueError(f"{case}: {model}.{field}: expected shape {shape}")
            rtol, atol = AB_RTOL, 0.0
            if model == "TS":
                rtol = TS_RTOL
                if field in FLUX_MOMENTS:
                    density, drift = FLUX_MOMENTS[field]
                    n = np.asarray(archive[model][density], dtype=float)
                    # Gamma = n*u. Propagate the local n and u tolerances.
                    rtol = 2 * TS_RTOL
                    atol = np.nan_to_num(n) * DRIFT_ATOL[drift]
                elif field in DRIFT_ATOL:
                    atol = DRIFT_ATOL[field]
                else:
                    atol = TS_ATOL[UNITS[field]]
            valid = np.isfinite(archived) & np.isfinite(calculated)
            matches = np.isnan(archived) & np.isnan(calculated)
            matches |= valid & (np.abs(calculated - archived) <= atol + rtol * np.abs(archived))
            failed = np.argwhere(~matches)
            if failed.size:
                i, j = failed[0]
                limit = np.broadcast_to(atol, shape)[i, j] + rtol * abs(archived[i, j])
                raise ValueError(
                    f"{case}: {model}.{field} at t={fresh['t_ns'][i]:g} ns, "
                    f"z={fresh['z_mm'][j]:.8g} mm: archived {archived[i, j]:.8g}, "
                    f"recomputed {calculated[i, j]:.8g}, tolerance {limit:.3g} {UNITS[field]}"
                )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--case", choices=CASES)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--output", type=Path, default=TARGET)
    args = parser.parse_args()
    for case in [args.case] if args.case else CASES:
        result = calculate(case)
        target = args.output / f"case-{case}.js"
        if args.check:
            compare_preset(case, result, read_preset(target, case))
        else:
            header = "// Generated by build_presets.py from the L01 solvers.\n"
            export = (
                "globalThis.L01_CASES ??= {};\nglobalThis.L01_CASES["
                + json.dumps(case)
                + "]="
                + json.dumps(result, separators=(",", ":"), allow_nan=False)
                + ";\n"
            )
            from datetime import datetime

            stamp = datetime.now().astimezone().strftime("%Y-%m-%d %H:%M %z")
            # Keep the publishing history when refreshing a bundled preset.
            if target.is_file():
                with target.open(encoding="utf-8") as previous:
                    for line in previous:
                        if not line.startswith("//"):
                            break
                        if line.startswith("// Contributor:"):
                            header += line
            header += "// Generator contributor: Yinjian Zhao (Codex-assisted)\n"
            header += f"// Generated: {stamp}\n"
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(header + export, encoding="utf-8")
        print(f"{case}: {len(result['t_ns'])} times × {len(result['z_mm'])} heights", flush=True)


if __name__ == "__main__":
    main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:51 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:31 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (赵隐剑), Codex-assisted 2026-12-03 16:11 +0800
