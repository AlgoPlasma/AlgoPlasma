# Tracing Cartesian construction

[Entry](INDEX.md) · [Files](SourceMap.md) · [Contracts](Contracts.md) · [Tests](Testing.md)

Use filenames relative to [src](../../../M_Boundary/M02_multimaterial_eb_geometry/src/). The public v2 namespace is `algoplasma::geometry::implicit`. The following is a decision tree. Branches are conditional, and internal functions can be called by multiple builders.

## Moment support

Check the [integration files](SourceMap.md#moments) only after identifying the published finite owner. For a regular box or wall, `fill_axis` subtracts the public binary64 centre over the rationals. `prepare_regular` groups equal one-dimensional factors separately for each power and stores the final products. During lookup the factor indices select one stored value. No factor multiplication, geometry query or quadrature occurs there.

`compact_exceptions` skips strict blocks and expands only split representatives and exceptional walls. In a repeated section choose the cell map for volumes and lateral faces, the knot map for transverse faces. On quadrics the left event owns a shared opening when present. `compact_minimum` counts mandatory charts once from the same event inventory. Keep its estimate below the actual initial quadrature work whenever the rules change.

- On a monotone quadratic atom choose a projection with derivative separated from zero. Transform the two physical coordinates using endpoint speeds. When every direction has a stationary end the atom retains the graded form-space chart. The incident labels supply signs.
- `EnvelopeSupport` reads an existing common-quadratic envelope proof. The stored diagonal, owner masks and affine differences between the retained forms identify bounded patches. A positive-definite shared part alone does not establish these conditions. For the convex backend, `convex_surface` uses the grouped tetrahedra and wall triangles of the actual connected component. The certified vertex signs, polynomial values, branch index and symmetric matrix determine the restriction including cross terms. For a folded harmonic height, follow `convex_profile.cpp` and `integration_profile.cpp` from the retained branch and its bounded intervals. A shared implicit expression alone cannot supply the missing trims. A mixed triangle has an affine density along each straight fibre. The column rule integrates the moment polynomial and this extra factor exactly. Refine only transversely.
- A section arc uses the existing trims and branch ordinal. `Trim` distinguishes exact zero from a narrow nonzero root. `Fiber` checks the carrier identity before using a quadratic root or a pair of conic levels. An angle on a circular or hyperbolic arc avoids inverse-root endpoint layers. Signed caps preserve holes. A sweep stays in a local Cartesian frame until centring.
- The snapshot adapter consumes planar loops, oriented affine pieces, ordinary untrimmed walls and product ranges with exact endpoints.

A mother with a single source may retain an exact height profile during `mother_faces.cpp` assembly. `mother_height_profile.hpp` accepts a bounded symbolic coefficient reduction. An unsupported form leaves this optional pointer empty. The current double-cap adapter requires a linear height coordinate and an exponential of a diagonal quadratic whose elliptic sections are centred at a box corner. Both cap arcs must fit the finite lateral domain. The adapter checks face ownership and trim conditions before using those coefficients. For other ordered roots, transverse intersections or incomplete boundary evidence return a missing-support diagnostic. The topology remains usable independently.

For a certified upper or lower envelope, follow `envelope_sense` in `piecewise_affine.cpp`. Each selected affine piece is compared with the losing subtree's coefficients. An optional Fourier–Motzkin projection on the closed box removes a branch only after proving infeasibility. A guard is redundant only if its closed opposite is impossible with the remaining guards. Erase such guards sequentially, retaining ties. The projection stops at its row or arithmetic threshold and leaves unproved constraints intact. Work limits still apply.

For an upper envelope, `piecewise_material.cpp` intersects the open negative half-spaces to get the strict negative set and the closed ones to get the nonpositive set. Their difference is the zero set. The complement of the closed set is positive. Negate coefficients and exchange signs for a lower envelope. Other expressions keep the bounded candidate-by-candidate construction. Check equality strata explicitly even when the two volume labels agree.

The chart locator in `piecewise_finite_chart.cpp` first checks all exact vertices and edges. In the complement, intersect a positive horizontal ray at height y + ε, with ε positive and infinitesimal. Sort the eligible upward halfedges by the exact intercept at y, breaking ties by dx/dy. The first hit has the requested DCEL face on its left. This also works for holes and disconnected cycles. Charge the actual visits and rational arithmetic. Exact ties at the query point were already resolved before testing the ray.

## Input

```text
Input or JSON
  implicit_input.cpp / check
    implicit_expression.cpp / compile
    CheckedDefinition
      prepare + workspace -> point and range evidence
      material rules      -> active sources and region labels
      grid + request      -> selected topology overload
```

- G.I owns accepted syntax, units, names, cycles and the checked definition. Start with `implicit.hpp`, `implicit_input.cpp`, `implicit_expression.cpp` and the node/operation types in `implicit_detail.hpp`. A successful parse still needs `check`. The [v2 input guide](../../source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implicit-input.md) defines the grammar.
- G.B supplies geometric evidence. Compare `implicit_query.cpp` with the interval conversion in `implicit_numeric.cpp`, cell bounds in `implicit_cell.cpp` and restricted source in `implicit_support.cpp`. An upper bound strictly below zero proves negativity throughout the box. An interval containing zero alone cannot prove a root. For a line discrepancy follow `implicit_roots.cpp` → `line_partition.cpp` → `root_equivalence.cpp`. Revisit root scope and the original domain before changing tolerances.
- `implicit_logic.cpp` owns three-valued sign logic and rule-source inspection. At an exact zero a strict comparison remains undecided, including under negation. `local_rule_support.cpp` and `piecewise_support_sources.cpp` narrow effective evidence. Keep material identity distinct from rule region, surface tag and source identity.
- For a new operator audit every consumer of `Op`. Check point values, interval bounds, derivatives, domain errors, sign rules, restricted forms and all affected lowering routines. A domain hole such as `1/x` at zero survives raising the expression to the zeroth power. Allow a specialized proof to decline an unsupported operation.

## Compact

**Call** `build_material_topology(def, request, ConnectivityOnly{})` → [material_connectivity_build.cpp](../../../M_Boundary/M02_multimaterial_eb_geometry/src/material_connectivity_build.cpp) → `build_connectivity`. Check `Result<MaterialConnectivity>` directly. A diagnostic here does not trigger an automatic full snapshot build.

1. Validate base-level XYZ, full physical extent, no halo or periodicity, versions, work limits and grid. A specified ROI must equal the full domain. Check the minimum cells, fragments, faces and incidences against limits *before* any explicit partition.
2. Obtain rule sources and test `uniform_block`. A proved uniform block returns with regular adjacency derived from indices. If the original domain is unresolved, polynomial cancellation cannot make the single-source quadratic shortcut valid.
3. **One active source.** Try `prove_section_axis_cut` and `prove_strict_section` in `curved_rim_signs.cpp`. If neither fits and the domain permits it, try `try_quadratic_connectivity`. **Two sources.** Inspect `prove_independent_section_with_work` for an independent axial rule, transverse support and material labels. An accepted section goes through `make_section_grid` in `section_sweep_atlas.cpp` and `assemble_connectivity` in `section_sweep_topology.cpp`. With no certificate, check `CONNECTIVITY_SECTION_UNSUPPORTED` and earlier diagnostics.
4. **Quadratic branch.** In `quadratic_connectivity.cpp`, distinguish a common quadratic envelope (`quadratic_envelope.cpp`), an additive form and a convex partition. The latter can use `convex_expression.cpp` or separable profiles. Check normalization, material-side assignment and proof at critical locations. Unresolved envelope construction can transfer strict evidence to the convex path with the original charges retained. For intersecting balls look at `convex_partition.cpp`, `convex_components.cpp`, `convex_traces.cpp` and `convex_connectivity.cpp`. No branch may depend on a particular center, radius or benchmark name.
5. **Read path.** Compare `ConnectivityData` in `material_connectivity_detail.hpp` with `MaterialConnectivity::fragments_at` and `walk` in `material_connectivity.cpp`. Location goes through `connectivity_location.cpp` and the retained section, quadratic or convex support. A successful build with a wrong local query needs an independent check of both storage and lookup. Inspect `statistics()` for `template_cells`, `derived_faces`, `stored_faces` and work. A full face traversal can still visit the entire mesh.

**Witness.** In [the single-cell example](../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp), the sphere uses the compact overload. The `double-cap` argument changes both geometry and overload. Comparing their timings cannot measure compact versus full cost. Use identical supported input for that comparison.

## Snapshot

**Call** `build_material_topology(def, request)` → [material_topology.cpp](../../../M_Boundary/M02_multimaterial_eb_geometry/src/material_topology.cpp) → `material_topology_with_work`. The three-argument overload with `CartesianGrid3` and `MaterialTopologyOptions` is forwarded from `cylindrical_public_topology.cpp`. Distinguish it from the overload with `ConnectivityOnly`.

Check `Result<ImplicitTopologyOutcome>` first. If the outer call succeeded, inspect `built.value->snapshot` before accessing graph rows. When the snapshot is absent, preserve `failures`, `boundary_failure`, `consumption` and any `execution_report`. The [double-cap example](../../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp) prints the stage and physical cell. For a zero-entity report first distinguish an incomplete build from a successful query returning an empty set.

If any edge array has more than two entries, follow [multicell](#multicell) before investigating a single-cell partition. Otherwise the material builder attempts a bounded piecewise partition.

```text
piecewise_affine -> piecewise_material -> piecewise_support
  retain geometry, labels, contributors and component ownership
  material_groups -> material_publish -> snapshot
```

Inspect `piecewise_components.cpp` for connected components, `piecewise_finite_chart.cpp` for arrangements, `piecewise_support_geometry.cpp` for clipping, and `piecewise_support_labels.cpp` / `piecewise_support_sources.cpp` for effective sides. A rule appearing in the input is insufficient evidence that it contributes on this finite patch.

When `PiecewiseMaterialState::NotApplicable` leaves no partition and the work budget is still live, the single-cell dispatcher considers the following in order. A returned outcome may itself be incomplete. Continue only if the attempted route declines.

| Decision | First files to inspect | Consequence |
| --- | --- | --- |
| `single_source_material_try_with_work` | `single_source_material_bridge.cpp` and `single_source_material_quota.cpp` | Adapt eligible evidence under the parent work and binding limits. See [single source](#single-source). |
| `transverse_try_with_work` | `transverse_admission.cpp`, `transverse_sources.cpp`, `transverse_atlas.cpp` | Check crossing and material selectors. Follow `material_union` into `transverse_union_builder.cpp` when present. Audit faces, skeleton and finite queries together. |
| `independent_section_try_with_work` | `section_sweep_topology.cpp`, `independent_section_proof.hpp` | Separate transverse partition and axial ownership. For coupled cases follow `publish_coupled_fiber_with_work` into mosaic, topology, geometry and query files. |
| `ordered_topology_with_work` | `ordered_root_publish.cpp`, `ordered_root_sources.cpp`, `ordered_root_proof.cpp` | Check axis, endpoints, sheet order and residual evidence before examining faces. Algebra and interval evaluation are separate files under `ordered_root_relation*`. |

## Multicell

Trace `multicell_with_work` in [material_topology_multicell.cpp](../../../M_Boundary/M02_multimaterial_eb_geometry/src/material_topology_multicell.cpp). An active-cell inventory supplied by ML changes the admissible paths.

1. With no active mask and a fitting inventory, `clipped_try_with_work` runs before the per-cell stage. Despite its name, `ordered_clip_publish.cpp` also dispatches eligible single sources, isolated oblique affine cases, transverse and independent sections. Inspect the standalone flag and material candidates before concluding that a clipped path ran.
2. If the early attempt declines, `prepare_cell` builds bounded geometry for each cell or records inapplicability. For an eligible unmasked grid, all required ordered cells must be prepared consistently before `ordered_grid_with_work`. The masked donor branch has a separate all-inapplicable single-source path. A mixed unsupported direct inventory can yield `ML_DIRECT_SUPPORT_UNSUPPORTED`.
3. For piecewise cells, `material_shared_face.cpp` establishes the common grid and face subdivision. Follow source pairing, grouping and point queries in `material_shared_face_{sources,groups,query}.cpp`. Assemble edge/point relations in `material_topology_skeleton.cpp` and `material_topology_star.cpp`. Confirm final incidence ownership in `material_topology_multicell_publish.cpp`.
4. For ordered layers inspect `ordered_grid_{prepare,shared,features,stars,publish}.cpp`. If the early clipped route succeeded, use `ordered_clip_{atlas,components,faces,shared,skeleton,support}.cpp` instead. Search by the actual backend and stage.

**Witness.** In [four_materials.cpp](../../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp), split x at 15/32. On that shared face, B lies below `z=1/2` and above `z=3/4-2(y-1/2)^2`. If only one B patch remains, compare the shared subdivision, the two distinct left fragments and the right fragment before inspecting the plotting code.

## Single source

`build_implicit_topology` uses `implicit_topology.cpp`. The material bridge has its own request conversion, identity and quota handling. Both use common boundary machinery. A call with an explicit source cannot silently drop other required sources.

- Check `cartesian_cell.cpp` and `cartesian_cell_support.cpp` for the local partition and queries. `cartesian_faces.cpp` and `cartesian_parallel.cpp` sequence cells and faces. Inspect `cartesian_face_analysis.cpp` and `cartesian_face_association.cpp` for support versus ownership.
- For an incorrect trace, distinguish affine, algebraic and product planar partitions. Compare the original plane, selected strata, boundary cycles and finite membership. `trace_overlay.cpp` orders trace events. `planar_area.cpp` exposes a finite planar support. `bounded_witness.cpp` finds interior evidence.
- Follow `boundary_preparation.cpp`, `boundary_complex.cpp` and `complex_with_physical_edges`. For missing continuations check `boundary_stars.cpp`, `boundary_continuation.cpp` and `boundary_maximal_graph.cpp`. Neighbor evidence lives in `boundary_neighbor_handoff.cpp`. Require both coverage and use preservation before collapsing a parameter seam.
- An incomplete common boundary may permit a signed factor, curved rim, section product or adaptive reconstruction. Inspect the exact guards in `build_with_work` and the material bridge. Once accepted, follow `topology_material.cpp`, `topology_publish.cpp` and `topology_identity.cpp` for the formal graph.

## Reassembly

A **mother** here is a physical entity rebuilt from temporary pieces inside a fixed host mesh. Inspect `try_public_adaptive_mother_with_work` in `adaptive_mother_topology.cpp` for work, depth, grid and execution-report conditions. The routes include shared adaptive joins, section sweeps and regular double caps.

Start with `adaptive_leaf_cover.cpp` → `adaptive_leaf_faces.cpp` → `adaptive_region_components.cpp`. Use `adaptive_curve_restrictions.cpp` for clipping and `adaptive_shared_face.cpp` for matching. Check `adaptive_mother_faces.cpp` and `adaptive_mother_skeleton.cpp` against the final source mappings in `mother_sources.cpp` and `mother_publish.cpp`. A temporary seam may disappear while the original physical support remains queryable. No auxiliary cell gains a host identity.

## Legacy

`algoplasma::geometry::load_geometry_file` and `build_topology` use `input.cpp`, `geometry.cpp`, `exact.cpp` and `topology.cpp` with the planar partition, assembly and validation files. `topology_local.cpp` supports local subdivisions. Check the [v1 contract](../../source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/affine-v1.md) before changing units, scoped splits, Cartesian2 or full-turn RZ. A name starting with `topology_` is not sufficient to identify this route. Check the namespace and request type.

<!-- 2026-12-26 19:42 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
