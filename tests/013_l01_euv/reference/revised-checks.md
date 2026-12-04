# Inputs for model and PIC checks

These are unchanged subsets distributed with *An analytical fluid model and a semi-analytical extension for EUV-induced hydrogen plasma near a photoemitting mask* by Yinjian Zhao and Zhe Liu. Yinjian Zhao (赵隐剑) contributed the model and manuscript materials. The table gives the source paths and SHA-256 checksums for the benchmark underlying [arXiv:2612.01003v1](https://arxiv.org/abs/2612.01003v1). The central-column profiles and three-dimensional PIC slices are documented in the [comparison data inventory](README.md).

| Source archive path | SHA-256 |
| --- | --- |
| `data/benchmark-checks.npz` | `ed27ece7c91debd4e2e431fc0317103f7f1e615db2cc846fc216784578fd5a9b` |
| `data/feedback-checks.npz` | `76e310534f8f1ba4dc7e3e46c96ffde5b7c53f299c4870193ce5cc123f1611fa` |
| `supplement/forward/birth-speeds.npz` | `62d82dfeb67cd13d9d2825660808dfed5476680cc85517986ce592326f8c507a` |
| `supplement/forward/mesh.npz` | `afd5bdd89a2d9e80f4d4f37b73174fa587fac6c705274b5239991ca496278df5` |

The first archive contains 10 ns raw electron moments, refined force controls, the switch-off ion number ledger, species-resolved PIC wall counts and the modeled one-way flux. A NaN in the last squared-weight interval means that the paired cumulative squared weights were unavailable. The second archive contains the staggered post-reversal fields, densities, wall currents and the electron-integration refinement. The last two archives provide the input speed quadratures, diagnostic mesh and time coordinates used in the independent forward example.

Use `examples/L01_euv_mask_plasma/paper_checks.py` with NumPy to recalculate the diagnostic tables. It uses the same physical-cell definitions and optical sheath constants as the manuscript's `build_bench_figures.py`, `supplement/gauss-check.py` and `supplement/check_feedback.py`. The independent optical forward/scoring scripts and their two input tables are under `examples/L01_euv_mask_plasma/paper_forward/`. Physical inputs and numerical quadrature follow the manuscript release. The bundled version computes the cumulative Simpson primitive explicitly on the same uniform grid and resolves its scorer's default archive path relative to the package.

<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:34 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:41 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800 -->
