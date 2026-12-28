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

## Read physical moments

For a supported graph, include [moments.hpp](include/algoplasma/geometry/moments.hpp) and call `prepare_moments(graph, request)` once. The result owns a read-only graph and tables indexed by the original bodies and faces. For the default XYZ degrees (3, 3, 2), `volume(id)` provides integrals through degree three, `face(id)` provides scalar area moments through degree three and oriented normal moments through degree two. Each row supplies its own expansion centre. Compact regular cells share precomputed values by power. For a trimmed section or a quadratic envelope, check that the graph retained a supported finite partition. The [moment guide](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/moments.rst) lists the available finite surfaces, cylindrical coordinates and hierarchy rules.

Build and run the [sphere consumer](../../examples/M02_multimaterial_eb_geometry/material_moments_getting_started.cpp) after configuring M02. It checks the plasma average of `x²` (1/20), its spherical surface integral (π/96) and its outward gradient flux (π/24).

```bash
cmake --build .build-m02 --target material_moments_getting_started
.build-m02/material_moments_getting_started
```

## Prepare a moving boundary

Choose the representation once per physical step. For a complete Cartesian grid, [topology_resources.hpp](include/algoplasma/geometry/topology_resources.hpp) supplies `make_topology_request(grid, geometry_version, version, def, TopologyRoute::Connectivity)`. The full-turn cylindrical counterpart is `make_topology_options(grid, geometry_version, version, def)`. Both return ordinary editable requests with estimates for the grid and expression. Explicit limits remain in effect. Estimates do not guarantee a successful proof.

Keep the analytic graph active while [projecting](include/algoplasma/geometry/level_set_projection.hpp) one sign source with two open phases. `project_level_set` checks the domain, signs and local interpolation quality. Rejecting an unresolved cell is the default. A [nodal field](include/algoplasma/geometry/level_set.hpp) describes a continuous piecewise linear interface. The Cartesian compact graph takes XYZ nodes with z fastest. The full-turn snapshot rotates a single axisymmetric RZ field with z fastest. Build the next graph under a new geometry version and [compare its retained crossings](include/algoplasma/geometry/level_set_change.hpp) with the last nodal graph. An absent displacement bound indicates a change in nodal signs. Prepare new moments even when all signs are unchanged.

The [one-step example](../../examples/M02_multimaterial_eb_geometry/level_set_step.cpp) advances a plane at a prescribed speed. It checks the conversion before switching tables. The host owns time integration, physical error tolerances, state transfer and publication. The [user guide](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/level-set.rst) covers the guarantees and API changes.

```bash
cmake --build .build-m02 --target level_set_step
.build-m02/level_set_step
```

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

The [Hall moment example](../../examples/M02_multimaterial_eb_geometry/README.md) plots plasma volume, outlet area and wall normal moments through degree eight and checks each integral analytically.

```bash
bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh --moments
```

The [Cartesian example](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_channel_case.cpp) and the [full-turn cylindrical example](../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp) share the [channel function](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_geometry.hpp). The inner and outer radii are 35 and 50 mm. The exit is at `z = 25 mm`. Print compact graph statistics for an 8³ Cartesian mesh with this command.

```bash
.build-m02/hall_channel_case 8 8 8 --connectivity
```

Expect 640 fragments, 1,560 openings and 128 EB faces. The cylindrical case uses three mesh levels. ML0 and ML2 meet directly at the exit across 16 plasma openings and 32 EB faces.

### Four materials in two cells

The [four-material example](../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp) cuts two adjacent cells with a plane and a curved surface. Their shared face has five openings. Two of them connect distinct B fragments in the left cell to the same B fragment in the right cell.

[Running and plotting](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples.rst) · [Examples and validation](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/validation.rst) · [Construction performance](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implementation.rst)

## Build and test independently

Use C++17, CMake ≥ 3.20, CGAL 5.6 with Core, Boost, GMP/GMPXX, MPFR ≥ 4.2.0, nlohmann JSON ≥ 3.11 and IBEX 2.9.1. The test script also uses the Python 3 standard library. CMake checks the CGAL version and [specific header hashes](notices/THIRD_PARTY_NOTICES.md).

The tested configuration used GCC 13.3, CMake 3.28.3, Ubuntu CGAL `5.6-1build3`, Boost 1.83, GMP 6.3, MPFR 4.2.1, nlohmann JSON 3.11.3 and static IBEX with static GAOL (`-DINTERVAL_LIB=gaol -DLP_LIB=none`).

Use the CMake target below on Linux x86-64 with SSE2 and a GNU-compatible linker. For static M02 the final executable link protects the host rounding mode across GAOL initialization and cleanup. Linking the bare M02 archive omits these options. The protection applies to all unresolved calls to those GAOL symbols at this link, including direct calls from the host. Calls already bound inside another object or shared library are outside this scope. Set up the arithmetic environment explicitly for independent interval work.

For nonstandard installations, set `GEOMETRY_DEPS` and `IBEX_PREFIX` to the general dependency prefix and the IBEX installation prefix respectively. Use this invocation of the script.

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh \
    "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS" \
    "-DIBEX_DIR=$IBEX_PREFIX/share/ibex/cmake"
```

The script defaults to `.build-m02`. Multi-configuration generators place executables in `.build-m02/Release/`. After the script completes, run the full default suite.

```bash
cmake --build .build-m02 --config Release --parallel 2
ctest --test-dir .build-m02 -C Release --parallel 4 --output-on-failure --no-tests=error
```

The [test guide](../../tests/014_boundary/M02_multimaterial_eb_geometry/README.md) lists expected results for the standalone checks. Configure with `ALGOPLASMA_EB_EXTENDED_TESTS=ON` to supplement the 14 default tests with 25 [extended regressions](../../tests/014_boundary/M02_multimaterial_eb_geometry/Regression.cmake).

## Host integration

For a host CMake project at the repository root, replace `my_solver` with the name of an existing target.

```cmake
add_subdirectory(M_Boundary/M02_multimaterial_eb_geometry)
target_link_libraries(my_solver PRIVATE AlgoPlasma::M02_EB_Geometry)
```

[Public headers](include/algoplasma/geometry/) · [Source groups](cmake/GeometrySources.cmake) · [GPL-3.0-only](LICENSE) · [Third-party notices](notices/THIRD_PARTY_NOTICES.md) · [File history](notices/FILE_HISTORY.md)

<!-- 2026-12-28 12:04 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
