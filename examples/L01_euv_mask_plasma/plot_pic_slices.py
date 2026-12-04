"""Rebuild the three-time PIC figure from the distributed orthogonal cuts."""

from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.colors import LogNorm, Normalize
import numpy as np


ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "docs/source/_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz/slices.png"
INPUT = ROOT / "tests/013_l01_euv/reference/pic-slices.npz"


def main():
    bounds = ((7.917, 12.083), (50, 70), (7.917, 12.083))
    views = (("ne_xz", "x"), ("ne_yz", "y"), ("phi_xz", "x"))
    fig, axes = plt.subplots(3, 3, figsize=(8, 5.8), layout="constrained")
    with np.load(INPUT, allow_pickle=False) as data:
        for row, (field, axis) in enumerate(views):
            density = field.startswith("ne")
            for col, (ns, values) in enumerate(zip(data["times_ns"], data[field])):
                ax = axes[row, col]
                im = ax.pcolormesh(
                    data[axis + "_faces_m"] * 1e3,
                    data["z_faces_m"] * 1e3,
                    np.maximum(values, 1e13) if density else values,
                    norm=LogNorm(1e13, 3e16) if density else Normalize(-1, 36),
                    cmap="magma" if density else "viridis",
                    shading="flat",
                    rasterized=True,
                )
                for edge in bounds[row]:
                    ax.axvline(edge, linestyle="--", color="white", linewidth=0.8, alpha=0.9)
                ax.set_xlabel(f"{axis} (mm)")
                if col == 0:
                    ax.set_ylabel("z (mm)")
                if row == 0:
                    ax.set_title(f"{ns:g} ns")
            bar = fig.colorbar(im, ax=axes[row].tolist())
            bar.set_label(r"$n_e$ (m$^{-3}$)" if density else r"$\phi$ (V)")
    OUT.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(
        OUT, dpi=150, metadata={"Author": "Yinjian Zhao (Codex-assisted); source: JAP first-pulse PIC slices"}
    )
    plt.close(fig)


if __name__ == "__main__":
    main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:38 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
