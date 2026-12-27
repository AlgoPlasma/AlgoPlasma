# Cylindrical grids and hierarchy provenance

[Entry](INDEX.md) · [Files](SourceMap.md) · [Contracts](Contracts.md) · [Tests](Testing.md)

The host owns grid layout and refinement. M02 reads that layout and constructs topology. Keep three operations separate.

| Operation | Input | Result |
| --- | --- | --- |
| Local geometric subdivision | One difficult region within a physical grid | Evidence for the original host entities. See [reassembly](Cartesian.md#reassembly). |
| Mesh levels (ML) | Physical grids with coverage between adjacent levels | One formal layer per host and the interfaces between active regions |
| Multigrid (MG) | A complete layer, an integer ratio and an explicit target on the same ML | The next coarser graph with links to the preceding graph |

## Moment assembly

See [the consumer contract](Contracts.md#consumers) and `moment_hierarchy.cpp`. Enumerate the real host `levels()` from fine to coarse. Partition a donor by G.T common ranges before integrating. Reuse a native owner or an exact polygon key. Translate each contribution to the target centre and apply `source_to_face_sign` only to the normal. For a direct body use its complete oriented shell. For a covered body use its children, then compare with the inherited shell. Keep formal face rows distinct from interface rows. A cumulative report for one level includes its finer predecessors.

The direct face cache uses the retained `GeometricFaceRef` as its ordered key. Equal key text locates a range, then `same_owner` validates the finite support. Two keys that print identically can therefore own different rows. Budget the actual index entry and link pointers. The public query handles keep the owning graph alive.

For height partitions cut by chords, use the native ray turns from G.T. Computing an angle from each rounded endpoint can separate two points on the same ray. For short arcs or nearly coincident walls, `integration_chord.hpp` forms the differences and the local coordinates with 50 decimal digits before quadrature. No implicit evaluation occurs here. In `moment_integrals.cpp`, trace the error of each normal component and the error of its matching flux primitive separately. A long tangential direction must not multiply a normal error in a short direction.

In an end-clipped plane walk, short projected edges can leave a radial gap of quadratic order in their length. `planar_walk` switches the entire walk to `chord::plane_walk` when it encounters such an edge. Form the lifted height, differences and area density before conversion to the local chart precision. Keep the sign of circular segments and charge every map. In the extended `moments_tilt` check, `tilt` in `moment_tests.cpp` compares the smallest fragment near decimal tangency to the leading circular segment integral with a relative bound.

On cylinders read the actual angular extent and the retained radial, axial, angular or height limits. A rotated segment uses a meridional recurrence and angular factors. A non-axisymmetric height uses a physical XYZ chart. In the vertical four-sector atlas the projected skeleton supplies the oriented cap walks, chords and circle limits. Their fan to the axis respects the signed chord contributions. Convert an identified algebraic endpoint with `abscissa`, keeping the exact conjugate binding. The active material index keeps its own order and tags. Use `active_face(face.origin)` on the prepared hierarchy. The size_t alternative must refer to a material interface. Use `interface_piece(i)` for a row in the complete connection table. For narrow sectors, test a centred moment with the local angular scale. The angular order accounts for cancellation in the centred powers. Bind an existing snapshot to `make_mg_base` using `prepare_moments(prepared, base)`. Subsequent MG calls require the immediate source level, including its identity. Inherited whole faces and child bodies require zero new mapping points.

For polar quadrics, `cylindrical_quadric.cpp` certifies corner masks and radial cut order. Coincident events share a mask only after comparing the signs and squared radical expressions. `integration_polar.cpp` consumes the ordered bands without sorting rounded coordinates. A numerically collapsed band rejects the bank. The uniform one-sector seam remains a physical wall with two incidences, while sign chambers and embedded patches continue across it.

`integration_cylinder.cpp` subtracts the axial expansion point from rational grid endpoints before conversion. A rotation retains this origin separately for XYZ and RZ. Absolute-coordinate charts test whether the grid spacing is resolvable at the requested tolerance. The oscillatory meridian path checks chart workspace and mapping availability before allocating a batch. A wide chord map also charges the call that selects its expansion point.

Cartesian snapshot rings and ML tiles share `recorded_polygon`. The chart is relative to a retained vertex. Form edge differences and fan area vectors as rationals, then keep the binary64 origin and its residual separate until recentering. Use `recorded_rectangle` for exact grid endpoints. Absolute coordinates rounded before subtraction can produce the same wrong width on every wall, so include an independent volume or face integral.

For an angular opening of a nodal meridian, `CircleWalk::polygon` retains both coordinates of the RZ chart. The radial residual follows the ray displacement and the axial residual follows the height offset. Check the face moments themselves. An angular face contributes zero to the axial divergence formula for volume.

## Cylindrical

Start with the `build_material_topology` overload in [cylindrical_public_topology.cpp](../../../M_Boundary/M02_multimaterial_eb_geometry/src/cylindrical_public_topology.cpp). This file also contains a Cartesian forwarder. Confirm the argument types.

During concurrent lookups keep coefficients of the published height law by const reference. CORE rational copies update a non-atomic counter even when the value is read-only. For a nodal plane, vertex enclosure or auxiliary meridian level, copy the needed GMP payload with `cylindrical_rational_value`. Audit implicit copies in arrays, aggregate initialization and conditional expressions. Test `locate_vertex` on retained feature handles as well as source, volume and normal queries.

1. `CylindricalGridView` borrows decimal edges. `CylindricalBinaryGridView` accepts binary edges. Keep backing storage alive during the call. Record the actual representation when reproducing an equality at a knot. Indices follow `(r, phi, z)`, lengths are in metres, angles in radians. A Cartesian expression on a cylindrical grid still has Cartesian variables.
2. `check_topology_options` and `read_cylindrical_grid` guard this single-grid entry. It requires version strings, one worker, the full physical domain without halo or ROI, uniform sectors over a full turn starting at zero, and default or zero local depth. An accepted expression alone says nothing about the available cut proofs.
3. `cylindrical_topology` tries a whole-cell partition. A qualifying `starts_cut` failure permits an aligned construction. If it yields no candidate or the allowed `CYLINDRICAL_ALIGNED_RULE` diagnostic, inspect `build_cylindrical_cut_with_work`. Only `supports_another_cut` permits the orthogonal RZ channel attempt. Its `CYLINDRICAL_RZ_EXPRESSION` diagnostic can lead to a height proof. Each retry requires live work. Check the original diagnostics and the final failure.
4. `publish_snapshot` builds the skeleton and binds it to the checked input and physical layout. Trace joins in `cylindrical_skeleton.cpp`, published queries in `cylindrical_public_queries.cpp` and coordinate decisions in `cylindrical_point.cpp`. ML windows have additional admission rules in the same public builder.

The publisher owns the only mutable skeleton draft. It reserves formal rows from actual occurrences subject to the work limits, transfers endpoint branches into public use IDs and rebuilds point-to-use lists. After publication use the formal reverse rows. Native face walks, curve contacts and lift addresses remain available for detached queries. A native-only build retains its original incidence lists. Test both the directed seam occurrences and a closed curve before changing storage.

**Seam or axis defect.** Trace the last and first sectors as periodic neighbors. Increasing `phi` goes from positive x toward positive y. At `r = 0` all sector representations meet on the same axis. A contact there cannot create a positive-area radial opening. Check incident uses as well as unique entities, especially for a single sector. Compare with a positive inner radius to isolate axis handling.

For multiple openings with the same sign on a covered horizontal end, a single material label is insufficient. A transverse profile retains the active-coordinate interval of each region. Connected fibres in a quadrant and a common physical cap imply that a positive interval overlap selects the parent of a connected child. A shifted polar quadric instead uses containment of signed subpanels. Both paths require complete child coverage.

## ML

Use the vector overload `build_ml_material_topology(def, grids, coverage, options)`. Supply actual MG0 hosts in increasing ML order and one inventory per adjacent pair. A covered parent needs its complete tensor of effective children. Verify ratio, physical edge agreement, origin, actual allocation and ghost status before investigating the material rules. A missing child is a layout problem even if all present children have the same material.

| Caller | First implementation files | Supported layout to check |
| --- | --- | --- |
| [Cartesian stack](../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/hierarchy_topology.hpp) | `hierarchy_cartesian_stack.cpp`, `hierarchy_cartesian_nested_blocks.cpp` | Two hosts allow unions of completely refined parents, including disconnected blocks. Longer stacks use nested rectangular blocks. |
| Cartesian `StaticMLLayoutView` | `hierarchy_ml_topology.cpp`, `hierarchy_ml_layout.cpp` | Two-host direct blocks and covered parents. Follow `hierarchy_ml_interface.cpp` into `hierarchy_ml_regular.cpp` or `hierarchy_ml_ordered.cpp` for tile proofs. |
| [Cylindrical stack](../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/cylindrical_ml.hpp) | `cylindrical_ml_layout.cpp`, `cylindrical_ml_hierarchy.cpp`, `cylindrical_ml.cpp` | Two and three hosts admit specified full-turn bands and certified RZ blocks. Some two-host cuts allow azimuthal variation. Longer stacks require nested end bands on one common axis with certified pure or orthogonal RZ support. Check the header for exact restrictions. |

Resolve coverage from finest to coarsest. Analyze direct windows on their own host. Inherit covered regions from the immediate finer layer. At coincident refinement boundaries the real neighbors can skip one or more hosts. Inspect the following objects in order.

1. **Formal layer.** `level(ml)` returns a checked pointer. Keep the hierarchy alive. `active_sources(ml)` reports original active snapshots. A fully inherited layer can have a valid formal graph and no direct snapshot.
2. **Physical join.** Traverse `interface_pieces()` and verify the two active addresses, role and outward signs. `opposite` is scoped to a piece and one of its ends. For Cartesian joins, `interface_sources(row)` gives original incidences. Inspect `piece.geometry.query(point, budget)` for the finite range. `exact_polygon()` and `exact_polygon_area()` are optional even on a flat grid plane. A curved boundary may enclose part of that plane.
3. **Skipped hosts.** `intermediate_sources(piece_row)` gives evidence in coarse-to-fine order. Adjacent active levels have none. Intermediate records carry no additional active flux. Use `immediate_face_sources(face_row)` on a formal level to answer a different question, namely which finer faces contributed to a retained face. These row spaces are distinct.
4. **Material selection.** For a `CylindricalMLHierarchy`, `build_active_material_interface_index` in `cylindrical_active_material_faces.cpp` indexes published active EB faces. `select(a, b, tag)` accepts an unordered material pair and optional tag. Inspect `origin` for a native face ID or an interface piece row. Preserve the actual sides and their signs even when the selection order is reversed.

### Witness with a skipped host

[hall_levels.cpp](../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp) uses 4, 8 and 16 sectors and steps `(1, 2, 2)`. ML1 covers 0–25 mm. ML2 covers 12.5–25 mm. The three radial bands at 25 mm produce 48 pieces, 16 openings and 32 EB pieces. All join ML0 to ML2. ML1 supplies evidence there. The join at 12.5 mm supplies another 48 pieces. If the total is 96 but the outlet includes active ML1 endpoints, the count has hidden an ownership defect.

## MG

Use `make_mg_base(snapshot, budget)` for a complete physical snapshot or obtain the existing MG0 `HierarchyLevel` from ML. Call `coarsen_material_topology(previous, target, step)` in `hierarchy_mg_topology.cpp`. The ML identity stays fixed while the MG index advances one step. This operation consumes published connectivity. It needs no new implicit evaluations.

- Validate the target extent, knots, ratio, layer and version before grouping children. Inspect `collect_components` and `hierarchy_components.hpp`. Join children across eligible internal ordinary openings within one target cell. Equal material labels alone cannot establish a path. A point or line contact cannot establish one either.
- Compare each parent fragment's `children` with its `roots`. The former identify immediate children, the latter retain original volumes across repeated coarsening. Check point membership through `hierarchy_aggregation_query.cpp`. For a single parent operation also inspect `aggregate_hierarchy_parent_with_work` in `hierarchy_aggregation.cpp`.
- Inspect `internalized_source_faces()` for removed internal openings. For a retained face, `immediate_face_sources(row)` gives the source row, actual contribution and `source_to_face_sign`. Resolve the row on `source()`. A native direct face may have no finer contributions. A single logical face may cover many pieces. Trace inherited pieces recursively and count each physical contribution once.
- The Hall witness coarsens ML0 by `(3, 4, 2)` into one cell with zero evaluation allowance. Expect one plasma component and two disconnected wall components. In the [export](../../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_output.cpp), compare the multiset of `active_roots` across these three fragments with all 132 active `(level, id)` pairs. Each should occur exactly once. A merge into one wall is a connectivity error even though the material set is unchanged.

Start with `moments_hall` for skipped levels and separate wall components, then `solver_hierarchy` for restriction and signed fluxes. Use the extended `moments_ml_plane` for translated Cartesian joins and `nodal_mg` for a sampled meridian. For a worked example, [Hall moments](../../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_moments.cpp) uses an MG volume, active openings and oriented EB faces from the same stack.

<!-- 2026-12-27 15:08 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
