# SPDX-License-Identifier: Apache-2.0
# 2026-12-16 20:05 +08:00 | Yingjie Chen | Codex-assisted
# 2026-12-16 20:57 +08:00 | Yingjie Chen | Codex-assisted
# 2026-12-16 21:33 +08:00 | Yingjie Chen | Codex-assisted
# 2026-12-16 21:47 +08:00 | Yingjie Chen | Codex-assisted
# 2026-12-16 22:12 +08:00 | Yingjie Chen | Codex-assisted
# 2026-12-17 01:29 +08:00 | Yingjie Chen | Codex-assisted
# 2026-12-17 02:00 +08:00 | Yingjie Chen | Codex-assisted
# 2026-12-17 02:17 +08:00 | Yingjie Chen | Codex-assisted
"""Check 5 ms cold-flow runs and compare with Boccelli et al. (2021), Fig. 3."""
import argparse
from pathlib import Path

import matplotlib
import numpy as np

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from matplotlib.patches import Rectangle
from matplotlib.patheffects import withStroke

REFERENCE = Path(__file__).resolve().with_name("reference")
H = 0.5  # output spacing in mm
EDGE = H * np.arange(141)
CENTRE = EDGE[:-1] + H / 2
MODELS = ("FM", "HS", "VHS", "VSS")
LEVELS = (12, 10, 8, 5, 3, 2, 1.5)
WEIGHT = 1e11
FRAMES = 20  # steps 20250, 20500, ..., 25000
VOLUME = np.pi * H * np.diff(EDGE**2) * 1e-9  # full annular cells in m^3


def read_table(path, integers):
    rows = np.genfromtxt(path, delimiter=",", names=True, ndmin=1)
    for name in rows.dtype.names:
        if not np.isfinite(rows[name]).all():
            raise ValueError(f"{path}: missing or nonfinite {name}")
    columns = {name: rows[name] for name in rows.dtype.names}
    for name in integers.split():
        values = columns[name]
        if (values < 0).any() or (values != np.floor(values)).any():
            raise ValueError(f"{path}: expected nonnegative integers in {name}")
        columns[name] = values.astype(np.int64)
    return columns


def check_windows(case):
    """Check independent windows from the empty start, without a machine timing target."""
    m = read_table(case / "metrics.csv", "step injected escaped inventory candidates accepted")
    np.testing.assert_array_equal(m["step"], np.arange(250, 25001, 250))
    np.testing.assert_array_equal(np.cumsum(m["injected"] - m["escaped"]), m["inventory"])
    macros = 5e-6 * 0.005 / (2.1801714e-25 * WEIGHT)
    if abs(m["injected"].sum() - macros) > 1 or (m["seconds"] <= 0).any():
        raise ValueError(f"{case}: invalid feed or elapsed time")
    fm = case.name in ("FM", "FM_fine")
    if ((m["accepted"] > m["candidates"]).any() or
            (m["candidates"].sum() == 0) != fm or (m["accepted"].sum() == 0) != fm):
        raise ValueError(f"{case}: inconsistent collision counts")
    print(f"{case.name}: {m['seconds'][-FRAMES:].sum()*1e3 / (250*FRAMES):.2f} ms/step "
          f"over 4–5 ms, final inventory {m['inventory'][-1]}")
    return m


def dense_order(table, axes, shape):
    """Index reshaped arrays by physical coordinates, independent of CSV row order."""
    indices = np.ravel_multi_index(tuple(table[k] for k in axes.split()), shape)
    order = np.argsort(indices)
    np.testing.assert_array_equal(indices[order], np.arange(np.prod(shape)))
    return order.reshape(shape)


def read_grid(case, windows):
    """Return [z, r] fields from pooled counts and signed axial velocity sums."""
    t = read_table(case / "grid.csv", "iz ir count")
    order = dense_order(t, "iz ir", (140, 140))
    counts, vz = t["count"][order], t["sum_vz"][order]
    z, r = CENTRE[:, None], CENTRE[None, :]
    gas = (z >= 25) | ((r >= 35) & (r < 50)) | (r >= 60)
    np.testing.assert_array_equal(counts[~gas], 0)
    np.testing.assert_array_equal(vz[counts == 0], 0)
    np.testing.assert_equal(counts.sum(), windows["inventory"][-FRAMES:].sum())
    field = np.ma.array(counts * WEIGHT / (FRAMES * VOLUME * 1e19), mask=~gas)

    # Interpolate n and n*u_z to r=42.5 mm, then pool four cells per 2 mm axial bin.
    def pool(a):
        return (a[:100, 84:86] / VOLUME[84:86]).reshape(25, 4, 2).mean(axis=(1, 2))

    number = pool(counts)
    if (number <= 0).any():
        raise ValueError(f"{case}: empty mid-radius sample")
    return field, number * WEIGHT / (FRAMES * 1e19), pool(vz) / number


def read_vdf(case, windows):
    """Both atoms of each accepted pair contribute to every component before and after."""
    t = read_table(case / "vdf.csv", "region stage component bin count")
    np.testing.assert_array_equal(t["grid_mm"], .25)
    order = dense_order(t, "region stage component bin", (4, 2, 3, 240))
    hist = t["count"][order]
    # G03 counts accepted pairs independently of the histogram. Region 4 is
    # the upstream exterior passage, included only in the whole-domain balance.
    counts = read_table(case / "vdf_pairs.csv", "region pairs")
    all_pairs = counts["pairs"][dense_order(counts, "region", (5,))]
    if all_pairs.sum() != windows["accepted"][-FRAMES:].sum():
        raise ValueError(f"{case}: regional pair counts do not match accepted collisions")
    pairs = all_pairs[:4]
    if (pairs == 0).any():
        raise ValueError(f"{case}: empty plotted collision region")
    totals = np.broadcast_to(2 * pairs[:, None, None], hist.shape[:3])
    if not np.array_equal(hist.sum(axis=-1), totals):
        raise ValueError(f"{case}: VDF sample counts do not match regional pair counts")
    return hist, pairs


def read_results(root):
    windows = {name: check_windows(root / name) for name in (*MODELS, "FM_fine", "VSS_fine")}
    grids = [read_grid(root / name, windows[name]) for name in MODELS]
    fields, density, velocity = zip(*grids)
    hist, pairs = read_vdf(root / "VSS_fine", windows["VSS_fine"])
    paper = np.loadtxt(REFERENCE / "boccelli_profiles.csv", delimiter=",")
    lines = np.loadtxt(REFERENCE / "boccelli_contours.csv", delimiter=",", dtype=np.float32)
    np.testing.assert_array_equal(paper[:, 0], np.arange(51))
    errors = np.abs(np.stack([density, velocity], axis=-1) - paper[1::2, 1:]).mean(axis=1)
    for name, (dn, du) in zip(MODELS, errors):
        print(f"{name}: mean absolute deviation from Fig. 3, n {dn:.3f}e19/m³, u_z {du:.3f} m/s")
    return dict(fields=fields, density=density, velocity=velocity, paper=paper, lines=lines,
                event_hist=hist, event_pairs=pairs, velocity_edges=np.arange(-1200, 1201, 10))


def contour_display(field):
    """Gaussian display copy only. The 1 mm width is in physical space."""
    sigma_mm = 1.0
    half = int(4 * sigma_mm / H)
    weights = np.exp(-0.5 * (np.arange(-half, half+1) * H / sigma_mm)**2)

    def blur(a):
        def convolve(line):
            return np.convolve(np.pad(line, half, mode="edge"), weights, "valid")
        for axis in (0, 1):
            a = np.apply_along_axis(convolve, axis, a)
        return a

    weight = blur((~field.mask).astype(float))
    values = np.divide(blur(field.filled(0)), weight,
                       out=np.zeros_like(weight), where=weight > 0)
    return np.ma.array(values, mask=field.mask)


def contour_plot(a):
    fig, axes = plt.subplots(2, 2, figsize=(11, 7.75), sharex=True, sharey=True)
    fig.subplots_adjust(left=.08, right=.986, top=.895, bottom=.10, hspace=.16, wspace=.085)
    ink, copper = "#1b2934", "#cf5125"
    for ax, model, field in zip(axes.flat, MODELS, a["fields"]):
        field = contour_display(field)
        ax.plot(*a["lines"].T, color=ink, lw=1.4)
        ax.contour(CENTRE, CENTRE, field.T, levels=[1, *LEVELS[::-1]],
                   colors=copper, linewidths=1.05, linestyles="dashed", corner_mask=False)
        for lo in (25, 50):
            ax.add_patch(Rectangle((0, lo), 25, 10, facecolor="#e3e8ec",
                                   edgecolor="#95a5af", lw=.9, zorder=3))
        ax.text(1.5, 52.35, model, va="center", color=ink, size=14, weight="bold")
        # Label the reference curves at the channel mid-radius. The outer
        # 1e19 line has two branches within the paper crop, one on each side.
        mid_z = (2.55102041, 8.39517625, 14.70315399, 23.14471243,
                 29.54545455, 35.20408163, 40.30612245)
        labels = [(x, 42.5, n) for x, n in zip(mid_z, LEVELS)]
        z, r = a["lines"].T
        for side in (r > 52, r < 31):
            i = np.nanargmin(np.where(side, abs(z - 39), np.nan))
            labels.append((z[i], r[i], 1))
        for x, y, value in labels:
            ax.text(x, y, f"{value:g}", color=ink, ha="center", va="center",
                    size=11, weight="semibold", zorder=6,
                    path_effects=[withStroke(linewidth=3.8, foreground="white")])
        ax.set(xlim=(0, 50), ylim=(25, 55), aspect="equal",
               xticks=[0, 10, 20, 25, 30, 40, 50], yticks=[25, 35, 42.5, 50, 55])
        ax.set_yticklabels(["25", "35", "42.5", "50", "55"])
        for spine in ax.spines.values():
            spine.set_color("#778690")
        ax.tick_params(labelsize=10)
    label = r"Simulation, 4–5 ms, Gaussian $\sigma$ = 1 mm"
    fig.legend(handles=[Line2D([], [], color=ink, lw=2, label="Boccelli et al. (2021)"),
                        Line2D([], [], color=copper, lw=2, ls="--", label=label)],
               loc="upper center", frameon=False, ncol=2, fontsize=12)
    fig.text(.53, .926, r"Number density  ($10^{19}$ m$^{-3}$)",
             ha="center", color=ink, size=11)
    fig.supxlabel("Axial position  z  (mm)", x=.53, y=.024)
    fig.supylabel("Radius  r  (mm)", x=.008)
    return fig


def profiles_plot(a):
    """Use the same horizontal scale for both centreline observables."""

    fig, axes = plt.subplots(2, 2, figsize=(11, 4.7), sharex=True,
                             gridspec_kw={"height_ratios": [2.7, 1]})
    fig.subplots_adjust(left=.086, right=.985, bottom=.15, top=.86, hspace=.12, wspace=.25)
    x = a["paper"][:, 0] - 25
    for i, key in enumerate(("density", "velocity")):
        main, diff = axes[:, i]
        ref = a["paper"][:, i + 1]
        for ax in (main, diff):
            ax.axvspan(-25, 0, color="#eef4f8")
            ax.axvline(0, color="#859aaa", lw=1)
            ax.grid(axis="y", color="#d8e1e7", lw=.7)
            ax.spines[["top", "right"]].set_visible(False)
            ax.set(xlim=(-25, 25), xticks=[-25, -15, -5, 0, 5, 15, 25])
        diff.axhline(0, color="#41515e", lw=.8)
        main.plot(x, ref, "--", color="#172431", lw=2, label="Boccelli et al. (2021)", zorder=5)
        styles = (("#bf481d", "o"), ("#167bb4", "s"), ("#7b45ac", "^"), ("#008672", "D"))
        for j, (name, line, (color, marker)) in enumerate(zip(MODELS, a[key], styles)):
            style = dict(color=color, lw=1.55, marker=marker, ms=4.8,
                         mfc="white", mew=1.3, markevery=(j, 4))
            main.plot(x[1::2], line, label=name, **style)
            diff.plot(x[1::2], line - ref[1::2], **style)
        main.set_ylim((0, 15) if i == 0 else (25, 235))
        main.set_ylabel((r"$n$  ($10^{19}$ m$^{-3}$)", r"$u_z$  (m/s)")[i], size=12)
        diff.set_ylabel((r"$\Delta n$  ($10^{19}$ m$^{-3}$)", r"$\Delta u_z$  (m/s)")[i], size=11)
        diff.margins(y=.2)
        for loc, text in ((.25, "Channel"), (.75, "Plume")):
            main.text(loc, .91, text, transform=main.transAxes, ha="center", color="#445f73")
    fig.legend(*axes[0, 0].get_legend_handles_labels(), loc="upper center",
               frameon=False, ncol=5, fontsize=11, columnspacing=2)
    fig.supxlabel("Distance from channel exit  z − 25  (mm)", y=.013, x=.54)
    return fig


def velocity_plot(a):
    """Four regions and three co-located velocity components per accepted collision."""

    ink, muted = "#17374d", "#405e73"
    colors = ("#11688a", "#c4502a")
    styles = ("-", (0, (4, 2.1)))
    regions = [
        ("Channel", 0, 25, 35, 50, "#a9c9da"),
        ("Exit plume", 25, 70, 35, 50, "#b8d1af"),
        ("Inner plume", 25, 70, 0, 35, "#edc596"),
        ("Outer plume", 25, 70, 50, 70, "#c9c2df"),
    ]
    titles = (r"Axial  $v_z$", r"Radial  $v_r$", r"Azimuthal  $v_\theta$")
    edges = a["velocity_edges"]
    hist = a["event_hist"]
    samples = 2 * a["event_pairs"][:, None, None, None]
    pdf = hist * 1e3 / (samples * np.diff(edges))
    negative = hist[..., edges[1:] <= 0].sum(axis=-1) * 100 / samples[..., 0]
    fig = plt.figure(figsize=(12, 9.2))
    fig.text(.023, .951, "Xe velocity distributions before and after collision",
             color=ink, size=17, weight="bold")
    fig.text(.023, .906, "VSS    ·    300 K    ·    0.25 mm grid    ·    4–5 ms    ·    10 m/s bins",
             color=muted, size=12)
    handles = [Line2D([], [], color=c, lw=2.1, ls=s, label=label)
               for c, s, label in zip(colors, styles, ("Before", "After"))]
    handles.append(Line2D([], [], color="#718796", lw=1.4, ls=":", label="Zero velocity"))
    fig.legend(handles=handles, loc="center left", bbox_to_anchor=(.014, .858),
               frameon=False, fontsize=11, ncol=3, columnspacing=1.4, labelcolor=ink)
    fig.text(.024, .812, r"Negative fraction  (before → after)      |      PDF  ($10^{-3}$ s/m)",
             color=muted, size=11.5)
    sketch = fig.add_axes([.811, .832, .17, .154])
    for j, (_, z0, z1, r0, r1, color) in enumerate(regions, 1):
        sketch.add_patch(Rectangle((z0, r0), z1-z0, r1-r0, fc=color, ec="white"))
        sketch.text((z0+z1)/2, (r0+r1)/2, str(j), ha="center", va="center",
                    color=ink, size=10, weight="bold")
    for r, width in ((0, 35), (50, 10)):
        sketch.add_patch(Rectangle((0, r), 25, width, fc="#79848c", ec="white"))
    sketch.set(xlim=(0, 70), ylim=(0, 70), aspect="equal", xticks=[0, 25, 70],
               yticks=[0, 35, 50, 70], xlabel="z (mm)", ylabel="r (mm)")
    sketch.tick_params(labelsize=8, length=2, pad=1)
    sketch.xaxis.labelpad = sketch.yaxis.labelpad = 1
    axes = fig.subplots(4, 3, sharex=True, sharey=True,
                        gridspec_kw={"left": .205, "right": .98, "bottom": .085,
                                     "top": .733, "hspace": .20, "wspace": .13})
    for i, (name, z0, z1, r0, r1, color) in enumerate(regions):
        pos = axes[i, 0].get_position()
        fig.text(.023, pos.y1-.029, f"{i+1}   {name}", color=ink, size=11.6, weight="bold",
                 bbox={"boxstyle": "round,pad=.25", "fc": color, "ec": "none"})
        for k, text in enumerate((f"{z0} ≤ z < {z1} mm", f"{r0} ≤ r < {r1} mm",
                                  f"{a['event_pairs'][i]:,} pairs")):
            fig.text(.023, pos.y1-.059-.029*k, text, color=muted, size=10.5)
        for j, ax in enumerate(axes[i]):
            ax.axvline(0, ymax=.816, color="#718796", lw=1.1, ls=":")
            for stage in (0, 1):
                ax.stairs(pdf[i, stage, j], edges, baseline=None, color=colors[stage],
                          lw=(1.7, 1.55)[stage], ls=styles[stage])
            pre, post = negative[i, :, j]
            ax.text(.031, .945, f"{pre:.1f}% → {post:.1f}%", va="top",
                    transform=ax.transAxes, fontsize=10.5, color=muted)
            ax.set(xlim=(-500, 800), ylim=(0, 8), xticks=[-500, -250, 0, 250, 500, 750],
                   yticks=[0, 2, 4, 6, 8])
            ax.grid(axis="y", color="#dbe4ea", lw=.7)
            ax.spines[["top", "right"]].set_visible(False)
            for side in ("bottom", "left"):
                ax.spines[side].set_color("#8da2b0")
            ax.tick_params(length=2, pad=3, labelsize=9.3, colors=muted)
            if i == 0:
                ax.set_title(titles[j], color=ink, fontsize=13, weight="bold", pad=7)
    fig.supxlabel("Signed velocity  (m/s)", x=.595, y=.016, color=ink, fontsize=12)
    return fig


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="directory containing the six case directories")
    root = parser.parse_args().output
    results = read_results(root)
    out = root / "figures"
    out.mkdir(exist_ok=True)
    for suffix, draw in (("contours", contour_plot), ("profiles", profiles_plot),
                         ("distributions", velocity_plot)):
        fig = draw(results)
        fig.savefig(out / f"xe_flow_{suffix}.png", dpi=180)
        plt.close(fig)
    print(f"PASS: particle balance, collision counts, grid and VDF totals. Figures in {out}")


if __name__ == "__main__":
    main()
