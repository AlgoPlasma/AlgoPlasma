# SPDX-License-Identifier: GPL-3.0-only
"""Compare hall_moments CSV with annular integrals. Plotting is optional."""
import argparse
import csv
import math
from pathlib import Path

NAMES = ("volume", "outlet", "wall_nr")
LIMIT = 5e-11
# Independent dimensions in mm. Use integer powers before converting to SI.
B, A, C, R, H = 35, 50, 25, 70, 70


def reference(p):
    """Plasma volume, open exit area and outward radial wall flux of r**p."""
    k = p + 2
    ring = A**k - B**k
    scale = 2 * math.pi / 1000**k
    return (scale * (C * ring + (H - C) * R**k) / (1000 * k),
            scale * ring / k,
            scale * C * (A**(p+1) - B**(p+1)))


def compare(path):
    with path.open(newline="") as stream:
        reader = csv.reader(stream)
        if next(reader, []) != ["p", *NAMES]:
            raise ValueError("expected hall_moments CSV")
        rows = list(reader)
    if len(rows) != 9:
        raise ValueError("expected one row per degree from 0 through 8")
    data = []
    print(" p        V [m^(3+p)]        A [m^(2+p)]      N_r [m^(2+p)]   max rel. error")
    for p, row in enumerate(rows):
        if len(row) != 4 or row[0] != str(p):
            raise ValueError(f"invalid row for degree {p}")
        values = list(map(float, row[1:]))
        errors = [(v - ref) / ref for v, ref in zip(values, reference(p))]
        for name, err in zip(NAMES, errors):
            if not math.isfinite(err) or abs(err) > LIMIT:
                raise ValueError(f"{name}, p={p}: relative error {err} exceeds {LIMIT}")
        print(f"{p:2d}" + "".join(f"{x:19.10e}" for x in values) + f"{max(map(abs, errors)):17.2e}")
        data.append((values, errors))
    return data


def plot(data, path):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.patches import Rectangle

    blue, green, red, ink = "#195e9b", "#007e71", "#b74424", "#152e43"
    plt.rcParams.update({"font.size": 12, "text.color": ink, "axes.labelcolor": ink,
                         "xtick.color": ink, "ytick.color": ink, "svg.fonttype": "none",
                         "svg.hashsalt": "hall", "axes.spines.top": False, "axes.spines.right": False})
    fig = plt.figure(figsize=(10, 7.4), layout="constrained")
    grid = fig.add_gridspec(2, 2, height_ratios=[1.6, 1], width_ratios=[1, 1.44])
    section = fig.add_subplot(grid[0, 0])
    profile = fig.add_subplot(grid[0, 1])
    error = fig.add_subplot(grid[1, :])
    section.set(title="Hall channel", xlabel="Radius r (mm)", ylabel="Height z (mm)",
                aspect="equal", xlim=(0, R), ylim=(0, H), xticks=[0, B, A, R], yticks=[0, C, H])
    section.set_facecolor("#ddecfb")
    section.text(R/2, 51, "Plasma", ha="center", color=blue, weight="bold")
    for lo, hi in [(0, B), (A, R)]:
        section.add_patch(Rectangle((lo, 0), hi-lo, C, fc="#e5e7ea"))
        section.text((lo+hi)/2, 5, "Wall", ha="center")
    for r, direction in [(B, -1), (A, 1)]:
        section.plot([r, r], [0, C], color=red, lw=3)
        section.annotate("", (r+direction*10, 15), (r, 15),
                         arrowprops=dict(arrowstyle="-|>", color=red, lw=2))
    section.plot([B, A], [C, C], color=green, lw=4)
    section.text((B+A)/2, C+3, "Outlet", color=green, ha="center")
    orders = range(len(data))
    for j, (name, color, marker) in enumerate(zip(
            ("Plasma volume", "Outlet area", "Wall normal"), (blue, green, red), ("o", "s", "^"))):
        scale = [reference(0)[j] * (R/1000)**p for p in orders]
        profile.plot(orders, [reference(p)[j] / scale[p] for p in orders], color=color, lw=1.8)
        profile.scatter(orders, [data[p][0][j] / scale[p] for p in orders], marker=marker,
                        s=46, edgecolor=color, facecolor="white", linewidth=1.6, zorder=3)
        error.bar([p + (j-1)*.24 for p in orders], [data[p][1][j]*1e15 for p in orders],
                  width=.22, color=color, label=name)
    profile.set(title="Analytic curves and computed markers", xticks=orders,
                xlabel="Radial power p", ylabel=r"$M_p\,/\,(M_0^{ref}\,R_{max}^p)$")
    error.set(xticks=orders, xlabel="Radial power p", ylabel="Relative error (×10⁻¹⁵)")
    error.axhline(0, color=ink, lw=.8)
    error.legend(loc="lower center", bbox_to_anchor=(.5, 1), ncol=3, frameon=False)
    for ax in [profile, error]:
        ax.set_axisbelow(True)
        ax.grid(axis="y", color="#d9e2ea", lw=.7)
    fig.savefig(path, dpi=160, metadata={"Date": None})
    plt.close(fig)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    parser.add_argument("--plot", type=Path, help="save a figure using Matplotlib")
    args = parser.parse_args()
    samples = compare(args.csv)
    if args.plot:
        plot(samples, args.plot)

# 2026-12-27 14:59 +0800 | Kunpeng Zhong | create (Codex-assisted)
