"""Draw the lesson 15 multi-harmonic supplement using the lesson's dielectric.
Usage: python plot_ecdi_harmonic_bands.py OUTPUT.png [--compact] (NumPy and Matplotlib).
"""
import argparse
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

from generate_ecdi_roots import DRIFT, R, low_frequency_pair


def scan():
    q = np.arange(500, 3501) / 1000
    roots = []
    for k in q:
        z = low_frequency_pair(k, 20)
        if abs(z - low_frequency_pair(k, 32)) > 1e-9:
            raise ValueError(f"Harmonic truncation failed to converge at q={k}")
        roots.append(z)
    return q, np.array(roots)


def draw(output, *, compact=False):
    q, roots = scan()
    background, text, grid = "#141f25", "#edf4f2", "#3c5056"
    blue, gold, guide = "#95cbff", "#ffc67c", "#b6c6c6"
    plt.rcParams.update({
        "font.size": 15 if compact else 18, "axes.labelsize": 23 if compact else 25,
        "text.color": text, "axes.labelcolor": text,
        "xtick.color": text, "ytick.color": text, "axes.edgecolor": grid,
        "axes.facecolor": background, "figure.facecolor": background,
        "axes.spines.top": False, "axes.spines.right": False,
        "mathtext.fontset": "dejavusans",
    })
    fig, (frequency, growth) = plt.subplots(2, 1, sharex=True, layout="constrained",
                                           figsize=(4.8, 5.5) if compact else (7.9, 5.6))
    for m in range(1, 5):
        marker = m / DRIFT
        order = f"|n|={m}" if m == 1 or not compact else str(m)
        frequency.text(marker, 1.035, order, ha="center", fontsize=20 if compact else 24,
                       color=guide, transform=frequency.get_xaxis_transform())
        for ax in (frequency, growth):
            ax.axvline(marker, color=guide, lw=1.1, ls=(0, (3, 3)), zorder=1)
    frequency.plot(q, roots.real, color=blue, lw=2.1)
    growth.fill_between(q, 0, roots.imag, color=gold, alpha=.15)
    growth.plot(q, roots.imag, color=gold, lw=2.2)
    # Mark the computed maximum in each contiguous interval with positive growth.
    indices = np.flatnonzero(roots.imag > 0)
    groups = np.split(indices, np.flatnonzero(np.diff(indices) != 1) + 1)
    for band in groups:
        peak = band[np.argmax(roots.imag[band])]
        growth.plot(q[peak], roots.imag[peak], "o", ms=5, color=gold)
        print(f"{q[peak]:.3f}  {roots.imag[peak]:.6f}")
    frequency.set(ylabel=r"$\omega_r/\Omega_e$", ylim=(-.001, .025), yticks=[0,.01,.02])
    growth.set(ylabel=r"$\gamma/\Omega_e$", ylim=(-.0006,.0165), yticks=[0,.005,.01,.015],
               xlabel=r"Wavenumber   $q=k\rho_T$", xlim=(.50,3.50), xticks=np.arange(.5,3.6,.5))
    for ax in (frequency, growth):
        ax.grid(axis="y", color=grid, lw=.7)
        ax.tick_params(length=4)
    fig.savefig(output, dpi=180, metadata={"Author": "Yinjian Zhao", "Contribution": "2026-12-10 15:49 +08:00 | Yinjian Zhao | edit (Codex-assisted)", "Description": f"Cold argon, R={R}, d={DRIFT}; dielectric roots at 3001 wavenumbers."})
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--compact", action="store_true", help="Use the narrow-screen layout.")
    args = parser.parse_args()
    draw(args.output, compact=args.compact)

# Plasma-wave contribution history.
# 2026-12-10 13:00 +08:00 | Yinjian Zhao | edit (Codex-assisted)
# 2026-12-10 15:49 +08:00 | Yinjian Zhao | edit (Codex-assisted)
