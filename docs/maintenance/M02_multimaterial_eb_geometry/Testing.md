# Choosing M02 checks

[Maintenance entry](INDEX.md) · [Source map](SourceMap.md) · [CTest registration](../../../tests/014_boundary/M02_multimaterial_eb_geometry/Regression.cmake) · [Target sources](../../../tests/014_boundary/M02_multimaterial_eb_geometry/Targets.cmake)

## Use the smallest reproducer first

From the repository root, set `guide=docs/maintenance/M02_multimaterial_eb_geometry`. Run `python3 "$guide/source_map.py" tests compact` for exact CTest names, executable sources and a selection regex. Groups in the tables are **review suggestions**, including nearby regressions. Only an observed backend, diagnostic or test assertion establishes that a specific implementation ran. The same executable can select different tests by argument.

For a configured default build, a compact-only edit can start here.

```bash
b=.build-m02
cmake --build "$b" --config Release --parallel 2 --target regular_cell_section_tests material_topology_getting_started
ctest --test-dir "$b" -C Release -N -R '^(material_connectivity|material_topology_getting_started)$'
ctest --test-dir "$b" -C Release -j4 --no-tests=error --output-on-failure -R '^(material_connectivity|material_topology_getting_started)$'
```

Check the selected **names** against the requested list. `--no-tests=error` cannot detect a filter matching only some tests. `ctest --test-dir "$b" -C Release -N -V` shows the executable, argument and working directory. A source change requires rebuilding the test executable as well as the library.

- If no build exists, use the [module build instructions](../../../M_Boundary/M02_multimaterial_eb_geometry/README.md#build-and-test-independently). The standalone [runner](../../../tests/014_boundary/M02_multimaterial_eb_geometry/run.sh) configures a Release build and runs two double-cap cases and Hall export checks. Build all targets before a full CTest run.
- Extended registration includes the default suite. Run `python3 "$guide/source_map.py" check` for current counts. Use a separately configured build with `-DALGOPLASMA_EB_EXTENDED_TESTS=ON` when needed. A second configure rooted at `tests/014_boundary/M02_multimaterial_eb_geometry` is also supported. Keep a distinct build directory for each CMake source root.
- Keep compiler flags, dependency versions and CPU allocation fixed for comparisons. Respect CTest `PROCESSORS`, especially for four-worker cases. Keep external thread pools at one. The four-worker limit includes the caller. On the local development machine use at most four CPU cores in total and no GPU.
- For a failure record the commit, input and grid, versions, selected overload, work limits, worker count, first diagnostic, failing cell/feature and exact test command. Keep large logs outside the source tree.

## Default tests

| CTest name | Source groups | Main comparison |
| --- | --- | --- |
| `geometry_input` | legacy | v1 loading, evaluation and invalid input |
| `implicit_input` | input logic | v2 names, rules, expressions and domain behavior |
| `topology_connectivity` | legacy | Planar fragments, openings and validation |
| `material_topology_getting_started` | compact quadratic | One octant, two bodies, ten faces and eleven incidences |
| `material_connectivity` | compact quadratic sweep numeric | Compact counts, neighbors, point hits, envelope cases, limits and repeatability |
| `material_topology_fold` | snapshot piecewise logic | Piecewise material boundary and contributing branches |
| `material_multicell_triple` | snapshot piecewise transverse | Multiple materials meeting across a grid face |
| `finite_direction_crease` | queries piecewise | One-sided directions at a crease |
| `cell_regular_section_double_cap_graph` | cartesian boundary adaptive mother snapshot | Two cut end faces, original curve membership and publication |
| `cell_regular_section_double_cap_controls` | cartesian mother numeric | Control inputs and failed proofs or budgets |
| `cell_regular_section_independent_section_graph` | sweep snapshot transverse | Independent section and axial separation through the material API |
| `adaptive_shared_face_public` | adaptive mother boundary queries | Public joins across locally refined faces |
| `numeric_failures` | numeric input | Floating-point setup and restoration errors |
| `cylindrical_grid` | cylindrical numeric | Grid construction, angular coordinates and seam |
| `cylindrical_material` | cylindrical queries | Material adjacency and retained support |
| `cylindrical_channel` | cylindrical | RZ partitions and cap openings |
| `cylindrical_height` | cylindrical queries | Height cuts, sector membership and directions |
| `cylindrical_external_grid` | cylindrical | Host-supplied edges and grid validation |
| `hierarchy_ml_plane` | ml snapshot ordered | Coarse/fine ownership and finite interface pieces |
| `hierarchy_mg_from_ml` | mg ml | MG parent graph derived from an ML layer |
| `hierarchy_mg_cylindrical_steps` | mg cylindrical | Successive cylindrical coarsenings and ancestry |

## Extended tests

| CTest name | Source groups | Main comparison |
| --- | --- | --- |
| `algebraic_planar_clipped` | planar | Restricted algebraic partitions and membership |
| `algebraic_planar_budgets` | planar numeric | Partial evidence and work limits |
| `numeric_propagation` | numeric snapshot | First numerical error through nested calls |
| `native_difference_regression` | planar boundary | Exact native difference operations |
| `single_source_material_quota_construction` | mother snapshot numeric | Piece and binding quotas during construction |
| `native_lifetime` | numeric planar | Native owners and analysis lifetime |
| `neighbor_handoff_Q8` | boundary adaptive | Neighbor handoff and Q8 graph checks |
| `neighbor_handoff_capacity` | boundary numeric | Capacity boundaries and retry behavior |
| `line_near` | logic | Nearby roots and line evidence |
| `finite_geometry_exact` | queries planar | Exact finite support and endpoints |
| `finite_direction_grid_and_tau` | queries snapshot | Grid orientation and source-to-face sign |
| `piecewise_support_rule_support` | piecewise logic | Effective sources after rule filtering |
| `material_graph_paraboloid_and_limits` | snapshot cartesian queries | Single-source curved graph and work limits |
| `material_topology_directions` | snapshot queries | Face reference and outward directions |
| `material_topology_limits` | snapshot numeric | Publication limits and diagnosis |
| `material_multicell_openings` | snapshot piecewise | Distinct connected patches and their endpoints |
| `material_multicell_contacts` | snapshot queries transverse | Lower-dimensional contacts versus ordinary faces |
| `adaptive_shared_face_limits` | adaptive numeric | Failure during adaptive matching |
| `ordered_clip_regression_tangent` | ordered queries | Clipped roots at a tangency and retained branches |
| `cell_regular_section_curved_rims` | cartesian sweep | Nonlinear cap rims |
| `cell_regular_section_section_sweep_neighbors` | sweep snapshot | Joined section neighbors |
| `cell_regular_section_section_sweep_grid4` | sweep snapshot | Swept graph across a larger grid |
| `cell_regular_section_coupled_fiber_multiple_root_public` | sweep ordered | Multiple-root fiber through a public call |
| `topology_threads` | legacy numeric | Repeated v1 construction across task orders |
| `algebraic_context_threads4` | planar numeric | Concurrent algebraic contexts |
| `cylindrical_height_threads4` | cylindrical numeric | Height queries across workers |
| `cylindrical_ml_axial_layout` | ml cylindrical | Coverage boundaries and axial layout |
| `cylindrical_ml_active_windows` | ml cylindrical | Directly active windows and inherited support |
| `cylindrical_ml` | ml cylindrical | Interlevel joins on full turns |
| `hierarchy_parent_plane` | mg ml | Parent aggregation and source ownership |
| `hierarchy_ml_cartesian_stack` | ml mg | Nested hosts, skipped levels and coarse traces |
| `hierarchy_ml_sparse_hole` | ml | Partially populated block layouts |
| `hierarchy_mg_stripes` | mg | Disconnected stripes inside a single parent |

## Gallery examples

These examples emit JSON on standard output. They are separate from the CTest suite. Build the targets if needed.

```bash
cmake --build "$b" --config Release --parallel 2 --target hall_levels_example four_materials_example
"$b/hall_levels_example" | python3 -c 'import json,sys,collections; g=json.load(sys.stdin); print(collections.Counter((p["z_um"],p["role"]) for p in g["interfaces"]))'
"$b/four_materials_example" | python3 -c 'import json,sys; g=json.load(sys.stdin); print([p["ends"] for p in g["faces"] if p["role"]=="opening"])'
```

The executable paths assume the single-configuration build above. For multi-configuration generators, use the executable directory for the selected configuration. The commands summarize output. Check the physical endpoints against the criteria below.

## Independent checks for regressions

1. **Connectivity.** Enumerate all unique faces once and all incidences separately. For a graph with two-sided interior faces, check `incidences = 2*(openings + internal_EB) + exterior`. Also compare unordered endpoint pairs **with multiplicity**, roles, materials and oriented sides. Equal totals can hide exchanged neighbors. Keep point/line contacts separate.
2. **Geometry.** Evaluate the original expression at known interior, exterior and boundary points. Include a point on the infinite continuation outside the actual patch. Check a reversed source with appropriately reversed material rules. For corners compare sets of admissible directions. A synthetic chart seam must not create a new physical endpoint.
3. **Transfers.** In the [Hall stack](../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp), select only the 25 mm outlet. Expect 16 openings and 32 EB pieces between ML0 and ML2. The 12.5 mm join supplies another 48 pieces. The MG result has three fragments and zero original-function evaluations. In the [four-material example](../../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp), check that two of five openings have distinct left B endpoints and the same right B endpoint.
4. **Scheduling.** Hold the request and input fixed. Compare one worker and several workers, including repeated runs and resource failures. Compare physical results across representations, never raw IDs. For a performance change distinguish construction, traversal, validation, peak memory and cut-cell counts. [Historical measurements](../../source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implementation.rst) are context for reproductions.
5. **Branch-specific fixes.** In particular, the transverse group has neighboring tests here. Trace the actual dispatch and add a witness selecting the changed branch when no direct assertion exists. For shared input, numeric or identity changes, broaden the selection beyond the file's primary group.

<!-- 2026-12-21 14:08 +0800 | Kunpeng Zhong | create (Codex-assisted) -->
<!-- 2026-12-21 14:22 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-21 14:32 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
