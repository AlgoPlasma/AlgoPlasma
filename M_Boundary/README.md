# M_Boundary

[简体中文](README.zh-CN.md)

Choose M01 for cut-cell metrics and local wall reconstruction on Cartesian meshes. Choose M02 to identify material regions, their interfaces and interlevel connections on supported Cartesian and cylindrical meshes. Both libraries build independently. The host owns the mesh, global assembly and field solve.

## Directories

| Directory | Algorithm | Main outputs |
| --- | --- | --- |
| [`M01_embedded_boundary`](M01_embedded_boundary/README.md) | 3-D uniform-grid EB cut-cell geometry (`ExternalAnalytic` / `EB_SDF_V1`), compressed extruded CEB packets (`CARTEB01/02/03`), normal-derivative stencils, virtual interpolation, and optional high-order CEB weights | Cut-cell gas volumes, open-face areas/centroids, wall geometry, and local derivative/integral/interpolation weights |
| [`M02_multimaterial_eb_geometry`](M02_multimaterial_eb_geometry/README.md) | Multi-material EB geometry from implicit functions and sign rules | Connected material fragments, openings, interfaces, ML/MG provenance and point queries |

**Material sign conventions.** M01 treats the positive side of the implicit function as gas. In M02, input rules assign a material to each side. When reusing an expression across both modules, check that the positive and negative sides refer to the intended materials.

## Build and dependencies

`M01_embedded_boundary` is a standalone C++17 static library (`AlgoPlasma::M01_EB`) built with CMake 3.20+, MPI, and OpenMP. Optional high-order CEB reconstruction targets (`M01_EB_ENABLE_CEB_WALL_FLUX`, `M01_EB_ENABLE_CEB_HIGH_ORDER`) are off by default and require Eigen when enabled.

`AlgoPlasma::M02_EB_Geometry` uses C++17, CGAL, IBEX and the [dependencies listed in M02](M02_multimaterial_eb_geometry/README.md#build-and-test-independently).

## Documentation and tests

- Module documentation, numerical lessons, and API guides: [docs/source/rst_files/M_Boundary.rst](../docs/source/rst_files/M_Boundary.rst)
- Automated regression tests and build commands: [tests/014_boundary](../tests/014_boundary/README.md) and [docs/source/tests/014_boundary/index.rst](../docs/source/tests/014_boundary/index.rst)

<!-- 2026-12-20 17:34 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-21 13:33 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
