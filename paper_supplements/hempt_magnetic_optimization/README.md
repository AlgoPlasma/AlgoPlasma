# Exit magnetic separatrix optimization for a three-stage HEMPT

[中文说明](README.zh-CN.md)

**Original algorithm and scripts** Zhaoyan Tian

**AlgoPlasma integration and documentation** Yinjian Zhao

How much can a cut in the final permanent-magnet ring flatten the exit separatrix while preserving a predominantly axial field in the body of the stage? This example couples a two-dimensional axisymmetric FEMM magnetostatic solve to a discrete search over ring profiles.

## Design problem

| Profile | Variables in command-line order (mm) | Uncut baseline |
| --- | --- | --- |
| Step | `Ls` axial step length measured from the exit, `ts` remaining radial thickness | `0 5` |
| Trapezoid | `t_up`, `t_exit` thicknesses at the start and end of the slope, `s_start`, `s_end` axial positions measured from the upstream face | `5 5 0 30` |

For each geometry, a coarse solve locates the exit-axis null. A refined solve yields the smoothed axial-field zero `Bz(0,z0)=0`. Starting near that point, the code follows one zero-flux branch radially to the channel radius. Ambiguous branches fail the numerical check. The objective `H` (mm) is the largest sampled axial coordinate minus the smallest, including the separately located axis point. Smaller values correspond to a flatter exit separatrix.

The constraint `J_body < 0.01` limits the volume-weighted fraction of squared field in the radial component. The numerator integrates `r Br²` and the denominator integrates `r (Br²+Bz²)` over the same meridional region, with radii from 1 to 8 mm and the central 60% of the last ring's axial length. Mirror ratios, wall fields and the axial position of the null are diagnostics.

## Run

From this directory in Linux or WSL, install the numerical dependencies and preview the geometry grids. These checks run without FEMM.

```sh
python3.12 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
python run.py step preview
python run.py trapezoid preview
```

Expect 151 and 19,537 distinct geometries, respectively. To solve a magnetic field or run a search, build the headless FEMM 5 executable and install its matching TCP Python binding (`pyfemm-qt`). The source archive records FEMM build `v5.0.20261021`. Set the first path to the built source tree on your system.

The geometry previews also passed with NumPy 2.3.4, SciPy 1.16.3 and Matplotlib 3.10.7. [FEMM release and Linux build instructions](https://github.com/dcm3c/femm-qt/tree/v5.0.20261021)

```sh
FEMM5_SOURCE=/path/to/femm5-source
python -m pip install "$FEMM5_SOURCE/pyfemm"
export FEMM_DIR="$FEMM5_SOURCE/build/bin"
test -x "$FEMM_DIR/femm_headless"
python -c 'from femm import FemmSession; print(FemmSession.__name__)'
python run.py step solve --variables 0 5 --output output/step-baseline
python run.py trapezoid solve --variables 4 2 2 30 --output output/trapezoid-example
```

Choose a fresh output directory for each solve. The following reproducible search evaluates a small initial population. Increase `--max-generations` to evolve the population. Both profiles support constrained differential evolution. The trapezoid profile also accepts `--method enumerate` for a complete discrete-grid search.

```sh
python run.py step optimize --seed 42 --searches 1 --population 5 --max-generations 0 --workers 2
```

## Inspect the results

The README in the supplied `hempt-source.zip` reports the following examples at its default settings. The trapezoid lies close to the constraint boundary. When comparing designs, repeat the single solves in new directories with finer `--axis-mesh-mm` and `--body-step-mm` values to check sensitivity.

| Profile and parameters (mm) | H (mm) | J_body |
| --- | ---: | ---: |
| Uncut baseline | 1.057365 | 0.003430812 |
| Trapezoid `4 2 2 30` | 0.449941 | 0.009910782 |

A single solve writes `separatrix_metrics.json` (span field `sampled_span_including_separate_axis_z0_mm`), `separatrix_points.csv` (off-axis trace), `diagnostics.json` (including `J_body`) and `body_field_grid.csv` (field samples for quadrature). A search writes `evaluations.csv` with feasibility and span per candidate, and `summary.json` with `best_evaluated_feasible`. Differential evolution reports the best design among those evaluated. A complete-grid minimum requires a full enumeration with all evaluations resolved.

## Adapt the example

1. Change the design variables, admissible grid and geometry in the selected [step](cases/step/geometry.py) or [trapezoid](cases/trapezoid/geometry.py) geometry module.
2. Change separatrix extraction, sampling or the body-field integral in [field_analysis.py](common/field_analysis.py). For a new objective, update its lookup and ranking in the corresponding case's `optimizer.py`.
3. Set the physical threshold and residual in [physics_constraints.py](common/physics_constraints.py). If you introduce new recorded metrics, update the case's `results.py` column definitions.

## Source and citation

Zhaoyan Tian, Yinjian Zhao, Tongyu Li, and Daren Yu. *An Automated Framework for Magnetic-Circuit Optimization of HEMPT Based on Magnetic Separatrix Metrics and Differential Evolution* (2026). [arXiv:2612.12410](https://arxiv.org/abs/2612.12410)

The HEMPT implementation and example values come from the supplied `hempt-source.zip`. For the AlgoPlasma collection, cite Yinjian Zhao et al., *AlgoPlasma: Open algorithms for plasma modeling*, SoftwareX 36 (2026), 103176. [DOI](https://doi.org/10.1016/j.softx.2026.103176)

<!-- Contributor: Codex (supplement preparation), 2026-12-07 12:20 +0800 -->
<!-- Contributor: Codex (verified preview environment), 2026-12-07 12:25 +0800 -->
<!-- Contributor: Codex (supplement credits), 2026-12-07 12:44 +0800 -->

<!-- 2026-12-09 13:33 +08:00 | Yinjian Zhao (Codex-assisted) -->

<!-- 2026-12-09 15:24 +08:00 | Yinjian Zhao | record original authorship (Codex-assisted) -->
