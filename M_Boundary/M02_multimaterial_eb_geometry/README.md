# M02 Multi-material Embedded Boundary Geometry

[简体中文](README.zh-CN.md) · [Boundary modules](../README.md) · [Illustrated guide](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry.rst)

M02 builds a static connectivity graph from a mesh, implicit functions and material rules. Each connected region of one material inside a cell is a **fragment**. An opening connects fragments of the same material in neighboring cells. An embedded boundary (EB) identifies the fragments on either side of a material interface.

The host supplies the mesh and controls refinement. M02 provides geometry and connectivity. For fixed geometry, reuse the graph across time steps and store fields such as potential and density separately.

## Run the single-cell example

Run these commands from the repository root. For a first build, check the [dependencies](#build-and-test-independently) below.

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh
.build-m02/material_topology_getting_started
```

The first command builds the examples and checks the double-cap and Hall channel cases. The second runs the [single-cell sphere example](../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp). In a unit cube `[0,1]³`, with coordinates in metres, set `f = x*x + y*y + z*z - 1/4`. Assign plasma to `f < 0` and wall material to `f > 0`.

![A sphere divides one cell into two fragments. The three faces through the origin split in two. The opposite faces stay whole.](../../docs/source/images/M_Boundary/M02_multimaterial_eb_geometry/octant.svg)

```text
material=plasma incidences=4
material=wall incidences=7
physical_cells=1 fragments=2 eb_faces=1 faces=10 incidences=11
```

Nine exterior patches and one internal spherical surface give 10 faces. Each fragment contributes one incidence for every face on its boundary. Both fragments share the sphere, so the graph has 11 incidences.

## Input and API selection

For new cases, use [schema v2](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implicit-input.md). Fill an `Input` in C++ or use `read_json_file` to load the [JSON example](../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/implicit_three_materials.json). Validate the definition with `check` before passing it to a graph builder with your mesh.

- Choose `xyz` or `r_phi_z`. Use metres and radians. Expressions support arithmetic and functions such as `abs`, `min`, `max`, `sin` and `cos`. Material rules can combine sign tests on several functions.
- Each interior region needs a unique material assignment. At a zero, M02 checks the rules on both sides to determine whether a material interface exists. [Schema v1](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/affine-v1.md) remains available for existing planar affine inputs and validation cases.

The functions below belong to `algoplasma::geometry::implicit`. Here `def` is a checked definition and `req` is a build request. For material and face adjacency queries on supported nonperiodic, full-domain, single-level Cartesian3 meshes, start with the compact graph.

| Task | C++ entry point | Result |
| --- | --- | --- |
| [Compact graph](include/algoplasma/geometry/material_connectivity.hpp) | `build_material_topology(def, req, ConnectivityOnly{})` | Derives regular neighbors from grid indices and exposes fragments, openings and EB faces in cut regions |
| [Full snapshot](include/algoplasma/geometry/implicit_topology.hpp) | `build_material_topology(def, req)` | Stores fragments, faces, edges, vertices and their incidences explicitly |
| [Full-turn cylindrical grid](include/algoplasma/geometry/cylindrical_grid.hpp) | `build_material_topology(def, grid, options)` | Uses host radial and axial edges and uniform sectors, accounting for the periodic seam and axis |
| [Mesh levels (ML)](include/algoplasma/geometry/hierarchy_topology.hpp) | `build_ml_material_topology(def, grids, coverage, options)` | Provides per-level graphs and identifies the active fragments on either side of each interlevel patch |
| [Multigrid (MG)](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/hierarchy.rst) | `coarsen_material_topology(fine, target, step)` | Coarsens an existing graph within one ML level and retains the fine sources of coarse fragments and faces |

In the [single-cell example](../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp), `definition` has passed validation and `request` contains the mesh, versions and analysis budget. The compact graph gives direct access to the fragments in a cell.

```cpp
const auto built = build_material_topology(definition, request, ConnectivityOnly{});
if (!built) { diagnostics(built.diagnostics); return 2; }
const auto& graph = *built.value;
const auto bodies = graph.fragments_at(request.grid.first_cell);
```

Use `for_each_face` to visit each face once and `for_each_incident` to visit a fragment's incidences. Addresses and IDs belong to their graph. Rebind field data after rebuilding.

Each builder supports a specific set of geometries. For a full snapshot, check the result first, then `built.value->snapshot`. If the snapshot is absent, inspect `failures` for the stage, cell and cause. An expression can evaluate successfully even when the topology cannot be established. See [API coverage and diagnostics](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/reference.rst).

Run `.build-m02/material_topology_getting_started double-cap` for the full snapshot example. The surface cuts both end faces, giving 11 faces and 12 incidences.

## More examples

### Hall thruster channel

The [Cartesian example](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_channel_case.cpp) and the [full-turn cylindrical example](../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp) share the [channel function](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_geometry.hpp). The inner and outer radii are 35 and 50 mm. The exit is at `z = 25 mm`. Print compact graph statistics for an 8³ Cartesian mesh with this command.

```bash
.build-m02/hall_channel_case 8 8 8 --connectivity
```

Expect 640 fragments, 1,560 openings and 128 EB faces. The cylindrical case uses three mesh levels. ML0 and ML2 meet directly at the exit across 16 plasma openings and 32 EB faces.

### Four materials in two cells

The [four-material example](../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp) cuts two adjacent cells with a plane and a curved surface. Their shared face has five openings. Two of them connect distinct B fragments in the left cell to the same B fragment in the right cell.

[Running and plotting](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples.rst) · [Examples and validation](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/validation.rst) · [Construction performance](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implementation.rst)

## Build and test independently

Use C++17, CMake ≥ 3.20, CGAL 5.6 with Core, Boost, GMP/GMPXX, MPFR, nlohmann JSON ≥ 3.11 and IBEX 2.9.1. The test script also uses the Python 3 standard library. CMake checks the CGAL version and [specific header hashes](notices/THIRD_PARTY_NOTICES.md).

The tested configuration used GCC 13.3, CMake 3.28.3, Ubuntu CGAL `5.6-1build3`, Boost 1.83, GMP 6.3, MPFR 4.2.1, nlohmann JSON 3.11.3 and IBEX with GAOL (`-DINTERVAL_LIB=gaol -DLP_LIB=none`).

For nonstandard installations, set `GEOMETRY_DEPS` and `IBEX_PREFIX` to the general dependency prefix and the IBEX installation prefix respectively. Use this invocation of the script.

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh \
    "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS" \
    "-DIBEX_DIR=$IBEX_PREFIX/share/ibex/cmake"
```

The script defaults to `.build-m02`. Multi-configuration generators place executables in `.build-m02/Release/`. After the script completes, run all 21 default regressions.

```bash
cmake --build .build-m02 --config Release --parallel 2
ctest --test-dir .build-m02 -C Release --parallel 4 --output-on-failure --no-tests=error
```

The [test guide](../../tests/014_boundary/M02_multimaterial_eb_geometry/README.md) lists expected results for the standalone checks. Configure with `ALGOPLASMA_EB_EXTENDED_TESTS=ON` to add 33 [extended regressions](../../tests/014_boundary/M02_multimaterial_eb_geometry/Regression.cmake).

## Host integration

For a host CMake project at the repository root, replace `my_solver` with the name of an existing target.

```cmake
add_subdirectory(M_Boundary/M02_multimaterial_eb_geometry)
target_link_libraries(my_solver PRIVATE AlgoPlasma::M02_EB_Geometry)
```

[Public headers](include/algoplasma/geometry/) · [Source groups](cmake/GeometrySources.cmake) · [GPL-3.0-only](LICENSE) · [Third-party notices](notices/THIRD_PARTY_NOTICES.md) · [File history](notices/FILE_HISTORY.md)

<!-- 2026-12-21 13:36 +0800 | Kunpeng Zhong | rewrite (Codex-assisted) -->
