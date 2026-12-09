# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""03 — Field samples, exit separatrix, wall samples and mirror diagnostics.

Coordinates are in millimetres and magnetic fields in tesla. The original
separatrix continuation and field-line integration are preserved.
"""
from __future__ import annotations

import csv
import json
import math
from dataclasses import asdict, dataclass
from math import ceil, hypot, isfinite
from pathlib import Path
from typing import Callable

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import brentq

from geometry import DEFAULT_DESIGN, Domain


AXIS_SEARCH_OFFSETS_MM = (-3.0, 40.0)


RADIAL_STEP_MM = 0.05


FIRST_RADIUS_MM = 0.05


ROOT_WINDOW_MM = 0.5


def bracket_roots(function, low, high, intervals):
    coordinates = np.linspace(low, high, intervals + 1)
    values = [float(function(float(x))) for x in coordinates]
    if not np.isfinite(values).all():
        raise ValueError("Non-finite FEMM values encountered while bracketing a root")
    roots = []
    for a, b, fa, fb in zip(coordinates[:-1], coordinates[1:], values[:-1], values[1:]):
        if fa == 0:
            roots.append(float(a))
        elif fa * fb < 0:
            roots.append(float(brentq(function, float(a), float(b), xtol=1e-8)))
    if values[-1] == 0:
        roots.append(float(coordinates[-1]))
    return [x for i, x in enumerate(roots) if i == 0 or abs(x - roots[i - 1]) > 1e-6]


def normalized_flux(femm_instance, r_mm, z_mm):
    # Phi/(pi*r^2) has units T, is well scaled near the axis, and has the
    # same roots as Phi for r>0. FEMM accepts mm, while the area uses m².
    return float(femm_instance.mo_geta(float(r_mm), float(z_mm))) / (np.pi * (r_mm * 1e-3) ** 2)


def root_near(femm_instance, r_mm, previous_z, search_bounds):
    lower, upper = search_bounds
    lo, hi = max(lower, previous_z - ROOT_WINDOW_MM), min(upper, previous_z + ROOT_WINDOW_MM)
    roots = bracket_roots(lambda z: normalized_flux(femm_instance, r_mm, z), lo, hi, 12)
    if not roots:
        raise ValueError(f"No zero-flux root near z={previous_z:.6f} mm at r={r_mm:.6f} mm")
    if len(roots) != 1:
        raise ValueError(f"Ambiguous zero-flux branch at r={r_mm:.6f} mm: {len(roots)} roots in continuation window")
    # A unique root is required so a nearby branch is not silently selected.
    root = min(roots, key=lambda z: abs(z - previous_z))
    if abs(root - previous_z) >= ROOT_WINDOW_MM * 0.95:
        raise ValueError(f"Zero-flux branch may have jumped at r={r_mm:.6f} mm")
    return root


def extract_exit_separatrix(femm_instance, output_dir, magnet_exit_z_mm, ceramic_radius_mm=9.0, refinement_bounds_mm=None, domain_z_mm=(-180., 370.)):
    """Read the supplied open FEMM solution; export results to output_dir."""
    output_dir = Path(output_dir)
    magnet_exit_z_mm = float(magnet_exit_z_mm)
    ceramic_radius_mm = float(ceramic_radius_mm)
    if ceramic_radius_mm <= FIRST_RADIUS_MM:
        raise ValueError("Ceramic radius must exceed the first sampled radius")
    axis_search_z_mm = (max(domain_z_mm[0]+0.001, magnet_exit_z_mm + AXIS_SEARCH_OFFSETS_MM[0]),
                        min(domain_z_mm[1]-0.001, magnet_exit_z_mm + AXIS_SEARCH_OFFSETS_MM[1]))
    femm_instance.mo_smooth("on")
    axis_roots = bracket_roots(lambda z: femm_instance.mo_getb(0.0, z)[1],
                               *axis_search_z_mm, intervals=240)
    if len(axis_roots) != 1:
        raise ValueError(f"Expected one exit-axis zero in {axis_search_z_mm}, found {axis_roots}; revise range")
    z0 = axis_roots[0]
    if refinement_bounds_mm is not None:
        _, _, refine_z_min, refine_z_max = refinement_bounds_mm
        if not refine_z_min < z0 < refine_z_max:
            raise ValueError(f"Final axis zero z0={z0:.6f} mm outside refinement [{refine_z_min:.6f}, {refine_z_max:.6f}] mm")
    radii = np.linspace(FIRST_RADIUS_MM, ceramic_radius_mm,
                        int(round((ceramic_radius_mm - FIRST_RADIUS_MM) / RADIAL_STEP_MM)) + 1)
    rows = []
    z_prev = z0
    for r in radii:
        z = root_near(femm_instance, float(r), z_prev, axis_search_z_mm)
        flux = float(femm_instance.mo_geta(float(r), z))
        br, bz = femm_instance.mo_getb(float(r), z)
        rows.append((float(r), float(z), flux, float(br), float(bz)))
        z_prev = z
    zc = rows[-1][1]
    intersection_note = ("交点在陶瓷出口下游，为壁面圆柱延长线交点。" if zc > magnet_exit_z_mm
                         else "交点不在陶瓷出口下游；是否位于实体壁面仍需确认壁面上游边界。")
    br_c, bz_c = rows[-1][3], rows[-1][4]
    if np.hypot(br_c, bz_c) <= 1e-12:
        raise ValueError("Magnetic field at r=rc is too small to define the tangent angle")
    # Angle of the field line to the radial normal of the r=rc cylinder.
    alpha_field_deg = float(np.degrees(np.arctan2(abs(bz_c), abs(br_c))))
    theta_field_deg = 90.0 - alpha_field_deg
    slope_field = float(bz_c / br_c) if abs(br_c) > 1e-12 else None
    # Probe the discrete zero-flux branch close to, but not on, the axis.
    probe_r = 0.001
    z_probe = root_near(femm_instance, probe_r, z0, axis_search_z_mm)
    z_all = np.array([z0] + [row[1] for row in rows])
    i_max, i_min = int(np.argmax(z_all)), int(np.argmin(z_all))
    r_all = np.array([0.0] + [row[0] for row in rows])
    report = {
        "method": "FEMM numerical solution; Bz smoothed on axis; continuous zero total flux branch",
        "femm_mo_geta": "axisymmetric total flux Phi=2*pi*psi, Wb",
        "axis_search_z_mm": list(axis_search_z_mm), "ceramic_radius_mm": ceramic_radius_mm,
        "z0_smoothed_axis_bz_zero_mm": z0, "zc_radius_cylinder_mm": zc,
        "rc_Br_smoothed_T": br_c, "rc_Bz_smoothed_T": bz_c,
        "rc_dz_dr_from_smoothed_field": slope_field,
        "rc_angle_to_radial_normal_from_smoothed_field_deg": alpha_field_deg,
        "rc_angle_to_cylinder_wall_from_smoothed_field_deg": theta_field_deg,
        "endpoint_difference_z0_minus_zc_mm": z0 - zc,
        "sampled_span_including_separate_axis_z0_mm": float(z_all.max() - z_all.min()),
        "sampled_min_z_mm": float(z_all[i_min]), "sampled_min_r_mm": float(r_all[i_min]),
        "sampled_max_z_mm": float(z_all[i_max]), "sampled_max_r_mm": float(r_all[i_max]),
        "first_traced_radius_mm": FIRST_RADIUS_MM, "radial_step_mm": float(radii[1] - radii[0]),
        "requested_radial_step_mm": RADIAL_STEP_MM,
        "near_axis_probe_radius_mm": probe_r, "near_axis_probe_zero_flux_z_mm": z_probe,
        "probe_minus_smoothed_axis_z0_mm": z_probe - z0,
        "max_abs_flux_residual_Wb": max(abs(row[2]) for row in rows),
        "magnet_exit_z_mm": magnet_exit_z_mm,
        "actual_ceramic_exit_z_mm": magnet_exit_z_mm,
        "intersection_downstream_of_ceramic_exit": zc > magnet_exit_z_mm,
        "caution": "The ceramic exit is flush with the magnet downstream end; compare z_c to this exit. "
                   "Smoothed Bz zero and discrete zero-flux branch need not meet at the axis; "
                   "sampled span includes the separate axis zero and is mesh dependent.",
    }
    with (output_dir / "separatrix_points.csv").open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["r_mm", "z_mm", "total_flux_Phi_Wb", "Br_smoothed_T", "Bz_smoothed_T"])
        writer.writerows(rows)
    text = (f"出口磁分界线计算结果（FEMM 数值解）\n"
            f"轴线 Bz 零点 z0（平滑磁场）：{z0:.6f} mm\n"
            f"r={ceramic_radius_mm:g} mm 圆柱面零磁通交点 zc：{zc:.6f} mm\n"
            f"轴线零点与交点之差 z0-zc：{z0-zc:.6f} mm\n"
            f"取样轴向跨度 max(z)-min(z)：{report['sampled_span_including_separate_axis_z0_mm']:.6f} mm\n"
            f"r=rc 处磁场 Br={br_c:.9f} T，Bz={bz_c:.9f} T（FEMM 平滑磁场）\n"
            f"按磁场方向估计：相对圆柱壁径向法线的锐角：{alpha_field_deg:.6f} 度\n"
            f"按磁场方向估计：相对圆柱壁面的锐角：{theta_field_deg:.6f} 度\n"
            f"离轴分支在 r={probe_r:g} mm 的零磁通位置：{z_probe:.6f} mm\n"
            f"该位置与平滑轴线零点之差：{z_probe-z0:+.6f} mm\n\n"
            "注意：跨度由有限个离轴取样点及单独求得的轴线零点计算。"
            "近轴磁通与平滑磁场不完全一致，结果需要网格与采样收敛检查。\n"
            f"陶瓷出口与末级磁环端面齐平：z={magnet_exit_z_mm:.6f} mm；zc−出口={zc-magnet_exit_z_mm:+.6f} mm。\n"
            f"{intersection_note}\n")
    (output_dir / "磁分界面结果.txt").write_text(text, encoding="utf-8")
    fig, ax = plt.subplots(figsize=(7.2, 5.2))
    ax.plot([row[1] for row in rows], [row[0] for row in rows], label="Zero-flux branch (r > 0)")
    ax.scatter([z0], [0], marker="x", s=65, color="black", label="Axis Bz=0 (smoothed)", zorder=5)
    ax.scatter([zc], [ceramic_radius_mm], s=35, color="tab:red", label=f"r = {ceramic_radius_mm:g} mm intersection", zorder=5)
    ax.axhline(ceramic_radius_mm, linestyle=":", color="gray", linewidth=1, label=f"r = {ceramic_radius_mm:g} mm cylinder")
    ax.axvline(magnet_exit_z_mm, linestyle="--", color="gray", linewidth=1, label="Magnet / ceramic exit")
    ax.set(xlabel="Axial coordinate z (mm)", ylabel="Radial coordinate r (mm)",
           title="Exit separatrix from FEMM flux (axes scaled independently)")
    ax.grid(True, alpha=0.25)
    ax.legend(fontsize=8, loc="best")
    fig.tight_layout()
    fig.savefig(output_dir / "exit_separatrix.png", dpi=180)
    plt.close(fig)
    print(f"Exit axis Bz zero z0 = {z0:.6f} mm; r={ceramic_radius_mm:g} mm flux-zero zc = {zc:.6f} mm")
    print(f"Sampled full axial span = {report['sampled_span_including_separate_axis_z0_mm']:.6f} mm; "
          f"z0 - zc = {z0-zc:.6f} mm")
    print(f"At rc: angle to wall normal = {alpha_field_deg:.6f} deg; to wall = {theta_field_deg:.6f} deg")
    print(f"Near-axis flux branch at r={probe_r:g} mm differs from smoothed axis zero by {z_probe-z0:+.6f} mm")
    if abs(z_probe-z0) > 0.005:
        print("WARNING: Near-axis difference exceeds 0.005 mm; inspect and reconverge the mesh.", flush=True)
    four_outputs = (f"推力器出口磁分界线：四项结果\n"
                    f"1. 轴线磁零点 z0（FEMM 平滑 Bz=0）：{z0:.6f} mm\n"
                    "2. 分界线形态：见 separatrix_points.csv 和 exit_separatrix.png；轴线零点单独记录。\n"
                    f"3. 原始离轴采样点与轴线零点的轴向跨度 H：{report['sampled_span_including_separate_axis_z0_mm']:.6f} mm\n"
                    f"4. r=rc={ceramic_radius_mm:g} mm 交点 zc：{zc:.6f} mm；按 FEMM 平滑磁场方向估计，"
                    f"相对壁面径向法线夹角 alpha={alpha_field_deg:.6f} 度；"
                    f"相对轴向壁面夹角 theta={theta_field_deg:.6f} 度。\n\n"
                    f"陶瓷出口与磁环端面齐平，z={magnet_exit_z_mm:.6f} mm；zc−出口={zc-magnet_exit_z_mm:+.6f} mm。{intersection_note}"
                    "FEMM 离散磁通分支与平滑 Bz 零点可能有近轴偏差；请结合网格收敛检查。\n")
    (output_dir / "磁分界线四项参数.txt").write_text(four_outputs, encoding="utf-8")
    return report


Field = Callable[[float, float], tuple[float, float]]


@dataclass(frozen=True)
class TraceOptions:
    seed_r_mm: float = 4.5
    seed_z_mm: float = DEFAULT_DESIGN.magnet3_midpoint_mm
    # Wall approached from channel side; this is NOT the ceramic interior.
    wall_r_mm: float = 9.0
    exit_z_mm: float = DEFAULT_DESIGN.ceramic_exit_mm
    domain_z_min_mm: float = Domain().z_min_mm
    domain_z_max_mm: float = Domain().z_max_mm
    # Numerical guard for closed or exceptionally long field lines; hitting
    # it is unresolved, not a valid computational-boundary termination.
    max_path_mm: float = 2000.0
    max_step_mm: float = 0.1
    sample_step_mm: float = 0.05
    abs_tol_mm: float = 1e-6
    rel_tol: float = 1e-7
    null_threshold_T: float = 1e-7
    # Do not label a branch upstream/downstream when initial Bz is negligible.
    min_axial_fraction: float = 1e-5


def femm_field(femm_module) -> Field:
    """Adapter to pyFEMM's currently open, solved magnetic problem."""
    def field(r_mm: float, z_mm: float) -> tuple[float, float]:
        values = femm_module.mo_getb(float(r_mm), float(z_mm))
        if values is None or len(values) < 2:
            raise RuntimeError(f"FEMM field unavailable at ({r_mm}, {z_mm}) mm")
        return float(values[0]), float(values[1])
    return field


def _vector(field: Field, r: float, z: float, opt: TraceOptions) -> tuple[float, float, float]:
    # Clamp only to the radial tracking limit and actual computational-domain
    # bounds during RK trial steps. Do not clamp z at the ceramic exit.
    r = min(max(float(r), 0.0), opt.wall_r_mm)
    z = min(max(float(z), opt.domain_z_min_mm), opt.domain_z_max_mm)
    br, bz = map(float, field(r, z))
    mag = hypot(br, bz)
    if not all(map(isfinite, (br, bz, mag))):
        raise ValueError(f"Non-finite field at r={r}, z={z} mm")
    return br, bz, mag


def _trace(field: Field, opt: TraceOptions, sign: float, b0: float) -> dict:
    def rhs(_s, y):
        br, bz, mag = _vector(field, y[0], y[1], opt)
        # The null event terminates the calculation; floor the denominator for
        # a trial step so the ODE does not divide by zero before event handling.
        denominator = max(mag, opt.null_threshold_T)
        return sign * np.array([br, bz]) / denominator

    def wall(_s, y):
        return opt.wall_r_mm - y[0]

    def axis(_s, y):
        return y[0]

    def domain_upstream(_s, y):
        return y[1] - opt.domain_z_min_mm

    def domain_downstream(_s, y):
        return opt.domain_z_max_mm - y[1]

    def null(_s, y):
        return _vector(field, y[0], y[1], opt)[2] - opt.null_threshold_T

    events = (wall, axis, domain_upstream, domain_downstream, null)
    event_names = ("radial_boundary", "axis", "domain_upstream", "domain_downstream", "weak_field")
    for event in events:
        event.terminal = True
        event.direction = -1

    sol = solve_ivp(
        rhs, (0.0, opt.max_path_mm), (opt.seed_r_mm, opt.seed_z_mm),
        events=events, dense_output=True, max_step=opt.max_step_mm,
        atol=opt.abs_tol_mm, rtol=opt.rel_tol,
    )
    if not sol.success:
        raise RuntimeError(f"Field-line integration failed: {sol.message}")
    termination = "max_path"
    for name, found in zip(event_names, sol.t_events):
        if len(found):
            termination = name
            break
    length = float(sol.t[-1])
    # The user selected r=9 as a stopping condition even beyond the exit. Only
    # the segment 0<=z<=exit is the physical channel inner wall; its exterior
    # extension is a virtual radial boundary and must never be called ceramic.
    if termination == "radial_boundary":
        z_endpoint = float(sol.y[1, -1])
        termination = "wall" if 0.0 <= z_endpoint <= opt.exit_z_mm else "radius_limit"
    # Sampling is bounded independently from the integrator's mesh. Endpoints
    # are included. Repeat with finer sample_step_mm before trusting extrema.
    sample_s = np.linspace(0.0, length, max(2, ceil(length / opt.sample_step_mm) + 1))
    coords = sol.sol(sample_s)
    fields = np.asarray([_vector(field, r, z, opt) for r, z in coords.T])
    mags = fields[:, 2]
    imax, imin = int(np.argmax(mags)), int(np.argmin(mags))
    # A weak-field, axis, or length stop is reported but is not treated as an
    # accepted comparison endpoint without the caller's topology review.
    usable = termination in {"wall", "radius_limit", "domain_upstream", "domain_downstream"}
    path = [{"s_mm": float(s), "r_mm": float(r), "z_mm": float(z),
             "Br_T": float(v[0]), "Bz_T": float(v[1]), "B_T": float(v[2])}
            for s, (r, z), v in zip(sample_s, coords.T, fields)]
    return {
        "usable": usable,
        "termination": termination,
        "length_mm": length,
        "endpoint": {"r_mm": float(coords[0, -1]), "z_mm": float(coords[1, -1])},
        "B_max_T": float(mags[imax]),
        "B_max_location": {"r_mm": float(coords[0, imax]), "z_mm": float(coords[1, imax])},
        "B_min_T": float(mags[imin]),
        "B_min_location": {"r_mm": float(coords[0, imin]), "z_mm": float(coords[1, imin])},
        "ratio_to_seed": float(mags[imax] / b0) if usable else None,
        "sample_step_mm": opt.sample_step_mm,
        "path": path,
    }


def compute_mirrors(field: Field, options: TraceOptions | None = None) -> dict:
    """Trace both branches and report ratios, endpoints, and sampled paths.

    Branch labels describe initial axial direction at the seed only; they do
    not claim that a particle reaches the anode or exits the thruster. Check
    actual termination and topology when comparing candidates. If Bz is too
    small at the seed, the branch labels are ambiguous and ValueError is raised.
    """
    opt = options or TraceOptions()
    if not (0 < opt.seed_r_mm < opt.wall_r_mm and
            opt.domain_z_min_mm < opt.seed_z_mm < opt.domain_z_max_mm and
            0.0 < opt.seed_z_mm < opt.exit_z_mm):
        raise ValueError("Seed must lie inside the channel and computational domain")
    if not opt.domain_z_min_mm < 0.0 < opt.exit_z_mm < opt.domain_z_max_mm:
        raise ValueError("Channel must lie strictly inside the axial computational domain")
    if min(opt.max_path_mm, opt.max_step_mm, opt.sample_step_mm,
           opt.null_threshold_T, opt.abs_tol_mm, opt.rel_tol) <= 0:
        raise ValueError("Integration parameters must be positive")
    br0, bz0, b0 = _vector(field, opt.seed_r_mm, opt.seed_z_mm, opt)
    if b0 <= opt.null_threshold_T:
        raise ValueError("Seed lies in weak field; mirror definition unavailable")
    if abs(bz0) / b0 < opt.min_axial_fraction:
        raise ValueError("Seed Bz is too small to classify upstream/downstream")
    down_sign = 1.0 if bz0 > 0 else -1.0
    return {
        "definition": "max |B| from common seed to physical wall, r=9 limit or domain boundary / |B(seed)|",
        "options": asdict(opt),
        "seed": {"r_mm": opt.seed_r_mm, "z_mm": opt.seed_z_mm,
                 "Br_T": br0, "Bz_T": bz0, "B_T": b0},
        "upstream": _trace(field, opt, -down_sign, b0),
        "exit_side": _trace(field, opt, down_sign, b0),
    }


def collect_metrics(field, *, wall_r_mm=9.0, wall_z_start_mm=0.0,
                    wall_z_end_mm=16.0, wall_step_mm=0.1,
                    seed_r_mm=4.5, seed_z_mm=DEFAULT_DESIGN.magnet3_midpoint_mm,
                    exit_z_mm=DEFAULT_DESIGN.ceramic_exit_mm,
                    domain_z_min_mm=Domain().z_min_mm, domain_z_max_mm=Domain().z_max_mm):
    """Return JSON-safe magnetic metrics, wall rows and both sampled paths.

    field(r_mm,z_mm) returns (Br_T,Bz_T). The user-selected radial tracking
    boundary is r=9 mm even downstream; its exterior extension is virtual.
    Branch labels describe initial axial direction; endpoint type is retained.
    """
    n = round((wall_z_end_mm-wall_z_start_mm)/wall_step_mm)
    if (not math.isclose(n*wall_step_mm, wall_z_end_mm-wall_z_start_mm, abs_tol=1e-9)
            or n <= 0):
        raise ValueError("The wall range must divide evenly into positive steps")
    wall = []
    for i in range(n+1):
        z = wall_z_start_mm + (wall_z_end_mm-wall_z_start_mm)*i/n
        br, bz = map(float, field(wall_r_mm, z))
        if not math.isfinite(br) or not math.isfinite(bz):
            raise ValueError(f"Nonfinite wall field at z={z:g} mm")
        wall.append({"z_mm": z, "r_mm": wall_r_mm,
                     "Br_T": br, "Bz_T": bz, "B_T": math.hypot(br, bz)})
    opt = TraceOptions(seed_r_mm=seed_r_mm, seed_z_mm=seed_z_mm,
                       wall_r_mm=wall_r_mm, exit_z_mm=exit_z_mm,
                       domain_z_min_mm=domain_z_min_mm, domain_z_max_mm=domain_z_max_mm)
    mirror = compute_mirrors(field, opt)
    up, down = mirror["upstream"], mirror["exit_side"]
    metrics = {
        "schema": "femm5-hempt-magnetic-metrics-v1",
        "B0_T": mirror["seed"]["B_T"],
        "Rm_up": up["ratio_to_seed"],
        "Rm_exit": down["ratio_to_seed"],
        "upstream_termination": up["termination"],
        "exit_termination": down["termination"],
        "upstream_usable": up["usable"], "exit_usable": down["usable"],
        "wall_z_mm": [row["z_mm"] for row in wall],
        "wall_B_T": [row["B_T"] for row in wall],
        "wall_r_mm": wall_r_mm, "wall_step_mm": wall_step_mm,
        "reference_r_mm": seed_r_mm, "reference_z_mm": seed_z_mm,
        "exit_z_mm": exit_z_mm,
        "units": {"length": "mm", "B": "T", "mirror_ratio": "dimensionless"},
        "mirror_definition": "max |B| from seed to first boundary / |B(seed)|",
        "upstream_endpoint": up["endpoint"], "exit_endpoint": down["endpoint"],
        "upstream_B_max_T": up["B_max_T"], "exit_B_max_T": down["B_max_T"],
        "upstream_B_min_T": up["B_min_T"], "exit_B_min_T": down["B_min_T"],
        "trace_options": mirror["options"],
    }
    return metrics, wall, {"upstream": up["path"], "exit": down["path"]}


def _csv(path, rows):
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def extract_magnetic_metrics(femm_instance, output_dir, *,
                             seed_z_mm=DEFAULT_DESIGN.magnet3_midpoint_mm,
                             exit_z_mm=DEFAULT_DESIGN.ceramic_exit_mm,
                             domain_z_min_mm=Domain().z_min_mm, domain_z_max_mm=Domain().z_max_mm):
    """Query and save magnetic metrics while the FEMM solution is open."""
    out = Path(output_dir)
    if not out.is_dir():
        raise ValueError("Output directory must already exist")
    def field(r,z):
        values = femm_instance.mo_getb(float(r), float(z))
        if values is None or len(values) < 2:
            raise ValueError(f"FEMM field unavailable at ({r:g}, {z:g}) mm")
        return float(values[0]), float(values[1])
    metrics, wall, paths = collect_metrics(field, seed_z_mm=seed_z_mm, exit_z_mm=exit_z_mm,
                                          domain_z_min_mm=domain_z_min_mm,
                                          domain_z_max_mm=domain_z_max_mm)
    _csv(out/"upstream_wall_field.csv", wall)
    for name, rows in paths.items():
        _csv(out/f"mirror_{name}_path.csv", rows)
    (out/"magnetic_metrics.json").write_text(
        json.dumps(metrics, indent=2, ensure_ascii=False, allow_nan=False)+"\n",
        encoding="utf-8")
    return metrics


def extract_field_grid(femm_instance, design, output_dir, body_step_mm=0.5):
    """Sample channel fields and compute the volume-weighted body parallelity J."""
    exit_z = design.ceramic_exit_mm
    rs = np.linspace(0.0, design.ceramic_radius_mm, 19)
    zs = np.linspace(0.0, exit_z, int(np.ceil(exit_z / 0.5)) + 1)
    rows = []
    for z in zs:
        for r in rs:
            br, bz = map(float, femm_instance.mo_getb(float(r), float(z)))
            b = math.hypot(br, bz)
            if not all(map(math.isfinite, (br, bz, b))):
                raise ValueError('Non-finite field grid sample')
            rows.append({'r_mm': float(r), 'z_mm': float(z), 'Br_T': br, 'Bz_T': bz, 'B_T': b})
    _csv(Path(output_dir) / 'field_grid.csv', rows)
    if not math.isfinite(body_step_mm) or body_step_mm <= 0:
        raise ValueError('Body sampling step must be positive and finite')
    if not 0 < 1.0 < 8.0 < design.ceramic_radius_mm:
        raise ValueError('Body radius 1..8 mm must fit strictly inside the channel')
    z_start = design.magnet3_start_mm + 0.2 * design.magnet3_length_mm
    z_end = design.magnet3_start_mm + 0.8 * design.magnet3_length_mm
    body_r = np.linspace(1.0, 8.0, math.ceil(7.0 / body_step_mm) + 1)
    body_z = np.linspace(z_start, z_end, math.ceil((z_end-z_start) / body_step_mm) + 1)
    body_br = np.empty((len(body_z), len(body_r)))
    body_bz = np.empty_like(body_br)
    body_rows, ratios = [], []
    excluded = 0
    for iz, z in enumerate(body_z):
        for ir, r in enumerate(body_r):
            br, bz = map(float, femm_instance.mo_getb(float(r), float(z)))
            b = math.hypot(br, bz)
            if not all(map(math.isfinite, (br, bz, b))):
                raise ValueError('Non-finite body field sample')
            body_br[iz, ir], body_bz[iz, ir] = br, bz
            body_rows.append({'r_mm': float(r), 'z_mm': float(z),
                              'Br_T': br, 'Bz_T': bz, 'B_T': b})
            # The requested radial interval is open. Boundary values are still
            # sampled below for quadrature; they have zero continuous volume.
            if 1.0 < r < 8.0:
                if b > 1e-7:
                    ratios.append(abs(br) / b)
                else:
                    excluded += 1
    _csv(Path(output_dir) / 'body_field_grid.csv', body_rows)
    # Integrate r*B² with the actual r and z coordinates; 2*pi cancels.
    from scipy.integrate import trapezoid
    numerator = float(trapezoid(trapezoid(body_br**2 * body_r, x=body_r, axis=1), x=body_z))
    denominator = float(trapezoid(trapezoid((body_br**2 + body_bz**2) * body_r,
                                            x=body_r, axis=1), x=body_z))
    if not math.isfinite(numerator) or not math.isfinite(denominator) or denominator <= 0:
        raise ValueError('Body J denominator is zero or non-finite')
    j_body = numerator / denominator
    if not math.isfinite(j_body) or not 0 <= j_body <= 1.0 + 1e-12:
        raise ValueError('Body J is outside its physical numerical range')
    br, bz = map(float, femm_instance.mo_getb(0.0, exit_z))
    return {'exit_axis_B_T': math.hypot(br, bz), 'exit_axis_Bz_T': bz,
            'J_body': j_body,
            'J_body_numerator_T2_mm3_over_2pi': numerator,
            'J_body_denominator_T2_mm3_over_2pi': denominator,
            'body_r_min_mm': 1.0, 'body_r_max_mm': 8.0,
            'body_z_min_mm': z_start, 'body_z_max_mm': z_end,
            'body_r_samples': len(body_r), 'body_z_samples': len(body_z),
            'body_step_requested_mm': body_step_mm,
            'parallelity_max_abs_Br_over_B': max(ratios) if ratios else None,
            'parallelity_mean_abs_Br_over_B': float(np.mean(ratios)) if ratios else None,
            'parallelity_region': '1<r<8 mm, z=start+0.2L3..start+0.8L3; B<=1e-7 T excluded from point ratios',
            'parallelity_weak_field_samples_excluded': excluded,
            'parallelity_status': 'point_ratios_diagnostic_only_no_threshold',
            'material_safety_status': 'not_configured_temperature_and_demagnetization_data_missing'}


def analyze_solution(femm_instance, design, output_dir, *, axis_zero_z_mm,
                     refinement_bounds_mm, domain=Domain(), body_step_mm=0.5):
    """Run and export all postprocessing while the refined solution is open.

    Every analysis uses the supplied FEMM backend. The caller owns its open
    solution and closes it afterwards; this module does not manage sessions.
    Retain the original analysis order, partial exports and optional mirror
    failure policy. This function does not apply physical feasibility limits.
    """
    from physics_constraints import check_axis_location

    run_dir = Path(output_dir)
    exit_z = design.ceramic_exit_mm
    bounds = refinement_bounds_mm
    location = check_axis_location(axis_zero_z_mm, exit_z)
    (run_dir / "location_check.json").write_text(
        json.dumps(location, indent=2, allow_nan=False), encoding="utf-8")
    diagnostics = extract_field_grid(femm_instance, design, run_dir, body_step_mm)
    diagnostics["B0_T"] = math.hypot(*femm_instance.mo_getb(4.5, design.magnet3_midpoint_mm))
    (run_dir / "diagnostics.json").write_text(
        json.dumps(diagnostics, indent=2, allow_nan=False), encoding="utf-8")
    separatrix = extract_exit_separatrix(
        femm_instance, run_dir, exit_z, ceramic_radius_mm=design.ceramic_radius_mm,
        refinement_bounds_mm=bounds,
        domain_z_mm=(domain.z_min_mm, domain.z_max_mm),
    )
    if abs(separatrix["z0_smoothed_axis_bz_zero_mm"] - axis_zero_z_mm) > 1e-7:
        raise ValueError("Inconsistent refined axis zero")
    (run_dir / "separatrix_metrics.json").write_text(
        json.dumps(separatrix, indent=2, allow_nan=False), encoding="utf-8")
    try:
        extract_magnetic_metrics(
            femm_instance, run_dir, seed_z_mm=design.magnet3_midpoint_mm,
            exit_z_mm=exit_z, domain_z_min_mm=domain.z_min_mm,
            domain_z_max_mm=domain.z_max_mm,
        )
        diagnostics["mirror_diagnostics_status"] = "available_diagnostic_only"
        diagnostics["mirror_diagnostics_message"] = ""
    except Exception as exc:
        diagnostics["mirror_diagnostics_status"] = "unavailable_diagnostic_only"
        diagnostics["mirror_diagnostics_message"] = f"{type(exc).__name__}: {exc}"
        print(f"Mirror diagnostics unavailable (not a hard constraint): {exc}", flush=True)
    (run_dir / "diagnostics.json").write_text(
        json.dumps(diagnostics, indent=2, allow_nan=False), encoding="utf-8")

    return {"location": location, "diagnostics": diagnostics, "separatrix": separatrix}

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)
