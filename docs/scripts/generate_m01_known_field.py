#!/usr/bin/env python3
"""Draw the M01 §2.1 straight-wall known-field example with Matplotlib.

The figure is a single, to-scale x-y plan view of the example shared by
§§2.2-2.6 of the M01 embedded-boundary lesson:

* the 10 mm x 10 mm computational square,
* the physical wall y = 0.5 x + 2 (mm), crossing (0, 2) and (10, 7),
* the tan solid below the wall and the green solution region V_i above it,
* an interior wall point B = (6, 5), the inward signed distance xi from B,
  and the outward wall normal n_i^B pointing into the solid.

Run from the repository root:

    python3 docs/scripts/generate_m01_known_field.py

The script also locates the repository when invoked by absolute path from
another working directory.  The SVG is the document figure; the PNG is a
review preview under the ignored docs/build directory.  The SVG is written
deterministically (fixed hash salt, no date metadata, trailing whitespace
stripped) so repeated runs are byte-identical.

The Arial registration is shared with generate_m01_face_plan.py: importing
that module has no figure-generation side effects, and it is not modified.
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
    "MPLCONFIGDIR", str(Path(tempfile.gettempdir()) / "m01-known-field-matplotlib")
)

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.patches import Polygon

# Reuse the sibling generator's Arial registration without modifying it.
sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_m01_face_plan import register_arial  # noqa: E402

PROJECT_ROOT = Path(__file__).resolve().parents[2]
SVG_PATH = (
    PROJECT_ROOT
    / "docs/source/_static/M_Boundary/M01_embedded_boundary/figures/lesson-02/"
    "known-field-example.svg"
)
PNG_PATH = PROJECT_ROOT / "docs/build/m01-figure-review/known-field-example.png"

INK = "#111111"
WALL = "#ad773d"
GRID = "#a6a6a6"
DOMAIN_EDGE = "#c0cdb7"
SOLID = "#eadfc9"
SOLUTION = "#d2e6bf"
SOLUTION_EDGE = "#486e49"
DISTANCE = "#ad773d"
GRID_SIZE = "#397b9c"
NORMAL_COLOR = "#486e49"
DIM = "#4d4d4d"

# Geometry, in millimetres, taken from the straight-wall example in the text.
H = 10.0
WALL_SLOPE = 0.5
WALL_INTERCEPT = 2.0
WALL_X0 = 0.0
WALL_X1 = 10.0
B = (6.0, 5.0)
XI_LENGTH = 3.0

# Inward unit normal (-0.5, 1) / sqrt(1.25); outward is its negative.
NORMAL = (-WALL_SLOPE, 1.0)
NORMAL_LEN = math.hypot(*NORMAL)
N_IN = (NORMAL[0] / NORMAL_LEN, NORMAL[1] / NORMAL_LEN)
N_OUT = (-N_IN[0], -N_IN[1])


@dataclass(frozen=True)
class Geometry:
    wall_y0: float
    wall_y1: float
    b: tuple[float, float]
    p: tuple[float, float]
    n_in: tuple[float, float]
    n_out: tuple[float, float]
    solid_area: float
    solution_area: float
    solution_fraction: float


def _polygon_area(vertices: list[tuple[float, float]]) -> float:
    """Return the unsigned shoelace area of a simple polygon."""
    twice_area = 0.0
    for (x0, y0), (x1, y1) in zip(vertices, vertices[1:] + vertices[:1]):
        twice_area += x0 * y1 - x1 * y0
    return abs(twice_area) / 2.0


def _signed_distance(point: tuple[float, float]) -> float:
    """Signed normal distance in millimetres, positive in the solution."""
    x, y = point
    return (y - WALL_SLOPE * x - WALL_INTERCEPT) / NORMAL_LEN


def compute_geometry() -> Geometry:
    """Return the figure geometry and check every value quoted in the text."""
    wall_y0 = WALL_SLOPE * WALL_X0 + WALL_INTERCEPT
    wall_y1 = WALL_SLOPE * WALL_X1 + WALL_INTERCEPT
    p = (B[0] + XI_LENGTH * N_IN[0], B[1] + XI_LENGTH * N_IN[1])
    solid_vertices = [
        (WALL_X0, 0.0),
        (WALL_X1, 0.0),
        (WALL_X1, wall_y1),
        (WALL_X0, wall_y0),
    ]
    solution_vertices = [
        (WALL_X0, wall_y0),
        (WALL_X1, wall_y1),
        (WALL_X1, H),
        (WALL_X0, H),
    ]
    solid_area = _polygon_area(solid_vertices)
    solution_area = _polygon_area(solution_vertices)

    geom = Geometry(
        wall_y0=wall_y0,
        wall_y1=wall_y1,
        b=B,
        p=p,
        n_in=N_IN,
        n_out=N_OUT,
        solid_area=solid_area,
        solution_area=solution_area,
        solution_fraction=solution_area / (H * H),
    )

    checks = {
        "wall meets x=0 at y=2 mm": (geom.wall_y0, 2.0),
        "wall meets x=10 at y=7 mm": (geom.wall_y1, 7.0),
        "B lies on the wall": (_signed_distance(geom.b), 0.0),
        "inward normal is unit length": (math.hypot(*geom.n_in), 1.0),
        "outward normal is unit length": (math.hypot(*geom.n_out), 1.0),
        "normals are opposite": (
            geom.n_in[0] + geom.n_out[0] + geom.n_in[1] + geom.n_out[1],
            0.0,
        ),
        "inward normal is orthogonal to the wall": (
            geom.n_in[0] * 1.0 + geom.n_in[1] * WALL_SLOPE,
            0.0,
        ),
        "xi(B) = 0 mm": (_signed_distance(geom.b), 0.0),
        "xi(P) = +3 mm into the solution": (_signed_distance(geom.p), 3.0),
        "xi one step outward is negative": (
            _signed_distance(
                (
                    geom.b[0] + 0.01 * geom.n_out[0],
                    geom.b[1] + 0.01 * geom.n_out[1],
                )
            ),
            -0.01,
        ),
        "solid area = 45 mm^2": (geom.solid_area, 45.0),
        "retained area = 55 mm^2": (geom.solution_area, 55.0),
        "area fraction kappa_i = 0.55": (geom.solution_fraction, 0.55),
    }
    failed = []
    for label, (actual, expected) in checks.items():
        if not math.isclose(actual, expected, rel_tol=0.0, abs_tol=1e-9):
            failed.append(f"{label}: got {actual!r}, expected {expected!r}")
    if failed:
        raise SystemExit("geometry check failed:\n  " + "\n  ".join(failed))
    return geom


def build_figure(geom: Geometry):
    register_arial()
    matplotlib.rcParams.update(
        {
            "font.family": "Arial",
            "font.size": 14.5,
            "mathtext.fontset": "custom",
            "mathtext.rm": "Arial",
            "mathtext.it": "Arial:italic",
            "mathtext.bf": "Arial:bold",
            "mathtext.sf": "Arial",
            "axes.unicode_minus": False,
            "svg.fonttype": "path",
            "svg.hashsalt": "m01-known-field-example",
            "path.simplify": False,
        }
    )

    fig, ax = plt.subplots(figsize=(5.65, 5.55))
    fig.subplots_adjust(left=0.01, right=0.99, bottom=0.01, top=0.99)
    ax.set_xlim(-1.32, 11.72)
    ax.set_ylim(-1.42, 11.62)
    ax.set_aspect("equal", adjustable="box")

    # Match the region, wall and distance palette of Lesson 1.
    # Solid below the straight wall.
    solid = Polygon(
        [(WALL_X0, 0.0), (WALL_X1, 0.0), (WALL_X1, geom.wall_y1),
         (WALL_X0, geom.wall_y0)],
        closed=True,
        facecolor=SOLID,
        edgecolor="none",
        zorder=0,
    )
    ax.add_patch(solid)

    # Retained solution region above the wall.
    solution = Polygon(
        [(WALL_X0, geom.wall_y0), (WALL_X1, geom.wall_y1),
         (WALL_X1, H), (WALL_X0, H)],
        closed=True,
        facecolor=SOLUTION,
        edgecolor=SOLUTION_EDGE,
        linewidth=0.7,
        zorder=1,
    )
    ax.add_patch(solution)

    # The square domain boundary; left and bottom are the axes.
    ax.plot([0.0, H, H], [H, H, 0.0], color=DOMAIN_EDGE, lw=0.8, zorder=2)

    # Straight physical wall y = 0.5 x + 2.
    ax.plot(
        [WALL_X0, WALL_X1],
        [geom.wall_y0, geom.wall_y1],
        color=WALL,
        lw=2.0,
        solid_capstyle="butt",
        zorder=4,
    )

    # Crossings of the wall with the left and right cell edges.
    for x, y in ((WALL_X0, geom.wall_y0), (WALL_X1, geom.wall_y1)):
        ax.plot(
            [x],
            [y],
            marker="o",
            markersize=5.2,
            markerfacecolor="white",
            markeredgecolor=WALL,
            markeredgewidth=1.1,
            linestyle="none",
            zorder=6,
        )
    ax.plot([-0.16, 0.0], [geom.wall_y0, geom.wall_y0], color=INK, lw=0.9, zorder=5)
    ax.text(
        -0.27,
        geom.wall_y0,
        r"$2$",
        ha="right",
        va="center",
        fontsize=14.5,
        color=INK,
    )
    ax.plot([WALL_X1, WALL_X1 + 0.16], [geom.wall_y1, geom.wall_y1],
            color=INK, lw=0.9, zorder=5)
    ax.text(
        WALL_X1 + 0.27,
        geom.wall_y1,
        r"$7$",
        ha="left",
        va="center",
        fontsize=14.5,
        color=INK,
    )

    # h = 10 mm dimension above the square.
    dim_y = H + 0.53
    ax.plot([0.0, 0.0], [H, dim_y + 0.20], color=DIM, lw=0.65,
            linestyle=(0, (2.0, 2.0)), zorder=3)
    ax.plot([H, H], [H, dim_y + 0.20], color=DIM, lw=0.65,
            linestyle=(0, (2.0, 2.0)), zorder=3)
    ax.annotate(
        "",
        xy=(H, dim_y),
        xytext=(0.0, dim_y),
        arrowprops=dict(
            arrowstyle="<|-|>",
            color=GRID_SIZE,
            lw=1.0,
            shrinkA=0.0,
            shrinkB=0.0,
            mutation_scale=7.5,
        ),
        annotation_clip=False,
        zorder=7,
    )
    ax.text(
        0.5 * H,
        dim_y + 0.18,
        r"$h=10\,\mathrm{mm}$",
        ha="center",
        va="bottom",
        fontsize=15.0,
        color=GRID_SIZE,
    )

    # Retained region label (universal math only).
    ax.text(
        0.62,
        8.85,
        r"$V_i,\ \kappa_i=0.55$",
        ha="left",
        va="center",
        fontsize=14.5,
        color=NORMAL_COLOR,
    )

    # Interior wall point B and its inward signed-distance arrow.
    ax.plot(
        [geom.b[0]],
        [geom.b[1]],
        marker="o",
        markersize=8.0,
        markerfacecolor=WALL,
        markeredgecolor="white",
        markeredgewidth=1.1,
        linestyle="none",
        zorder=9,
    )
    ax.annotate(
        "",
        xy=geom.p,
        xytext=geom.b,
        arrowprops=dict(
            arrowstyle="-|>",
            color=DISTANCE,
            lw=1.8,
            shrinkA=4.0,
            shrinkB=0.0,
            mutation_scale=11.0,
        ),
        annotation_clip=False,
        zorder=8,
    )
    ax.plot(
        [geom.p[0]],
        [geom.p[1]],
        marker="o",
        markersize=5.0,
        markerfacecolor="white",
        markeredgecolor=DISTANCE,
        markeredgewidth=1.2,
        linestyle="none",
        zorder=9,
    )
    ax.text(
        4.58,
        6.22,
        r"$\xi>0$",
        ha="right",
        va="center",
        fontsize=15.0,
        color=DISTANCE,
        bbox={"facecolor": SOLUTION, "edgecolor": "none", "pad": 0.6},
        zorder=10,
    )
    ax.text(
        6.22,
        5.25,
        r"$B$",
        ha="left",
        va="bottom",
        fontsize=15.0,
        color=WALL,
        zorder=10,
    )
    ax.annotate(
        "",
        xy=(6.06, 5.13),
        xytext=(6.31, 6.88),
        arrowprops={"arrowstyle": "-", "color": DIM, "lw": 0.7,
                    "linestyle": (0, (2.0, 2.0))},
        zorder=7,
    )
    ax.text(
        6.39,
        7.02,
        r"$\xi=0,\ \phi^B=1\,\mathrm{V}$",
        ha="left",
        va="center",
        fontsize=13.8,
        color=WALL,
        zorder=10,
    )

    # Outward wall normal, clearly distinct from the inward xi arrow.
    n_tip = (
        geom.b[0] + 2.25 * geom.n_out[0],
        geom.b[1] + 2.25 * geom.n_out[1],
    )
    ax.annotate(
        "",
        xy=n_tip,
        xytext=geom.b,
        arrowprops=dict(
            arrowstyle="-|>",
            color=NORMAL_COLOR,
            lw=1.4,
            shrinkA=4.0,
            shrinkB=0.0,
            mutation_scale=10.0,
            linestyle=(0, (3.0, 1.8)),
        ),
        annotation_clip=False,
        zorder=8,
    )
    ax.text(
        7.22,
        2.58,
        r"$\mathbf{n}_i^B$",
        ha="left",
        va="center",
        fontsize=15.0,
        color=NORMAL_COLOR,
        zorder=10,
    )

    # Axes: lines at x=0 and y=0, ticks at 0, 5 and 10 only.
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.spines["left"].set_position(("data", 0.0))
    ax.spines["bottom"].set_position(("data", 0.0))
    ax.spines["left"].set_bounds(0.0, H)
    ax.spines["bottom"].set_bounds(0.0, H)
    ax.spines["left"].set_linewidth(1.0)
    ax.spines["bottom"].set_linewidth(1.0)
    ax.set_xticks([0.0, 5.0, 10.0])
    ax.set_yticks([0.0, 5.0, 10.0])
    ax.tick_params(
        axis="both",
        which="major",
        direction="out",
        length=3.2,
        width=0.9,
        labelsize=13.5,
        pad=3.5,
        colors=INK,
    )
    ax.text(
        -1.12,
        0.5 * H,
        r"$y$ (mm)",
        ha="center",
        va="center",
        rotation=90,
        fontsize=15.5,
        color=INK,
    )
    ax.text(
        5.0,
        -0.92,
        r"$x$ (mm)",
        ha="center",
        va="center",
        fontsize=15.5,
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
        f"wall (0,{geom.wall_y0:g})-(10,{geom.wall_y1:g}) mm, "
        f"B={geom.b}, P=({geom.p[0]:.6f},{geom.p[1]:.6f}), "
        f"solid={geom.solid_area:g} mm^2, solution={geom.solution_area:g} mm^2, "
        f"fraction={geom.solution_fraction:g}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())

# M01 contribution history (Git author dates; edit times include timezone).
# 2026-11-02 12:19 +08:00 | Zhe Liu | git 89c20eb
# 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
