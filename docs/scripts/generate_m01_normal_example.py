#!/usr/bin/env python3
"""Draw the M01 2.3 wall-normal stencil on its Cartesian grid.

Grid spacing is 10 mm and the wall is y = 0.5*x + 2 mm, as in section 2.1.
The wall point B=(6,5) mm has inward normal (-0.5,1)/sqrt(1.25).
Its intersections with the horizontal grid-center lines y=15,25 mm are
P1=(1,15) and P2=(-4,25) mm. Their distances and potential values are
computed from this geometry, rather than assigned independently.
"""
from __future__ import annotations
import math
import os
from pathlib import Path
import re
import tempfile

os.environ.setdefault("MPLCONFIGDIR", str(Path(tempfile.gettempdir()) / "m01-normal-example-mpl"))
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon, Rectangle
from generate_m01_face_plan import register_arial

ROOT = Path(__file__).resolve().parents[2]
SVG = ROOT / "docs/source/_static/M_Boundary/M01_embedded_boundary/figures/lesson-02/normal-gradient-example.svg"
PNG = ROOT / "docs/build/m01-figure-review/normal-gradient-example.png"
GREEN = "#486e49"
SOLUTION = "#d2e6bf"
SOLID = "#eadfc9"
WALL = "#ad773d"
POTENTIAL = "#397b9c"
GUIDE = "#9aa88e"
INK = "#222222"


def geometry():
    h = 10.0
    b = (6.0, 5.0)
    norm = math.sqrt(1.25)
    inward = (-0.5/norm, 1.0/norm)
    points = tuple((b[0]-0.5*(y-b[1]), y) for y in (15.0, 25.0))
    distances = tuple(math.dist(b, p) for p in points)
    phi = lambda d_mm: 1.0 + 100.0*(d_mm*1e-3) + 1e4*(d_mm*1e-3)**2
    potentials = tuple(phi(d) for d in distances)
    d1, d2 = (d*1e-3 for d in distances)
    v1, v2 = potentials
    length_mm = math.hypot(h, 0.5*h)
    outward = ((d2/d1)*(1.0-v1)-(d1/d2)*(1.0-v2))/(d2-d1)
    integral = -(length_mm*1e-3)*outward
    assert points == ((1.0,15.0),(-4.0,25.0))
    assert math.isclose(distances[0], h*norm, abs_tol=1e-12)
    assert math.isclose(distances[1], 2*distances[0], abs_tol=1e-12)
    for p, d in zip(points, distances):
        assert math.isclose((p[1]-0.5*p[0]-2.0)/norm, d, abs_tol=1e-12)
    assert math.isclose(v1,3.368033988749895,abs_tol=1e-12)
    assert math.isclose(v2,8.23606797749979,abs_tol=1e-12)
    assert math.isclose(outward,-100.0,abs_tol=1e-10)
    assert math.isclose(integral,1.118033988749895,abs_tol=1e-12)
    return b, points, inward, distances, potentials, length_mm, outward, integral


def normal_dimension(ax, b, p, offset, label):
    tangent = (1/math.sqrt(1.25),0.5/math.sqrt(1.25))
    shift = tuple(-offset*t for t in tangent)
    q0 = tuple(b[i]+shift[i] for i in range(2))
    q1 = tuple(p[i]+shift[i] for i in range(2))
    for a, z in ((b,q0),(p,q1)):
        ax.plot([a[0],z[0]],[a[1],z[1]],color=WALL,lw=0.6,ls=(0,(2,3)),alpha=0.75,zorder=3)
    ax.annotate("",xy=q1,xytext=q0,
                arrowprops={"arrowstyle":"<|-|>","color":WALL,"lw":1.05,
                            "shrinkA":0,"shrinkB":0,"mutation_scale":7.5},zorder=5)
    mid = ((q0[0]+q1[0])/2-0.65,(q0[1]+q1[1])/2)
    ax.text(*mid,label,color=WALL,fontsize=18,rotation=-63.43495,
            ha="right",va="center",bbox={"facecolor":SOLUTION,"edgecolor":"none","pad":0.3},zorder=7)


def main():
    b, points, inward, distances, potentials, length_mm, outward, integral = geometry()
    register_arial()
    matplotlib.rcParams.update({
        "font.family":"Arial","font.size":16,
        "mathtext.fontset":"custom","mathtext.rm":"Arial",
        "mathtext.it":"Arial:italic","mathtext.bf":"Arial:bold",
        "mathtext.sf":"Arial","svg.fonttype":"path",
        "svg.hashsalt":"m01-normal-gradient-example","axes.unicode_minus":False,
    })
    fig, ax = plt.subplots(figsize=(5.7,6.15))
    fig.subplots_adjust(left=0.01,right=0.99,bottom=0.01,top=0.99)
    ax.set(xlim=(-24.5,15),ylim=(-9.2,34),aspect="equal")
    ax.axis("off")
    # Nine actual h=10 mm Cartesian cells and the retained side of the wall.
    ax.add_patch(Polygon([(-20,0),(-4,0),(10,7),(10,30),(-20,30)],
                         closed=True,facecolor=SOLUTION,edgecolor="none",zorder=0))
    ax.add_patch(Polygon([(-4,0),(10,0),(10,7)],
                         closed=True,facecolor=SOLID,edgecolor="none",zorder=0))
    for x in (-20,-10,0,10):
        ax.plot([x,x],[0,30],color=GUIDE,lw=0.7,zorder=1)
    for y in (0,10,20,30):
        ax.plot([-20,10],[y,y],color=GUIDE,lw=0.7,zorder=1)
    # Highlight the original [0,10] x [0,10] cell and its physical EB segment.
    ax.add_patch(Rectangle((0,0),10,10,fill=False,ec=GREEN,lw=1.5,zorder=2))
    ax.plot([-4,10],[0,7],color=WALL,lw=1.0,zorder=3)
    ax.plot([0,10],[2,7],color=WALL,lw=2.8,solid_capstyle="butt",zorder=4)

    # Horizontal lines through the grid centers supply the two interpolation stencils.
    for y in (15,25):
        ax.plot([-20,10],[y,y],color=POTENTIAL,lw=0.85,ls=(0,(4,3)),alpha=0.8,zorder=2)
    for y in (5,15,25):
        for x in (-15,-5,5):
            ax.plot(x,y,marker="o",ms=3.8,mfc=INK if y>5 else "#7d8874",
                    mec="none",zorder=4)
    # Normal line, interpolation positions, and their corresponding potentials.
    tip = (b[0]+27*inward[0],b[1]+27*inward[1])
    ax.plot([b[0],tip[0]],[b[1],tip[1]],color=WALL,lw=1.15,ls=(0,(4,3)),zorder=4)
    for p in points:
        ax.plot(*p,marker="o",ms=7.3,mfc="white",mec=POTENTIAL,mew=1.3,zorder=8)
    ax.plot(*b,marker="s",ms=7.2,mfc=WALL,mec="white",mew=0.7,zorder=8)
    # Labels sit between grid rows; light boxes keep guides from crossing the text.
    for p, text, pos in (
        (points[0],r"$\phi_1^I=3.368034\,\mathrm{V}$",(0.1,18.1)),
        (points[1],r"$\phi_2^I=8.236068\,\mathrm{V}$",(-3.0,28.1)),
        (b,r"$\phi^B=1\,\mathrm{V}$",(6.0,10.6)),
    ):
        ax.annotate(text,xy=p,xytext=pos,fontsize=14.8,color=WALL if p==b else POTENTIAL,
                    ha="left",va="center",arrowprops={"arrowstyle":"-","color":GUIDE,"lw":0.65},
                    bbox={"facecolor":"white","edgecolor":"none","pad":0.35},zorder=10)
    normal_dimension(ax,b,points[0],4.0,r"$d_1$")
    normal_dimension(ax,b,points[1],8.0,r"$d_2$")
    # Outward direction is into the solid, opposite to the dashed inward normal.
    out_tip = (b[0]-5*inward[0],b[1]-5*inward[1])
    ax.annotate("",xy=out_tip,xytext=b,
                arrowprops={"arrowstyle":"-|>","color":GREEN,"lw":1.3,
                            "shrinkA":3,"shrinkB":0,"mutation_scale":9},zorder=6)
    ax.text(10.6,1.0,r"$\mathbf{n}_i^B$",color=GREEN,fontsize=18,ha="left",va="center")
    ax.text(11.2,6.0,r"$A_i^B$",color=WALL,fontsize=16,ha="left",va="center")
    # Axis values expose the grid geometry used for d1 and d2.
    for x in (-20,-10,0,10):
        ax.text(x,-0.95,str(x),fontsize=11.5,ha="center",va="top",color=INK)
    for y in (0,10,20,30):
        ax.text(-21.1,y,str(y),fontsize=11.5,ha="right",va="center",color=INK)
    ax.text(-23.5,15,r"$y$ (mm)",fontsize=13,rotation=90,ha="center",va="center")
    ax.text(-16,-3.8,r"$x$ (mm)",fontsize=13,ha="left",va="top")
    ax.annotate("",xy=(10,-3.5),xytext=(0,-3.5),
                arrowprops={"arrowstyle":"|-|","color":POTENTIAL,"lw":1.0,"shrinkA":0,"shrinkB":0})
    ax.text(5,-4.2,r"$h=10\,\mathrm{mm}$",fontsize=14,color=POTENTIAL,ha="center",va="top")
    ax.text(-5,-7.1,r"$|A_i^B|=11.1803\,\mathrm{mm}$",fontsize=16,color=WALL,ha="center",va="center")
    SVG.parent.mkdir(parents=True,exist_ok=True)
    PNG.parent.mkdir(parents=True,exist_ok=True)
    fig.savefig(SVG,metadata={"Date":None})
    fig.savefig(PNG,dpi=200)
    plt.close(fig)
    s=re.sub(r"<!DOCTYPE svg PUBLIC[^>]*>\s*","",SVG.read_text(),count=1)
    s=s.replace("<defs>",'<title>Wall-normal interpolation on a three by three Cartesian grid</title>'
                '<desc>Grid spacing is 10 mm. The wall point is B=(6,5) mm. The inward '
                'normal intersects the grid-center lines y=15 and y=25 mm at (1,15) '
                'and (-4,25) mm, giving distances 11.18034 and 22.36068 mm and potentials '
                '3.368034 and 8.236068 V. Green denotes solution, tan solid. Filled dots '
                'are grid centers and open blue circles are interpolation locations.</desc>\n <defs>',1)
    SVG.write_text("\n".join(line.rstrip() for line in s.splitlines())+"\n")
    print(f"Wrote {SVG}\nWrote {PNG}")
    print(f"d(mm)={distances}; phi(V)={potentials}; gradient={outward}; integral={integral}")
    return 0


if __name__=="__main__":
    raise SystemExit(main())

# M01 contribution history (Git author dates; edit times include timezone).
# 2026-11-02 12:19 +08:00 | Zhe Liu | git 89c20eb
# 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
