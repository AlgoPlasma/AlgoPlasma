# 014_boundary Tests

[简体中文](README.zh-CN.md)

This directory contains automated CTest regression suites for [L_Boundary](../../L_Boundary/README.md).

## Test directories

| Directory | Module tested | Coverage |
| --- | --- | --- |
| [`L02_embedded_boundary`](L02_embedded_boundary/README.md) | [`L_Boundary/L02_embedded_boundary`](../../L_Boundary/L02_embedded_boundary/README.md) | 11 base CTest cases (sampled SDF, analytic/SDF MPI geometry & halo, virtual interpolation, CEB packets) plus 2 optional Eigen high-order cases (wall flux, cubic section & quartic axis) |

## Quick run

Run from the repository root (requires CMake 3.20+, C++17, MPI, OpenMP, and Python 3):

```bash
cmake -S tests/014_boundary/L02_embedded_boundary -B build-l02-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-l02-eb-tests -j
ctest --test-dir build-l02-eb-tests --output-on-failure
```

For optional high-order CEB tests, Eigen configuration, and per-test descriptions, see [`L02_embedded_boundary/README.md`](L02_embedded_boundary/README.md) and the Sphinx page [docs/source/tests/014_boundary/index.rst](../../docs/source/tests/014_boundary/index.rst).
