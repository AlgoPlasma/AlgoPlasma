#!/usr/bin/env python3
"""Draw the M01 §2.2 straight cut-cell plan view with Matplotlib.

The figure is a single, to-scale x-y plan view of the straight-wall example
used in §§2.1-2.2 of the M01 embedded-boundary lesson.  It shows the 2 x 2
grid, the wall, the open fragment of the x=10 face, the two full-face centres,
the fragment centroid and the three distances h, Delta y and ell_f.

Run from the repository root:

    python3 docs/scripts/generate_m01_face_plan.py

The script also locates the repository when invoked by absolute path from
another working directory.

The SVG is the document figure; the PNG is a review preview under the ignored
docs/build directory.  The SVG is written deterministically (fixed hash salt,
no date metadata, trailing whitespace stripped) so repeated runs are
byte-identical.
"""

from __future__ import annotations

import math
import os
import re
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path

# Keep Matplotlib's cache out of the repository and avoid a warning when the
# user's default config directory is read-only.  This only affects this run.
os.environ.setdefault(
    "MPLCONFIGDIR", str(Path(tempfile.gettempdir()) / "m01-face-plan-matplotlib")
)

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib import font_manager
from matplotlib.patches import Polygon

PROJECT_ROOT = Path(__file__).resolve().parents[2]
SVG_PATH = (
    PROJECT_ROOT
    / "docs/source/_static/M_Boundary/M01_embedded_boundary/figures/lesson-02/"
    "face-interpolation-plan-python.svg"
)
PNG_PATH = (
    PROJECT_ROOT / "docs/build/m01-figure-review/face-interpolation-plan-python.png"
)

INK = "#111111"
WALL = "#111111"
GRID = "#a6a6a6"
DOMAIN_EDGE = "#c4c4c4"
SOLID = "#dcdcdc"
BLUE = "#1f5fbf"
ORANGE = "#d95f02"
DIM = "#4d4d4d"

# Geometry, in millimetres, taken from the straight-wall example in the text.
H = 10.0
X_FACE = 10.0
Y0 = 5.0
Y1 = 15.0
Y_OPEN_START = 7.0
Y_OPEN_END = 10.0
WALL_SLOPE = 0.5
WALL_INTERCEPT = 2.0
DOMAIN = 20.0


@dataclass(frozen=True)
class Geometry:
    h: float
    x_face: float
    y0: float
    y1: float
    y_open_start: float
    y_open_end: float
    y_f: float
    delta_y: float
    ell_f: float
    eta: float


def compute_geometry() -> Geometry:
    """Return the figure geometry and check all values quoted in the text."""
    wall_at_face = WALL_SLOPE * X_FACE + WALL_INTERCEPT
    geometry = Geometry(
        h=H,
        x_face=X_FACE,
        y0=Y0,
        y1=Y1,
        y_open_start=Y_OPEN_START,
        y_open_end=Y_OPEN_END,
        y_f=0.5 * (Y_OPEN_START + Y_OPEN_END),
        delta_y=0.5 * (Y_OPEN_START + Y_OPEN_END) - Y0,
        ell_f=Y_OPEN_END - Y_OPEN_START,
        eta=1.0 - (0.5 * (Y_OPEN_START + Y_OPEN_END) - Y0) / H,
    )

    checks = {
        "wall crosses x=10 at y=7 mm": (wall_at_face, 7.0),
        "h = y1 - y0 = 10 mm": (geometry.y1 - geometry.y0, 10.0),
        "open fragment starts at the wall": (geometry.y_open_start, wall_at_face),
        "open fragment length ell_f = 3 mm": (geometry.ell_f, 3.0),
        "fragment centroid y_f = 8.5 mm": (geometry.y_f, 8.5),
        "Delta y = y_f - y0 = 3.5 mm": (geometry.delta_y, 3.5),
        "interpolation weight eta = 0.65": (geometry.eta, 0.65),
        "centroid lies inside the open fragment": (
            geometry.y_open_start < geometry.y_f < geometry.y_open_end,
            True,
        ),
        "wall meets the left boundary at y=2 mm": (
            WALL_SLOPE * 0.0 + WALL_INTERCEPT,
            2.0,
        ),
        "wall meets the right boundary at y=12 mm": (
            WALL_SLOPE * DOMAIN + WALL_INTERCEPT,
            12.0,
        ),
    }
    failed = []
    for label, (actual, expected) in checks.items():
        if isinstance(expected, bool):
            ok = actual == expected
        else:
            ok = math.isclose(actual, expected, rel_tol=0.0, abs_tol=1e-9)
        if not ok:
            failed.append(f"{label}: got {actual!r}, expected {expected!r}")
    if failed:
        raise SystemExit("geometry check failed:\n  " + "\n  ".join(failed))
    return geometry


def _double_arrow(ax, x, y_start, y_end, color, *, lw=1.0, scale=8.0):
    """Draw a dimension line with arrowheads exactly at both endpoints."""
    ax.annotate(
        "",
        xy=(x, y_end),
        xytext=(x, y_start),
        arrowprops=dict(
            arrowstyle="<|-|>",
            color=color,
            lw=lw,
            shrinkA=0.0,
            shrinkB=0.0,
            mutation_scale=scale,
        ),
        annotation_clip=False,
        zorder=4,
    )


def register_arial() -> None:
    """Use the actual Arial family, including its italic and bold faces."""
    names = {
        "arial.ttf", "ariali.ttf", "arialbd.ttf", "arialbi.ttf",
        "arial_italic.ttf", "arial_bold.ttf", "arial_bold_italic.ttf",
    }
    candidates = {Path(p) for p in font_manager.findSystemFonts()
                  if Path(p).name.lower() in names}
    windows_fonts = Path("/mnt/c/Windows/Fonts")
    candidates.update(windows_fonts / name for name in names)
    for path in sorted(candidates):
        if path.is_file():
            font_manager.fontManager.addfont(str(path))
    try:
        font_manager.findfont(font_manager.FontProperties(family="Arial"),
                              fallback_to_default=False)
    except ValueError as exc:
        raise SystemExit("Arial is required to regenerate this figure; install the Arial font first.") from exc


def build_figure(geom: Geometry):
    register_arial()
    matplotlib.rcParams.update(
        {
            "font.family": "Arial",
            "font.size": 21.0,
            "mathtext.fontset": "custom",
            "mathtext.rm": "Arial",
            "mathtext.it": "Arial:italic",
            "mathtext.bf": "Arial:bold",
            "mathtext.sf": "Arial",
            "axes.unicode_minus": False,
            "svg.fonttype": "path",
            "svg.hashsalt": "m01-face-interpolation-plan-python",
            "path.simplify": False,
        }
    )

    fig, ax = plt.subplots(figsize=(6.2, 6.30))
    fig.subplots_adjust(left=0.01, right=0.99, bottom=0.01, top=0.99)
    ax.set_xlim(-2.4, 24.7)
    ax.set_ylim(-3.2, 23.0)
    ax.set_aspect("equal", adjustable="box")

    # Solid side below the straight wall.
    solid = Polygon(
        [(0.0, 0.0), (DOMAIN, 0.0), (DOMAIN, WALL_SLOPE * DOMAIN + WALL_INTERCEPT),
         (0.0, WALL_INTERCEPT)],
        closed=True,
        facecolor=SOLID,
        edgecolor="none",
        zorder=0,
    )
    ax.add_patch(solid)

    # 2 x 2 grid: x, y = 0, 10, 20.  The x=0 and y=0 lines are the axes.
    ax.plot([X_FACE, X_FACE], [0.0, DOMAIN], color=GRID, lw=0.8, zorder=1)
    ax.plot([0.0, DOMAIN], [X_FACE, X_FACE], color=GRID, lw=0.8, zorder=1)
    ax.plot([DOMAIN, DOMAIN], [0.0, DOMAIN], color=DOMAIN_EDGE, lw=0.7, zorder=1)
    ax.plot([0.0, DOMAIN], [DOMAIN, DOMAIN], color=DOMAIN_EDGE, lw=0.7, zorder=1)

    # Straight wall y = 0.5 x + 2.
    ax.plot(
        [0.0, DOMAIN],
        [WALL_INTERCEPT, WALL_SLOPE * DOMAIN + WALL_INTERCEPT],
        color=WALL,
        lw=1.7,
        solid_capstyle="butt",
        zorder=3,
    )

    # Open fragment of the x=10 face, y=7..10.
    ax.plot(
        [X_FACE, X_FACE],
        [geom.y_open_start, geom.y_open_end],
        color=ORANGE,
        lw=4.4,
        solid_capstyle="butt",
        zorder=5,
    )

    # Full-face centres (hollow: numerical extension from the solution side)
    # and the centroid of the open fragment.
    ax.plot(
        [X_FACE],
        [geom.y0],
        marker="o",
        markersize=9.0,
        markerfacecolor="white",
        markeredgecolor=BLUE,
        markeredgewidth=1.8,
        linestyle="none",
        zorder=7,
    )
    ax.plot(
        [X_FACE],
        [geom.y1],
        marker="o",
        markersize=9.0,
        markerfacecolor=BLUE,
        markeredgecolor=BLUE,
        markeredgewidth=1.0,
        linestyle="none",
        zorder=7,
    )
    ax.plot(
        [X_FACE],
        [geom.y_f],
        marker="o",
        markersize=8.2,
        markerfacecolor=ORANGE,
        markeredgecolor="white",
        markeredgewidth=1.2,
        linestyle="none",
        zorder=8,
    )

    # Dimensions on the right.  Delta y goes from y0 to y_f and h from y0 to
    # y1.  The y0 extension line is shared by both dimensions and runs from
    # the grid edge to the h arrow; the Delta y text is raised just above it.
    dy_x = 20.25
    h_x = 22.48
    dy_label_x = 21.38
    ext_style = dict(color=DIM, lw=0.7, linestyle=(0, (2.0, 2.0)), zorder=2, clip_on=False)

    ax.plot([DOMAIN, h_x + 0.28], [geom.y0, geom.y0], **ext_style)
    ax.plot([DOMAIN, h_x + 0.28], [geom.y1, geom.y1], **ext_style)
    ax.plot([DOMAIN, dy_x + 0.28], [geom.y_f, geom.y_f], **ext_style)

    _double_arrow(ax, dy_x, geom.y0, geom.y_f, INK, scale=7.0)
    ax.text(
        dy_label_x,
        geom.y_f - 0.8,
        r"$\Delta y=3.5\,\mathrm{mm}$",
        ha="center",
        va="center",
        rotation=90,
        fontsize=21.000,
        color=INK,
        clip_on=False,
    )

    _double_arrow(ax, h_x, geom.y0, geom.y1, INK, scale=7.0)
    ax.text(
        h_x + 0.87,
        0.5 * (geom.y0 + geom.y1),
        r"$h=10\,\mathrm{mm}$",
        ha="center",
        va="center",
        rotation=90,
        fontsize=21.000,
        color=INK,
        clip_on=False,
    )

    # ell_f = 3 mm, measured along the open fragment, offset to its left.
    ell_x = 9.05
    ax.plot(
        [ell_x, X_FACE],
        [geom.y_open_start, geom.y_open_start],
        color=ORANGE,
        lw=0.7,
        linestyle=(0, (2.0, 1.6)),
        zorder=4,
    )
    ax.plot(
        [ell_x, X_FACE],
        [geom.y_open_end, geom.y_open_end],
        color=ORANGE,
        lw=0.7,
        linestyle=(0, (2.0, 1.6)),
        zorder=4,
    )
    _double_arrow(
        ax, ell_x, geom.y_open_start, geom.y_open_end, ORANGE, lw=1.0, scale=6.5
    )
    ax.text(
        ell_x - 0.25,
        0.5 * (geom.y_open_start + geom.y_open_end),
        r"$\ell_f=3\,\mathrm{mm}$",
        ha="right",
        va="center",
        fontsize=21.000,
        color=ORANGE,
    )

    # Point and centroid labels.  All text sits in the white solution region.
    ax.text(
        X_FACE - 0.65,
        geom.y0 - 0.6,
        r"$y_0=5$",
        ha="right",
        va="center",
        fontsize=21.000,
        color=INK,
    )
    ax.text(
        X_FACE + 0.35,
        geom.y0 - 0.75,
        r"$F_0^x$",
        ha="left",
        va="center",
        fontsize=22.050,
        color=BLUE,
    )
    ax.text(
        X_FACE - 0.65,
        geom.y1,
        r"$y_1=15$",
        ha="right",
        va="center",
        fontsize=21.000,
        color=INK,
    )
    ax.text(
        X_FACE + 0.35,
        geom.y1 + 0.85,
        r"$F_1^x$",
        ha="left",
        va="center",
        fontsize=22.050,
        color=BLUE,
    )
    ax.text(
        X_FACE + 0.65,
        geom.y_f + 1.5,
        r"$F_f^x$",
        ha="left",
        va="center",
        fontsize=21.000,
        color=ORANGE,
        bbox={"facecolor": "white", "edgecolor": "none", "pad": 0.7},
    )
    ax.annotate(
        "",
        xy=(X_FACE, geom.y_f),
        xytext=(X_FACE - 0.55, geom.y_f + 2.15),
        arrowprops={"arrowstyle": "-", "color": DIM, "lw": 0.7},
        zorder=4,
    )
    ax.text(
        X_FACE - 0.65,
        geom.y_f + 2.8,
        r"$\mathbf{x}_f,\ y_f=8.5$",
        ha="right",
        va="center",
        fontsize=21.000,
        color=INK,
    )

    # Keep the wall label inside the solid so it clears the enlarged labels.
    ax.text(
        0.65,
        0.45,
        r"$y=0.5x+2$",
        ha="left",
        va="bottom",
        fontsize=18.900,
        color=INK,
    )

    # Axes: black lines at x=0 and y=0, ticks at 0, 10, 20 only.
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.spines["left"].set_position(("data", 0.0))
    ax.spines["bottom"].set_position(("data", 0.0))
    ax.spines["left"].set_bounds(0.0, 21.3)
    ax.spines["bottom"].set_bounds(0.0, 21.3)
    ax.spines["left"].set_linewidth(1.1)
    ax.spines["bottom"].set_linewidth(1.1)
    ax.set_xticks([0.0, 10.0, 20.0])
    ax.set_yticks([0.0, 10.0, 20.0])
    ax.tick_params(
        axis="both",
        which="major",
        direction="out",
        length=3.5,
        width=0.9,
        labelsize=19.95,
        pad=4.0,
        colors=INK,
    )
    ax.text(
        0.25,
        20.65,
        r"$y$ (mm)",
        ha="left",
        va="bottom",
        fontsize=23.100,
        color=INK,
    )
    ax.text(
        15.0,
        -1.9,
        r"$x$ (mm)",
        ha="center",
        va="center",
        fontsize=23.100,
        color=INK,
    )

    ax.set_facecolor("white")
    fig.patch.set_facecolor("white")
    return fig, ax


def _clean_svg(path: Path) -> None:
    """Strip the external DTD reference and trailing whitespace."""
    text = path.read_text(encoding="utf-8")
    text = re.sub(r"<!DOCTYPE svg PUBLIC[^>]*>\s*", "", text, count=1)
    cleaned = "\n".join(line.rstrip() for line in text.splitlines()) + "\n"
    path.write_text(cleaned, encoding="utf-8")


def main() -> int:
    geom = compute_geometry()
    if not (PROJECT_ROOT / "docs").is_dir():
        raise SystemExit(f"could not locate project root from {__file__}")
    SVG_PATH.parent.mkdir(parents=True, exist_ok=True)
    PNG_PATH.parent.mkdir(parents=True, exist_ok=True)

    fig, _ = build_figure(geom)
    metadata = {"Date": None, "Creator": None, "Format": None, "Type": None}
    fig.savefig(SVG_PATH, format="svg", metadata=metadata)
    fig.savefig(PNG_PATH, format="png", dpi=200, metadata={"Software": None})
    plt.close(fig)
    _clean_svg(SVG_PATH)

    print(f"wrote {SVG_PATH}")
    print(f"wrote {PNG_PATH}")
    print(
        "geometry: "
        f"h={geom.h:g} mm, open={geom.y_open_start:g}..{geom.y_open_end:g} mm, "
        f"ell_f={geom.ell_f:g} mm, y_f={geom.y_f:g} mm, "
        f"Delta y={geom.delta_y:g} mm, eta={geom.eta:g}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())

# M01 contribution history (Git author dates; edit times include timezone).
# 2026-11-02 12:19 +08:00 | Zhe Liu | git 89c20eb
# 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
