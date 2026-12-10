"""Plot the course dispersion review. Run: python plot_dispersion_review.py OUTPUT.png."""
from pathlib import Path
import sys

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


def draw(output):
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
        "font.size": 13, "text.color": ink, "axes.labelcolor": ink,
        "axes.edgecolor": grid, "xtick.color": ink, "ytick.color": ink,
        "axes.facecolor": bg, "figure.facecolor": bg, "mathtext.fontset": "dejavusans",
        "axes.spines.top": False, "axes.spines.right": False,
    })
    fig, axes = plt.subplots(3, 1, sharex=True, figsize=(10.8, 8.7),
                             gridspec_kw={"height_ratios": [2.35, 1.48, 1]})
    full, zoom, growth = axes
    fig.subplots_adjust(left=.105, right=.735, bottom=.082, top=.95, hspace=.38)
    for ax, title in zip(axes, ["Frequency overview", "Low-frequency detail", "Growth of the coupled mode"]):
        ax.set_title(title, loc="left", fontweight="bold", fontsize=15, pad=7)
        ax.set_xlim(0, 3.5)
        ax.set_axisbelow(True)
        ax.grid(axis="y", color=grid, lw=.55, alpha=.65)
        ax.axvline(1, color=ink, ls=(0, (2, 4)), lw=1.05)
    full.set(ylabel=r"$\omega_r/\Omega_e$", ylim=(-4.35, 9), yticks=[-4,-2,0,2,4,6,8])
    full.plot(q, np.full_like(q, R), color=orange, lw=1.9, ls="--", label="Langmuir · cold")
    full.plot(q, np.sqrt(R**2 + 3*q**2), color=orange, lw=2.3, label="Langmuir · warm")
    for i in range(modes.shape[1]):
        curve = modes[:, i]
        full.axhline(i + 1, color=gray, ls=":", lw=1, label="Cyclotron harmonics" if not i else None)
        full.plot(qb, curve, color=green, lw=2, label="Bernstein · at rest" if not i else None)
        full.plot(qb, DRIFT*qb + curve, color=purple, ls="--", lw=1.35,
                  label=r"Drift · $qd+\omega_B/\Omega_e$" if not i else None)
        full.plot(qb, DRIFT*qb - curve, color=purple, lw=1.75,
                  label=r"Drift · $qd-\omega_B/\Omega_e$" if not i else None)
        zoom.plot(qb, DRIFT*qb - curve, color=purple, lw=1.2, alpha=.85,
                  label="Shifted electron branch" if not i else None)
    for sign in (1, -1):
        full.plot(q, sign * screened, color=blue, lw=1)
        zoom.plot(q, sign * sound, color=blue, ls="--", lw=1.45,
                  label="Ion sound · long wave" if sign == 1 else None)
        zoom.plot(q, sign * screened, color=blue, lw=2,
                  label="Ion sound · finite Debye" if sign == 1 else None)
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
        growth.annotate(f"|n| = {n}", (qs[peak], roots.imag[peak]), xytext=(0, 5),
                        textcoords="offset points", ha="center", fontsize=10, color=gold)
    first = np.flatnonzero(qs == 1)[0]
    zoom.plot(1, roots.real[first], "o", ms=5, color=rose)
    rest_at_one = modes[np.flatnonzero(qb == 1)[0], 0]
    full.plot(1, rest_at_one, "o", ms=5, color=green)
    zoom.plot(1, DRIFT - rest_at_one, "o", ms=4, color=purple)
    for ax in axes:
        ax.legend(loc="center left", bbox_to_anchor=(1.01, .5), frameon=False,
                  handlelength=1.8, fontsize=11, labelspacing=.55)
    fig.savefig(output, dpi=185, metadata={
        "Author": "Yinjian Zhao", "Contribution": "2026-12-10 13:11 +08:00 | Yinjian Zhao | edit (Codex-assisted)",
        "Description": "Course review: R=1.5, cold Ar ions, d=1.289 for relative electron drift.",
    })
    plt.close(fig)


if __name__ == "__main__":
    draw(Path(sys.argv[1]))

# Plasma-wave contribution history.
# 2026-12-10 13:11 +08:00 | Yinjian Zhao | edit (Codex-assisted)
