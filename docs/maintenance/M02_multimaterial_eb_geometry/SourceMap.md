# M02 source map

Paths are relative to [the module](../../../M_Boundary/M02_multimaterial_eb_geometry/). Each file has one primary group. A search key is an identifier present in the file. It may be a type or a use of a shared function. Start with [task routes](INDEX.md) for control flow or [test selection](Testing.md) for regression names.

Run `python3 source_map.py file material_connectivity_build.cpp` here to see the live line number, local includes, reverse includes and candidate checks.

[Groups](INDEX.md) · [input](#input) · [logic](#logic) · [numeric](#numeric) · [planar](#planar) · [cartesian](#cartesian) · [boundary](#boundary) · [adaptive](#adaptive) · [mother](#mother) · [piecewise](#piecewise) · [snapshot](#snapshot) · [ordered](#ordered) · [transverse](#transverse) · [sweep](#sweep) · [compact](#compact) · [quadratic](#quadratic) · [queries](#queries) · [cylindrical](#cylindrical) · [ml](#ml) · [mg](#mg) · [moments](#moments) · [legacy](#legacy)

## input

Expression input and evaluation.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/implicit.hpp` | `CheckedDefinition` | Public v2 expressions, rules, check, preparation and queries. |
| `src/exact_quarter_turn.hpp` | `QuarterTurn` | Detect exact quarter turns before enclosing sine and cosine. |
| `src/implicit_cell.cpp` | `partition_cell_range` | Enclose expression values over a physical cell. |
| `include/algoplasma/geometry/level_set.hpp` | `NodalLevelSet` | Declared nodal scalar fields and topology overloads. |
| `include/algoplasma/geometry/level_set_projection.hpp` | `project_level_set` | Explicit conversion, quality thresholds and per-cell evidence. |
| `src/level_set_projection.cpp` | `project_level_set` | Bind a sampled field to the lattice, open phases and source tags. |
| `src/level_set_projection_proof.hpp` | `Evidence` | Outward field error bounds and recursive trace checks. |
| `src/nodal_contract.hpp` | `validate_nodal` | Check sample shape, ownership, grid, versions and labels. |
| `src/implicit_detail.hpp` | `Op` | Internal expression DAG, rule nodes, prepared state and jets. |
| `src/implicit_expression.cpp` | `compile` | Compile arithmetic and rule expressions to indexed nodes. |
| `src/implicit_input.cpp` | `check` | Decode v2 JSON and reject invalid names, coordinates and dependencies. |
| `src/implicit_numeric.cpp` | `decimal_box` | Convert input bounds and scalar values for interval evaluation. |
| `src/implicit_query.cpp` | `classify` | Evaluate points, bounds and material classification with a workspace. |

## logic

Material rules and one-dimensional evidence.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/implicit_support.hpp` | `RootSupport` | Public restricted sources, root scope, ordering and work allowances. |
| `include/algoplasma/geometry/line_partition.hpp` | `LineCompleteness` | Public partition of a line into intervals, events and unresolved spans. |
| `include/algoplasma/geometry/material_logic.hpp` | `interpret_material` | Public interpretation of signs, contributing sources and surface sides. |
| `src/implicit_logic.cpp` | `rule_sources_with_work` | Determine which sources can affect a rule and evaluate material claims. |
| `src/implicit_equivalence.hpp` | `equivalent_field` | Private support of an oriented field on a certified closed box. |
| `src/implicit_equivalence.cpp` | `strict_sign` | Prove the original domain, smoothness and strict sign before cancelling a factor. |
| `src/implicit_logic_detail.hpp` | `RuleTruth` | Internal truth and evidence records, including zero cases. |
| `src/implicit_roots.cpp` | `isolate_known` | Isolate and order roots and compare certified positions. |
| `src/implicit_support.cpp` | `restrict_source` | Restrict a source to a line and retain its original evaluation domain. |
| `src/implicit_support_detail.hpp` | `RootData` | Internal algebraic factors, restricted functions and scoped roots. |
| `src/line_partition.cpp` | `partition_line` | Assemble intervals, endpoints and zero spans from line evidence. |
| `src/local_rule_support.cpp` | `local_rule_support_with_work` | Resolve rule support on local geometry before assigning labels. |
| `src/local_rule_support_detail.hpp` | `LocalRuleContext` | Bind local material evidence to its region and proof context. |
| `src/root_budget.cpp` | `root_location_allowance` | Bound refinement effort available to locate a root. |
| `src/root_budget_detail.hpp` | `RootLocationAllowance` | Carry local root limits alongside shared work limits. |
| `src/root_equivalence.cpp` | `RootEquivalence` | Compare root representations under a common scope. |
| `src/scalar_event_registry.cpp` | `scalar_root_locate_with_work` | Bind scalar events to a common coordinate and recover their positions. |
| `src/source_identity.cpp` | `source_identity` | Encode original source identities and geometric addresses. |

## numeric

Numerical execution and resource accounting.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/analysis_budget.hpp` | `AnalysisBudget` | Public ceilings and counters for analysis work. |
| `src/algebraic_context.cpp` | `AlgebraicContext` | Bind the algebraic kernel and manage its scoped random state. |
| `src/algebraic_context.hpp` | `AlgebraicContext` | Context, traits and bindings shared by algebraic operations. |
| `src/analysis_batch.hpp` | `charge_analysis_batch` | Charge repeated work as a batch with overflow and stop handling. |
| `src/analysis_budget.cpp` | `AnalysisScope` | Install a work scope, charge operations and report consumption deltas. |
| `src/analysis_budget_detail.hpp` | `AnalysisWork` | Carry per-operation counters, latched failure and shared resources. |
| `src/analysis_preflight.hpp` | `estimate_analysis` | Separate the mandatory grid records from a starting analysis budget. |
| `include/algoplasma/geometry/topology_resources.hpp` | `make_topology_request` | Public resource factories for complete physical grids. |
| `src/topology_resources.cpp` | `make_topology_options` | Validate axis data and estimate shape-dependent work limits. |
| `src/backend_failure_detail.hpp` | `backend_resource_failure` | Distinguish resource failure from unsupported capability. |
| `src/cartesian_backend_detail.hpp` | `rethrow_numeric_environment_failure` | Propagate backend and environment failures during Cartesian retries. |
| `src/core_execution.cpp` | `CoreKernelScope` | Protect execution of the shared CORE kernel. |
| `src/core_execution.hpp` | `core_kernel_mutex` | Kernel lock and guard declarations. |
| `src/grid_storage.hpp` | `require_grid_storage` | Bound storage implied by input grid metadata. |
| `src/native_analysis_lifetime.cpp` | `NativeAnalysisLifetime` | Keep native analysis objects alive within scoped kernel epochs. |
| `src/native_analysis_lifetime.hpp` | `NativeLifetimeProfile` | Keeper counts, lifetime hooks and profile access. |
| `src/gaol_lifetime.cpp` | `HostEnvironment` | Preserve host controls across static GAOL initialization and cleanup at the final link. |
| `src/numeric_execution.cpp` | `NumericExecutionScope` | Enter and restore the floating-point environment and surface failures. |
| `src/numeric_execution.hpp` | `NumericExecutionScope` | Numeric scope guard and environment failure classification. |
| `src/parallel_tasks.cpp` | `run_parallel_tasks` | Run bounded task sets and cell batches with per-task results. |
| `src/parallel_tasks.hpp` | `ParallelTaskOptions` | Task options and result slots for a worker stage. |
| `src/scoped_mpfr_detail.hpp` | `CylindricalMpfrEnvironment` | Scope MPFR state used by cylindrical calculations. |
| `src/shared_analysis_budget.cpp` | `SharedAnalysisBudget` | Reserve shared counters and merge work from concurrent tasks. |
| `src/shared_analysis_budget.hpp` | `SharedAnalysisBudget` | Shared reservation state, resource limits and owning quotas. |

## planar

Planar partitions and exact operations.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/planar_affine.hpp` | `AffineRequest` | Public affine coefficients, plane entries and partition requests. |
| `include/algoplasma/geometry/planar_algebraic.hpp` | `AlgebraicRequest` | Polynomial plane requests and algebraic point, arc and region records. |
| `include/algoplasma/geometry/planar_area.hpp` | `PlanarAreaSupport` | Public finite planar support, membership and interior witnesses. |
| `include/algoplasma/geometry/planar_partition.hpp` | `PlanarRequest` | Planar projection, regions and decomposition result types. |
| `include/algoplasma/geometry/planar_product.hpp` | `ProductRequest` | Product partition routes, strata and witnesses. |
| `include/algoplasma/geometry/stratified_partition.hpp` | `StrictSelector` | Selection of strata and connected regions by strict signs. |
| `include/algoplasma/geometry/trace_overlay.hpp` | `TraceOverlayRequest` | Public trace intervals, endpoint events and unresolved pieces. |
| `src/algebraic_joint.cpp` | `AlgebraicJointWorkspace` | Hold a joint workspace for comparing algebraic supports. |
| `src/algebraic_joint.hpp` | `JointArcSupport` | Arc, containment and coordinate comparison contracts for a joint. |
| `src/algebraic_joint_native.cpp` | `compare_same_side_germs` | Restore native points and arcs and compare local branches exactly. |
| `src/area_support_detail.hpp` | `AreaOwner` | Backing ownership, fences and boundary data for planar areas. |
| `src/bounded_nef.cpp` | `bounded_nef_clip` | Clip bounded solids with the exact Nef backend. |
| `src/bounded_nef_detail.hpp` | `BoundedNefLimits` | Nef operation limits and accounting for finite partitions. |
| `src/bounded_witness.cpp` | `witness_with_work` | Choose a certified interior witness within rational or isolated fences. |
| `src/implicit_affine.cpp` | `affine_add` | Bounded rational arithmetic for affine coefficients and supports. |
| `src/implicit_product.cpp` | `analyze_product` | Analyze one product plane and try bounded witness coordinates. |
| `src/planar_affine.cpp` | `partition_affine` | Build a planar affine partition and answer its point queries. |
| `src/planar_affine_detail.hpp` | `AffineData` | Ownership of planar affine results and internal access. |
| `src/planar_algebraic.cpp` | `partition_algebraic` | Construct algebraic subdivisions, including bounded rectangular sections. |
| `src/planar_algebraic_box.cpp` | `certify_strict_box` | Certify strict sign over an algebraic box. |
| `src/planar_algebraic_box.hpp` | `SectionPlaneProof` | Plane restriction and box proof data for algebraic sections. |
| `src/planar_algebraic_detail.hpp` | `AlgebraicData` | Backend storage and access for algebraic cells, curves and points. |
| `src/planar_algebraic_lookup.hpp` | `algebraic_query_stratum` | Query a specified stratum in a retained algebraic partition. |
| `src/planar_algebraic_native.cpp` | `algebraic_locate` | Resolve membership and location against native algebraic primitives. |
| `src/planar_algebraic_rectangles.hpp` | `AlgebraicRectangles` | Share a polynomial over multiple rectangular restrictions. |
| `src/planar_algebraic_source.cpp` | `prove_algebraic` | Extract an admissible polynomial from a source expression. |
| `src/planar_area.cpp` | `area_support` | Expose bounded area membership, boundary references and witnesses. |
| `src/planar_chart_point_detail.hpp` | `locate_simple_atom` | Recognize and locate a simple chart atom. |
| `src/planar_partition.cpp` | `partition_planar` | Produce projected planar regions and dispatch supported partitions. |
| `src/planar_product.cpp` | `partition_product` | Partition independent factors and query product strata. |
| `src/planar_product_detail.hpp` | `ProductData` | Product decomposition storage and access. |
| `src/planar_support.cpp` | `validate_planar` | Check planar evidence and evaluate curve and projection membership. |
| `src/planar_support_detail.hpp` | `PlanarContext` | Internal trace overlay and planar analysis state. |
| `src/stratified_selection.cpp` | `select_product` | Apply a selector to planar strata and join compatible components. |
| `src/stratified_selection_detail.hpp` | `StratifiedOwner` | Internal owner and addresses for selected strata. |
| `src/trace_overlay.cpp` | `overlay_traces` | Merge events from several traces in one ordered line partition. |

## cartesian

Cartesian cell and face analysis.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/cartesian_cell.hpp` | `CellRoute` | Public cell decomposition routes, support queries and root evidence. |
| `include/algoplasma/geometry/cartesian_faces.hpp` | `FaceAssemblyRequest` | Cartesian grid, cell keys, face assembly and execution records. |
| `src/cartesian_cell.cpp` | `partition_cartesian_cell` | Choose and check a partition of a single Cartesian cell. |
| `src/cartesian_cell_detail.hpp` | `RegularCellSection` | Internal cell backends, work context and retained partition data. |
| `src/cartesian_cell_support.cpp` | `cell_locate_with_work` | Locate points and evaluate support on the selected cell result. |
| `src/cartesian_face_analysis.cpp` | `analyze_face` | Analyze a grid face and lift planar evidence to its physical plane. |
| `src/cartesian_face_association.cpp` | `associate_patch` | Bind face patches, including wholly zero faces, to cell regions. |
| `src/cartesian_faces.cpp` | `assemble_cartesian_faces` | Coordinate cell work, grid-face work and assembly checks. |
| `src/cartesian_faces_detail.hpp` | `CartesianLeafSourceData` | Internal face records and ownership of reusable leaf sources. |
| `src/cartesian_grid.cpp` | `grid_faces` | Check grid compatibility and derive the physical face inventory. |
| `src/cartesian_leaf_source.cpp` | `import_cartesian_leaf_source` | Validate and import existing leaf data for assembly. |
| `src/cartesian_parallel.cpp` | `construct_cells` | Schedule the cell and dependent face stages. |
| `src/cartesian_strict_owner.hpp` | `unique_strict_region` | Require a unique owner from strict region evidence. |
| `src/local_cell_analysis.cpp` | `build_local_cell_analysis_with_work` | Analyze one physical cell with private local grid bookkeeping. |
| `src/local_cell_analysis.hpp` | `LocalCellAnalysisRequest` | Specify the physical address and limits of local cell analysis. |
| `src/local_cell_analysis_detail.hpp` | `ObservedFailure` | Keep local failures and charge copied cell metadata. |
| `src/regular_cell_section.cpp` | `regular_cell_section_with_work` | Construct monotone sections from cap matches and side roots. |
| `src/regular_cell_section.hpp` | `RegularCellSection` | Retain cell-section evidence and analysis outcome. |
| `src/regular_double_cap_mother.cpp` | `try_regular_double_cap_mother_with_work` | Reassemble a regular cell intersecting both end faces. |
| `src/regular_double_cap_mother.hpp` | `try_regular_double_cap_mother_with_work` | Contracts for double-cap donors, execution and assembly. |

## boundary

Boundary preparation and curve continuity.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/boundary_complex.hpp` | `BoundaryCurveId` | Public curves, vertices, restrictions and oriented uses. |
| `include/algoplasma/geometry/boundary_preparation.hpp` | `PreparationFaceId` | Public face preparation, carrier keys and scalar or joint evidence. |
| `src/boundary_algebraic.cpp` | `validate_joint_point` | Bind common algebraic points to original carriers and verify origins. |
| `src/boundary_atlas.cpp` | `refine_face_boundaries_with_work` | Select source candidates and refine the face atlas. |
| `src/boundary_atlas_detail.hpp` | `HandoffBuildContext` | Atlas refinement inputs and limits. |
| `src/boundary_auxiliary_cuts.cpp` | `refine_auxiliary_cuts_with_work` | Refine temporary cuts without assigning physical feature IDs. |
| `src/boundary_chart_support.cpp` | `chart_query_with_work` | Query positions and endpoints using the chart's own support. |
| `src/boundary_common.cpp` | `analyze_common_arcs` | Identify coincident portions of original arcs. |
| `src/boundary_common_detail.hpp` | `OriginalArcOccurrence` | Occurrences and physical support shared by matching arcs. |
| `src/boundary_complex.cpp` | `build_boundary_complex` | Build the boundary complex and encode its records. |
| `src/boundary_complex_detail.hpp` | `ComplexInput` | Internal vertex, root, refinement and complex construction state. |
| `src/boundary_complex_support.cpp` | `curve_query_with_work` | Resolve chart or whole-curve membership on a retained complex. |
| `src/boundary_continuation.cpp` | `pair_target_ports_with_work` | Pair incident branches and transport uses across a continuation. |
| `src/boundary_coverage.cpp` | `validate_complex` | Prove coverage and validate the assembled boundary complex. |
| `src/boundary_fragment_query.cpp` | `fragment_query_with_work` | Evaluate an individual chart fragment and recover its ends. |
| `src/boundary_fragment_query_detail.hpp` | `FragmentQueryData` | Storage and support references for fragment-level queries. |
| `src/boundary_fragments.cpp` | `atlas_point` | Build fragments of parameterized boundary charts and endpoint evidence. |
| `src/boundary_handoff.cpp` | `HandoffBuildContext` | Collect side, point and face evidence for transfer between analyses. |
| `src/boundary_handoff_coverage.cpp` | `certify_boundary_end_with_work` | Certify endpoint coverage across mixed boundary representations. |
| `src/boundary_handoff_detail.hpp` | `HandoffOriginalAddress` | Address original entities used by boundary handoff. |
| `src/boundary_handoff_product.cpp` | `product_root_fan_with_work` | Transfer product-root evidence through fans and rectangles. |
| `src/boundary_handoff_product.hpp` | `ProductRootRectangleProof` | Product-root rectangle and fan evidence types. |
| `src/boundary_import.cpp` | `import_face_boundaries` | Register face and edge carriers and import their events. |
| `src/boundary_lift.cpp` | `lift_root_boundaries` | Lift root endpoints and intervals to physical boundaries. |
| `src/boundary_match.cpp` | `match_original_atoms` | Match physical arcs and group equivalent original atoms. |
| `src/boundary_maximal_detail.hpp` | `MaximalPlanState` | State for maximal-curve planning over faces. |
| `src/boundary_maximal_graph.cpp` | `build_paths` | Trace, sort and canonicalize maximal paths. |
| `src/boundary_maximal_scope.cpp` | `plan_maximal_curves_with_work` | Set maximal-curve scope and check original coverage. |
| `src/boundary_maximal_uses.cpp` | `prove_uses` | Prove that merged paths preserve all original oriented uses. |
| `src/boundary_neighbor_handoff.cpp` | `certify_neighbor_arc_with_work` | Certify arcs and bind endpoints from adjacent cells. |
| `src/boundary_overlap_coverage.hpp` | `native_overlap_union_coverage` | Check union coverage of native overlapping intervals. |
| `src/boundary_planned_coverage.cpp` | `validate_planned_complex` | Check and serialize coverage of the proposed complex. |
| `src/boundary_planned_detail.hpp` | `PlannedComplexInput` | Planned routes, logical uses and neighboring publication records. |
| `src/boundary_planned_publication.cpp` | `publish_planned_curves` | Convert prepared records to published curves and point uses. |
| `src/boundary_preparation.cpp` | `prepare_cartesian_boundaries` | Prepare and validate boundary data from Cartesian face assembly. |
| `src/boundary_preparation_detail.hpp` | `PreparationData` | Internal original boundaries, atoms, carriers and prepared faces. |
| `src/boundary_refine.cpp` | `refine_boundaries` | Split boundary walks at required events. |
| `src/boundary_selected_fans.cpp` | `analyze_selected_fan_with_work` | Resolve selected sectors and occurrences around a candidate vertex. |
| `src/boundary_side_binding.cpp` | `bind_side_arc_with_work` | Match one side arc with retained endpoints and candidate uses. |
| `src/boundary_side_binding_detail.hpp` | `EndpointOrdinaryProof` | Endpoint proofs for binding an ordinary side. |
| `src/boundary_star_detail.hpp` | `BoundaryEndCertificateRef` | Endpoint certificates, local defects and star audits. |
| `src/boundary_stars.cpp` | `analyze_face_stars_with_work` | Audit the incident arcs at face vertices. |
| `src/boundary_walks.cpp` | `import_original_boundaries` | Collect and check original area walks before refinement. |
| `src/physical_joint.cpp` | `restrict_joint_with_work` | Restrict joint geometry and compare positions in its own coordinates. |
| `src/physical_joint_detail.hpp` | `JointDerivationData` | Joint metrics, provenance and derived support state. |

## adaptive

Adaptive subdivision and physical cell reconstruction.

| File | Search key | Responsibility |
| --- | --- | --- |
| `src/adaptive_closed_box.hpp` | `AdaptiveClosedBox` | Represent closed subboxes and their plane proofs. |
| `src/adaptive_curve_restrictions.cpp` | `build_adaptive_curve_restrictions_with_work` | Restrict original curve projections to leaf extents. |
| `src/adaptive_curve_restrictions.hpp` | `AdaptiveCurvePlane` | Curve restriction requests and per-plane data. |
| `src/adaptive_curve_restrictions_detail.hpp` | `OriginalDomain` | Internal restriction inventory and original-domain addresses. |
| `src/adaptive_curve_restrictions_geometry.cpp` | `projection_domain` | Compare restricted roots, endpoints and original arc geometry. |
| `src/adaptive_grid_proofs.hpp` | `AdaptiveGridProofs` | Scope proof reuse to a serial grid join and its work ledger. |
| `src/adaptive_joint_reuse.hpp` | `Encoding` | Encode local joint operations for reuse without publishing native addresses. |
| `src/adaptive_leaf_cover.cpp` | `make_adaptive_leaf_cover_with_work` | Split difficult regions into bounded leaves and validate the cover. |
| `src/adaptive_leaf_cover.hpp` | `AdaptiveLeafCoverRequest` | Leaf inputs, cover ownership, requests and limits. |
| `src/adaptive_leaf_faces.cpp` | `build_adaptive_leaf_faces_with_work` | Assemble and audit an inventory of leaf faces. |
| `src/adaptive_mother_curve_inventory.cpp` | `validate_adaptive_curve_inventory_with_work` | Seal and check the physical curve inventory. |
| `src/adaptive_mother_edge_star.cpp` | `adaptive_mother_edge_stars` | Inspect the incident material and face sectors around edges. |
| `src/adaptive_mother_edge_star.hpp` | `adaptive_mother_edge_stars` | Entry contract for edge-star assembly. |
| `src/adaptive_mother_faces.cpp` | `build_adaptive_mother_faces_with_work` | Consolidate leaf patches into faces of the physical cell. |
| `src/adaptive_mother_faces.hpp` | `AdaptiveMotherFace` | Face patches and contributing leaf data. |
| `src/adaptive_mother_geometry.hpp` | `AdaptiveMotherGeometry` | Retained geometry of an adaptive physical cell. |
| `src/adaptive_mother_queries.cpp` | `adaptive_mother_volume_query` | Resolve physical queries by visiting the incident leaves. |
| `src/adaptive_mother_skeleton.cpp` | `build_adaptive_mother_skeleton_with_work` | Register tensor edges and reconstruct physical line and point features. |
| `src/adaptive_mother_skeleton.hpp` | `AdaptiveMotherPointOrigin` | Physical skeleton positions, support and point provenance. |
| `src/adaptive_mother_topology.cpp` | `build_adaptive_mother_with_work` | Construct adaptive physical cells and donors for neighboring joins. |
| `src/adaptive_mother_topology.hpp` | `AdaptiveMotherRequest` | Inputs and outcomes of adaptive reassembly. |
| `src/adaptive_region_components.cpp` | `build_adaptive_region_components_with_work` | Combine leaf regions into components through admissible openings. |
| `src/adaptive_region_components.hpp` | `AdaptiveRegion` | Component limits and leaf-to-region membership. |
| `src/adaptive_shared_curve_overlap.hpp` | `AdaptiveSharedArcOverlap` | Chart pairs and overlap intervals on common arcs. |
| `src/adaptive_shared_face.cpp` | `match_adaptive_shared_face_with_work` | Match the two adaptive descriptions of a shared grid face. |
| `src/adaptive_shared_face.hpp` | `AdaptiveSharedOpeningSide` | Side ownership of shared adaptive patches and openings. |
| `src/adaptive_shared_features.cpp` | `match_adaptive_shared_features` | Align arcs and lower-dimensional features across adaptive neighbors. |
| `src/adaptive_shared_topology.cpp` | `try_adaptive_physical_grid_with_work` | Connect adaptive cell results into a grid and resolve shared ownership. |
| `src/adaptive_shared_topology.hpp` | `AdaptiveSharedFeatureOwners` | Shared feature and topology handoff across physical cells. |
| `src/subblock_aggregation.cpp` | `aggregate_subblock_with_work` | Aggregate subblocks with limits and preserve source occurrences. |
| `src/subblock_aggregation_detail.hpp` | `SubblockPurpose` | Subblock aggregation purposes, bounds and donor records. |
| `src/subblock_query.cpp` | `subblock_volume_query_with_work` | Answer membership questions on a retained aggregate. |

## mother

Physical graph assembly from auxiliary geometry.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/assembled_geometry.hpp` | `AssembledFeatureSupportRef` | Public sector and feature references after reassembly. |
| `src/assembled_geometry.cpp` | `AssembledOccurrenceRef` | Recover atomic and incident occurrences and their geometry. |
| `src/assembled_geometry_detail.hpp` | `AssemblyContext` | Backing context and access for assembled entities. |
| `src/mother_certificates.cpp` | `mother_seam` | Check ranks, seam evidence and ordering for physical reassembly. |
| `src/mother_curve_queries.cpp` | `mother_feature_query` | Query feature membership and positions on reconstructed curves. |
| `src/mother_face_queries.cpp` | `mother_face_query` | Query the finite extent of a reassembled face. |
| `src/mother_faces.cpp` | `mother_faces` | Reconstruct physical faces from retained pieces. |
| `src/mother_geometry_detail.hpp` | `MotherLeafGeometry` | Backing supports for physical volumes, faces and features. |
| `src/mother_geometry_fwd.hpp` | `MotherGeometryContext` | Forward declarations for the physical geometry context. |
| `src/mother_publish.cpp` | `mother_publish` | Publish physical entities and map original data to their new owners. |
| `src/mother_skeleton.cpp` | `mother_skeleton` | Assemble the physical feature skeleton and continuation relations. |
| `src/mother_sources.cpp` | `mother_sources` | Collect backing sources and charge copied records, pieces and relations. |
| `src/mother_support.cpp` | `mother_occurrence` | Resolve retained pieces and occurrences for support queries. |
| `src/mother_topology_detail.hpp` | `MotherTopologyMapping` | Mapping categories, chart origins and publication state. |
| `src/single_source_material_bridge.cpp` | `single_source_material_try_with_work` | Adapt eligible material requests to a single-source construction. |
| `src/single_source_material_detail.hpp` | `ActiveMaterialWindow` | Restrict the bridge to requested cells and control material policy. |
| `src/single_source_material_quota.cpp` | `reserve_binding` | Reserve single-source pieces and bindings, including quota failure. |
| `src/single_source_material_quota.hpp` | `SingleSourceMaterialQuota` | Per-build and shared ownership limits for bridge results. |

## piecewise

Piecewise material partitions and finite support.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/piecewise_geometry.hpp` | `PiecewiseChartAddress` | Public chart, volume and feature references for piecewise geometry. |
| `src/piecewise_affine.cpp` | `piecewise_affine_with_work` | Reduce admissible piecewise expressions to bounded affine regions. |
| `src/piecewise_affine_detail.hpp` | `PiecewiseAffineRequest` | Affine decomposition input, limits and results. |
| `src/piecewise_envelope.hpp` | `envelope_sense` | Closed-box upper or lower envelope certificate shared with the material builder. |
| `src/piecewise_components.cpp` | `piecewise_components_with_work` | Join same-material regions and query component membership. |
| `src/piecewise_components_detail.hpp` | `PiecewiseComponentRecord` | Component addresses, work limits and region membership. |
| `src/piecewise_finite_chart.cpp` | `freeze_chart` | Freeze finite arrangements and locate points with exact directed halfedges. |
| `src/piecewise_finite_chart_detail.hpp` | `freeze_chart` | Chart origins, finite cuts and arrangement operations. |
| `src/piecewise_geometry.cpp` | `PiecewiseFeatureRef` | Bind immutable feature, source and volume references. |
| `src/piecewise_geometry_detail.hpp` | `PiecewiseGeometryContext` | Raw cycles, piece geometry records and retained context. |
| `src/piecewise_geometry_query.cpp` | `volume_query_with_work` | Query finite faces, regions and features in piecewise geometry. |
| `src/piecewise_material.cpp` | `piecewise_material_with_work` | Select material regions and candidate separating surfaces. |
| `src/piecewise_material_detail.hpp` | `PiecewiseMaterialRequest` | Material partition request and candidate proof records. |
| `src/piecewise_normals.cpp` | `original_normals_with_work` | Recover one-sided source normals at the original evaluation point. |
| `src/piecewise_support.cpp` | `piecewise_support_with_work` | Coordinate construction of bounded support for each partition. |
| `src/piecewise_support_detail.hpp` | `PiecewiseSupportRequest` | Support request, rational primitives and native addresses. |
| `src/piecewise_support_geometry.cpp` | `build_geometry` | Resolve physical clipping and assemble chart geometry. |
| `src/piecewise_support_internal.hpp` | `RuntimeChart` | Mutable construction charts and private support data. |
| `src/piecewise_support_labels.cpp` | `label_geometry` | Label and link retained geometric features. |
| `src/piecewise_support_query.cpp` | `piecewise_support_query_with_work` | Locate a point against bounded piecewise support. |
| `src/piecewise_support_sources.cpp` | `prove_sources` | Establish effective sources and preserve their evidence. |

## snapshot

Material snapshots and shared-face joins.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/implicit_topology.hpp` | `ImplicitTopologySnapshot` | Typed identities, requests, snapshot queries and incomplete outcomes. |
| `include/algoplasma/geometry/shared_geometry.hpp` | `SharedFacePieceRef` | Public finite shared pieces and one-sided material proof objects. |
| `src/compact_topology_signature.hpp` | `CompactTopologySignature` | Encode bounded signature blocks with a lossless token grammar. |
| `src/implicit_feature_contacts.hpp` | `for_each_feature_contact` | Enumerate fragment pairs meeting on features without adding an opening. |
| `src/implicit_topology.cpp` | `build_implicit_topology` | Drive an explicit single-source build and convert failures to outcomes. |
| `src/implicit_topology_detail.hpp` | `ImplicitTopologyData` | Retained backend variants, entity tables and graph state. |
| `src/material_shared_face.cpp` | `build_shared_face_with_work` | Build the common subdivision of two finite material faces. |
| `src/material_shared_face_detail.hpp` | `SharedFaceCellOwner` | Side and component ownership of a shared face. |
| `src/material_shared_face_groups.cpp` | `group_shared_face` | Group compatible openings and check shared-face coverage. |
| `src/material_shared_face_internal.hpp` | `SharedFaceData` | Internal shared face records and access to construction data. |
| `src/material_shared_face_query.cpp` | `shared_face_query_with_work` | Answer membership queries on the retained common subdivision. |
| `src/material_shared_face_sources.cpp` | `paired_sources` | Pair and orient original source evidence across a join. |
| `src/material_topology.cpp` | `material_topology_with_work` | Dispatch single-cell and multicell material builds under one budget. |
| `src/material_topology_detail.hpp` | `MaterialGraphBuilder` | Builder state, material cell bindings, grouped faces and directions. |
| `src/material_topology_groups.cpp` | `material_groups` | Group compatible physical patches before assigning face identities. |
| `src/material_topology_multicell.cpp` | `material_topology_multicell_with_work` | Coordinate Cartesian cell preparation, ordered alternatives and face tasks. |
| `src/material_topology_multicell_detail.hpp` | `ScopedMaterialComponent` | Keep cell-scoped component addresses during grid assembly. |
| `src/material_topology_multicell_publish.cpp` | `multicell_publish` | Emit multicell volumes, faces and incidence records. |
| `src/material_topology_publish.cpp` | `material_publish` | Publish one bounded material partition with component ownership. |
| `src/material_topology_skeleton.cpp` | `multicell_skeleton` | Assemble shared curve and vertex features for a multicell graph. |
| `src/material_topology_star.cpp` | `multicell_stars` | Resolve local incident configurations across neighboring cells. |
| `src/oblique_affine_publish.hpp` | `feature_evidence` | Publish an oblique affine cut using its exact carrier data. |
| `src/oblique_affine_support.hpp` | `ObliquePlane` | Retain oblique plane equations and feature support. |
| `src/shared_geometry.cpp` | `SharedSourceFactRef` | Access published shared pieces and their source facts. |
| `src/shared_geometry_detail.hpp` | `SharedGeometryContext` | Geometry backing for shared feature and piece handles. |
| `src/shared_geometry_query.cpp` | `query_with_work` | Resolve shared support and normals with a query budget. |
| `src/signed_factor_plane.cpp` | `prove_signed_factor_plane` | Prove a signed factor reduces to a plane with known orientation. |
| `src/signed_factor_plane.hpp` | `SignedFactorPlane` | Signed plane certificate and carrier handoff declarations. |
| `src/signed_factor_topology.cpp` | `try_signed_factor_topology_with_work` | Build the plane carrier while preserving original source semantics. |
| `src/topology_identity.cpp` | `topology_signature` | Serialize the topology signature used by downstream identity checks. |
| `src/topology_material.cpp` | `topology_materials` | Assign material evidence and construct faces on the single-source path. |
| `src/topology_publish.cpp` | `topology_validate` | Validate and publish the single-source graph. |

## ordered

Ordered roots, layers and clipped grids.

| File | Search key | Responsibility |
| --- | --- | --- |
| `src/fiber_root_proof.cpp` | `prove_fiber_root_sources` | Certify endpoint planes and roots along a fiber. |
| `src/fiber_root_proof.hpp` | `FiberEndpointProof` | Fiber endpoint evidence and source constraints. |
| `src/ordered_clip_atlas.cpp` | `clipped_cell_atlas` | Construct a clipped cell atlas from selectors and projected pieces. |
| `src/ordered_clip_components.cpp` | `clipped_components` | Connect projected regions after clipping. |
| `src/ordered_clip_detail.hpp` | `ClipSelection` | Traces, selectors and private storage for clipped construction. |
| `src/ordered_clip_faces.cpp` | `clipped_faces` | Build finite clipped plane and layer faces. |
| `src/ordered_clip_fwd.hpp` | `OrderedClipContext` | Forward declarations for clipped geometry and its addresses. |
| `src/ordered_clip_publish.cpp` | `clipped_try_with_work` | Test applicability and publish a clipped snapshot. |
| `src/ordered_clip_shared.cpp` | `clipped_shared` | Match clipped regions on a common grid face. |
| `src/ordered_clip_skeleton.cpp` | `clipped_skeleton` | Recover clipped curve and point features. |
| `src/ordered_clip_sources.cpp` | `clipped_sources` | Identify and bound sources for clipped ordered regions. |
| `src/ordered_clip_support.cpp` | `clipped_face_query` | Query retained clipped volumes and face support. |
| `src/ordered_grid_detail.hpp` | `OrderedGridCell` | Cell and shared records for the ordered grid. |
| `src/ordered_grid_features.cpp` | `ordered_grid_features` | Materialize faces and lower-dimensional grid features. |
| `src/ordered_grid_prepare.cpp` | `ordered_grid_with_work` | Coordinate ordered-grid preparation, prepared cells and work accounting. |
| `src/ordered_grid_publish.cpp` | `ordered_grid_publish` | Finalize ordered multicell records and their identities. |
| `src/ordered_grid_shared.cpp` | `ordered_grid_shared` | Construct ordered layer joins across neighboring cells. |
| `src/ordered_grid_stars.cpp` | `ordered_grid_stars` | Resolve local incidences around grid features. |
| `src/ordered_root_boundary.cpp` | `ordered_boundaries` | Resolve ordered-root boundary positions and equivalent points. |
| `src/ordered_root_faces.cpp` | `ordered_faces` | Create oriented face records between ordered layers. |
| `src/ordered_root_fwd.hpp` | `OrderedRootContext` | Forward declarations and opaque addresses for ordered geometry. |
| `src/ordered_root_proof.cpp` | `prove_ordered_root_sources` | Establish a common axis and prove the order of root sheets. |
| `src/ordered_root_proof.hpp` | `OrderedRootProofContext` | Layer structure and bounded proof context. |
| `src/ordered_root_publish.cpp` | `ordered_topology_with_work` | Assemble and publish a single ordered-layer result. |
| `src/ordered_root_relation.cpp` | `prove_root_order_residual` | Prove relative order through residual expressions. |
| `src/ordered_root_relation.hpp` | `ResidualRootOrderProof` | Root-order limits, witnesses and residual proof outcomes. |
| `src/ordered_root_relation_algebra.cpp` | `Lowering` | Reduce supported expressions to bounded rational polynomials. |
| `src/ordered_root_relation_algebra.hpp` | `Algebra` | Polynomial, fraction and divisor operations with work limits. |
| `src/ordered_root_relation_interval.cpp` | `quotient` | Bound polynomial values and safe quotients on a box. |
| `src/ordered_root_sources.cpp` | `ordered_sources` | Identify layer sources and plane evidence for ordered construction. |
| `src/ordered_root_support.cpp` | `ordered_face_query` | Locate a volume or face and recover source ownership by layer. |
| `src/ordered_root_support_detail.hpp` | `OrderedSource` | Ordered supports, point uses and per-source records. |

## transverse

Intersecting sheets and union features.

| File | Search key | Responsibility |
| --- | --- | --- |
| `src/transverse_admission.cpp` | `transverse_try_with_work` | Decide whether the intersecting-sheet construction applies. |
| `src/transverse_atlas.cpp` | `transverse_selector` | Build projected regions and select their material components. |
| `src/transverse_builder.cpp` | `TransverseBuilder` | Stage transverse construction and account for keys and limits. |
| `src/transverse_detail.hpp` | `TransverseProof` | Private crossing evidence, source algebra and working data. |
| `src/transverse_faces.cpp` | `transverse_faces` | Add plane and curved faces to transverse cells. |
| `src/transverse_fwd.hpp` | `TransverseContext` | Forward declarations for transverse supports and their addresses. |
| `src/transverse_geometry.cpp` | `transverse_carrier` | Build retained carrier geometry and account for copies. |
| `src/transverse_geometry.hpp` | `TransverseCarrier` | Bind transverse carrier kinds to analytic data. |
| `src/transverse_location.cpp` | `transverse_locate_point` | Locate a physical point relative to intersecting sheets. |
| `src/transverse_location.hpp` | `transverse_locate_point` | Internal point-location contract for transverse queries. |
| `src/transverse_publish.cpp` | `transverse_publish` | Emit a transverse graph after checking construction records. |
| `src/transverse_shared.cpp` | `transverse_shared` | Join the two descriptions of a crossed grid face. |
| `src/transverse_skeleton.cpp` | `transverse_skeleton` | Build feature incidences along the intersection skeleton. |
| `src/transverse_sources.cpp` | `transverse_sources` | Prove source signs and identify admissible crossing sheets. |
| `src/transverse_support.cpp` | `transverse_face_query` | Resolve finite face and volume membership for this backend. |
| `src/transverse_union_aliases.cpp` | `transverse_union_aliases` | Reconcile equivalent sources in union geometry. |
| `src/transverse_union_builder.cpp` | `transverse_union_build` | Coordinate construction for a union of intersecting regions. |
| `src/transverse_union_components.cpp` | `TransverseUnionBuilder` | Determine connected union components before face publication. |
| `src/transverse_union_detail.hpp` | `TransverseUnionComponent` | Union component, piece and construction records. |
| `src/transverse_union_faces.cpp` | `transverse_union_faces` | Build union faces and convert individual source directions. |
| `src/transverse_union_fwd.hpp` | `TransverseUnionContext` | Opaque references for union geometry queries. |
| `src/transverse_union_publish.cpp` | `transverse_union_publish` | Publish the union graph and its retained support. |
| `src/transverse_union_queries.cpp` | `transverse_union_face_query` | Query finite faces and volumes after union assembly. |
| `src/transverse_union_remaining.hpp` | `transverse_union_remaining` | Limit further union work by the resources already consumed. |
| `src/transverse_union_skeleton.cpp` | `transverse_union_skeleton` | Assemble lower-dimensional union features. |

## sweep

Section proofs and coupled fibers.

| File | Search key | Responsibility |
| --- | --- | --- |
| `src/coupled_fiber_geometry.cpp` | `coupled_body_interval` | Derive vertical bounds and edge endpoints for a fiber body. |
| `src/coupled_fiber_geometry.hpp` | `FiberLevel` | Define fiber levels, vertices and retained support. |
| `src/coupled_fiber_mosaic.cpp` | `build_coupled_fiber_mosaic_with_work` | Assemble abutting fiber strips into a common subdivision. |
| `src/coupled_fiber_mosaic.hpp` | `CoupledMosaicStrip` | Store strip geometry and mosaic addresses. |
| `src/coupled_fiber_publish.cpp` | `publish_coupled_fiber_with_work` | Publish the coupled mosaic and its material incidences. |
| `src/coupled_fiber_publish.hpp` | `publish_coupled_fiber_with_work` | Declare the coupled-fiber publication boundary. |
| `src/coupled_fiber_queries.cpp` | `fiber_face_query` | Evaluate bounded fiber faces and original sources. |
| `src/coupled_fiber_queries.hpp` | `fiber_volume_query` | Declare fiber volume, face and source query functions. |
| `src/coupled_fiber_topology.cpp` | `build_coupled_fiber_topology_with_work` | Build a topology over coupled fibers and their restrictions. |
| `src/coupled_fiber_topology.hpp` | `CoupledFiberBody` | Associate physical bodies with projected fiber regions. |
| `src/coupled_section_detail.hpp` | `CoupledSectionProof` | Coupled section evidence, patches and projection records. |
| `src/coupled_section_transport.hpp` | `CoupledSourceJet` | Transport source bounds and derivatives across section coordinates. |
| `src/curved_rim_queries.cpp` | `sweep_branch_with_work` | Recover branch position and strict section signs on a rim. |
| `src/curved_rim_signs.cpp` | `prove_strict_section` | Prove section dependence, axis cuts and curved rim signs. |
| `src/curved_rim_signs.hpp` | `SeparableSectionProof` | Carry the cross section, retained branch and cap factors. |
| `src/curved_rim_topology.cpp` | `try_curved_rim_with_work` | Admit and assemble an eligible curved rim. |
| `src/curved_rim_topology.hpp` | `try_curved_rim_with_work` | Declare rim routing and original exact-node checks. |
| `src/independent_section_proof.hpp` | `IndependentSectionAxis` | Evidence separating an axial rule from the transverse partition. |
| `src/independent_section_queries.hpp` | `independent_section_source_with_work` | Evaluate sources retained by an independent section. |
| `src/section_sweep_atlas.cpp` | `make_section_grid` | Build planar rectangles and shared section edge data. |
| `src/section_sweep_detail.hpp` | `SectionArea` | Atlas records and shared contracts for both sweep consumers. |
| `src/section_sweep_queries.cpp` | `locate_section` | Locate a compact section hit and query swept faces. |
| `src/section_sweep_topology.cpp` | `try_section_sweep_with_work` | Assemble a sweep for a snapshot or dispatch compact section assembly. |

## compact

Compact graph and traversal.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/material_connectivity.hpp` | `MaterialConnectivity` | Compact graph, graph-local addresses, visitors and statistics. |
| `include/algoplasma/geometry/level_set_change.hpp` | `LevelSetChange` | Cross-version evidence for two accepted discrete interfaces. |
| `src/level_set_change.cpp` | `compare_level_sets` | Pair retained crossings and bound physical displacement from above. |
| `src/nodal_complex.hpp` | `NodalComplex` | Own oriented triangles, simplex memberships and crossing references. |
| `src/nodal_cartesian.cpp` | `Assembly` | Clip continuous nodal fields and join connected openings. |
| `src/nodal_location.cpp` | `locate_nodal` | Resolve closed volumes, finite faces and crease directions. |
| `src/connectivity_location.cpp` | `ConnectivityLocation` | Prepare point hits and route location and normal queries. |
| `src/connectivity_location.hpp` | `ConnectivityLocation` | Common state passed into backend-specific location routines. |
| `src/material_connectivity.cpp` | `fragments_at` | Resolve cell addresses and enumerate faces globally or from one body. |
| `src/material_connectivity_build.cpp` | `build_connectivity` | Gate the full domain, choose certificates and assemble section runs. |
| `src/material_connectivity_detail.hpp` | `ConnectivityData` | Store grid, sparse exceptions, runs, variant data and counts. |

## quadratic

Compact quadratic and convex geometry.

| File | Search key | Responsibility |
| --- | --- | --- |
| `src/convex_components.cpp` | `components` | Recover connected regions and opening compatibility from the partition. |
| `src/convex_components.hpp` | `Layout` | Finite openings, surface pieces, traces and loop classification. |
| `src/convex_connectivity.cpp` | `assemble` | Populate the compact graph from convex cell and region data. |
| `src/convex_connectivity.hpp` | `Geometry` | Retain convex regions, strict cell evidence and location results. |
| `src/convex_expression.cpp` | `lower` | Lower admissible expressions to convex fields with affine partitions. |
| `src/convex_location.cpp` | `locate` | Determine point membership within a convex region. |
| `src/convex_partition.cpp` | `partition` | Build convex cell partitions and evaluate polynomial and gradient bounds. |
| `src/convex_partition.hpp` | `Field` | Field coefficients, tetrahedra, partitions and cell geometry. |
| `src/convex_support.cpp` | `locate_convex` | Expose convex hits and supporting directions to compact location. |
| `src/convex_traces.cpp` | `trace_boundaries` | Trace boundary loops of convex partition pieces. |
| `src/quadratic_connectivity.cpp` | `try_quadratic_connectivity` | Choose envelope, additive or convex proofs and walk compact cells. |
| `src/quadratic_domain.hpp` | `QuadraticPatch` | Bound a complete signed opening or one connected quadratic sheet to its exact host. |
| `src/snapshot_charts.hpp` | `SnapshotCharts` | Bind certified native or adaptive faces to their retained integration data. |
| `src/quadratic_domain.cpp` | `certify_quadratic_domain` | Retain separable coefficients and exact extrema for native and adaptive faces. |
| `src/section_height.hpp` | `Atlas` | Own the graph, trim events and connected runs of an explicit height. |
| `src/convex_profile.hpp` | `ProfileCover` | Keep branch-oriented increment coordinates and finite value-space triangles. |
| `src/convex_profile.cpp` | `Cover` | Clip certified monotone value boxes with physical-owner checks. |
| `src/convex_skeleton.hpp` | `EdgeCrossing` | Retain strict brackets for quadratic envelope crossings. |
| `src/convex_shell.hpp` | `Shell` | Store bounded bodies, faces, oriented cycles and physical arcs. |
| `src/convex_charts.hpp` | `Atlas` | Address exact vertices and finite parameter ranges in a common shell. |
| `src/convex_skeleton.cpp` | `Builder` | Certify finite branch arcs and their shared endpoints. |
| `src/convex_shell.cpp` | `build_shell` | Form true grid openings, orient cycles and check volume incidence. |
| `src/convex_charts.cpp` | `parameterize` | Separate physical extrema and retain bounded algebraic charts. |
| `src/convex_queries.hpp` | `face_query` | Dispatch finite-domain queries through the original shell. |
| `src/convex_queries.cpp` | `volume_query` | Locate connected volumes, trimmed faces and features. |
| `src/convex_publish.hpp` | `try_publish` | Declare the full Cartesian envelope route. |
| `src/convex_publish.cpp` | `try_publish` | Validate labels and prepare a finite carrier for the common publisher. |
| `src/integration_profile.cpp` | `profile_surface` | Recover finite volume and face charts from retained monotone inverse profiles. |
| `src/section_height.cpp` | `assemble` | Order events for mixed and harmonic heights and locate material occurrences. |
| `src/rectilinear_geometry.hpp` | `RectilinearGeometry` | Bind rectilinear knots and finite tiles to source occurrences. |
| `src/rectilinear_partition.hpp` | `Partition` | Keep Boolean branches, sign evidence and the exact event grid. |
| `src/rectilinear_partition.cpp` | `Partition::interior` | Prove axis carriers and interpret strict source signs per open region. |
| `src/rectilinear_connectivity.cpp` | `try_rectilinear_connectivity` | Reassemble material components and finite openings inside the caller's grid. |
| `src/rectilinear_location.cpp` | `locate_rectilinear` | Resolve exact point membership and incident finite tiles. |
| `src/quadratic_connectivity.hpp` | `QuadraticCellView` | Contract for quadratic cell views and enumeration. |
| `src/quadratic_envelope.cpp` | `lower_envelope` | Extract a common quadratic part and intersecting branch cuts. |
| `src/quadratic_envelope.hpp` | `Envelope` | Bounded range, envelope, cut and leaf representations. |
| `src/quadratic_storage.hpp` | `QuadraticConnectivity` | Store grouped quadratic events, blocks, cells and exceptional data. |
| `src/quadratic_support.cpp` | `locate_quadratic` | Locate a compact quadratic hit and recover its supporting branch. |
| `src/separable_expression.cpp` | `lower_profiles` | Recognize a sum of separable profiles for the compact convex path. |
| `src/separable_partition.cpp` | `profile_partition` | Subdivide profile ranges and certify relevant slope signs. |
| `src/separable_partition.hpp` | `lower_profiles` | Interface between profile lowering and convex cell subdivision. |

## queries

Snapshot geometry, curves and normals.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/curve_view.hpp` | `CurveView` | Public whole curves, chart views, endpoints and position queries. |
| `include/algoplasma/geometry/curve_view_fwd.hpp` | `CurveChartView` | Forward declarations for curve and endpoint view types. |
| `include/algoplasma/geometry/finite_geometry.hpp` | `FiniteFaceSupportRef` | Public finite faces, pieces, occurrences, sources and normal results. |
| `include/algoplasma/geometry/finite_geometry_fwd.hpp` | `FiniteFaceSupportRef` | Forward declarations of public finite geometry handles. |
| `include/algoplasma/geometry/physical_geometry.hpp` | `ExactPhysicalPoint` | Public physical coordinates, intervals and query status. |
| `src/curve_view.cpp` | `make_view_with_work` | Choose a chart backend and query logical or chart endpoints. |
| `src/curve_view_clipped.cpp` | `clipped_query` | Adapt a clipped ordered curve to a chart view. |
| `src/curve_view_detail.hpp` | `CurveViewBackend` | Dispatch tags, backing addresses and chart view state. |
| `src/curve_view_legacy.cpp` | `legacy_query` | Expose original boundary curves through the common interface. |
| `src/curve_view_mother.cpp` | `mother_query` | Expose charts of reassembled physical curves. |
| `src/curve_view_ordered.cpp` | `ordered_query` | Resolve an ordered root curve through its retained chart. |
| `src/curve_view_segments.cpp` | `segment_query` | Parameterize and query segment-backed curves. |
| `src/curve_view_transverse.cpp` | `transverse_query` | Resolve a transverse curve on its supporting sheets. |
| `src/finite_direction_query_detail.hpp` | `finite_direction_bindings_with_work` | Bind direction queries to a face or an incident fragment. |
| `src/finite_geometry.cpp` | `finite_support` | Expose face support and map piece ordinals to backend geometry. |
| `src/finite_geometry_boundary.cpp` | `curve_view` | Link finite boundaries to their supporting curves and owners. |
| `src/finite_geometry_detail.hpp` | `FiniteAccess` | Internal access to finite face, occurrence and feature state. |
| `src/finite_geometry_normals.cpp` | `normals_with_work` | Compute supported normal values for finite geometry. |
| `src/finite_geometry_queries.cpp` | `query_with_work` | Dispatch finite point queries and convert exact input coordinates. |
| `src/finite_geometry_sources.cpp` | `source_with_work` | Recover an original support source and evaluate it at a physical point. |
| `src/finite_normal_interval_detail.hpp` | `interval_normal_with_work` | Enclose a normal from bounded gradient components. |
| `src/finite_topology_directions.cpp` | `finite_outward_normals` | Apply reference and fragment-side conventions to finite topology. |
| `src/material_topology_directions.cpp` | `shared_material_direction` | Resolve directions on local and shared material faces. |
| `src/topology_queries.cpp` | `components_with_work` | Traverse a snapshot and derive material components and incidences. |
| `src/topology_support_refs.cpp` | `fragment_volume` | Recover geometry from snapshot fragment and feature identities. |

## cylindrical

Cylindrical host grids and physical support.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/cylindrical_grid.hpp` | `CylindricalBinaryGridView` | Borrow binary grid edge arrays for constructing cylindrical topology. |
| `src/cylindrical_aligned_detail.hpp` | `CylindricalAlignedLaw` | Describe laws aligned to cylindrical coordinates. |
| `src/cylindrical_angular.cpp` | `build_angular_regions_with_work` | Construct angular regions and bind their faces. |
| `src/cylindrical_angular.hpp` | `CylindricalAngularSupport` | Angular support and side binding data. |
| `src/cylindrical_channel_detail.hpp` | `CylindricalChannelFragment` | Retain RZ fragments, pieces and channel topology data. |
| `src/cylindrical_channel_proof.cpp` | `prove_cylindrical_rz_with_work` | Prove radial and axial structure and evaluate RZ limits. |
| `src/cylindrical_channel_proof.hpp` | `CylindricalRZProgram` | RZ programs, evaluation points and proof interfaces. |
| `src/cylindrical_channel_topology.cpp` | `build_cylindrical_channel_with_work` | Build orthogonal RZ partitions on full or active cell sets. |
| `src/cylindrical_cut_atlas.cpp` | `cylindrical_footprints` | Construct sector footprints for cut cells. |
| `src/cylindrical_cut_detail.hpp` | `CylindricalSectionFootprint` | Bind finite sector footprints to cut topology. |
| `src/cylindrical_cut_queries.cpp` | `cylindrical_cut_source_with_work` | Query cut sources, bounded faces and their directions. |
| `src/cylindrical_cut_topology.cpp` | `build_cylindrical_cut_with_work` | Resolve supported section cuts on cylindrical cells. |
| `src/cylindrical_grid.cpp` | `build_cylindrical_grid_with_work` | Normalize turns and grid edges and compute physical frame bounds. |
| `src/cylindrical_grid_detail.hpp` | `CylindricalTurn` | Exact turn representation and grid-internal coordinate state. |
| `src/cylindrical_height_arithmetic.hpp` | `quadratic_sign` | Perform bounded arithmetic and sign checks for height cuts. |
| `src/cylindrical_height_detail.hpp` | `CylindricalHeightTrim` | Store trimmed heights and spans for the retained graph. |
| `src/cylindrical_height_meridian.cpp` | `build_meridian` | Clip oriented circular meridians, bind open sectors and locate real arc occurrences. |
| `src/cylindrical_height_meridian.hpp` | `CylindricalMeridian` | Own the finite meridian loops, source orientation and interval endpoints. |
| `src/cylindrical_nodal.hpp` | `NodalMeridian` | Retain physical affine traces and cut witnesses in the meridian. |
| `src/cylindrical_nodal.cpp` | `nodal_meridian` | Own sampled provenance and resolve the RZ source on incident simplices. |
| `src/cylindrical_height_diagonal.hpp` | `Atlas` | Clip centred diagonal quadratic heights in squared Cartesian coordinates. |
| `src/cylindrical_height_profile_detail.hpp` | `CylindricalSectionContact` | Retain active coordinates, monotone branches and finite trim enclosures. |
| `src/cylindrical_profile_section.cpp` | `Sweep` | Construct and locate cubic and harmonic profiles in annular sectors. |
| `src/cylindrical_height_wave.hpp` | `WaveRange` | Enclose radial phase events, allocate monotonic arcs and bind revolved openings. |
| `src/cylindrical_quadric.hpp` | `Panel` | Store signed subdomains and edge events of a shifted polar quadric. |
| `src/cylindrical_quadric.cpp` | `Builder` | Certify polar sections, join components and remove internal construction edges. |
| `src/cylindrical_quadric_queries.cpp` | `at_vertex` | Locate finite polar supports and enclose physical coordinates of their vertices. |
| `src/cylindrical_height_proof.cpp` | `prove_cylindrical_height_with_work` | Certify height laws, roots and cap chord partitions. |
| `src/cylindrical_height_proof.hpp` | `CylindricalHeightLaw` | Height intervals, law and chord proof data. |
| `src/cylindrical_height_sector.cpp` | `cylindrical_ray_affine_sign` | Evaluate affine signs and ray geometry within a sector. |
| `src/cylindrical_height_sector_detail.hpp` | `cylindrical_ray_affine_sign` | Internal sector arithmetic and ray contracts. |
| `src/cylindrical_height_sector_order.cpp` | `cylindrical_native_chord_order` | Order chords in the native sector representation. |
| `src/cylindrical_height_sector_order.hpp` | `cylindrical_native_chord_order` | Chord order interface shared by height routines. |
| `src/cylindrical_height_topology.cpp` | `build_cylindrical_height_with_work` | Construct height regions, lateral edges and finite faces. |
| `src/cylindrical_material.cpp` | `connect_cylindrical_cells` | Connect proved whole cells and create pure cylindrical graphs. |
| `src/cylindrical_material_detail.hpp` | `CylindricalPureFragment` | Full-cell fragments, faces and material assembly records. |
| `src/cylindrical_numeric_detail.hpp` | `cylindrical_rational_value` | Convert rational cylindrical values for numerical operations. |
| `src/cylindrical_point.cpp` | `cylindrical_locate_point_with_work` | Locate a point using exact angular and cylindrical addresses. |
| `src/cylindrical_point_detail.hpp` | `CylindricalPointAddress` | Represent physical points and cell-local cylindrical addresses. |
| `src/cylindrical_public_detail.hpp` | `read_cylindrical_grid` | Internal host adapters and window publication contracts. |
| `src/cylindrical_public_queries.cpp` | `cylindrical_face_query` | Dispatch cylindrical volume, face, source and feature lookups. |
| `src/cylindrical_public_topology.cpp` | `build_material_topology` | Route cylindrical builds, size the public tables and transfer native endpoint walks. |
| `src/cylindrical_section_proof.cpp` | `cylindrical_section_plane_with_work` | Recognize cuts, aligned laws and admissible height functions. |
| `src/cylindrical_section_proof.hpp` | `CylindricalSectionPlane` | Represent plane evidence and section law checks. |
| `src/cylindrical_skeleton.cpp` | `assemble_cylindrical_skeleton_with_work` | Construct the incidence draft for snapshot publication or an immutable native graph. |
| `src/cylindrical_skeleton_detail.hpp` | `CylindricalNativeVertex` | Native vertices, projections and draft ownership for the cylindrical skeleton. |
| `src/cylindrical_support_refs.hpp` | `CylindricalFaceRef` | Retain typed references to cylindrical support and features. |

## ml

Mesh levels and active interfaces.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/active_material_interface_index.hpp` | `CylindricalActiveMaterialInterfaceIndex` | Public index of material interfaces on active cylindrical cells. |
| `include/algoplasma/geometry/cylindrical_ml.hpp` | `CylindricalMLCoverageView` | Public coverage, paired layouts and full cylindrical stacks. |
| `include/algoplasma/geometry/hierarchy_topology.hpp` | `HierarchyLevel` | Public grids, hierarchy levels, face ancestry and coarsening contracts. |
| `src/cylindrical_active_material_faces.cpp` | `index_cylindrical_active_material_faces` | Index actual active faces by the identities on the two sides. |
| `src/cylindrical_active_material_faces.hpp` | `CylindricalActiveMaterialFaces` | Internal index builder for active cylindrical material pairs. |
| `src/cylindrical_ml.cpp` | `connect_cylindrical_ml_faces` | Pair cylindrical ML faces and check coverage. |
| `src/cylindrical_ml_detail.hpp` | `CylindricalMLBandWindow` | Band windows, offsets and cylindrical interlevel data. |
| `src/cylindrical_ml_hierarchy.cpp` | `build_cylindrical_ml_band_hierarchy_with_work` | Resolve active neighbors across levels and expose intermediate sources. |
| `src/cylindrical_ml_layout.cpp` | `build_cylindrical_ml_stack_with_work` | Assemble supported cylindrical coverage bands, end joins and pairs. |
| `src/cylindrical_ml_refinement_detail.hpp` | `append_cylindrical_ml_end_splits` | Split ends of a window along boundaries of the finer coverage. |
| `src/hierarchy_cartesian_nested_blocks.cpp` | `publish_cartesian_ml_nested_blocks` | Publish supported nested Cartesian coverage blocks. |
| `src/hierarchy_cartesian_stack.cpp` | `build_ml_material_topology` | Dispatch Cartesian stacks and assemble effective levels and sources. |
| `src/hierarchy_cartesian_stack_detail.hpp` | `CartesianMLHierarchyData` | Retain native windows, active incidences and stack provenance. |
| `src/hierarchy_ml_detail.hpp` | `MLGrid` | Internal layout, grid and donor contracts for two-host joins. |
| `src/hierarchy_ml_interface.cpp` | `prove_ml_tile` | Establish finite interface tiles and matching side evidence. |
| `src/hierarchy_ml_layout.cpp` | `validate_ml_layout` | Check Cartesian layouts, nesting, integer ratios and crop addresses. |
| `src/hierarchy_ml_ordered.cpp` | `join_ordered_ml_interface` | Match ordered profiles across a Cartesian level boundary. |
| `src/hierarchy_ml_regular.cpp` | `ml_fine_tiling` | Recover fine tilings and rectangles on regular level transitions. |
| `src/hierarchy_ml_envelope.cpp` | `join_envelope_ml_interface` | Check child covers and match connected openings on certified envelope walls. |
| `src/hierarchy_ml_regular_detail.hpp` | `MLFineTiling` | Fine tiling descriptors and regular interface locations. |
| `src/hierarchy_ml_topology.cpp` | `publish_cartesian_ml_pair` | Construct the two-host Cartesian block and publish joined levels. |

## mg

Parent aggregation and multigrid.

| File | Search key | Responsibility |
| --- | --- | --- |
| `src/hierarchy_aggregation.cpp` | `aggregate_hierarchy_parent_with_work` | Combine fine fragments and patches inside a target parent. |
| `src/hierarchy_aggregation_detail.hpp` | `HierarchyPurpose` | Aggregation context, side kinds and fine-to-parent mappings. |
| `src/hierarchy_aggregation_query.cpp` | `hierarchy_volume_query_with_work` | Resolve membership of a parent volume using its fine sources. |
| `src/hierarchy_components.hpp` | `HierarchyComponents` | Track connected groups during parent construction. |
| `src/hierarchy_level_queries.cpp` | `immediate_face_sources` | Read levels, fragment mappings, face ancestry and internalized faces. |
| `src/hierarchy_mg_topology.cpp` | `coarsen_material_topology` | Check target and ratios and derive an MG graph from a level. |

## moments

Read-only integration of finite G.T supports, followed by material and hierarchy lookups.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/moments.hpp` | `prepare_moments` | Owning results, requested families, budgets and public overloads. |
| `src/integration_support.hpp` | `Surface` | Bounded maps, area densities, rotations and local coordinates. |
| `src/integration_planar.hpp` | `recorded_polygon` | Planar support interface for exact vertex strings in snapshots and ML tiles. |
| `src/integration_support.cpp` | `recorded_polygon` | Exact differences, area vectors, bounded algebraic addresses, rectangles and signed planar fans. |
| `src/integration_compact.cpp` | `compact_surface` | Sparse exceptions, monotone quadratic atoms and bounded section arcs. |
| `src/integration_nodal_cartesian.cpp` | `nodal_surface` | Create translated polynomial charts on the stored triangles. |
| `src/section_harmonic_metric.hpp` | `Wave` | Reduce harmonic phase exactly and enclose translated chart metrics. |
| `src/integration_section_fiber.hpp` | `Fiber` | Translate certified trims and decode ordered conic roots and pairs of levels. |
| `src/integration_section_height.hpp` | `height_surface` | Map certified mixed and periodic height intervals into oriented strips. |
| `src/quadratic_envelope_support.hpp` | `EnvelopeSupport` | Restrict G.T corner masks, branch coefficients and the proved simplex diagonal. |
| `src/integration_envelope.hpp` | `envelope_surface` | Finite simplex chart adapter boundary. |
| `src/integration_envelope.cpp` | `crossing` | Use the envelope diagonal or retained convex flags for curved surfaces and split openings. |
| `src/moment_cartesian.cpp` | `prepare_regular` | Precomputed component tables, sparse cut shells, preflight and local retries. |
| `src/integration_snapshot.cpp` | `cartesian_surface` | Finite snapshot faces, planar rings and selected grid strata. |
| `src/mother_height_profile.hpp` | `graph_proof` | Optional exact height coefficients retained during G.T construction. |
| `src/integration_snapshot_caps.hpp` | `mother_surface` | Private physical mother export boundary. |
| `src/integration_snapshot_caps.cpp` | `export_map` | Bounded elliptic height charts, caps and corresponding side patches. |
| `src/integration_chord.hpp` | `lateral` | Use stored rays and higher precision to map nearly tangent chord caps and side strips. |
| `src/integration_cylinder.cpp` | `cylindrical_surface` | Cylindrical angular limits, meridians, height, chord and vertical section patches. |
| `src/integration_polar.cpp` | `polar_surface` | Parametrize off-axis polar quadric panels, including equators crossing the axis. |
| `src/moments_detail.hpp` | `MomentWork` | Internal rows, assembly scope, failures and work accounting. |
| `src/moment_preparation.cpp` | `prepare_moments` | Single-graph row preparation and complete shells. |
| `src/moment_queries.cpp` | `MomentAccess` | Guarded lookup, total degree and identity checks. |
| `src/moment_integrals.cpp` | `ChartIntegral` | Adaptive quadrature, graph recurrence, translation, divergence and closure. |
| `src/moment_revolution.cpp` | `meridian` | Descending scalar moments, independent length checks and angular factors. |
| `src/moment_hierarchy.cpp` | `formal_face` | Shared ranges, fine-first construction and reuse on MG levels. |

## legacy

Schema v1 geometry and planar topology.

| File | Search key | Responsibility |
| --- | --- | --- |
| `include/algoplasma/geometry/definition.hpp` | `DefinitionInput` | Public v1 geometry declarations, tags, diagnostics and input units. |
| `include/algoplasma/geometry/exact_adapter.hpp` | `ExactKernel` | Public exact primitives, affine ranges and interface resolution. |
| `include/algoplasma/geometry/geometry.hpp` | `PreparedGeometry` | Public prepared geometry, evaluation, classification and capabilities. |
| `include/algoplasma/geometry/topology.hpp` | `Grid2` | Public planar grid, topology identities, requests and subdivision. |
| `include/algoplasma/geometry/topology_support.hpp` | `TopologyAccess` | Internal-facing public support access for planar geometry. |
| `src/detail.hpp` | `EvalExact` | Private prepared geometry state and evaluation results. |
| `src/exact.cpp` | `affine_supports` | Evaluate affine ranges, line intersections and interface choices exactly. |
| `src/geometry.cpp` | `prepare_geometry` | Validate and prepare the scoped v1 geometry and file path. |
| `src/input.cpp` | `read_json_file` | Read and decode the v1 JSON input. |
| `src/topology.cpp` | `build_topology` | Construct, validate and query planar topology and subdivisions. |
| `src/topology_assemble.cpp` | `assemble` | Assemble the planar topology graph from cell pieces. |
| `src/topology_detail.hpp` | `TopologyStorage` | Planar graph storage, intermediate pieces and cell edges. |
| `src/topology_local.cpp` | `subdivide_storage` | Derive local subgeometry for an existing planar topology. |
| `src/topology_partition.cpp` | `partition_cell` | Partition a planar cell and connect compatible fragments. |
| `src/topology_validate.cpp` | `validate_storage` | Validate the stored planar geometry and its associations. |

<!-- 2026-12-27 14:11 +0800 | Kunpeng Zhong | create (Codex-assisted) -->
