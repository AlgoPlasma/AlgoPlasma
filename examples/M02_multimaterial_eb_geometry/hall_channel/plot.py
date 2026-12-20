"""Render the C++ point queries, and draw only connections present in its snapshot."""

import itertools
import json
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection
from matplotlib.colors import BoundaryNorm, ListedColormap
from matplotlib.lines import Line2D
from matplotlib.patches import Patch, Rectangle
from mpl_toolkits.mplot3d.art3d import Line3DCollection
import numpy as np


COLORS = {"p": "#529fb4", "w": "#edc99d", "0": "#22303c", "?": "#a3a4aa"}
NAMES = {"p": "Plasma", "w": "Wall", "0": "Certified zero", "?": "Unresolved"}
CMAP = ListedColormap(list(COLORS.values()))
NORM = BoundaryNorm(np.arange(5) - 0.5, CMAP.N)
CELL_OUTLINE = "#a22f43"
LINK_COLORS = {False: "#647989", True: "#ac3d2c"}


def pixels(section):
    rows = section["rows"]
    table = {c: i for i, c in enumerate(COLORS)}
    return np.array([[table[c] for c in row] for row in rows])


def draw_section(ax, section, edges, cell):
    image = pixels(section)
    vertical = 1 if section["plane"] == "xy" else 2
    x, v = edges[0], edges[vertical]
    ax.imshow(image, origin="lower", extent=(x[0], x[-1], v[0], v[-1]),
              interpolation="nearest", aspect="equal", cmap=CMAP, norm=NORM)
    if len(x) <= 33:
        ax.vlines(x[1:-1], v[0], v[-1], color="#384954", lw=0.5, alpha=0.35)
    if len(v) <= 33:
        ax.hlines(v[1:-1], x[0], x[-1], color="#384954", lw=0.5, alpha=0.35)
    if cell is not None:
        i, j = cell[0], cell[vertical]
        ax.add_patch(Rectangle((x[i], v[j]), x[i+1] - x[i], v[j+1] - v[j],
                               fill=False, edgecolor=CELL_OUTLINE, linewidth=1.7))
    ax.set(xlabel="x (mm)", ylabel=("y" if vertical == 1 else "z") + " (mm)")
    at = section["at_m"] * 1000
    ax.set_title(f"Transverse section at z = {at:.4g} mm" if vertical == 1
                 else f"Axial section at y = {at:.4g} mm", loc="left")


def draw_cube(ax, sections, edges):
    limits = [(axis[0], axis[-1]) for axis in edges]
    for axis in range(3):
        fixed = [i for i in range(3) if i != axis]
        for a, b in itertools.product(limits[fixed[0]], limits[fixed[1]]):
            line = np.empty((3, 2))
            line[axis], line[fixed[0]], line[fixed[1]] = limits[axis], a, b
            ax.plot(*line, color="#59666e", lw=0.8)
    for i, s in enumerate(sections):
        image = pixels(s)
        x = np.linspace(*limits[0], image.shape[1] + 1)
        y = np.linspace(*limits[1], image.shape[0] + 1)
        xx, yy = np.meshgrid(x, y)
        zz = np.full_like(xx, s["at_m"] * 1000)
        rgba = CMAP(NORM(image))
        rgba[:, :, 3] = 1.0 if i == 0 else 0.40
        ax.plot_surface(xx, yy, zz, facecolors=rgba, shade=False,
                        linewidth=0, antialiased=False, rstride=1, cstride=1)
    ax.set(xlabel="x (mm)", ylabel="y (mm)", zlabel="z (mm)",
           xlim=limits[0], ylim=limits[1], zlim=limits[2])
    ax.set_box_aspect([hi - lo for lo, hi in limits])
    ax.view_init(elev=22, azim=-52)
    ax.grid(False)
    heights = " and ".join(f"{s['at_m'] * 1000:.4g}" for s in sections)
    ax.set_title(f"Transverse sections at z = {heights} mm", loc="left")


def draw_connections(ax, graph):
    """Each point on the right is one original two-sided face, including distinct openings."""
    fragments, links = graph["fragments"], graph["links"]
    rows = {f["id"]: y for f, y in zip(fragments, np.linspace(0, 1, len(fragments) + 2)[1:-1])}
    for y, face in zip(np.linspace(0, 1, len(links) + 2)[1:-1], links):
        color = "#ad503a" if face["eb"] else "#66787e"
        for end in face["ends"]:
            ax.plot([0, 1], [rows[end], y], c=color, lw=0.8, alpha=0.55)
        ax.scatter(1, y, c=color, s=14, zorder=3)
        if len(links) <= 3:
            label = "EB face" if face["eb"] else "Grid face"
            ax.annotate(f"{label} #{face['face']}", (1, y), xytext=(-2, 9),
                        textcoords="offset points", ha="right", fontsize=9)
    for f in fragments:
        ax.scatter(0, rows[f["id"]], color=COLORS["p" if f["material"] == "plasma" else "w"],
                   s=24, edgecolor="#34434a", linewidth=0.4, zorder=3)
        if len(fragments) <= 3:
            ax.annotate(f"{f['material'].capitalize()} #{f['id']}", (0, rows[f["id"]]),
                        xytext=(2, 9), textcoords="offset points", fontsize=9)
    ax.set(xlim=(-.15, 1.15), ylim=(-.08, 1.08), yticks=[], xticks=[0, 1],
           xticklabels=["Fragments", "Two-sided faces"])
    ax.set_title("Native connectivity", loc="left")
    ax.set_box_aspect(1)
    ax.spines[:].set_visible(False)


def draw_grid_graph(ax, graph, shape):
    """Place nodes by physical cell. Every line is one face exported by C++."""
    cells = defaultdict(list)
    for fragment in graph["fragments"]:
        cells[tuple(fragment["cell"])].append(fragment)
    points = {}
    colors = []
    for cell, fragments in cells.items():
        for k, fragment in enumerate(sorted(fragments, key=lambda f: (f["material"], f["id"]))):
            xyz = np.array(cell, dtype=float)
            if len(fragments) > 1:
                # Display offsets separate fragments in the same cell; they are not centroids.
                angle = 2 * np.pi * k / len(fragments)
                xyz[:2] += .25 * np.array([np.cos(angle), np.sin(angle)])
            points[fragment["id"]] = xyz
            colors.append(COLORS["p" if fragment["material"] == "plasma" else "w"])

    by_pair = defaultdict(list)
    for face in graph["links"]:
        by_pair[tuple(sorted(face["ends"]))].append(face)
    segments = {False: [], True: []}
    for (i, j), faces in by_pair.items():
        a, b = points[i], points[j]
        if len(faces) == 1:
            segments[faces[0]["eb"]].append([a, b])
            continue
        # Draw separate openings between the same two fragments as separate paths.
        direction = b - a
        lateral = np.cross(direction, np.eye(3)[np.argmin(np.abs(direction))])
        lateral /= np.linalg.norm(lateral)
        for offset, face in zip(np.linspace(-.16, .16, len(faces)), faces):
            segments[face["eb"]].append([a, (a + b) / 2 + offset * lateral, b])
    for eb, lines in segments.items():
        if lines:
            ax.add_collection3d(Line3DCollection(lines, colors=LINK_COLORS[eb],
                                                 linewidths=1.4 if eb else .75,
                                                 alpha=.92 if eb else .48))
    coords = np.array(list(points.values())).T
    ax.scatter(*coords, c=colors, s=max(5, 23 - max(shape)), edgecolors="#34434a",
               linewidths=.35, depthshade=False)
    for size, set_lim, set_ticks in zip(shape, (ax.set_xlim, ax.set_ylim, ax.set_zlim),
                                        (ax.set_xticks, ax.set_yticks, ax.set_zticks)):
        set_lim(-.5, size - .5)
        set_ticks(np.unique(np.linspace(0, size - 1, min(size, 4), dtype=int)))
    ax.set(xlabel="i", ylabel="j", zlabel="k")
    ax.set_box_aspect(shape)
    ax.view_init(elev=18, azim=-57)
    ax.grid(False)
    ax.set_title(f"Fragment graph by cell (i, j, k)\n{len(points)} fragments · "
                 f"{len(graph['links'])} two-sided faces", loc="left")


def draw_layer(ax, layer, edges):
    graph, k = layer["graph"], layer["lower"][2]
    fragments, links = graph["fragments"], graph["links"]
    cells = [tuple(f["cell"]) for f in fragments]
    if len(set(cells)) != len(cells):
        draw_connections(ax, graph)
    else:
        # Cell centres position the nodes. Only the face records in C++ supply lines.
        centers = [(e[:-1] + e[1:]) / 2 for e in edges[:2]]
        xy = {f["id"]: (centers[0][cell[0]], centers[1][cell[1]])
              for f, cell in zip(fragments, cells)}
        ax.add_collection(LineCollection([[xy[a], xy[b]] for a, b in (link["ends"] for link in links)],
                                         colors="#566c75", linewidths=1.1))
        points = np.array(list(xy.values())).reshape(-1, 2)
        ax.scatter(points[:, 0], points[:, 1], s=36, edgecolors="#34434a", linewidths=.6,
                   c=[COLORS["p" if f["material"] == "plasma" else "w"] for f in fragments], zorder=3)
        ax.set(xlim=edges[0][[0, -1]], ylim=edges[1][[0, -1]], xlabel="x (mm)", ylabel="y (mm)",
               aspect="equal")
    lo, hi = edges[2][k:k+2]
    ax.set_title(f"Connected fragments above the outlet\nz = {lo:g}–{hi:g} mm", loc="left")
    ax.text(.5, -.20, f"{len(fragments)} fragments  ·  {len(links)} two-sided faces",
            ha="center", transform=ax.transAxes, fontsize=9)


def render(path):
    result = json.loads(path.read_text())
    edges = [1000 * np.asarray(axis, dtype=float) for axis in result["edges_m"]]
    transverse = [s for s in result["sections"] if s["plane"] == "xy"]
    axial = next(s for s in result["sections"] if s["plane"] == "xz")
    graph = result["graph"]
    local = result.get("local", {})
    cell = local["lower"] if local.get("kind") == "cell" else None
    show_full_graph = graph is not None and (cell is None or local.get("graph") is None)
    show_graph = graph is not None or local.get("graph") is not None
    fig = plt.figure(figsize=(14 if show_graph else 9.6, 6.9), layout="constrained")
    ratios = [1.5, 1, 1] if show_graph else [1.5, 1]
    layout = fig.add_gridspec(2, len(ratios), width_ratios=ratios)
    draw_cube(fig.add_subplot(layout[:, 0], projection="3d"), transverse, edges)
    draw_section(fig.add_subplot(layout[0, 1]), transverse[0], edges, cell)
    draw_section(fig.add_subplot(layout[1, 1]), axial, edges, cell)
    if local.get("kind") == "cell" and local.get("graph") is not None:
        ax = fig.add_subplot(layout[:, 2])
        draw_connections(ax, local["graph"])
        ax.set_title(f"Native connectivity in cell {tuple(local['lower'])}", loc="left")
    elif show_full_graph:
        draw_grid_graph(fig.add_subplot(layout[:, 2], projection="3d"), graph, result["shape"])
    elif local.get("graph") is not None:
        draw_layer(fig.add_subplot(layout[:, 2]), local, edges)
    shape = " × ".join(str(n) for n in result["shape"])
    status = "Full-domain topology published" if graph is not None else "Full-domain topology unavailable"
    fig.suptitle(f"Hall thruster channel  |  {shape} cells\nMaterial point queries  ·  {status}",
                 fontsize=14)
    used = set("".join(row for s in result["sections"] for row in s["rows"]))
    legend = [Patch(facecolor=c, label=NAMES[k]) for k, c in COLORS.items() if k in used]
    if show_full_graph:
        legend.extend(Line2D([], [], color=LINK_COLORS[eb], label=label)
                      for eb, label in [(False, "Ordinary opening"), (True, "EB face")])
    if cell is not None:
        legend.append(Patch(facecolor="none", edgecolor=CELL_OUTLINE, label="Selected cell"))
    fig.legend(handles=legend, loc="outside lower center", ncols=len(legend), frameon=False)
    output = path.with_suffix(".png")
    fig.savefig(output, dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    render(Path(sys.argv[1]))

# 2026-12-01 18:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 18:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 18:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 18:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 23:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
