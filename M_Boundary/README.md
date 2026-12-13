# M_Boundary

[简体中文](README.zh-CN.md)

This group provides boundary geometry and local boundary-discretization algorithms for Cartesian grids. Embedded-boundary (EB) modules describe physical walls cutting through regular meshes and return local geometry and reconstruction weights; host solvers assemble global linear systems and apply outer-box boundary conditions.

## Directories

| Directory | Algorithm | Main outputs |
| --- | --- | --- |
| [`M01_embedded_boundary`](M01_embedded_boundary/README.md) | 3-D uniform-grid EB cut-cell geometry (`ExternalAnalytic` / `EB_SDF_V1`), compressed extruded CEB packets (`CARTEB01/02/03`), normal-derivative stencils, virtual interpolation, and optional high-order CEB weights | Cut-cell gas volumes, open-face areas/centroids, wall geometry, and local derivative/integral/interpolation weights |

## Build and dependencies

`M01_embedded_boundary` is a standalone C++17 static library (`AlgoPlasma::M01_EB`) built with CMake 3.20+, MPI, and OpenMP. Optional high-order CEB reconstruction targets (`M01_EB_ENABLE_CEB_WALL_FLUX`, `M01_EB_ENABLE_CEB_HIGH_ORDER`) are off by default and require Eigen when enabled.

## Documentation and tests

- Module documentation, numerical lessons, and API guides: [docs/source/rst_files/M_Boundary.rst](../docs/source/rst_files/M_Boundary.rst)
- Automated regression tests and build commands: [tests/014_boundary](../tests/014_boundary/README.md) and [docs/source/tests/014_boundary/index.rst](../docs/source/tests/014_boundary/index.rst)
