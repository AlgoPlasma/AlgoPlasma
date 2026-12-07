"""Plot the illuminated endpoint at 5 Pa or a user-supplied gas pressure."""

import argparse
from pathlib import Path
import sys

import matplotlib.pyplot as plt
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz import ModelParams, solve_ab, solve_ts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pressure-pa", type=float, default=5.0)
    args = parser.parse_args()
    params = ModelParams(pressure_pa=args.pressure_pa)
    reference = ROOT / "tests/013_l01_euv/reference/benchmarks.npz"
    with np.load(reference, allow_pickle=False) as data:
        z = data["z_mm"] * 1e-3
        frame = np.abs(data["full_t_ns"] - 100).argmin()
        observed = {
            key: np.where(
                data[f"full_{key}_pic_valid"][frame], data[f"full_{key}_pic"][frame] * 1e15, np.nan
            )
            for key in ("ne", "ni")
        }
    fig, axes = plt.subplots(1, 2, figsize=(8, 3.5), constrained_layout=True)
    for solve in (solve_ab, solve_ts):
        result = solve(params, z, [params.pulse_width_s])
        for ax, key, label in zip(axes, ("ne", "ni"), ("Electron", "Positive-ion")):
            ax.plot(z * 1000, result.fields[key][0], label=result.model)
            ax.set(xlabel="Distance from mask (mm)", ylabel=f"{label} density (m$^{{-3}}$)")
    for ax, key in zip(axes, ("ne", "ni")):
        if params == ModelParams():
            ax.scatter(z * 1000, observed[key], s=8, color="black", label="PIC")
        ax.legend()
    plt.show()


if __name__ == "__main__":
    main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:38 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
