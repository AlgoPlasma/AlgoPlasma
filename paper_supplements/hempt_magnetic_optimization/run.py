# Original HEMPT algorithm and scripts by Zhaoyan Tian.
"""Run the HEMPT step or trapezoid case with its existing calculation settings."""

import argparse
import os
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parent
VARIABLES = {
    "step": "Ls ts",
    "trapezoid": "t_up t_exit s_start s_end",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=VARIABLES, help="terminal magnet profile")
    actions = parser.add_subparsers(dest="action", required=True)

    preview = actions.add_parser("preview", help="check the geometry grid without FEMM")
    solve = actions.add_parser("solve", help="solve one design and export fields and metrics")
    optimize = actions.add_parser("optimize", help="search for a feasible design")
    for action in (preview, optimize):
        action.add_argument("--method", choices=("de", "enumerate"), default="de",
                            help="search method (enumerate is available for trapezoid)")
        action.add_argument("--seed", type=int)
        action.add_argument("--searches", type=int)
        action.add_argument("--population", type=int)
        action.add_argument("--max-generations", type=int)
        action.add_argument("--workers", type=int)
        action.add_argument("--timeout-seconds", type=int)
    optimize.add_argument("--output-root", type=Path, help="default: output/<case>")
    solve.add_argument("--variables", nargs="+", type=float, metavar="MM",
                       help="step: Ls ts; trapezoid: t_up t_exit s_start s_end; omit for baseline")
    solve.add_argument("--output", type=Path, required=True, help="new output directory")
    solve.add_argument("--axis-mesh-mm", type=float)
    solve.add_argument("--body-step-mm", type=float)
    solve.add_argument("--reference-domain", action="store_true")
    args = parser.parse_args()

    case_dir = ROOT / "cases" / args.case
    common_dir = ROOT / "common"
    if args.action == "solve":
        parameters = VARIABLES[args.case]
        if args.variables is not None and len(args.variables) != len(parameters.split()):
            solve.error(f"{args.case} expects --variables {parameters}, in millimetres")
        command = [str(common_dir / "femm_solver.py"), "--run-dir", str(args.output)]
        if args.variables is not None:
            command.extend(("--variables", *map(str, args.variables)))
        if args.reference_domain:
            command.append("--reference-domain")
        options = ("axis_mesh_mm", "body_step_mm")
    else:
        if args.case == "step" and args.method == "enumerate":
            parser.error("enumerate is available for the trapezoid case")
        command = [str(case_dir / "optimizer.py"), "--preview" if args.action == "preview" else "--run"]
        if args.case == "trapezoid":
            command.extend(("--method", args.method))
        if args.action == "optimize":
            output = args.output_root or Path("output") / args.case
            command.extend(("--output-root", str(output)))
        options = ("seed", "searches", "population", "max_generations", "workers", "timeout_seconds")

    for option in options:
        value = getattr(args, option)
        if value is not None:
            command.extend(("--" + option.replace("_", "-"), str(value)))

    if args.action != "preview":
        if os.name != "posix":
            parser.error("run FEMM commands from WSL or Linux")
        try:
            import femm
        except ImportError:
            parser.error("install the FEMM TCP binding (pyfemm-qt); see README.md")
        if not hasattr(femm, "FemmSession"):
            parser.error("the femm module must provide FemmSession; see README.md")

    env = os.environ.copy()
    paths = [str(case_dir), str(common_dir)]
    if env.get("PYTHONPATH"):
        paths.append(env["PYTHONPATH"])
    env["PYTHONPATH"] = os.pathsep.join(paths)
    return subprocess.run([sys.executable, *command], env=env, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())

# Contributor: Codex (supplement packaging), 2026-12-07 12:20 +0800
# 2026-12-07 12:20 +08:00 | Yinjian Zhao | supplement packaging (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)
# 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted)
