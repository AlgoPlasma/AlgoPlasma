# L02_embedded_boundary Tests

[简体中文](README.zh-CN.md)

Automated CMake/CTest regression suite for [`L_Boundary/L02_embedded_boundary`](../../../L_Boundary/L02_embedded_boundary/README.md).
Algorithm documentation lives in [docs/source/rst_files/L_Boundary/L02_embedded_boundary.rst](../../../docs/source/rst_files/L_Boundary/L02_embedded_boundary.rst), and the Sphinx test summary lives in [docs/source/tests/013_boundary/index.rst](../../../docs/source/tests/013_boundary/index.rst).

## Requirements

- CMake 3.20+, C++17 compiler, MPI (with launcher), OpenMP, and Python 3 (for fixture generation).
- Eigen3 (optional; required only when enabling `L02_EB_ENABLE_CEB_WALL_FLUX` or `L02_EB_ENABLE_CEB_HIGH_ORDER`).

## Registered CTest cases

| CTest name | Source / script | Checks |
| --- | --- | --- |
| `L02_EB_sampled_sdf` | `test_sampled_sdf.cpp` | `EB_SDF_V1` header parsing, trilinear interpolation, coverage bounds, and invalid files |
| `L02_EB_virtual_interpolation` | `test_virtual_interpolation.cpp` | Linear and constant-slope fallback, changing wall values, and invalid inputs |
| `L02_EB_geometry_1`, `_2`, `_4` | `test_eb_geometry.cpp` | Analytic uniform-grid cut-cell geometry, MPI partitioning, and halo consistency on 1, 2, and 4 ranks |
| `L02_EB_geometry_weighted_4` | `test_eb_geometry.cpp` | Weighted cut-cell partitioning on 4 ranks |
| `L02_EB_make_sphere_sdf` | `make_sphere_sdf.py` | Fixture generator producing `sphere65.sdf` |
| `L02_EB_sdf_geometry_1`, `_4` | `test_eb_geometry.cpp` | Sampled-SDF cut-cell geometry on 1 and 4 ranks |
| `L02_EB_make_ceb_fixture` | `make_ceb_fixture.py` | Fixture generator producing synthetic `CARTEB01/02/03` packets |
| `L02_EB_ceb` | `test_ceb_geometry.cpp` | All three packet versions, corrupt-file handling, and physical cell/face queries |
| `L02_EB_ceb_wall_flux` *(opt-in)* | `test_ceb_wall_flux.cpp` | Slanted/aligned wall-normal derivative weights, integrated flux, and sample rejection |
| `L02_EB_ceb_high_order` *(opt-in)* | `test_ceb_high_order.cpp` | Shared faces, slanted walls, polygon integrals with holes, tiny translated polygons, nonuniform axes, and invalid inputs |
| `L02_EB_ceb_real_packet` *(optional)* | `test_ceb_geometry.cpp` | Read-only verification against a local archived reference packet when `-DL02_EB_REAL_CEB_PACKET=<path>` is supplied |

## Build and run

Run from the repository root.

Base suite (11 tests):

```bash
cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-l02-eb-tests -j
ctest --test-dir build-l02-eb-tests --output-on-failure
```

Full suite with optional high-order CEB tests (13 tests):

```bash
cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-ceb-tests -DCMAKE_BUILD_TYPE=Release \
  -DL02_EB_ENABLE_CEB_WALL_FLUX=ON -DL02_EB_ENABLE_CEB_HIGH_ORDER=ON
cmake --build build-l02-ceb-tests -j
ctest --test-dir build-l02-ceb-tests --output-on-failure
```

If `Eigen3::Eigen` is not auto-discovered, append `-DL02_EB_EIGEN_INCLUDE_DIR=<path containing Eigen/SVD>`.

## Pass criteria and cleanup

Every test passes when CTest reports `100% tests passed` with exit code `0`. All build artifacts and generated fixtures stay inside your chosen out-of-source build directory (`build-l02-eb-tests/` or `build-l02-ceb-tests/`); remove those directories to clean up.
