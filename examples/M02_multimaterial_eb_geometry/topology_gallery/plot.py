# SPDX-License-Identifier: GPL-3.0-only
"""Draw the Hall and four-material examples from JSON written by the public C++ API."""
import argparse
from collections import Counter, defaultdict
from itertools import pairwise
import json
from pathlib import Path
import subprocess
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
from matplotlib.patches import Circle, Patch, Rectangle, Wedge

INK = "#1d3140"
MATERIAL = {"plasma": "#8bd0cf", "wall": "#e9b17d"}
LEVEL = {0: "#e0e7ee", 1: "#94c4c6", 2: "#5487ae"}
ROLE = {"eb": "#b65639", "opening": "#78c9c1"}
FOUR = {"A": "#8fc8d9", "B": "#edb478", "C": "#9bcba6", "D": "#c2aed6"}
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10, "text.color": INK,
                     "axes.labelcolor": INK, "axes.edgecolor": "#71818b", "axes.titlecolor": INK,
                     "axes.titleweight": "bold", "xtick.color": INK, "ytick.color": INK,
                     "savefig.facecolor": "white", "figure.facecolor": "white"})


def page(title, caption, widths=(1, 1)):
    fig, axes = plt.subplots(1, 2, figsize=(10.4, 5.35), gridspec_kw={"width_ratios": widths})
    fig.subplots_adjust(left=.08, right=.96, top=.75, bottom=.18, wspace=.32)
    fig.text(.08, .93, title, ha="left", size=20, weight="bold")
    fig.text(.08, .86, caption, ha="left", size=10.2, color="#465b68")
    return fig, axes


def finish(fig, out, name, handles=()):
    if handles:
        fig.legend(handles=handles, loc="lower center", bbox_to_anchor=(.5, .01),
                   ncol=len(handles), frameon=False, handlelength=1.5, columnspacing=2)
    fig.savefig(out / name, dpi=170)
    plt.close(fig)


def key(color, label):
    return Patch(facecolor=color, edgecolor="none", label=label)


def meridional(ax, cells, colors, field, grid):
    # One angular sector per material tile intersects this fixed meridional half-plane.
    for cell in cells:
        if cell["sector"] != 0:
            continue
        r0, r1 = (v/1000 for v in cell["r_um"])
        z0, z1 = (v/1000 for v in cell["z_um"])
        ax.add_patch(Rectangle((r0, z0), r1-r0, z1-z0, facecolor=colors[cell[field]],
                               edgecolor="#51697a" if grid else "none", lw=.7, antialiased=grid))
    ax.set(xlim=(0, 70), ylim=(0, 70), xlabel="Radius r (mm)", ylabel="Height z (mm)",
           xticks=[0, 20, 35, 50, 70], yticks=[0, 12.5, 25, 50, 70], aspect="equal")


def disk(ax, tiles, colors, field, grid=False):
    # Each wedge uses the original host sector and radial bounds exported with its cell or face.
    for tile in tiles:
        r0, r1 = (v/1000 for v in tile["r_um"])
        j, n = tile["sector"], tile["sectors"]
        ax.add_patch(Wedge((0, 0), r1, 360*j/n, 360*(j+1)/n, width=r1-r0,
                           facecolor=colors[tile[field]], edgecolor="#eae7df" if grid else "none",
                           linewidth=.55, antialiased=grid))
    ax.add_patch(Circle((0, 0), 70, fill=False, edgecolor=INK, lw=.8))
    ax.set(xlim=(-73, 73), ylim=(-73, 73), xlabel="x (mm)", ylabel="y (mm)",
           xticks=[-70,-35,0,35,70], yticks=[-70,-35,0,35,70], aspect="equal")


def hall_figures(data, out):
    cells, faces = data["cells"], data["interfaces"]
    fig, (side, end) = page("Hall channel materials",
                            "Original level set on a full-turn cylindrical grid, from the axis to r = 70 mm.")
    meridional(side, cells, MATERIAL, "material", False)
    side.set_title("Meridional section", loc="left")
    side.annotate("Outlet", xy=(51, 25), xytext=(50, 36), color=INK,
                  arrowprops={"arrowstyle": "-", "color": INK, "lw": .9})
    disk(end, [c for c in cells if c["z_um"][0] < 20000 < c["z_um"][1]], MATERIAL, "material")
    end.set_title("Transverse section at z = 20 mm", loc="left")
    finish(fig, out, "hall_materials.png", [key(MATERIAL[m], m.capitalize()) for m in MATERIAL])

    outlet = [f for f in faces if f["z_um"] == 25000]
    counts = Counter(f["role"] for f in outlet)
    fig, (side, end) = page("Active mesh levels and the Hall outlet",
                            f"At z = 25 mm, ML0 meets ML2 across {len(outlet)} physical pieces. Each retains its ML1 source.")
    meridional(side, cells, LEVEL, "level", True)
    side.set_title("Active cells in a meridional section", loc="left")
    for level in LEVEL:
        band = [c["z_um"] for c in cells if c["level"] == level]
        middle = (min(v[0] for v in band) + max(v[1] for v in band)) / 2000
        side.text(17.5, middle, f"ML{level}", ha="center", va="center", weight="bold",
                  bbox={"facecolor": LEVEL[level], "edgecolor": "none", "pad": 1.3})
    disk(end, outlet, ROLE, "role", True)
    end.set_title("Looking down on the outlet face", loc="left")
    finish(fig, out, "hall_levels.png",
           [key(ROLE["eb"], f"Wall cap (EB), {counts['eb']} pieces"),
            key(ROLE["opening"], f"Plasma opening, {counts['opening']} pieces")])


def hall_mg_figure(data, out):
    cells = {(c["level"], c["id"]): c for c in data["cells"]}
    # Use the memberships returned by MG for both the section and the bar counts.
    groups = []
    for body in data["mg_bodies"]:
        roots = [cells[tuple(address)] for address in body["active_roots"]]
        bottom = [c for c in roots if c["z_um"][0] == 0]
        r0 = min(c["r_um"][0] for c in bottom)/1000
        r1 = max(c["r_um"][1] for c in bottom)/1000
        groups.append((r0, r1, body, roots))
    groups.sort(key=lambda group: group[0])
    fig, (side, bars) = page("Hall topology in one MG cell",
                             f"{len(groups)} material fragments inherited from {len(cells)} active ML fragments. "
                             f"The MG step used {data['mg_evaluations']} level-set evaluations.")
    display_cells, colors, labels = [], {}, []
    for row, (r0, r1, body, roots) in enumerate(groups):
        fid = body["id"]
        colors[fid] = MATERIAL[body["material"]]
        display_cells.extend(dict(cell, coarse_id=fid) for cell in roots)
        if body["material"] == "plasma":
            label, x, z = "Plasma", 35, 47
        else:
            label, x, z = "Inner wall" if r0 == 0 else "Outer wall", (r0+r1)/2, 12.5
        labels.append(label)
        side.text(x, z, f"{label}\n#{fid}", ha="center", va="center", weight="bold", size=9)
        counts = Counter(c["level"] for c in roots)
        left = 0
        for level, color in LEVEL.items():
            count = counts[level]
            if count:
                bars.barh(row, count, left=left, height=.55, color=color)
                bars.text(left+count/2, row, str(count), ha="center", va="center")
                left += count
        bars.annotate(str(left), (left, row), xytext=(5, 0), textcoords="offset points",
                      va="center", weight="bold")
    meridional(side, display_cells, colors, "coarse_id", False)
    side.set_title("One coarse cell in the r–z section", loc="left")
    bars.set(yticks=range(len(labels)), yticklabels=labels, xlabel="Number of active fragments",
             xlim=(0, max(len(g[3]) for g in groups)*1.16))
    bars.invert_yaxis()
    bars.spines[["top", "right", "left"]].set_visible(False)
    bars.tick_params(axis="y", length=0)
    bars.set_title("Source level of each fragment", loc="left")
    finish(fig, out, "hall_mg.png", [key(color, f"ML{level}") for level, color in LEVEL.items()])


def face_figure(data, bodies, openings, out):
    columns = data["columns"]
    face_material = {f["id"]: bodies[f["ends"][0]]["material"] for f in openings}
    polygons, colors = [], []
    candidates = defaultdict(list)

    def vertices(col):
        roots = col["roots"]
        return [0, *sorted((roots["p"], roots["q"])), 1]

    def draw_strip(x0, z0, x1, z1, ids):
        for j, face in enumerate(ids):
            polygons.append([(x0,z0[j]), (x1,z1[j]), (x1,z1[j+1]), (x0,z0[j+1])])
            colors.append(FOUR[face_material[face]])

    for c in columns:
        edges = vertices(c)
        for j, fid in enumerate(c["openings_bottom_to_top"]):
            candidates[fid].append((c["y"], (edges[j]+edges[j+1])/2, edges[j+1]-edges[j]))
    for lft, rgt in pairwise(columns):
        x0, x1 = lft["y"], rgt["y"]
        a, b = vertices(lft), vertices(rgt)
        ids0, ids1 = lft["openings_bottom_to_top"], rgt["openings_bottom_to_top"]
        if ids0 == ids1:
            draw_strip(x0, a, x1, b, ids0)
        else:
            # Interpolate only the drawn intersection of the two sampled line segments.
            # The band IDs on each side came from separate finite-face queries in C++.
            d0 = lft["roots"]["p"] - lft["roots"]["q"]
            d1 = rgt["roots"]["p"] - rgt["roots"]["q"]
            if d0*d1 >= 0:
                raise ValueError("Unexplained change of face label in display data")
            t = d0/(d0-d1)
            x = x0 + (x1-x0)*t
            z = (1-t)*lft["roots"]["p"] + t*rgt["roots"]["p"]
            pinch = [0,z,z,1]
            draw_strip(x0, a, x, pinch, ids0)
            draw_strip(x, pinch, x1, b, ids1)

    fig, (ax, info) = page("Four materials on a shared grid face",
                           "Two Cartesian cells meet at x = 15/32 m. Each colored region is one C++ opening.", (1.3, .82))
    ax.add_collection(PolyCollection(polygons, facecolors=colors, edgecolors="none", antialiaseds=False))
    y = [c["y"] for c in columns]
    for name, style in [("p","--"), ("q","-")]:
        ax.plot(y, [c["roots"][name] for c in columns], color=INK, lw=1.5, ls=style)
    for fid, opts in candidates.items():
        cy = sum(v[0] for v in opts)/len(opts)
        x, z, _ = max(opts, key=lambda v: min(v[2]/2, v[0], 1-v[0]) - .12*abs(v[0]-cy))
        ax.text(x, z, face_material[fid], ha="center", va="center", size=11, weight="bold")
    ax.set(xlabel="y (m)", ylabel="z (m)", xlim=(0,1), ylim=(0,1), aspect="equal")
    ax.set_title("Five distinct openings", loc="left")
    info.set_axis_off()
    info.text(.02, .96, "Material rules", fontsize=13, weight="bold", transform=info.transAxes)
    for j, (name, signs) in enumerate([("A","p < 0,   q < 0"),("B","p < 0,   q > 0"),
                                        ("C","p > 0,   q < 0"),("D","p > 0,   q > 0")]):
        at = .82 - .12*j
        info.add_patch(Rectangle((.02,at-.028),.07,.058, transform=info.transAxes, color=FOUR[name]))
        info.text(.125,at, name+"     "+signs, va="center", transform=info.transAxes)
    for j, (label, style) in enumerate([("p = 0  (plane)", "--"), ("q = 0  (curved sheet)", "-")]):
        at = .31-.10*j
        info.plot([.02,.17], [at,at], transform=info.transAxes, color=INK, lw=1.5, ls=style)
        info.text(.21,at,label,transform=info.transAxes,va="center")
    left = columns[0]["openings_bottom_to_top"][1]
    right = columns[-1]["openings_bottom_to_top"][1]
    info.text(.02, .055, f"B openings: #{left} (left), #{right} (right)", fontsize=9.5, transform=info.transAxes)
    finish(fig, out, "four_materials.png")


def graph_figure(data, bodies, openings, out):
    eb_faces = [f for f in data["faces"] if f["role"] == "eb"]
    fig, (ax, pairs) = page("Fragment and material connections",
                            f"{len(bodies)} native fragments, {len(openings)} shared-face openings and {len(eb_faces)} material-interface faces.")
    pos = {}
    grouped = defaultdict(list)
    for fid, body in bodies.items():
        grouped[body["cell"], body["material"]].append(fid)
    for (cell, mat), ids in grouped.items():
        for k, fid in enumerate(sorted(ids)):
            pos[fid] = (cell, 3-"ABCD".index(mat) + (k-(len(ids)-1)/2)*.46)
    for face in openings:
        a, b = sorted((pos[i] for i in face["ends"]))
        ax.plot([a[0],b[0]], [a[1],b[1]], color="#617684", lw=1.5, zorder=1)
        ax.text(.28, .72*a[1]+.28*b[1]+.04, f"#{face['id']}", va="bottom", ha="center", fontsize=8,
                bbox={"facecolor":"white","edgecolor":"none","pad":.25})
    for fid, (x, y) in pos.items():
        mat = bodies[fid]["material"]
        ax.scatter(x,y,s=260,c=FOUR[mat],edgecolors=INK,linewidths=.7,zorder=3)
        ax.text(x,y,mat,ha="center",va="center",weight="bold",size=9)
        ax.annotate(f"#{fid}", (x,y), xytext=((-15 if x==0 else 15),0), textcoords="offset points",
                    ha="right" if x==0 else "left", va="center", size=8.5)
    ax.text(0,-.50,"Left cell",ha="center",weight="bold")
    ax.text(1,-.50,"Right cell",ha="center",weight="bold")
    ax.set(xlim=(-.33,1.33),ylim=(-.75,3.45)); ax.set_axis_off()
    ax.set_title("One link per shared opening", loc="left")

    # Count the stored two-sided EB faces by material pair. No graph is built in Python.
    adj = Counter(tuple(sorted(bodies[i]["material"] for i in f["ends"])) for f in eb_faces)
    xy = {"A":(0,0), "B":(1,0), "C":(0,1), "D":(1,1)}
    for (a,b), count in adj.items():
        x,y = xy[a]; xx,yy = xy[b]
        pairs.plot([x,xx],[y,yy],color="#526979",lw=1.8)
        pairs.text((x+xx)/2,(y+yy)/2,str(count),ha="center",va="center",size=11,weight="bold",
                   bbox={"facecolor":"white","edgecolor":"none","pad":2})
    for mat,(x,y) in xy.items():
        pairs.scatter(x,y,s=620,c=FOUR[mat],edgecolors=INK,linewidths=.9,zorder=3)
        pairs.text(x,y,mat,ha="center",va="center",weight="bold")
    pairs.text(.5,-.30,"Number on a link = original EB faces",ha="center",fontsize=9)
    pairs.set(xlim=(-.35,1.35),ylim=(-.48,1.28),aspect="equal"); pairs.set_axis_off()
    pairs.set_title("EB faces by material pair", loc="left")
    finish(fig,out,"four_material_graph.png")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="M02 CMake build directory")
    parser.add_argument("output", type=Path, help="directory for the JSON data and PNG figures")
    args = parser.parse_args()
    build, out = args.build.resolve(), args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    def read_case(executable, stem, *parameters):
        result = subprocess.run([build/executable,*parameters], check=True,
                                stdout=subprocess.PIPE, text=True)
        parsed = json.loads(result.stdout)
        (out/(stem+".json")).write_text(result.stdout, encoding="utf-8")
        return parsed
    hall = read_case("hall_levels_example", "hall_levels")
    four = read_case("four_materials_example", "four_materials")
    read_case("hall_channel_case", "hall_cartesian", "4", "4", "4")
    hall_figures(hall,out)
    hall_mg_figure(hall,out)
    bodies = {f["id"]:f for f in four["fragments"]}
    openings = [f for f in four["faces"] if f["role"] == "opening"]
    face_figure(four,bodies,openings,out)
    graph_figure(four,bodies,openings,out)
    original_plot = Path(__file__).resolve().parents[1]/"hall_channel"/"plot.py"
    subprocess.run([sys.executable, original_plot, out/"hall_cartesian.json"], check=True)
    print(f"Saved six figures and three C++ data files in {out}")


if __name__ == "__main__":
    main()

# 2026-12-07 12:20 +08:00 | Kunpeng Zhong | create (Codex-assisted)
# 2026-12-07 12:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
