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

## Nodal geometry

Use `make_topology_request` or `make_topology_options` to initialize work limits for a complete decimal grid. They are estimates. The checked-definition overload counts the expression nodes. Explicit limits are hard caps, including when a derived allowance is reduced. The ledger counts cumulative work, while the moment report counts table and workspace bytes. The source identity has a separate fixed ceiling. The compact graph has no full signature or feature inventory.

An analytic conversion is explicit. `project_level_set` requires one active source with opposing open phases. It checks the source domain and sample signs before interpolation. The stored lattice owns exact knots, origin indices, layer and sector count. Copy the field when advancing it. Raw fields without this binding declare their own layout at the point of construction. The geometry version must be new for a new candidate. A conversion or a reinitialization alone does not advance time.

Each `CellProjection` records an absolute field error bound and local evidence. On a simplex the interpolated affine part cancels exactly. The average distance of the vertices from coordinate x along axis i, weighted by barycentric coordinates, is at most half the grid width. Subtracting the midpoint of the derivative enclosure gives the sum of width times derivative oscillation divided by four, plus sample uncertainty. A second bound follows from the whole range. A strict cell sign, a common monotone bracket, or regularity on recursively checked coordinate faces permits a local pass. An analytic fibre with a one-sided derivative and a strictly signed transverse section is strictly monotone even if its derivative vanishes at an endpoint. Explicit unresolved reports may contain subgrid cuts. These predicates give no universal equivalence to an analytic interface. Apply physical acceptance criteria separately.

Both graph builders use conforming, continuous piecewise linear fields. The Cartesian chains follow sorted normalized cell coordinates. The meridional diagonal runs between the two common corners, and all angular sectors use the same meridian. Merge components on strict interior spans. In particular a zero diagonal on a wall cannot merge ordinary openings. Reject a zero plateau or a two-sided zero facet with identical phases. On the RZ axis merge every sector's copy of the same segment, and retain the local zero trace during MG coarsening. A periodic seam may have two uses of a single physical feature.

An RZ sampled source has no public expression tree. Its private owner encodes the complete ordered samples in a separate namespace for snapshot provenance. `analytic_definition()` on a finite face or source returns a null pointer for this carrier. The legacy `definition()` accessor now throws `std::logic_error` on this new kind and no longer has a `noexcept` specification. Use the retained finite query to evaluate a particular source or obtain limiting directions. The integration code sees only oriented, bounded charts and native measures.

`compare_level_sets` reads two accepted G.T graphs. It checks their lattices and material metadata. Equal ternary signs give corresponding cut polytopes. Pair their vertices by lattice edge and use the same convex coefficients for any point in either polytope. The largest displacement of corresponding vertices bounds both directed distances, including rotations at a common angle. Changed signs leave the bound absent. Even unchanged signs require new moments. A comparison gives no permission to reuse fragment keys or transfer physical state. Callers keep each old table alive until geometry and state checks have passed.

Cartesian nodal fields currently use the full-domain base-level compact route. RZ accepts a single full-turn layer and the existing MG aggregation. Independent nodal reconstructions do not define a common trace across an ML interface. Do not construct an ML stack by sampling each level independently.

## Execution

- **Failure during moment setup.** `MomentEnvironment` captures the host state before holding exceptions, checks nearest rounding and restores the original state even when a failing operation has already changed the flags. An unrecoverable failure to restore a captured environment terminates execution, as in `NumericExecutionScope`.
- **Proof and cost.** Trace `AnalysisScope` and `AnalysisWork` from the builder through `analysis_budget.cpp` and the relevant `*_with_work` functions. Preserve the first failure, stage, location and consumption. Distinguish unsupported input, incomplete proof, resource exhaustion and execution failure. Retry only for diagnostics explicitly permitted by that dispatcher. Failed work still consumes budget.
- **Startup and shutdown.** Link the CMake target. The static IBEX/GAOL combination can set upward rounding before `main`. The final GNU-compatible link routes GAOL initialization and cleanup through `HostEnvironment` in `gaol_lifetime.cpp`. For static M02 the options propagate to the executable, where they also affect direct calls to the same GAOL symbols. Keep libc rounding operations untouched. Check both host tests when changing the toolchain, ABI, dependency or link order. An isolated call guard cannot restore state already lost during startup.
- **Parallel behavior.** Check `parallel_tasks.cpp` for task partitioning and `shared_analysis_budget.cpp` for reservations. Compare one and multiple supported workers, with repeated runs at a tight budget. Check both topology and failure location. Keep publication order independent of task completion. Do not infer parallel support for the [serial cylindrical entry](Hierarchy.md#cylindrical).
- **Numerical environment.** `NumericExecutionScope` in `numeric_execution.cpp` controls the floating-point environment. Check restoration on success and failure. `CoreKernelScope` in `core_execution.cpp` protects shared kernel execution. Preserve strict arithmetic when moving code. [GeometrySources.cmake](../../../M_Boundary/M02_multimaterial_eb_geometry/cmake/GeometrySources.cmake) assigns `-fno-fast-math` and `-frounding-math` to the explicit `_geometry_numeric_sources` group. Confirm the actual compile command for any new numeric translation unit.
- **Native dependencies.** Before changing exact kernel wrappers, caches, lifetime or thread boundaries, read [private native analysis epochs](../../../M_Boundary/M02_multimaterial_eb_geometry/cmake/NativeAnalysisLifetime.md) and [the CGAL Nef overlay](../../../M_Boundary/M02_multimaterial_eb_geometry/cmake/CgalNefOverlay.md). Keep mutable native handles inside their workspace. Review target-private includes and generated overlays when updating a dependency. Editing an installed header would affect other builds.

A strict smooth nonzero multiplier permits an oriented equivalent carrier on the certified closed domain. The private `SignedFieldOwner` retains the checked expression, source and domain. Queries for an original value, gradient or limiting normal must refer to that owner, including direct root-surface queries. A zero multiplier, an unresolved domain and repeated or folded roots require separate proofs.

## Consumers

For the public contract see [moments.hpp](../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/moments.hpp) and [the guide](../../source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/moments.rst). Follow [the moments group](SourceMap.md#moments) from `prepare_moments`. G.T owns all signs, topology, bounded supports and physical incidence. G.M prepares one immutable result. A small cut volume may force tighter integration of its incident faces and recovery of both sides before publication. G.Q uses the same IDs and reads the stored rows. Integration has no access path to a user function evaluator, point locator or root finder. Only the construction stage may reduce a checked expression to an optional geometric certificate.

A request carries independent optional XYZ and RZ degrees (volume, area, normal), each between 0 and 8 inclusive. The face working degree is the maximum of area, normal and volume plus one. It stays private. A missing family, excessive degree or invalid ID returns a diagnostic. The graph and rows outlive their input handles. A bare compact key or row number is interpreted in the local graph. IDs with an owner use the original namespace.

`MOMENT_SUPPORT_UNAVAILABLE` means an adapter could not supply the required finite geometry or a requested coordinate family. Check the retained certificate. `MOMENT_CLOSURE` requires checking the reference ray, incidence and exact range before changing any tolerances. `MOMENT_ACCURACY` includes subdivision exhaustion and error amplification on a small entity. `MOMENT_BUDGET` distinguishes mapped samples from estimated row and workspace storage. The estimate excludes construction of the topology and allocator overhead. `maximum_estimated_error` is an estimator. It gives no interval enclosure. No partial table is published.

The normal column encoding in `moment_integrals.cpp` can reuse zero or plus or minus the area column only when every stored binary64 entry agrees exactly. The conversion check still rejects nonzero entries that underflow. Every component is compared to its own extended-precision value for the error estimate, even when it shares a stored column.

For compact graphs `integrated_faces` counts logical faces covered by the preparation, including regular template uses. It is not an evaluation count. `mapping_points` counts grid coordinates for the regular tables and mapped points for each explicit integral, including retries. Temporary factors contribute to peak storage and are released before preparing cut cells. Different powers can share a coordinate while referring to different tables.

The stack report covers one preparation. Level reports are cumulative snapshots taken as the layers finish. A subsequent MG call reports only its new work. Selection through an active index passes its original face ID or interface piece row to `active_face` on the matching stack. Ordinary connections can be read with `interface_piece` only. An ordinary row passed to the material-only interface returns `MOMENT_ADDRESS`.

For downstream tests, traverse only allowed channels inside the selected neighborhood. Two faces with the same endpoint fragments can represent disjoint openings. Use each physical face once, distribute its reference flux with the published signs and use common ML pieces at window boundaries. Verify restriction of both volumes and fluxes. `solver_geometry` and `solver_hierarchy` give public examples.

Translate and scale the polynomials before testing the rank of volume averages. For a potential of degree p and a coefficient of degree q, their gradient product needs normal moments through p−1+q for p ≥ 1. Angular coarsening can remove information even with exact moments. On four equal quadrants a full sector averages x²−y² to zero at every radius and height. A larger stencil of those same sectors cannot recover that mode. See `solver_angular` for both Cartesian and axisymmetric rows. Basis choice, weights and the treatment of deficient stencils belong to the solver.

- Start with the **actual representation** a caller holds. The compact graph can supply incidence and supported point queries. Determine which finite pieces, boundary curves and provenance are available before planning integration. Document any missing adapter. Avoid materializing a domain-wide full graph to fill a local gap.
- Keep volume moments, surface moments and integrals weighted by a normal component distinct. An averaged normal and a scalar area cannot recover arbitrary weighted moments on a curved surface. Preserve the physical patches and their orientations.
- State the measure and coordinate chart once. In physical cylindrical coordinates the volume factor is `r dr dphi dz`. The positive-coordinate surface measures are `r dphi dz`, `dr dz` and `r dr dphi` on constant `r`, `phi` and `z` respectively. Sector integration already includes the angular extent. A collapsed axis has no finite radial area. For arbitrary curved surfaces use the actual surface metric.
- Subdivide locally for accuracy without mutating the published topology. Transform moments to a common origin and basis before adding them. Check that each physical piece is counted once and that internal oriented contributions cancel. For inherited geometry follow the [fine contributions](Hierarchy.md#mg) and test a parent against its children.

<!-- 2026-12-27 14:19 +0800 | Kunpeng Zhong | create (Codex-assisted) -->
