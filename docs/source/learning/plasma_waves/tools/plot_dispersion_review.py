"""Plot the course dispersion review. Run: python plot_dispersion_review.py OUTPUT.png [--compact].
Requires NumPy and Matplotlib 3.7 or newer for the outside figure legend.
"""
import argparse
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

from generate_ecdi_roots import DRIFT, MASS_RATIO, R, coefficients
from plot_ecdi_harmonic_bands import scan


def positive_bernstein(q):
    """First four positive roots of the rest-frame dielectric, Eq. (13.17)."""
    count = 32
    poles = np.diag(np.arange(1, count + 1, dtype=float)**2)
    modes = []
    for k in q:
        v = np.sqrt(coefficients(k, count)[1:])
        # The rank-one determinant gives 1 - sum(v_n^2 / (u^2 - n^2)) = 0.
        modes.append(np.sqrt(np.linalg.eigvalsh(poles + np.outer(v, v))[:4]))
    return np.array(modes)


def draw(output, *, compact=False):
    q = np.linspace(0, 3.5, 701)
    qb = q[q >= .3]  # Lesson 13 starts at q = 0.3, away from vanishing residues.
    modes = positive_bernstein(qb)
    qs, roots = scan()
    sound = q * np.sqrt(MASS_RATIO)
    screened = sound / np.sqrt(1 + (q / R)**2)
    growing = roots.imag > 0

    bg, ink, grid = "#141f25", "#f2f6f5", "#41535c"
    orange, green, blue = "#ffb05b", "#92e5b5", "#7ccaff"
    purple, rose, gold, gray = "#c09aff", "#ff99ab", "#ffd56c", "#b3c2ca"
    plt.rcParams.update({
        "font.size": 16 if compact else 18, "axes.labelsize": 24 if compact else 28,
        "text.color": ink, "axes.labelcolor": ink,
        "axes.edgecolor": grid, "xtick.color": ink, "ytick.color": ink,
        "axes.facecolor": bg, "figure.facecolor": bg, "mathtext.fontset": "dejavusans",
        "axes.spines.top": False, "axes.spines.right": False,
    })
    fig, axes = plt.subplots(3, 1, sharex=True, layout="constrained",
                             figsize=(5.1, 10.1) if compact else (10.8, 9.7),
                             gridspec_kw={"height_ratios": [2.35, 1.48, 1]})
    full, zoom, growth = axes
    for ax, title in zip(axes, ["Frequency overview", "Low-frequency detail", "Coupled-mode growth"]):
        ax.set_title(title, loc="left", fontweight="bold", fontsize=22 if compact else 26, pad=7)
        ax.set_xlim(0, 3.5)
        ax.set_axisbelow(True)
        ax.grid(axis="y", color=grid, lw=.55, alpha=.65)
        ax.axvline(1, color=ink, ls=(0, (2, 4)), lw=1.05)
    full.set(ylabel=r"$\omega_r/\Omega_e$", ylim=(-4.35, 9), yticks=[-4,-2,0,2,4,6,8])
    full.plot(q, np.full_like(q, R), color=orange, lw=1.9, ls="--", label="Cold Langmuir")
    full.plot(q, np.sqrt(R**2 + 3*q**2), color=orange, lw=2.3, label="Warm Langmuir")
    for i in range(modes.shape[1]):
        curve = modes[:, i]
        full.axhline(i + 1, color=gray, ls=":", lw=1, label="Harmonics" if not i else None)
        full.plot(qb, curve, color=green, lw=2, label="Bernstein (rest)" if not i else None)
        full.plot(qb, DRIFT*qb + curve, color=purple, ls="--", lw=1.35,
                  label=r"Drift · $qd+\omega_B/\Omega_e$" if not i else None)
        full.plot(qb, DRIFT*qb - curve, color=purple, lw=1.75,
                  label=r"Drift · $qd-\omega_B/\Omega_e$" if not i else None)
        zoom.plot(qb, DRIFT*qb - curve, color=purple, lw=1.2, alpha=.85,
                  label="Shifted Bernstein" if i == 0 and not compact else None)
    for sign in (1, -1):
        full.plot(q, sign * screened, color=blue, lw=1)
        zoom.plot(q, sign * sound, color=blue, ls="--", lw=1.45,
                  label="Long-wave sound" if sign == 1 else None)
        zoom.plot(q, sign * screened, color=blue, lw=2,
                  label="Screened sound" if sign == 1 else None)
        zoom.plot(q, (1 + sign) * sound, color=gray, ls=":", lw=1.75,
                  label=r"Bulk flow · $U_0=c_s$" if sign == 1 else None)
    # In stable intervals the displayed real root is selected by frequency.
    # Break the line where the selection changes at a band boundary.
    edges = np.flatnonzero(np.diff(growing)) + 1
    for i, indices in enumerate(np.split(np.arange(qs.size), edges)):
        for ax in (full, zoom):
            ax.plot(qs[indices], roots.real[indices], color=rose, lw=2.1,
                    label="Coupled mode" if i == 0 else None)
    zoom.set(ylabel=r"$\omega_r/\Omega_e$", ylim=(-.014, .028), yticks=[-.01, 0, .01, .02])
    growth.set(ylabel=r"$\gamma/\Omega_e$", xlabel=r"Wavenumber  $q=k\rho_T$",
               ylim=(-.0009, .018), yticks=[0,.005,.01,.015], xticks=np.arange(0,3.6,.5))
    growth.fill_between(qs, 0, roots.imag, color=gold, alpha=.24)
    growth.plot(qs, roots.imag, color=gold, lw=2, label="Growth rate")
    bands = np.flatnonzero(growing)
    for n, band in enumerate(np.split(bands, np.flatnonzero(np.diff(bands) > 1) + 1), start=1):
        peak = band[np.argmax(roots.imag[band])]
        growth.plot(qs[peak], roots.imag[peak], "o", color=gold, ms=4)
        order = f"|n|={n}" if n == 1 or not compact else str(n)
        growth.annotate(order, (qs[peak], roots.imag[peak]), xytext=(0, 5),
                        textcoords="offset points", ha="center", fontsize=20 if compact else 24,
                        color=gold)
    first = np.flatnonzero(qs == 1)[0]
    zoom.plot(1, roots.real[first], "o", ms=5, color=rose)
    rest_at_one = modes[np.flatnonzero(qb == 1)[0], 0]
    full.plot(1, rest_at_one, "o", ms=5, color=green)
    zoom.plot(1, DRIFT - rest_at_one, "o", ms=4, color=purple)
    if compact:
        # Share one key below the panels so the mobile plot keeps its full width.
        keys = {}
        for ax in axes:
            handles, labels = ax.get_legend_handles_labels()
            keys.update(zip(labels, handles))
        fig.legend(keys.values(), keys, loc="outside lower center", ncols=2, frameon=False,
                   fontsize=16, handlelength=1.25, handletextpad=.35, columnspacing=.7)
    else:
        for ax in axes:
            ax.legend(loc="center left", bbox_to_anchor=(1.01, .5), frameon=False,
                      handlelength=1.5, handletextpad=.45, fontsize=19, labelspacing=.38)
    fig.savefig(output, dpi=185, metadata={
        "Author": "Yinjian Zhao", "Contribution": "2026-12-10 15:49 +08:00 | Yinjian Zhao | edit (Codex-assisted)",
        "Description": "Course review: R=1.5, cold Ar ions, d=1.289 for relative electron drift.",
    })
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--compact", action="store_true", help="Use the narrow-screen layout.")
    args = parser.parse_args()
    draw(args.output, compact=args.compact)

# Plasma-wave contribution history.
# 2026-12-10 13:11 +08:00 | Yinjian Zhao | edit (Codex-assisted)
# 2026-12-10 15:49 +08:00 | Yinjian Zhao | edit (Codex-assisted)
