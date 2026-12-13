"""Run the explicit and semi-implicit cold-electron oscillation cases."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import subprocess
import time

QE = 1.602176634e-19
ME = 9.1093837015e-31
MP = 1.67262192369e-27
EPS0 = 8.8541878128e-12
COLD_OMEGA = math.sqrt(1e16 * QE**2 * (1 / ME + 1 / MP) / EPS0)
RESULT = re.compile(r"^\s*PIC_RESULT\s+(\d+)\s+(\S+)\s+(\S+)", re.MULTILINE)


def planned_cases(args):
    nr, na, nz = args.cold_grid
    duration = args.cold_periods * 2 * math.pi / COLD_OMEGA
    for h in (0.2, 1.0, 1.8, 2.4, 4.0):
        dt = h / COLD_OMEGA
        if duration / dt < 2:
            raise ValueError("Observation must span at least two steps")
        steps = round(duration / dt)
        for method in ("explicit", "ep"):
            name = f"cold_{method}_h{h:g}".replace(".", "p")
            yield name, dict(case_kind="cold", method=method, nr=nr, na=na, nz=nz, ppc=args.cold_ppc,
                             dt=dt, steps=steps, sample_every=1, seed=args.seed, perturbation=1e-5, drive=True)


def fortran_value(x):
    if isinstance(x, bool):
        return ".true." if x else ".false."
    if isinstance(x, str):
        return "'" + x.replace("'", "''") + "'"
    return repr(x)


def run_case(directory, settings, args, sha):
    directory.mkdir(parents=True, exist_ok=True)
    record = dict(settings=settings, exe_sha256=sha, ranks=args.ranks, threads=1)
    metadata = directory / "case.json"
    if metadata.exists():
        previous = json.loads(metadata.read_text())
        if any(previous[key] != value for key, value in record.items()):
            raise ValueError(f"{directory} contains a run with different parameters or executable")
        if previous.get("returncode") == 0:
            if not (directory / "modes.csv").is_file():
                raise ValueError(f"{directory} has no modes.csv for its recorded run")
            print(f"Using measured {directory.name}", flush=True)
            return
    if (directory / "modes.csv").exists() or (directory / "run.log").exists():
        raise ValueError(f"{directory} contains an unfinished or failed run. Retain it and rerun at a new output path.")
    (directory / "input.nml").write_text("&pic\n" + "".join(
        f" {key} = {fortran_value(val)}\n" for key, val in settings.items()) + "/\n")
    env = dict(os.environ, OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1")
    print(f"Running {directory.name} on {args.ranks} ranks ({settings['steps']} steps)", flush=True)
    start = time.perf_counter()
    with (directory / "run.log").open("w") as stream:
        proc = subprocess.run([args.mpiexec, "-n", str(args.ranks), str(args.exe), "input.nml"],
                              cwd=directory, env=env, stdout=stream, stderr=subprocess.STDOUT)
    wall = time.perf_counter() - start
    log = (directory / "run.log").read_text(errors="replace")
    result = RESULT.search(log)
    record.update(wall_s=wall, returncode=proc.returncode)
    if result:
        record.update(completed_steps=int(result[1]), field_loop_s=float(result[2]),
                      max_rel_charge_error=float(result[3]))
    elif not proc.returncode:
        record["returncode"] = 1
    pending = metadata.with_suffix(".json.tmp")
    pending.write_text(json.dumps(record, indent=2, allow_nan=False) + "\n")
    pending.replace(metadata)
    print(f"{directory.name}: {wall:.3f} s wall, report {record.get('completed_steps', 'missing')}", flush=True)
    if record["returncode"]:
        raise RuntimeError(f"{directory.name} failed, see {directory / 'run.log'}")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("exe", type=Path)
    p.add_argument("out", type=Path)
    p.add_argument("--case", choices=("cold",), default="cold")
    p.add_argument("--pick", nargs="+", help="Run only the named cold cases")
    p.add_argument("--ranks", type=int, default=4)
    p.add_argument("--mpiexec", default=os.environ.get("MPIEXEC", "mpirun"))
    p.add_argument("--seed", type=int, default=84323)
    p.add_argument("--cold-grid", type=int, nargs=3, default=[8, 24, 16], metavar=("NR", "NA", "NZ"))
    p.add_argument("--cold-ppc", type=int, default=8)
    p.add_argument("--cold-periods", type=int, default=16)
    args = p.parse_args()
    args.exe = args.exe.resolve(strict=True)
    args.out = args.out.resolve()
    if min(args.ranks, args.cold_ppc, args.cold_periods, *args.cold_grid) < 1:
        p.error("Grid, rank, particle and period counts must be positive")
    sha = hashlib.sha256(args.exe.read_bytes()).hexdigest()
    planned = dict(planned_cases(args))
    if args.pick and any(name not in planned for name in args.pick):
        p.error(f"Pick from {', '.join(planned)}")
    for name in args.pick or planned:
        run_case(args.out / name, planned[name], args, sha)


if __name__ == "__main__":
    main()

# 2026-12-07 00:11 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-07 00:18 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-07 12:37 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit (Codex-assisted)
