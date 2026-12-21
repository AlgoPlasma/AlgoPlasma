# Cylindrical grids and hierarchy provenance

[Entry](INDEX.md) · [Files](SourceMap.md) · [Contracts](Contracts.md) · [Tests](Testing.md)

The host owns grid layout and refinement. M02 reads that layout and constructs topology. Keep three operations separate.

| Operation | Input | Result |
| --- | --- | --- |
| Local geometric subdivision | One difficult region within a physical grid | Evidence for the original host entities. See [reassembly](Cartesian.md#reassembly). |
| Mesh levels (ML) | Physical grids with coverage between adjacent levels | One formal layer per host and the interfaces between active regions |
| Multigrid (MG) | A complete layer, an integer ratio and an explicit target on the same ML | The next coarser graph with links to the preceding graph |

## Cylindrical

Start with the `build_material_topology` overload in [cylindrical_public_topology.cpp](../../../M_Boundary/M02_multimaterial_eb_geometry/src/cylindrical_public_topology.cpp). This file also contains a Cartesian forwarder. Confirm the argument types.

1. `CylindricalGridView` borrows decimal edges. `CylindricalBinaryGridView` accepts binary edges. Keep backing storage alive during the call. Record the actual representation when reproducing an equality at a knot. Indices follow `(r, phi, z)`, lengths are in metres, angles in radians. A Cartesian expression on a cylindrical grid still has Cartesian variables.
2. `check_topology_options` and `read_cylindrical_grid` guard this single-grid entry. It requires version strings, one worker, the full physical domain without halo or ROI, uniform sectors over a full turn starting at zero, and default or zero local depth. An accepted expression alone says nothing about the available cut proofs.
3. `cylindrical_topology` tries a whole-cell partition. A qualifying `starts_cut` failure permits an aligned construction. If it yields no candidate or the allowed `CYLINDRICAL_ALIGNED_RULE` diagnostic, inspect `build_cylindrical_cut_with_work`. Only `supports_another_cut` permits the orthogonal RZ channel attempt. Its `CYLINDRICAL_RZ_EXPRESSION` diagnostic can lead to a height proof. Each retry requires live work. Check the original diagnostics and the final failure.
4. `publish_snapshot` builds the skeleton and binds it to the checked input and physical layout. Trace joins in `cylindrical_skeleton.cpp`, published queries in `cylindrical_public_queries.cpp` and coordinate decisions in `cylindrical_point.cpp`. ML windows have additional admission rules in the same public builder.

**Seam or axis defect.** Trace the last and first sectors as periodic neighbors. Increasing `phi` goes from positive x toward positive y. At `r = 0` all sector representations meet on the same axis. A contact there cannot create a positive-area radial opening. Check incident uses as well as unique entities, especially for a single sector. Compare with a positive inner radius to isolate axis handling.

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

Start with `hierarchy_ml_plane`, `hierarchy_mg_from_ml` and `hierarchy_mg_cylindrical_steps`. Also check `hierarchy_ml_cartesian_stack`, `hierarchy_mg_stripes` and the cylindrical ML tests in an extended build. The gallery witness is a separate example.

<!-- 2026-12-21 14:19 +0800 | Kunpeng Zhong | create (Codex-assisted) -->
<!-- 2026-12-21 14:22 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
