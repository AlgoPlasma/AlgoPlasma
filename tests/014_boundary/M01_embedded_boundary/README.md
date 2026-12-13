# M01_embedded_boundary Tests

[简体中文](README.zh-CN.md)

Automated CMake/CTest regression suite for [`M_Boundary/M01_embedded_boundary`](../../../M_Boundary/M01_embedded_boundary/README.md).
Algorithm documentation lives in [docs/source/rst_files/M_Boundary/M01_embedded_boundary.rst](../../../docs/source/rst_files/M_Boundary/M01_embedded_boundary.rst), and the Sphinx test summary lives in [docs/source/tests/014_boundary/index.rst](../../../docs/source/tests/014_boundary/index.rst).

## Requirements

- CMake 3.20+, C++17 compiler, MPI (with launcher), OpenMP, and Python 3 (for fixture generation).
- Eigen3 (optional; required only when enabling `M01_EB_ENABLE_CEB_WALL_FLUX` or `M01_EB_ENABLE_CEB_HIGH_ORDER`).

## Registered CTest cases

| CTest name | Source / script | Checks |
| --- | --- | --- |
| `M01_EB_sampled_sdf` | `test_sampled_sdf.cpp` | `EB_SDF_V1` header parsing, trilinear interpolation, coverage bounds, and invalid files |
| `M01_EB_virtual_interpolation` | `test_virtual_interpolation.cpp` | Linear and constant-slope fallback, changing wall values, and invalid inputs |
| `M01_EB_geometry_1`, `_2`, `_4` | `test_eb_geometry.cpp` | Analytic uniform-grid cut-cell geometry, MPI partitioning, and halo consistency on 1, 2, and 4 ranks |
| `M01_EB_geometry_weighted_4` | `test_eb_geometry.cpp` | Weighted cut-cell partitioning on 4 ranks |
| `M01_EB_make_sphere_sdf` | `make_sphere_sdf.py` | Fixture generator producing `sphere65.sdf` |
| `M01_EB_sdf_geometry_1`, `_4` | `test_eb_geometry.cpp` | Sampled-SDF cut-cell geometry on 1 and 4 ranks |
| `M01_EB_make_ceb_fixture` | `make_ceb_fixture.py` | Fixture generator producing synthetic `CARTEB01/02/03` packets |
| `M01_EB_ceb` | `test_ceb_geometry.cpp` | All three packet versions, corrupt-file handling, and physical cell/face queries |
| `M01_EB_ceb_wall_flux` *(opt-in)* | `test_ceb_wall_flux.cpp` | Slanted/aligned wall-normal derivative weights, integrated flux, and sample rejection |
| `M01_EB_ceb_high_order` *(opt-in)* | `test_ceb_high_order.cpp` | Shared faces, slanted walls, polygon integrals with holes, tiny translated polygons, nonuniform axes, and invalid inputs |
| `M01_EB_ceb_real_packet` *(optional)* | `test_ceb_geometry.cpp` | Read-only verification against a local archived reference packet when `-DM01_EB_REAL_CEB_PACKET=<path>` is supplied |

## Build and run

Run from the repository root.

Base suite (11 tests):

```bash
cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-m01-eb-tests -j
ctest --test-dir build-m01-eb-tests --output-on-failure
```

Full suite with optional high-order CEB tests (13 tests):

```bash
cmake -S tests/014_boundary/M01_embedded_boundary -B build-m01-ceb-tests -DCMAKE_BUILD_TYPE=Release \
  -DM01_EB_ENABLE_CEB_WALL_FLUX=ON -DM01_EB_ENABLE_CEB_HIGH_ORDER=ON
cmake --build build-m01-ceb-tests -j
ctest --test-dir build-m01-ceb-tests --output-on-failure
```

If `Eigen3::Eigen` is not auto-discovered, append `-DM01_EB_EIGEN_INCLUDE_DIR=<path containing Eigen/SVD>`.

## Pass criteria and cleanup

Every test passes when CTest reports `100% tests passed` with exit code `0`. All build artifacts and generated fixtures stay inside your chosen out-of-source build directory (`build-m01-eb-tests/` or `build-m01-ceb-tests/`); remove those directories to clean up.
