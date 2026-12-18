"""Plot the fourth azimuthal mode of probe 5 from the two archived runs."""
import argparse
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from scipy.ndimage import gaussian_filter1d


def amplitudes(path):
    rows = np.genfromtxt(path, delimiter=",", names=True)
    data = rows[(rows["patch"] == 5) & (rows["mode"] == 4)]
    t = data["time_s"]
    if len(t) < 2 or t[0] > 1e-12 or t[-1] < 80e-9 or not np.allclose(
            np.diff(t), 2e-10, atol=1e-16, rtol=1e-6):
        raise ValueError(f"{path}: expected probe 5, mode 4 at 0.2 ns intervals through 80 ns")
    # Integrate the ion rotation frequency before smoothing the complex traces.
    frequency = 4 * data["ui_theta"] / data["Ltheta_m"]
    turns = np.r_[0., np.cumsum(0.5 * (frequency[1:] + frequency[:-1]) * np.diff(t))]
    signals = np.column_stack((data["ea_re"] + 1j * data["ea_im"],
                               data["ni_re"] + 1j * data["ni_im"]))
    rotating = signals * np.exp(2j * np.pi * turns[:, None])
    amp = np.abs(gaussian_filter1d(rotating, 1e-9 / np.median(np.diff(t)), axis=0, mode="nearest"))
    amp[:, 1] /= data["ni0"]
    window = (t >= 4e-9 - 1e-16) & (t <= 76e-9 + 1e-16)
    if not np.isfinite(amp[window]).all():
        raise ValueError(f"{path}: invalid mode amplitude")
    return t[window] * 1e9, amp[window]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pair", type=Path, help="Output directory of run_archived_pair.py")
    args = parser.parse_args()
    plt.rcParams.update({"font.size": 12, "legend.fontsize": 10, "xtick.labelsize": 10, "ytick.labelsize": 10})
    fig, axes = plt.subplots(2, 1, sharex=True, figsize=(8, 5.4), constrained_layout=True)
    for method, label, color, style in (("explicit", "Explicit", "#275476", "-"),
                                        ("ep", "Semi-implicit EP", "#b24c2f", "--")):
        t, amp = amplitudes(args.pair / method / "ecdi_modes.csv")
        for ax, y in zip(axes, amp.T):
            ax.semilogy(t, y, style, color=color, label=label, lw=1.8)
    axes[0].set_ylabel(r"$|E_{\theta,4}|$ (V/m)")
    axes[1].set_ylabel(r"$|\delta n_{i,4}|/n_{i,0}$")
    axes[1].set_xlabel("Time (ns)")
    axes[1].set_xticks(np.arange(4, 77, 12))
    axes[0].legend(loc="lower right", frameon=False, ncol=2)
    for ax in axes:
        ax.grid(axis="y", which="both", alpha=0.2)
        ax.margins(x=0.015, y=0.12)
    fig.align_ylabels()
    fig.savefig(args.pair / "ecdi_archive_pair.png", dpi=180, metadata={"Author": "Zhijun Zhou"})
    plt.close(fig)


if __name__ == "__main__":
    main()

# 2026-12-17 10:49 +08:00 | Zhijun Zhou | edit
