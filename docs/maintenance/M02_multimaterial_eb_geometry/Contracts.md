# Shared M02 contracts

[Entry](INDEX.md) · [Cartesian](Cartesian.md) · [Hierarchy](Hierarchy.md) · [Tests](Testing.md)

## Geometry

G.I checks input and material rules. G.B owns the geometric description, metric information and evidence about points, roots and bounded supports. G.T resolves connectivity and publishes entities with material labels, oriented incidence and provenance. Connectivity predicates belong to G.T. A solver can attach fields to these entities in its own storage. Geometry has no solver numbering, permittivity, density or potential.

### Connectivity and contact

A fragment is a connected volume of one material **inside one physical cell**. More precisely, follow paths in the material interior restricted to the cell interior. A connection outside that cell cannot merge its two local components. At a shared grid face, preserve each connected open patch separately. Connectivity between volumes requires an ordinary opening, with positive area in 3D. An EB can have two material sides without joining them.

When investigating a missing contact, inspect the face, edge and point **uses** as well as the unique entities. In `implicit_feature_contacts.hpp`, `for_each_feature_contact` expects completed closures. It considers pairs incident at that feature and excludes pairs already sharing a face there. Such a pair can still share a different face elsewhere. Replacing this local check with a global pair lookup loses information. Preserve genuine endpoints and creases when removing smooth chart seams.

### Ownership and identity

| Access | Scope | Safe use |
| --- | --- | --- |
| [MaterialConnectivity](../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/material_connectivity.hpp) | Immutable compact graph | Keep an owning handle alive for `CellFragments` and borrowed labels. Copy values needed beyond the callback. `ConnectivityFace` itself is temporary. |
| `FragmentAddress` and `ConnectivityFaceKey` | One compact graph | Use physical indices including `first_cell` and the local ordinal. A grid anchor fixes the knot in `axis`. For an in-cell EB, `axis == 3` and the anchor identifies the cell. |
| [ImplicitTopologySnapshot](../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/implicit_topology.hpp) | Published full graph | Use the owning graph's typed IDs. Keep the owner for references to its rows. Preserve the identity on which a row lookup depends. |
| `HierarchyLevel` | Formal layer at one ML and MG | Resolve child and source rows against their owning layer. Keep the hierarchy alive for borrowed level pointers. See [ML](Hierarchy.md#ml) and [MG](Hierarchy.md#mg). |

Compact traversal visits each physical face once in `for_each_face` and each incident use in `for_each_incident`. The sum of incident uses equals twice the number of two-sided faces plus the number of one-sided faces. A pair of adjacent bodies can have more than one key. Compact `locate` takes an exact XYZ point and a physical cell. Its owning result can report several closed volumes and faces. Join hits to faces in the same graph. It provides no persistent point or curve IDs.

**When changing identity**, review `topology_identity.cpp`, the publishing backend, `compact_topology_signature.hpp` and any [derived hierarchy](Hierarchy.md). There are three separate choices here.

- Input schema v1 versus v2 controls syntax and available geometry.
- `ConnectivityOnly` versus the full snapshot controls the representation and queries.
- Signature encodings v1 and v2 concern the representation of full graph provenance. The bounded encoding uses independent blocks and verifies every byte of a candidate match.

Backend selection, canonical ordering, contacts or signature changes can affect IDs or derived caches. If identity changes, rebuild the affected graphs and their derived data, then rebind IDs. Never translate by ordinal alone. For a comparison across graph types use physical cells, material, local components, paired sides, finite support and direction.

### Membership and direction

1. Check the outer `Result`, any inner query state, diagnostics and the relevant capability. A missing proof, a point outside the support and a boundary hit require different actions. `FiniteCapability` describes available provenance. `CurveViewCapability` separately describes curve access.
2. Use [FiniteFaceSupportRef](../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/finite_geometry.hpp) and its `query` to test membership in a bounded face. `SourceSupportRef::query` evaluates the original checked function. A zero there can lie on a continuation outside the face or a branch hidden by the material rule. Check the returned piece and effective source. Compare `finite_geometry_queries.cpp` with `finite_geometry_sources.cpp`.
3. For a curve, inspect `finite_geometry_boundary.cpp`, `curve_view.cpp` and the corresponding backend in `curve_view_*.cpp`. A parameter interval can end at a smooth chart join. A closed physical curve has no distinguished pair of endpoints. Use the supported exact endpoint representation when joining pieces.
4. Inspect `material_topology_directions.cpp`, `finite_geometry_normals.cpp` and `finite_topology_directions.cpp`. At a smooth source, `n_source` follows increasing function value from negative to positive. At a crease preserve each supported branch. Check `CertifiedNormalState` and `target_reached` before using a numerical enclosure. A zero gradient cannot supply a unit vector.

For a source-backed full face, the sign chain is

```text
n_reference = source_to_face_sign * n_source
n_outward   = sigma * n_reference
```

Apply each conversion once. `reference_normals` already gives the reference direction and `outward_normals` already applies incidence. A `GridAxis` direction uses the increasing coordinate and has no source conversion. A grid-aligned EB can still carry a source direction. Read the direction record. In full snapshots use the explicit `sigma`, independently of the side's array position. A donor's `donor_grid_sigma` or an inherited face's `source_to_face_sign` refers to its own mapping.

In the compact convention, `sides[0]` lies on the negative side and has outward sign +1. `sides[1]` has sign −1. An absent side marks the exterior. Ordinary grid faces use the positive axis. The source gradient takes precedence for EB faces even on a grid plane.

## Execution

- **Proof and cost.** Trace `AnalysisScope` and `AnalysisWork` from the builder through `analysis_budget.cpp` and the relevant `*_with_work` functions. Preserve the first failure, stage, location and consumption. Distinguish unsupported input, incomplete proof, resource exhaustion and execution failure. Retry only for diagnostics explicitly permitted by that dispatcher. Failed work still consumes budget.
- **Parallel behavior.** Check `parallel_tasks.cpp` for task partitioning and `shared_analysis_budget.cpp` for reservations. Compare one and multiple supported workers, with repeated runs at a tight budget. Check both topology and failure location. Keep publication order independent of task completion. Do not infer parallel support for the [serial cylindrical entry](Hierarchy.md#cylindrical).
- **Numerical environment.** `NumericExecutionScope` in `numeric_execution.cpp` controls the floating-point environment. Check restoration on success and failure. `CoreKernelScope` in `core_execution.cpp` protects shared kernel execution. Preserve strict arithmetic when moving code. [GeometrySources.cmake](../../../M_Boundary/M02_multimaterial_eb_geometry/cmake/GeometrySources.cmake) assigns `-fno-fast-math` and `-frounding-math` to the explicit `_geometry_numeric_sources` group. Confirm the actual compile command for any new numeric translation unit.
- **Native dependencies.** Before changing exact kernel wrappers, caches, lifetime or thread boundaries, read [private native analysis epochs](../../../M_Boundary/M02_multimaterial_eb_geometry/cmake/NativeAnalysisLifetime.md) and [the CGAL Nef overlay](../../../M_Boundary/M02_multimaterial_eb_geometry/cmake/CgalNefOverlay.md). Keep mutable native handles inside their workspace. Review target-private includes and generated overlays when updating a dependency. Editing an installed header would affect other builds.

## Consumers

General geometric moments (G.M) remain a future consumer. These are integration checks for that design. No general moment API is implied.

- Start with the **actual representation** a caller holds. The compact graph can supply incidence and supported point queries. Determine which finite pieces, boundary curves and provenance are available before planning integration. Document any missing adapter. Avoid materializing a domain-wide full graph to fill a local gap.
- Keep volume moments, surface moments and integrals weighted by a normal component distinct. An averaged normal and a scalar area cannot recover arbitrary weighted moments on a curved surface. Preserve the physical patches and their orientations.
- State the measure and coordinate chart once. In physical cylindrical coordinates the volume factor is `r dr dphi dz`. The positive-coordinate surface measures are `r dphi dz`, `dr dz` and `r dr dphi` on constant `r`, `phi` and `z` respectively. Sector integration already includes the angular extent. A collapsed axis has no finite radial area. For arbitrary curved surfaces use the actual surface metric.
- Subdivide locally for accuracy without mutating the published topology. Transform moments to a common origin and basis before adding them. Check that each physical piece is counted once and that internal oriented contributions cancel. For inherited geometry follow the [fine contributions](Hierarchy.md#mg) and test a parent against its children.

<!-- 2026-12-21 14:20 +0800 | Kunpeng Zhong | create (Codex-assisted) -->
