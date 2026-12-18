# D08 particle tests on a uniform cylindrical grid

[简体中文](README.zh-CN.md)

Run the same three-dimensional particle model with either the explicit Poisson solve or the D08 semi-implicit effective-potential (EP) solve. Both advance electrons and ions in three dimensions. The rotating xenon case uses a prescribed axial magnetic field. D08 uses the freshly deposited densities to update the response coefficient and rebuild the matrix each step.

Build from this directory with GNU Fortran, MPI and double-precision HYPRE. Set `HYPRE_INC` and `HYPRE_LIB` for a custom installation.

```bash
mkdir -p work
bash build.sh work/pic_3draz
```

## Electron plasma oscillation

Compare the two schemes at five time steps. The analysis uses NumPy, SciPy and Matplotlib.

```bash
python3 run_study.py work/pic_3draz work/cold --case cold --ranks 4
python3 analyze.py work/cold --plots
```

## Rotating xenon reference pair

Supply the original `reflecting/rotating/input_fine` directory, including its `manifest.json` and little-endian binary64 particle shards. The archive is external to this repository.

```bash
python3 run_archived_pair.py work/pic_3draz /path/to/input_fine work/archive_results
python3 plot_ecdi.py work/archive_results
```

The runner verifies the input hashes and runs the two methods in sequence with four MPI ranks each. They share the same archived particles, 24 × 96 × 4 uniform mesh and 5 ps time step. Each run advances to 100 ns, writing `input.nml`, `case.json`, `run.log`, `ecdi_patches.csv` and `ecdi_modes.csv` under its own output directory. Both use the reference particle weights, reflecting walls and initial velocity time level and solve for the total potential with radial electrode voltages of 0 and 61.0156 V.

The [particle test guide](../../../../docs/source/tests/001_poisson/D08_particle.rst) records the diagnostic window, probe and measured results. The [D08 test directory](../README.md) provides a short automated regression with generated particles.

<!-- 2026-12-07 00:16 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-07 10:01 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-07 10:39 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-07 11:33 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit -->
