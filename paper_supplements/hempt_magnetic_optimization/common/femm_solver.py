# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""Static-field solution shared by the step and trapezoid cases.

The selected geometry supplies its nodes, segments and material labels.
The first solve locates the axis magnetic null for the refined solve.
"""
from __future__ import annotations

import argparse
import fcntl
import json
import math
from pathlib import Path
import shutil
import socket
import subprocess
import tempfile
import time

import femm as binding
from geometry import BASELINE, VARIABLE_COLUMNS, Domain, build_geometry, make_design


class Backend:
    def __init__(self):
        self.session = None

    def openfemm(self):
        if self.session is not None:
            raise RuntimeError("FEMM session is already open")
        # Serialise only the short port-selection/startup section across all
        # cooperating workers in this case. The FEMM solves remain parallel.
        # An unrelated process that does not use this lock may still race.
        lock_path = Path(__file__).resolve().parent / ".femm5_start.lock"
        with lock_path.open("a+") as lock:
            fcntl.flock(lock.fileno(), fcntl.LOCK_EX)
            try:
                with socket.socket() as probe:
                    probe.bind(("127.0.0.1", 0))
                    port = probe.getsockname()[1]
                session = binding.FemmSession(port=port, headless=True)
                # Never close a session attached to someone else's server.
                process = session._proc
                if process is None:
                    session._sock.close()
                    raise RuntimeError("Port unexpectedly belongs to another FEMM process")
                time.sleep(0.1)
                if process.poll() is not None:
                    session._sock.close()
                    raise RuntimeError("New FEMM process failed to start")
            finally:
                fcntl.flock(lock.fileno(), fcntl.LOCK_UN)
        self.session = session
        print(f"FEMM 5 headless instance: port {port}", flush=True)

    def closefemm(self):
        session, self.session = self.session, None
        if session is None:
            return
        process = session._proc
        session.close()
        if process is not None:
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.terminate()
                process.wait(timeout=5)

    def __getattr__(self, name):
        if self.session is None:
            raise RuntimeError("FEMM session is not open")
        return getattr(self.session, name)


femm = Backend()


NEAR_AXIS_MESH_MM = 0.00625


NEAR_AXIS_RADIUS_MM = 2.0


NEAR_AXIS_OFFSETS_MM = (-2.5, 2.5)


def refinement_bounds(center_z_mm):
    return (0.0, NEAR_AXIS_RADIUS_MM,
            center_z_mm + NEAR_AXIS_OFFSETS_MM[0],
            center_z_mm + NEAR_AXIS_OFFSETS_MM[1])


def _subdivision_levels(nodes, segments, bounds):
    """Handle full-width horizontal air divisions; reject unsupported crossings."""
    r0, r1, z0, z1 = bounds
    eps = 1e-8     #数值误差容限
    levels = [z0, z1]
    for i, j, *_ in segments:
        x1, y1 = nodes[i]
        x2, y2 = nodes[j]
        # Axis segments are the boundary of the refinement region, not a crossing.
        if max(abs(x1-r0), abs(x2-r0)) < eps:
            continue
        if max(x1, x2) <= r0 + eps or min(x1, x2) >= r1 - eps:
            continue
        if max(y1, y2) <= z0 + eps or min(y1, y2) >= z1 - eps:
            continue
        if abs(y1-y2) <= eps and min(x1,x2) <= r0+eps and max(x1,x2) >= r1-eps:
            levels.append((y1+y2)/2)
        else:
            raise ValueError(
                f"Near-axis mesh box intersects unsupported geometry segment {i}-{j}; "
                "check the geometry and refinement region before solving.")
    return sorted(set(levels))


def add_near_axis_refinement(mesh_mm=NEAR_AXIS_MESH_MM, center_z_mm=None,
                             nodes=None, segments=None, domain=None):
    """Refine the air area around the supplied coarse axis zero."""
    if mesh_mm <= 0:
        raise ValueError("Near-axis mesh size must be positive")
    if nodes is None or segments is None or center_z_mm is None or domain is None:
        raise ValueError("Need geometry, coarse axis zero and domain")
    center_z_mm = float(center_z_mm)
    r0, r1, low, high = refinement_bounds(center_z_mm)
    bounds = (r0, r1, max(low, domain.z_min_mm+0.01), min(high, domain.z_max_mm-0.01))
    if bounds[3] - bounds[2] < 0.1:
        raise ValueError("Axis null is too close to the domain boundary for refinement")
    levels = _subdivision_levels(nodes, segments, bounds)
    r0, r1, z0, z1 = bounds
    for r, z in [(r0,z0), (r1,z0), (r1,z1), (r0,z1)]:
        femm.mi_addnode(r, z)
    for z in levels[1:-1]:
        femm.mi_addnode(r0, z)
        femm.mi_addnode(r1, z)
    femm.mi_addsegment(r0, z0, r1, z0)
    for a, b in zip(levels[:-1], levels[1:]):
        femm.mi_addsegment(r1, a, r1, b)
    femm.mi_addsegment(r1, z1, r0, z1)
    for a, b in zip(levels[:-1], levels[1:]):
        r_label = (r0+r1)/2
        z_label = (a+b)/2
        femm.mi_addblocklabel(r_label, z_label)
        femm.mi_selectlabel(r_label, z_label)
        femm.mi_setblockprop("Air", 0, mesh_mm, "<None>", 0, 0, 1)
        femm.mi_clearselected()
    return bounds


# Model parameters: mm, T, A/m, and MS/m (FEMM's conductivity units).
PRECISION = 1e-8
MIN_ANGLE_DEG = 30
MAGNET_MU_R = 1.066
MAGNET_HC_A_M = 647461.0
MAGNET_SIGMA_MS_M = 1.176
IRON_MU_R = 14872.0
IRON_SIGMA_MS_M = 10.44
IRON_BH = [
    (0, 0), (0.227065, 13.8984), (0.45413, 27.7967),
    (0.681195, 42.3974), (0.90826, 61.4157), (1.13533, 82.3824),
    (1.36239, 144.669), (1.58935, 897.76), (1.81236, 4581.74),
    (2.01004, 17736.2), (2.13316, 41339.3), (2.19999, 68321.8),
    (2.25479, 95685.5), (2.29993, 123355), (2.34251, 151083),
    (2.37876, 178954), (2.41501, 206825), (2.45126, 234696),
    (2.4875, 262568), (2.52375, 290439), (2.56, 318310),
]
#用21个点去定义纯铁内的磁化程度



def build_model(nodes, segments, block_labels):
    femm.newdocument(0)
    femm.mi_probdef(0, "millimeters", "axi", PRECISION, 1, MIN_ANGLE_DEG)  #0Hz静磁场
    femm.mi_addboundprop("New Boundary", 0, 0, 0, 0, 0, 0, 0, 0, 0)
    femm.mi_addmaterial("Air", 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0)
    femm.mi_addmaterial("Pure Iron", IRON_MU_R, IRON_MU_R, 0, 0,
                        IRON_SIGMA_MS_M, 0, 0, 1, 0, 0, 0, 0, 0)
    for b, h in IRON_BH:
        femm.mi_addbhpoint("Pure Iron", b, h)
    femm.mi_addmaterial("yong", MAGNET_MU_R, MAGNET_MU_R, MAGNET_HC_A_M, 0,
                        MAGNET_SIGMA_MS_M, 0, 0, 1, 0, 0, 0, 0, 0)
    # The original model includes these circuit definitions; none is assigned
    # to a region in the baseline, but they are kept for traceability.
    for name, current in [("out", 3.8), ("in", 3.8), ("fujia", 0)]:
        femm.mi_addcircprop(name, current, 1)
    for r, z in nodes:
        femm.mi_addnode(r, z)
    for i, j, boundary in segments:
        femm.mi_addsegment(*nodes[i], *nodes[j])
    for i, j, boundary in segments:
        if boundary:
            r = (nodes[i][0] + nodes[j][0]) / 2
            z = (nodes[i][1] + nodes[j][1]) / 2
            femm.mi_selectsegment(r, z)
            femm.mi_setsegmentprop("New Boundary", 0, 1, 0, 0)
            femm.mi_clearselected()
    for r, z, material, meshsize, angle in block_labels:
        femm.mi_addblocklabel(r, z)
        femm.mi_selectlabel(r, z)
        automesh = 1 if meshsize < 0 else 0
        femm.mi_setblockprop(material, automesh, max(meshsize, 0), "<None>", angle, 0, 1)
        femm.mi_clearselected()




def solve_design(variables, output_dir, axis_mesh_mm=NEAR_AXIS_MESH_MM,
                 body_step_mm=0.5, reference_domain=False):
    """Solve a single geometry, leaving only requested exports in output_dir."""
    from field_analysis import (
        AXIS_SEARCH_OFFSETS_MM, bracket_roots, analyze_solution,
    )

    if not math.isfinite(axis_mesh_mm) or axis_mesh_mm <= 0:
        raise ValueError("Near-axis mesh must be positive and finite")
    if not math.isfinite(body_step_mm) or body_step_mm <= 0:
        raise ValueError("Body sampling step must be positive and finite")
    design = make_design(variables)
    domain = Domain(580.0, -360.0, 740.0) if reference_domain else Domain()
    nodes, segments, labels = build_geometry(design, domain)
    exit_z = design.ceramic_exit_mm
    run_dir = Path(output_dir).resolve()
    run_dir.mkdir(parents=True, exist_ok=False)
    geometry = {"variable_names": list(VARIABLE_COLUMNS), "variables_mm": list(variables), "design": vars(design),
                "domain": vars(domain), "exit_z_mm": exit_z,
                "axis_mesh_mm": axis_mesh_mm}
    (run_dir / "geometry.json").write_text(
        json.dumps(geometry, indent=2, allow_nan=False), encoding="utf-8")

    with tempfile.TemporaryDirectory(prefix="femm5_work_") as work:
        model = Path(work) / "scripted_model.fem"
        femm.openfemm()
        model_open = solution_open = False
        try:
            build_model(nodes, segments, labels)
            model_open = True
            femm.mi_saveas(str(model))
            femm.mi_analyze()
            femm.mi_loadsolution()
            solution_open = True
            femm.mo_smooth("on")
            search = (
                max(domain.z_min_mm + 0.001, exit_z + AXIS_SEARCH_OFFSETS_MM[0]),
                min(domain.z_max_mm - 0.001, exit_z + AXIS_SEARCH_OFFSETS_MM[1]),
            )
            roots = bracket_roots(lambda z: femm.mo_getb(0.0, z)[1],
                                  *search, intervals=240)
            if len(roots) != 1:
                raise ValueError(f"Expected one coarse exit-axis zero in {search}; found {roots}")
            femm.mo_close()
            solution_open = False
            bounds = add_near_axis_refinement(
                axis_mesh_mm, center_z_mm=roots[0], nodes=nodes,
                segments=segments, domain=domain,
            )
            femm.mi_saveas(str(model))
            shutil.copy2(model, run_dir / "scripted_model.fem")
            femm.mi_analyze()
            femm.mi_loadsolution()
            solution_open = True
            femm.mo_smooth("on")
            roots = bracket_roots(lambda z: femm.mo_getb(0.0, z)[1],
                                  *search, intervals=240)
            if len(roots) != 1 or not bounds[2] < roots[0] < bounds[3]:
                raise ValueError(f"Invalid or out-of-refinement axis zero: {roots}")
            analyze_solution(
                femm, design, run_dir, axis_zero_z_mm=roots[0],
                refinement_bounds_mm=bounds, domain=domain,
                body_step_mm=body_step_mm,
            )
        finally:
            try:
                if solution_open:
                    femm.mo_close()
            finally:
                try:
                    if model_open:
                        femm.mi_close()
                finally:
                    femm.closefemm()


def main():
    parser = argparse.ArgumentParser(description="Solve one terminal-ring geometry")
    parser.add_argument("--variables", nargs=len(VARIABLE_COLUMNS), type=float, default=BASELINE,
                        metavar=VARIABLE_COLUMNS,
                        help="design variables in millimetres (default: uncut baseline)")
    parser.add_argument("--run-dir", type=Path, required=True)
    parser.add_argument("--axis-mesh-mm", type=float, default=NEAR_AXIS_MESH_MM)
    parser.add_argument("--body-step-mm", type=float, default=0.5)
    parser.add_argument("--reference-domain", action="store_true")
    args = parser.parse_args()
    solve_design(args.variables, args.run_dir, args.axis_mesh_mm,
                 args.body_step_mm, args.reference_domain)


if __name__ == "__main__":
    main()

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)
