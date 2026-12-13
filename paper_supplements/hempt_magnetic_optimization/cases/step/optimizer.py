# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""05 — Discrete DE with the configured body-parallelity constraint.

Variable bounds and steps come from geometry.py; strategy is rand/1/bin.
FEMM and optimization start only when the user explicitly supplies --run.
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

import numpy as np
from scipy.optimize import NonlinearConstraint, differential_evolution

from geometry import (
    BASELINE, BOUNDS, DEFAULT_DESIGN, LENGTH_STEP_MM, LENGTH_VALUES_MM,
    ORIGINAL_THICKNESS_MM, THICKNESS_STEP_MM, THICKNESS_VALUES_MM, VARIABLE_STEPS_MM,
    integer_grid_bounds,
    canonical_geometry, discrete_geometries, make_design, preflight_geometry_space,
)
from physics_constraints import (
    CONSTRAINT_COUNT, CONSTRAINT_ORDER, J_BODY_LIMIT, check_axis_location,
    constraint_values, margin_summary,
)
import results


ROOT = Path(__file__).resolve().parent
DEFAULT_POPULATION = 24
DEFAULT_MAX_GENERATIONS = 40
DEFAULT_SEARCHES = 4
STRATEGY = "rand1bin"
BAD = 1e6
# Algorithm settings are defined once and used both by SciPy and run metadata.
DE_OPTIONS = dict(strategy=STRATEGY, mutation=(0.5, 1.0), recombination=0.7,
                  tol=0.001, atol=0, polish=False, integrality=(True, True),
                  vectorized=True, updating="deferred", workers=1)
STRATUM_COUNTS = (5, 5, 4, 4, 5)
SEEDED_CANDIDATE = (12, 4.0)
BASELINE_SEARCH_POINT = (BASELINE[0], THICKNESS_VALUES_MM[-1])
SEARCH_BOUNDS = tuple(integer_grid_bounds(bounds, step)
                      for bounds, step in zip(BOUNDS, VARIABLE_STEPS_MM))


def encode_variables(variables):
    length, thickness = canonical_geometry(variables)
    if (length, thickness) == BASELINE:
        length, thickness = BASELINE_SEARCH_POINT
    return (round(length / LENGTH_STEP_MM), round(thickness / THICKNESS_STEP_MM))


def decode_variables(variables):
    length, thickness_index = map(float, variables)
    return canonical_geometry((length * LENGTH_STEP_MM, thickness_index * THICKNESS_STEP_MM))


def initial_population(seed, size=DEFAULT_POPULATION):
    """Use the unchanged stratified sampling policy on the configured grid."""
    geometries = discrete_geometries()
    if not 5 <= size <= len(geometries):
        raise ValueError(f"Population must be between 5 and {len(geometries)}")
    rng = np.random.default_rng(seed)
    canonical_geometry(SEEDED_CANDIDATE)
    lengths = [length for length in LENGTH_VALUES_MM if length != BASELINE[0]]
    if size == 1 + sum(STRATUM_COUNTS):
        if len(THICKNESS_VALUES_MM) != len(STRATUM_COUNTS) or min(STRATUM_COUNTS) <= 0 or len(lengths) < max(STRATUM_COUNTS):
            raise ValueError("Configured variable grid does not support the stratified population")
        population = [BASELINE_SEARCH_POINT]
        for thickness, count in zip(THICKNESS_VALUES_MM, STRATUM_COUNTS):
            for index in range(count):
                low = 1 + (len(lengths) * index) // count
                high = (len(lengths) * (index + 1)) // count
                length = lengths[int(rng.integers(low, high + 1)) - 1]
                if thickness == SEEDED_CANDIDATE[1] and lengths[low - 1] <= SEEDED_CANDIDATE[0] <= lengths[high - 1]:
                    length = SEEDED_CANDIDATE[0]
                population.append((length, thickness))
    else:
        population = [BASELINE_SEARCH_POINT, SEEDED_CANDIDATE]
        mandatory = {canonical_geometry(point) for point in population}
        others = [point for point in geometries if point not in mandatory]
        selected = rng.choice(len(others), size=size - 2, replace=False)
        population.extend(others[index] for index in selected)
    if len({canonical_geometry(point) for point in population}) != size:
        raise ValueError("Initial population contains duplicate geometries")
    return np.asarray(population, dtype=float)


def candidates(x):
    """Convert SciPy scalar (2,) or vectorized (2, n) inputs to rows."""
    values = np.asarray(x, dtype=float)
    if values.ndim == 1 and values.shape == (2,):
        return [values], True
    if values.ndim != 2 or values.shape[0] != 2:
        raise ValueError("Expected candidate shape (2,) or (2, n)")
    return list(values.T), False


def best_feasible(records):
    feasible = [record for record in records if record["status"] == "FEASIBLE"]
    return min(feasible, key=lambda record: record["H_mm"]) if feasible else None


class Evaluator:
    """Cache a launch's geometries and persist data before deleting work dirs."""

    def __init__(self, run_dir, workers=4, timeout=900):
        self.run_dir = Path(run_dir)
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
        self.work_dir = Path(tempfile.mkdtemp(prefix="femm_step_optimizer_"))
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
            "index": index, "Ls_mm": key[0], "ts_mm": key[1], "cut_mm": ORIGINAL_THICKNESS_MM - key[1],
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
                record.update(json.loads((model / "diagnostics.json").read_text()))
                record.update(margin_summary(record))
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


def run_configuration(args):
    """Snapshot actual geometry, constraint, command-line and SciPy settings."""
    return {
        "variables": ["Ls", "ts"], "bounds_mm": BOUNDS, "increments_mm": VARIABLE_STEPS_MM,
        "thickness_values_mm": THICKNESS_VALUES_MM,
        "baseline": BASELINE, "distinct_geometry_count": len(discrete_geometries()),
        "search_bounds_encoded": SEARCH_BOUNDS,
        "integer_encoding": f"DE uses (Ls_mm/{LENGTH_STEP_MM:g}, ts_mm/{THICKNESS_STEP_MM:g}); worker/CSV values are physical millimetres",
        "fixed_L3_mm": DEFAULT_DESIGN.magnet3_length_mm, "fixed_t3_mm": ORIGINAL_THICKNESS_MM,
        "strategy": DE_OPTIONS["strategy"], "searches": args.searches,
        "population": args.population, "max_generations": args.max_generations,
        **{name: DE_OPTIONS[name] for name in ("tol", "atol", "polish", "mutation", "recombination")},
        "de_options": dict(DE_OPTIONS),
        "seeds": [args.seed + index for index in range(args.searches)],
        "workers": args.workers, "timeout_seconds": args.timeout_seconds,
        "objective": "minimize H_mm (unchanged); f1=H/H_ref is diagnostic only",
        "constraint_residual_order": CONSTRAINT_ORDER,
        "physical_constraints": f"J_body < {J_BODY_LIMIT:g} only (strict)",
        "J_body_limit_strict": J_BODY_LIMIT,
        "body_region": "1<r<8 mm; z=start+0.2L3..start+0.8L3; quadrature includes radial endpoints",
        "body_J": "integral(r*Br^2 dr dz) / integral(r*(Br^2+Bz^2) dr dz); 2*pi cancels",
        "diagnostic_only": ["B0", "mirrors", "upstream_wall", "axis_location", "mirror_endpoint_types"],
        "initialization": f"{len(THICKNESS_VALUES_MM)} thickness strata when size={1 + sum(STRATUM_COUNTS)}; baseline represented by {BASELINE_SEARCH_POINT} and {SEEDED_CANDIDATE} included",
        "stratum_counts": STRATUM_COUNTS, "seeded_candidate_mm": SEEDED_CANDIDATE,
        "cache": "shared within this launch; no automatic historical result reuse",
    }


def run(args):
    preflight_geometry_space()
    folder = args.output_root.resolve() / datetime.now().strftime("de_%Y%m%d_%H%M%S_%f")
    folder.mkdir(parents=True)
    results.snapshot_sources(folder / "source_snapshot", ROOT)
    results.write_json(folder / "config.json", run_configuration(args))
    evaluator = Evaluator(folder, args.workers, args.timeout_seconds)
    try:
        baseline = evaluator.evaluate(BASELINE)
        if baseline["status"] not in ("FEASIBLE", "INFEASIBLE") or evaluator.H_ref is None:
            results.write_json(folder / "summary.json", {"status": "baseline_failed", "baseline": baseline})
            raise RuntimeError(f"Baseline failed: {baseline['message']}")
        convergence = []
        searches = []
        for index in range(args.searches):
            seed = args.seed + index
            population = initial_population(seed, args.population)
            results.write_json(folder / f"initial_population_{index + 1:02d}.json",
                               population.tolist())
            encoded_population = np.asarray([encode_variables(point) for point in population], dtype=float)
            generation = 0
            seen = set()
            issued_before = evaluator.issued
            print(f"Search {index + 1}/{args.searches}; seed={seed}", flush=True)

            def residual(x):
                points, scalar = candidates(x)
                points = [decode_variables(point) for point in points]
                seen.update(evaluator.key(point) for point in points)
                records = evaluator.evaluate_many(points)
                if not records:
                    return np.empty((CONSTRAINT_COUNT, 0))
                values = np.asarray([r["constraint_residuals"] for r in records], dtype=float)
                return values[0] if scalar else values.T

            def objective(x):
                points, scalar = candidates(x)
                points = [decode_variables(point) for point in points]
                seen.update(evaluator.key(point) for point in points)
                records = evaluator.evaluate_many(points)
                values = np.asarray([r.get("H_mm", math.inf) for r in records], dtype=float)
                return float(values[0]) if scalar else values

            def callback(x, convergence_value):
                nonlocal generation
                generation += 1
                best = best_feasible(evaluator.cache[key] for key in seen)
                convergence.append({
                    "search": index + 1, "generation": generation, "evaluations": evaluator.issued,
                    "best_H_mm": best["H_mm"] if best else None,
                    "best_f1": best["f1"] if best else None,
                })
                results.save_convergence(folder / "convergence.png", convergence)

            result = differential_evolution(
                objective, SEARCH_BOUNDS,
                constraints=(NonlinearConstraint(residual, -np.inf, 0),),
                init=encoded_population, maxiter=args.max_generations, rng=seed,
                **DE_OPTIONS,
                callback=callback,
            )
            item = {
                "search": index + 1, "seed": seed, "success": bool(result.success),
                "message": str(result.message), "generations": int(result.nit),
                "new_geometry_evaluations": evaluator.issued - issued_before,
                "best_evaluated_feasible": best_feasible(evaluator.cache[key] for key in seen),
            }
            searches.append(item)
            results.write_json(folder / f"search_{index + 1:02d}_summary.json", item)
        best = best_feasible(evaluator.cache.values())
        statuses = ("FEASIBLE", "INFEASIBLE", "INVALID", "TIMEOUT")
        counts = {status: sum(r["status"] == status for r in evaluator.cache.values())
                  for status in statuses}
        results.write_json(folder / "summary.json", {
            "status": "complete" if best else "no_feasible_design",
            "baseline": baseline, "H_ref_mm": evaluator.H_ref,
            "best_evaluated_feasible": best,
            "unique_evaluations": len(evaluator.cache), "distinct_geometry_count": len(discrete_geometries()),
            "coverage_evaluated_fraction": len(evaluator.cache) / len(discrete_geometries()),
            "counts": counts, "searches": searches,
            "limitation": "Best evaluated feasible geometry; no proof of global optimum or propulsion performance.",
        })
        results.save_convergence(folder / "convergence.png", convergence)
        print(f"Results: {folder}", flush=True)
        return folder
    finally:
        evaluator.close()


def main():
    parser = argparse.ArgumentParser(description="Fixed-ring two-variable constrained FEMM optimization")
    parser.add_argument("--run", action="store_true", help="explicitly start FEMM optimization")
    parser.add_argument("--preview", action="store_true", help="check all geometries without FEMM")
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--timeout-seconds", type=int, default=900)
    parser.add_argument("--searches", type=int, default=DEFAULT_SEARCHES)
    parser.add_argument("--population", type=int, default=DEFAULT_POPULATION)
    parser.add_argument("--max-generations", type=int, default=DEFAULT_MAX_GENERATIONS)
    parser.add_argument("--output-root", type=Path, default=ROOT / "results_de")
    args = parser.parse_args()
    if (args.seed < 0 or not 1 <= args.workers <= 4 or args.timeout_seconds <= 0 or
            args.searches < 1 or args.max_generations < 0 or not 5 <= args.population <= len(discrete_geometries())):
        parser.error(f"Invalid seed, workers (1..4), timeout, searches, population (5..{len(discrete_geometries())}), or generations")
    if args.preview or not args.run:
        for index in range(args.searches):
            initial_population(args.seed + index, args.population)
        if args.preview:
            count = preflight_geometry_space()
            print(f"Geometry checks passed: {count}/{count}")
        print(f"Variables: Ls={BOUNDS[0]} step {LENGTH_STEP_MM:g} mm; ts={BOUNDS[1]} step {THICKNESS_STEP_MM:g} mm; fixed L3={DEFAULT_DESIGN.magnet3_length_mm:g}, t3={ORIGINAL_THICKNESS_MM:g} mm; strategy={DE_OPTIONS['strategy']}")
        print(f"Population={args.population}; generations<={args.max_generations}; searches={args.searches}; workers={args.workers}")
        print(f"Only physical hard constraint: J_body < {J_BODY_LIMIT}; B0/mirrors/wall/axis location are diagnostic.")
        print("No FEMM or optimization started. Use --run to start.")
        return
    run(args)


if __name__ == "__main__":
    main()

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)
