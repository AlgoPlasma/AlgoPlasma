# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""05 — Switchable rand/1/bin DE and complete terminal-taper enumeration.

Ranges and steps come from geometry.py. Only --run starts FEMM.
"""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime
import json
import math
import os
from pathlib import Path
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time

from dataclasses import asdict
import numpy as np
from scipy.optimize import NonlinearConstraint, differential_evolution

from geometry import (
    BASELINE, BOUNDS, DEFAULT_DESIGN, Domain, VARIABLE_COLUMNS,
    VARIABLE_STEPS_MM, PHYSICAL_REGION_MESH_MM, EXIT_AIR_MESH_MM,
    integer_grid_bounds, canonical_geometry, discrete_geometries, make_design, preflight_geometry_space,
)
from physics_constraints import (
    CONSTRAINT_COUNT, CONSTRAINT_ORDER, J_BODY_LIMIT, check_axis_location,
    constraint_values, margin_summary,
)
import results


ROOT = Path(__file__).resolve().parent
# 枚举开关：False=差分进化，True=完整枚举。命令行 --method 可覆盖。
USE_ENUMERATION = False
DEFAULT_POPULATION = 40
DEFAULT_MAX_GENERATIONS = 100
DEFAULT_SEARCHES = 5
DEFAULT_SEED = 60
DE_OPTIONS = dict(strategy="rand1bin", mutation=(0.5, 1.0), recombination=0.7,
                  tol=0.001, atol=0, polish=False,
                  integrality=(True,) * len(VARIABLE_COLUMNS),
                  vectorized=True, updating="deferred", workers=1)
SEARCH_BOUNDS = tuple(integer_grid_bounds(bounds, step)
                      for bounds, step in zip(BOUNDS, VARIABLE_STEPS_MM))
# 已有全长梯形代表点；若将来调整范围，超出范围的点自动跳过。
INITIAL_CANDIDATES = ((4.0, 2.0, 0.0, DEFAULT_DESIGN.magnet3_length_mm),
                      (5.0, 2.5, 0.0, DEFAULT_DESIGN.magnet3_length_mm))
BAD = 1e6


def encode_variables(variables):
    return tuple(round(value / step) for value, step
                 in zip(canonical_geometry(variables), VARIABLE_STEPS_MM))


def decode_variables(variables):
    if len(variables) != len(VARIABLE_COLUMNS):
        raise ValueError(f"Expected {len(VARIABLE_COLUMNS)} encoded variables")
    return canonical_geometry(tuple(value * step for value, step
                                    in zip(variables, VARIABLE_STEPS_MM)))


def initial_population(seed, size=DEFAULT_POPULATION):
    """Physical mm: reference and available seeds, then unique random shapes."""
    geometries = discrete_geometries()
    if not 5 <= size <= len(geometries):
        raise ValueError(f"Population must be between 5 and {len(geometries)}")
    population = [BASELINE]
    for candidate in INITIAL_CANDIDATES:
        try:
            candidate = canonical_geometry(candidate)
        except ValueError:
            continue
        if candidate not in population:
            population.append(candidate)
    mandatory = set(population)
    others = [point for point in geometries if point not in mandatory]
    rng = np.random.default_rng(seed)
    selected = rng.choice(len(others), size=size-len(population), replace=False)
    population.extend(others[index] for index in selected)
    return np.asarray(population, dtype=float)


def candidates(x):
    """Accept SciPy scalar (N,) or vectorized (N, S), including S=0."""
    values = np.asarray(x, dtype=float)
    count = len(VARIABLE_COLUMNS)
    if values.ndim == 1 and values.shape == (count,):
        return [values], True
    if values.ndim != 2 or values.shape[0] != count:
        raise ValueError(f"Expected candidate shape ({count},) or ({count}, S)")
    return list(values.T), False


def best_feasible(records):
    feasible = [record for record in records if record["status"] == "FEASIBLE"]
    return min(feasible, key=lambda record: record["H_mm"]) if feasible else None


class Evaluator:
    """Cache a launch's geometries and persist data before deleting work dirs."""

    def __init__(self, run_dir, workers=4, timeout=900, method="enumerate"):
        self.run_dir = Path(run_dir)
        self.method = method
        self.geometry_count = len(discrete_geometries())
        self.workers = workers
        self.timeout = timeout
        self.lock = threading.RLock()
        self.cache = {}
        self.active = {}
        self.issued = 0
        self.requests = 0
        self.cancelled = False
        self.baseline = None
        self.H_ref = None
        self.best_so_far = None
        self.history = []
        self.progress_path = self.run_dir / ("evaluation_progress.csv" if method == "de" else "convergence.csv")
        self.work_dir = Path(tempfile.mkdtemp(prefix="femm_trapezoid_"))
        self.database_path = self.run_dir / "diagnostics.sqlite3"
        results.initialize_database(self.database_path)

    def close(self):
        shutil.rmtree(self.work_dir, ignore_errors=True)

    @staticmethod
    def key(variables):
        return canonical_geometry(variables)

    @staticmethod
    def stop_process(process):
        for sig in (signal.SIGTERM, signal.SIGKILL):
            try:
                os.killpg(process.pid, sig)
            except ProcessLookupError:
                pass
            try:
                process.wait(timeout=3)
            except subprocess.TimeoutExpired:
                pass

    def _run_worker(self, key, case):
        model = case / "model"
        temporary = case / "tmp"
        temporary.mkdir()
        env = os.environ.copy()
        env.update(
            PYTHONIOENCODING="utf-8", PYTHONDONTWRITEBYTECODE="1",
            MPLBACKEND="Agg", OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1",
            MKL_NUM_THREADS="1", TMPDIR=str(temporary),
            MPLCONFIGDIR=str(temporary / "mpl"),
        )
        command = [
            sys.executable, str(self.run_dir / "source_snapshot" / "femm_solver.py"),
            "--variables", *map(str, key), "--run-dir", str(model),
        ]
        with (case / "run.log").open("w", encoding="utf-8") as log:
            with self.lock:
                if self.cancelled:
                    raise RuntimeError("Evaluation cancelled")
                process = subprocess.Popen(
                    command, cwd=case, env=env, stdout=log,
                    stderr=subprocess.STDOUT, start_new_session=True,
                )
                self.active[process.pid] = process
            try:
                code = process.wait(timeout=self.timeout)
            except BaseException:
                self.stop_process(process)
                raise
            finally:
                with self.lock:
                    self.active.pop(process.pid, None)
            if code:
                self.stop_process(process)
                raise RuntimeError(f"FEMM process exited {code}; inspect femm.log")

    def _read_metrics(self, record, key, model):
        design = make_design(key)
        stored = json.loads((model / "location_check.json").read_text())
        location = check_axis_location(stored["axis_zero_z_mm"], design.ceramic_exit_mm)
        if abs(stored["exit_z_mm"] - design.ceramic_exit_mm) > 1e-9:
            raise ValueError("Inconsistent exit-axis location")
        record.update(axis_zero_z_mm=location["axis_zero_z_mm"],
                      delta_z0_mm=location["delta_z0_mm"],
                      axis_location_constraint_enabled=False)
        record.update(json.loads((model / "diagnostics.json").read_text()))
        residuals = constraint_values(record).tolist()
        record.update(constraint_residuals=residuals, **margin_summary(record))
        separatrix = json.loads((model / "separatrix_metrics.json").read_text())
        if abs(separatrix["z0_smoothed_axis_bz_zero_mm"] - location["axis_zero_z_mm"]) > 1e-7:
            raise ValueError("Inconsistent refined axis zero")
        span = float(separatrix["sampled_span_including_separate_axis_z0_mm"])
        if not math.isfinite(span) or span < 0:
            raise ValueError("Invalid separatrix span")
        if self.baseline is None:
            if key != BASELINE:
                raise RuntimeError("Baseline must be evaluated first")
            self.baseline = {"H_mm": span}
            self.H_ref = span
        record.update(
            H_mm=span, H_ref_mm=self.H_ref,
            f1=span / self.H_ref if self.H_ref > 0 else None,
            zc_mm=separatrix["zc_radius_cylinder_mm"],
            angle_to_normal_deg=separatrix["rc_angle_to_radial_normal_from_smoothed_field_deg"],
        )
        magnetic_path = model / "magnetic_metrics.json"
        if magnetic_path.is_file():
            try:
                magnetic = json.loads(magnetic_path.read_text())
                for name in ("B0_T", "Rm_up", "Rm_exit", "upstream_termination", "exit_termination"):
                    record[name] = magnetic.get(name)
            except (OSError, ValueError, TypeError, AttributeError) as exc:
                record.update(mirror_diagnostics_status="unavailable_diagnostic_only",
                              mirror_diagnostics_message=f"{type(exc).__name__}: {exc}")
            # Changes or failures in diagnostic mirrors do not reject a design.
        record["status"] = "FEASIBLE" if all(value <= 0 for value in residuals) else "INFEASIBLE"

    def _persist(self, record, key, model, case):
        results.append_database(self.database_path, record, model_dir=model)
        results.append_evaluation(self.run_dir / "evaluations.csv", record)
        results.append_run_log(self.run_dir / "femm.log", record, case / "run.log")
        if key == BASELINE and (model / "field_grid.csv").is_file():
            results.render_field(model, self.run_dir / "baseline_field.png", "Baseline |B|")
        if record["status"] == "FEASIBLE" and (
                self.best_so_far is None or record["H_mm"] < self.best_so_far["H_mm"]):
            results.render_field(model, self.run_dir / "best_field.png", "Best feasible |B|")
            shutil.copy2(model / "scripted_model.fem", self.run_dir / "best_model.fem")
            shutil.copy2(model / "exit_separatrix.png", self.run_dir / "best_separatrix.png")
            results.write_json(self.run_dir / "best_design.json", record)
            self.best_so_far = record
        self.cache[key] = record
        self.history.append({
            "evaluations": len(self.cache), "evaluation_index": record["index"],
            "best_H_mm": self.best_so_far["H_mm"] if self.best_so_far else None,
            "best_f1": self.best_so_far["f1"] if self.best_so_far else None,
        })
        results.append_progress(self.progress_path, self.history[-1])
        label = "Unique evaluated geometries" if self.method == "de" else "Completed"
        print(f"{label} {len(self.cache)}/{self.geometry_count}", flush=True)

    def evaluate(self, variables):
        key = self.key(variables)
        with self.lock:
            self.requests += 1
            if key in self.cache:
                return self.cache[key]
            if self.cancelled:
                raise RuntimeError("Evaluation cancelled")
            self.issued += 1
            index = self.issued
        case = Path(tempfile.mkdtemp(prefix="case_", dir=self.work_dir))
        model = case / "model"
        record = {
            "index": index, **dict(zip(VARIABLE_COLUMNS, key)),
            "status": "INVALID", "message": "",
            "constraint_residuals": [BAD] * CONSTRAINT_COUNT,
        }
        start = time.monotonic()
        print(f"Start {index}: {key}", flush=True)
        try:
            try:
                make_design(key)
                self._run_worker(key, case)
                self._read_metrics(record, key, model)
            except subprocess.TimeoutExpired as exc:
                record.update(status="TIMEOUT", message=str(exc))
            except Exception as exc:
                record.update(status="INVALID", message=f"{type(exc).__name__}: {exc}",
                              constraint_residuals=[BAD] * CONSTRAINT_COUNT)
            record["elapsed_seconds"] = round(time.monotonic() - start, 3)
            if "J_body" not in record and (model / "diagnostics.json").is_file():
                try:
                    partial = json.loads((model / "diagnostics.json").read_text())
                    record.update(partial)
                    record.update(margin_summary(record))
                except (OSError, ValueError, KeyError, TypeError):
                    pass
            with self.lock:
                self._persist(record, key, model, case)
        finally:
            shutil.rmtree(case, ignore_errors=True)
        print(f"Done {key}: {record['status']} {record['message']}", flush=True)
        return record

    def evaluate_many(self, variables):
        keys = [self.key(point) for point in variables]
        unique = list(dict.fromkeys(keys))
        if not unique:
            return []
        pool = ThreadPoolExecutor(max_workers=self.workers)
        try:
            records = list(pool.map(self.evaluate, unique))
        except BaseException:
            with self.lock:
                self.cancelled = True
                active = list(self.active.values())
            pool.shutdown(wait=False, cancel_futures=True)
            for process in active:
                self.stop_process(process)
            pool.shutdown(wait=True, cancel_futures=True)
            raise
        else:
            pool.shutdown(wait=True)
        lookup = dict(zip(unique, records))
        return [lookup[key] for key in keys]


def run_de(args, evaluator, folder, convergence, searches):
    """The chafeng_H rand1bin/constraint flow adapted to N grid variables."""
    for index in range(args.searches):
        seed = args.seed + index
        population = initial_population(seed, args.population)
        results.write_json(folder / f"initial_population_{index + 1:02d}.json", population.tolist())
        encoded_population = np.asarray([encode_variables(point) for point in population], dtype=float)
        generation = 0
        seen = {BASELINE}
        geometry_rejected_requests = 0
        issued_before = evaluator.issued
        print(f"Search {index + 1}/{args.searches}; seed={seed}; population={len(population)}", flush=True)

        def evaluate_encoded(x):
            nonlocal geometry_rejected_requests
            points, scalar = candidates(x)
            keys, positions = [], []
            records = [None] * len(points)
            for position, point in enumerate(points):
                try:
                    key = decode_variables(point)
                except ValueError:
                    # DE's rectangular bounds can propose start >= end.
                    # Reject geometry before FEMM; keep the rest of the batch.
                    geometry_rejected_requests += 1
                    continue
                keys.append(key)
                positions.append(position)
            seen.update(keys)
            for position, record in zip(positions, evaluator.evaluate_many(keys)):
                records[position] = record
            return records, scalar

        def residual(x):
            records, scalar = evaluate_encoded(x)
            if not records:
                return np.empty((CONSTRAINT_COUNT, 0))
            values = np.asarray([record["constraint_residuals"] if record is not None
                                 else [BAD] * CONSTRAINT_COUNT for record in records], dtype=float)
            return values[0] if scalar else values.T

        def objective(x):
            records, scalar = evaluate_encoded(x)
            values = np.asarray([record.get("H_mm", math.inf) if record is not None
                                 else math.inf for record in records], dtype=float)
            return float(values[0]) if scalar else values

        def callback(x, convergence_value):
            nonlocal generation
            generation += 1
            best = best_feasible(evaluator.cache[key] for key in seen)
            convergence.append({
                "search": index + 1, "generation": generation,
                "evaluations": evaluator.issued,
                "best_H_mm": best["H_mm"] if best else None,
                "best_f1": best["f1"] if best else None,
            })
            results.save_de_convergence(folder / "convergence.png", convergence)
            print(f"Search {index + 1}; generation {generation}/{args.max_generations}; "
                  f"unique evaluations={evaluator.issued}; best H={best['H_mm'] if best else None}", flush=True)

        outcome = differential_evolution(
            objective, SEARCH_BOUNDS,
            constraints=(NonlinearConstraint(residual, -np.inf, 0),),
            init=encoded_population, maxiter=args.max_generations, rng=seed,
            callback=callback, **DE_OPTIONS,
        )
        item = {
            "search": index + 1, "seed": seed, "success": bool(outcome.success),
            "message": str(outcome.message), "generations": int(outcome.nit),
            "new_geometry_evaluations": evaluator.issued - issued_before,
            "geometry_rejected_requests": geometry_rejected_requests,
            "best_evaluated_feasible": best_feasible(evaluator.cache[key] for key in seen),
        }
        searches.append(item)
        results.write_json(folder / f"search_{index + 1:02d}_summary.json", item)


def run_configuration(args):
    """Record the actual grid, reference geometry and runtime settings."""
    from femm_solver import NEAR_AXIS_MESH_MM, NEAR_AXIS_RADIUS_MM, NEAR_AXIS_OFFSETS_MM
    configuration = {
        "method": "differential_evolution" if args.method == "de" else "complete_discrete_enumeration",
        "enumeration_enabled": args.method == "enumerate",
        "variables": VARIABLE_COLUMNS, "bounds_mm": BOUNDS,
        "increments_mm": VARIABLE_STEPS_MM,
        "s_start_reference": "s_start_mm and s_end_mm are distances from terminal magnet upstream face",
        "geometry_rule": "0 <= s_start_mm < s_end_mm <= L3; invalid proposals rejected before FEMM",
        "uniform_ring_normalization": "equal endpoint thicknesses share s_start_mm=0 and s_end_mm=L3",
        "baseline": BASELINE, "baseline_design": asdict(make_design(BASELINE)),
        "distinct_geometry_count": len(discrete_geometries()),
        "workers": args.workers, "timeout_seconds": args.timeout_seconds,
        "objective": "minimize H_mm; f1=H/H_ref is recorded for comparison",
        "constraint_residual_order": CONSTRAINT_ORDER,
        "J_body_limit_strict": J_BODY_LIMIT,
        "body_region": "1<r<8 mm; z=start+0.2L3..start+0.8L3; quadrature includes radial endpoints",
        "body_J": "integral(r*Br^2 dr dz) / integral(r*(Br^2+Bz^2) dr dz); 2*pi cancels",
        "diagnostic_only": ["B0", "mirrors", "upstream_wall", "axis_location", "mirror_endpoint_types"],
        "domain": asdict(Domain()),
        "mesh_mm": {"physical": PHYSICAL_REGION_MESH_MM, "exit_air": EXIT_AIR_MESH_MM,
                    "near_axis": NEAR_AXIS_MESH_MM, "near_axis_radius": NEAR_AXIS_RADIUS_MM,
                    "near_axis_z_offsets": NEAR_AXIS_OFFSETS_MM},
        "cache": "canonical geometries shared across requests and searches in this launch; no historical result reuse",
    }
    if args.method == "de":
        configuration.update(
            strategy=DE_OPTIONS["strategy"], de_options=dict(DE_OPTIONS),
            population=args.population, max_generations=args.max_generations, searches=args.searches,
            seeds=[args.seed + index for index in range(args.searches)],
            search_bounds_encoded=SEARCH_BOUNDS,
            integer_encoding="each physical variable divided by its configured step; CSV/SQLite use millimetres",
            initialization="unique canonical geometries: baseline, valid representative candidates, seeded random remainder",
            initial_candidates_mm=INITIAL_CANDIDATES,
        )
    else:
        configuration["evaluation_order_mm"] = discrete_geometries()
    return configuration


def run(args):
    preflight_geometry_space()
    points = discrete_geometries()
    prefix = "de" if args.method == "de" else "scan"
    folder = args.output_root.resolve() / datetime.now().strftime(prefix + "_%Y%m%d_%H%M%S_%f")
    folder.mkdir(parents=True)
    results.snapshot_sources(folder / "source_snapshot", ROOT)
    results.write_json(folder / "config.json", run_configuration(args))
    evaluator = Evaluator(folder, args.workers, args.timeout_seconds, method=args.method)
    convergence, searches = [], []
    started_at = datetime.now().isoformat()
    started = time.monotonic()
    print(f"Results: {folder}", flush=True)
    try:
        baseline = evaluator.evaluate(BASELINE)
        if baseline["status"] not in ("FEASIBLE", "INFEASIBLE") or evaluator.H_ref is None:
            raise RuntimeError(f"Baseline failed: {baseline['message']}")
        if args.method == "de":
            run_de(args, evaluator, folder, convergence, searches)
        else:
            evaluator.evaluate_many([point for point in points if point != BASELINE])
        best = best_feasible(evaluator.cache.values())
        statuses = ("FEASIBLE", "INFEASIBLE", "INVALID", "TIMEOUT")
        counts = {status: sum(r["status"] == status for r in evaluator.cache.values())
                  for status in statuses}
        failures = [r for r in evaluator.cache.values() if r["status"] in ("INVALID", "TIMEOUT")]
        evaluated = len(evaluator.cache)
        valid_count = counts["FEASIBLE"] + counts["INFEASIBLE"]
        confirmed = valid_count == len(points) and best is not None
        results.write_json(folder / "summary.json", {
            "status": ("complete" if not failures else "complete_with_failures") if best else "no_feasible_design",
            "method": "differential_evolution" if args.method == "de" else "complete_discrete_enumeration",
            "started_at": started_at, "finished_at": datetime.now().isoformat(),
            "elapsed_seconds": round(time.monotonic()-started, 3),
            "baseline": baseline, "H_ref_mm": evaluator.H_ref,
            "best_evaluated_feasible": best,
            "unique_evaluations": evaluated, "distinct_geometry_count": len(points),
            "coverage_evaluated_fraction": evaluated / len(points),
            "valid_evaluations": valid_count, "coverage_valid_fraction": valid_count / len(points),
            "grid_optimum_confirmed": confirmed, "counts": counts, "failed_evaluations": failures,
            "searches": searches,
            "limitation": ("Minimum feasible H on the complete configured discrete grid; continuous shapes and propulsion performance are not assessed."
                           if confirmed else "Best evaluated feasible geometry; unevaluated or failed points prevent a complete-grid optimum claim."),
        })
        print(f"Finished {evaluated}/{len(points)}; statuses={counts}", flush=True)
        if best:
            print(f"Best feasible {VARIABLE_COLUMNS}={tuple(best[name] for name in VARIABLE_COLUMNS)} mm; H={best['H_mm']:.12g} mm; J={best['J_body']:.12g}", flush=True)
        return folder
    except BaseException as exc:
        results.write_json(folder / "summary.json", {
            "status": "interrupted" if isinstance(exc, KeyboardInterrupt) else "failed",
            "message": f"{type(exc).__name__}: {exc}",
            "started_at": started_at, "finished_at": datetime.now().isoformat(),
            "elapsed_seconds": round(time.monotonic()-started, 3),
            "unique_evaluations": len(evaluator.cache), "distinct_geometry_count": len(points),
            "best_evaluated_feasible": best_feasible(evaluator.cache.values()),
            "grid_optimum_confirmed": False,
        })
        raise
    finally:
        try:
            if args.method == "de":
                results.save_de_convergence(folder / "convergence.png", convergence)
            else:
                results.save_convergence(folder / "convergence.png", evaluator.history)
        finally:
            evaluator.close()


def main():
    parser = argparse.ArgumentParser(description="Terminal-ring constrained DE or complete enumeration")
    parser.add_argument("--run", action="store_true", help="explicitly start FEMM computation")
    parser.add_argument("--preview", action="store_true", help="check all geometries without FEMM")
    parser.add_argument("--method", choices=("de", "enumerate"),
                        default="enumerate" if USE_ENUMERATION else "de",
                        help="override USE_ENUMERATION: de=rand1bin, enumerate=complete grid")
    parser.add_argument("--seed", type=int, default=DEFAULT_SEED)
    parser.add_argument("--searches", type=int, default=DEFAULT_SEARCHES)
    parser.add_argument("--population", type=int, default=DEFAULT_POPULATION)
    parser.add_argument("--max-generations", type=int, default=DEFAULT_MAX_GENERATIONS)
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--timeout-seconds", type=int, default=900)
    parser.add_argument("--output-root", type=Path, default=None)
    args = parser.parse_args()
    if not 1 <= args.workers <= 4 or args.timeout_seconds <= 0:
        parser.error("workers must be 1..4 and timeout-seconds must be positive")
    if args.method == "de" and (args.seed < 0 or args.searches < 1 or args.max_generations < 0
                                or not 5 <= args.population <= len(discrete_geometries())):
        parser.error(f"DE needs seed>=0, searches>=1, generations>=0 and population 5..{len(discrete_geometries())}")
    if args.output_root is None:
        args.output_root = ROOT / ("results_de" if args.method == "de" else "results_scan")
    if args.preview or not args.run:
        if args.method == "de":
            for index in range(args.searches):
                initial_population(args.seed + index, args.population)
        if args.preview:
            count = preflight_geometry_space()
            print(f"Geometry checks passed: {count}/{count}")
        print(f"Variables {VARIABLE_COLUMNS}: bounds={BOUNDS}, steps={VARIABLE_STEPS_MM} mm")
        print(f"Fixed L3={DEFAULT_DESIGN.magnet3_length_mm:g} mm; original baseline={BASELINE}")
        if args.method == "de":
            print(f"Method=DE ({DE_OPTIONS['strategy']}); population={args.population}; generations<={args.max_generations}; searches={args.searches}; seeds={args.seed}..{args.seed + args.searches - 1}; workers={args.workers}")
        else:
            print(f"Method=complete enumeration; {len(discrete_geometries())} geometries; workers={args.workers}")
        print(f"Only physical hard constraint: J_body < {J_BODY_LIMIT}; B0/mirrors/wall/axis location are diagnostic.")
        print("No FEMM started. Use --run to start.")
        return
    run(args)


if __name__ == "__main__":
    main()

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)
