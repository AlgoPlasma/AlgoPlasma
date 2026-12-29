# Choosing M02 checks

[Maintenance entry](INDEX.md) · [Source map](SourceMap.md) · [CTest registration](../../../tests/014_boundary/M02_multimaterial_eb_geometry/Regression.cmake) · [Target sources](../../../tests/014_boundary/M02_multimaterial_eb_geometry/Targets.cmake)

## Use the smallest reproducer first

From the repository root, set `guide=docs/maintenance/M02_multimaterial_eb_geometry`. Run `python3 "$guide/source_map.py" tests compact` for exact CTest names, executable sources and a selection regex. Groups in the tables are **review suggestions**, including nearby regressions. Only an observed backend, diagnostic or test assertion establishes that a specific implementation ran. The same executable can select different tests by argument.

For a configured default build, a compact-only edit can start here.

```bash
b=.build-m02
cmake --build "$b" --config Release --parallel 2 --target regular_cell_section_tests moment_tests
ctest --test-dir "$b" -C Release -N -R '^(material_connectivity|moments_cartesian)$'
ctest --test-dir "$b" -C Release -j4 --no-tests=error --output-on-failure -R '^(material_connectivity|moments_cartesian)$'
```

Check the selected **names** against the requested list. `--no-tests=error` cannot detect a filter matching only some tests. `ctest --test-dir "$b" -C Release -N -V` shows the executable, argument and working directory. A source change requires rebuilding the test executable as well as the library.

- If no build exists, use the [module build instructions](../../../M_Boundary/M02_multimaterial_eb_geometry/README.md#build-and-test-independently). The standalone [runner](../../../tests/014_boundary/M02_multimaterial_eb_geometry/run.sh) configures a Release build and runs two double-cap cases, Hall export checks and the Hall moment comparison. Build all targets before a full CTest run.
- Extended registration includes the default suite. Run `python3 "$guide/source_map.py" check` for current counts. Use a separately configured build with `-DALGOPLASMA_EB_EXTENDED_TESTS=ON` when needed. A second configure rooted at `tests/014_boundary/M02_multimaterial_eb_geometry` is also supported. Keep a distinct build directory for each CMake source root.
- Keep compiler flags, dependency versions and CPU allocation fixed for comparisons. Respect CTest `PROCESSORS`, especially for four-worker cases. Keep external thread pools at one. The four-worker limit includes the caller. On the local development machine use at most four CPU cores in total and no GPU.
- For a failure record the commit, input and grid, versions, selected overload, work limits, worker count, first diagnostic, failing cell/feature and exact test command. Keep large logs outside the source tree.

## Default tests

Keep one small witness per failure mode. The default build has 11 test programs. The extended build adds compatibility, geometry and concurrency cases. Keep parameter sweeps and performance runs outside the regression suite. A newly reproduced defect should retain its smallest distinguishing assertion. The source map checks that each test translation unit has a registration.

| CTest name | Source groups | Main comparison |
| --- | --- | --- |
| `implicit_input` | input logic | v2 names, rules, expressions and domain behavior |
| `geometry_host` | numeric moments | Default host controls across startup, success, failure, worker access and shutdown |
| `numeric_failures` | numeric input moments | Setup diagnostics and full environment rollback, including partial changes before moment preparation |
| `cell_regular_section_double_cap_graph` | cartesian boundary adaptive mother snapshot | Two cut end faces, original curve membership and publication |
| `cell_regular_section_double_cap_controls` | cartesian mother numeric | Control inputs and failed proofs or budgets |
| `material_connectivity` | compact quadratic numeric | Union and intersection of four balls, orientation, rotated edges and comparison budget cutoff |
| `moments_cartesian` | moments compact quadratic numeric | Thin, translated and decimal boxes, budgets, rounding and readers, sphere octants, ellipsoid envelopes and cross terms |
| `moments_cylinder` | moments cylindrical | Axis, full turn, eighth moment of a narrow sector, curved meridian, refinement limits and analytic XYZ/RZ columns |
| `moments_hall` | moments cylindrical ml mg | Active material index, ordinary openings, skipped layer, disconnected walls and zero-work MG inheritance |
| `solver_geometry` | compact moments | Connected stencils, distinct openings, translated small cuts and variable-coefficient flux |
| `solver_hierarchy` | cylindrical ml mg moments | Per-leaf balances across skipped levels, restriction and oriented immediate sources |
| `nodal_cartesian` | compact moments | All binary corner cases, closure, flux and failure paths |
| `nodal_meridian` | cylindrical moments | P1 meridians, sub-ulp angular openings, axial cuts, point queries and both moment families |
| `level_set_evolution` | compact moments | Advection, normal growth, merger, stationary redistancing drift, independent sphere integrals and rollback |

## Extended tests

| CTest name | Source groups | Main comparison |
| --- | --- | --- |
| `geometry_input` | legacy | v1 loading, evaluation and invalid input |
| `topology_connectivity` | legacy | Planar v1 fragments, openings, refinement and validation |
| `geometry_host_downward` | numeric moments | A downward host policy installed before dependency constructors |
| `numeric_propagation` | numeric snapshot | First numerical error through nested calls |
| `native_difference_regression` | planar boundary | Exact native difference operations |
| `adaptive_shared_face_public` | adaptive mother boundary queries numeric | Arc transport, finite joins, ordinary neighbors and publication failures |
| `material_multicell_triple` | snapshot piecewise transverse queries | Three materials, finite shared patches and a common junction |
| `ordered_clip_regression_tangent` | ordered queries | Clipped roots at a tangency and retained branches |
| `equivalent_field` | logic compact quadratic | Certified strict factors, original domain, orientation, labels and polynomial moments |
| `projection_condition` | moments quadratic | Near-stationary projection, thin cap, sign reversal and mandatory point budget |
| `smooth_section` | compact moments | Tilted and oscillating heights, shared trims and normal moments |
| `polar_quadric` | moments cylindrical | Off-axis ellipsoids crossing the polar axis, sign reversal and point budgets |
| `meridian` | cylindrical moments | Circular meridians, conical branches, poles, enclosed loops and revolved moments |
| `cylindrical_external_grid` | cylindrical | Host-supplied edges and grid validation |
| `moments_plane` | moments snapshot piecewise mother | Tetrahedron, translated fold, three openings, round and elliptic double caps |
| `moments_section` | moments compact sweep | Line, parabola, hyperbola, near-tangent trims and saddle closure across cells |
| `moments_tilt` | moments cylindrical | Tilted and clipped vertical planes, tangent sliver, saddle and cap fans |
| `moments_ml_plane` | moments ml | First moments on each half of a clipped plane, including translated decimal widths |
| `solver_angular` | cylindrical mg moments | Seam and axis flux, XYZ/RZ divergence and volume-average ranks under angular coarsening |
| `level_set_projection` | compact cylindrical | Interval conversion, hidden cuts and cell error bounds |
| `nodal_mg` | cylindrical mg moments | Nodal axis strata, unique seam features and inherited MG integrals |
| `topology_resources` | compact snapshot cylindrical | Grid estimates, explicit caps, large regular and invalid inputs |
| `rz_storage` | cylindrical snapshot queries | Endpoint walks, detached queries, independent owners, exact record and limited relation quotas |
| `cylindrical_height_threads4` | cylindrical numeric queries | Concurrent height, chord, vertical and inherited direction queries |
| `cylindrical_meridian_threads4` | cylindrical numeric queries | Shared nodal planes and circle queries, plus detached P1, radial wave and transverse profile vertex bounds |

## Gallery examples

For [Hall moments](../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp), run the standalone runner above. It checks 27 unnormalised integrals against the closed forms in [moments.py](../../../examples/M02_multimaterial_eb_geometry/hall_channel/moments.py) with no plotting dependency. To regenerate the shared documentation figure from the same executable, run these commands from the root.

```bash
cmake --build "$b" --config Release --parallel 2 --target hall_moments
"$b/hall_moments" > "$b/hall_moments.csv"
python3 examples/M02_multimaterial_eb_geometry/hall_channel/moments.py "$b/hall_moments.csv" \
    --plot docs/source/images/M_Boundary/M02_multimaterial_eb_geometry/hall_moments.svg
```

The two topology examples below emit JSON on standard output. They are separate from the CTest suite. Build the targets if needed.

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

<!-- 2026-12-27 15:08 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
