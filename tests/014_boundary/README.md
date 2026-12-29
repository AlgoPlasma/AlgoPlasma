# 014_boundary Tests

[简体中文](README.zh-CN.md)

This directory contains automated CTest regression suites for [M_Boundary](../../M_Boundary/README.md).

## Test directories

| Directory | Module tested | Coverage |
| --- | --- | --- |
| [`M01_embedded_boundary`](M01_embedded_boundary/README.md) | [`M_Boundary/M01_embedded_boundary`](../../M_Boundary/M01_embedded_boundary/README.md) | 11 base CTest cases (sampled SDF, analytic/SDF MPI geometry & halo, virtual interpolation, CEB packets) plus 2 optional Eigen high-order cases (wall flux, cubic section & quartic axis) |
| [`M02_multimaterial_eb_geometry`](M02_multimaterial_eb_geometry/README.md) | [`M_Boundary/M02_multimaterial_eb_geometry`](../../M_Boundary/M02_multimaterial_eb_geometry/README.md) | Material connectivity, two-cap geometry, cylindrical meshes and ML/MG. 14 default checks plus 25 additional checks in the extended suite (39 total). |

## Quick run · M01

Run from the repository root (requires CMake 3.20+, C++17, MPI, OpenMP, and Python 3):

```bash
cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-m01-eb-tests -j
ctest --test-dir build-m01-eb-tests --output-on-failure
```

For optional high-order CEB tests, Eigen configuration, and per-test descriptions, see [`M01_embedded_boundary/README.md`](M01_embedded_boundary/README.md) and the Sphinx page [docs/source/tests/014_boundary/index.rst](../../docs/source/tests/014_boundary/index.rst).

## Quick run · M02

With the [M02 dependencies](../../M_Boundary/M02_multimaterial_eb_geometry/README.md#build-and-test-independently) installed, verify the two-cap and Hall examples from the repository root.

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh
```

<!-- 2026-12-28 12:04 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
