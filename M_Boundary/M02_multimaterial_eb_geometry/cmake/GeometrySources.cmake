# SPDX-License-Identifier: GPL-3.0-only
# Explicit lists keep local probes out of the library. Preserve the per-file
# floating-point settings used by the exact and interval kernels.
set(_geometry_numeric_sources
  # Read-only integration support, physical moments and lookups
  src/integration_support.cpp
  src/integration_compact.cpp
  src/integration_nodal_cartesian.cpp
  src/nodal_cartesian.cpp
  src/nodal_location.cpp
  src/topology_resources.cpp
  src/level_set_projection.cpp
  src/level_set_change.cpp
  src/cylindrical_nodal.cpp
  src/integration_envelope.cpp
  src/integration_profile.cpp
  src/convex_profile.cpp
  src/convex_skeleton.cpp
  src/convex_shell.cpp
  src/convex_charts.cpp
  src/convex_queries.cpp
  src/convex_publish.cpp
  src/cylindrical_quadric.cpp
  src/cylindrical_quadric_queries.cpp
  src/cylindrical_profile_section.cpp
  src/integration_snapshot.cpp
  src/integration_snapshot_caps.cpp
  src/integration_cylinder.cpp
  src/integration_polar.cpp
  src/moment_integrals.cpp
  src/moment_revolution.cpp
  src/moment_preparation.cpp
  src/moment_cartesian.cpp
  src/moment_hierarchy.cpp
  src/moment_queries.cpp

  # Adaptive covers and reassembly
  src/adaptive_curve_restrictions.cpp
  src/adaptive_curve_restrictions_geometry.cpp
  src/adaptive_leaf_cover.cpp
  src/adaptive_leaf_faces.cpp
  src/adaptive_mother_curve_inventory.cpp
  src/adaptive_mother_edge_star.cpp
  src/adaptive_mother_faces.cpp
  src/adaptive_mother_queries.cpp
  src/adaptive_mother_skeleton.cpp
  src/adaptive_mother_topology.cpp
  src/adaptive_region_components.cpp
  src/adaptive_shared_face.cpp
  src/adaptive_shared_features.cpp
  src/adaptive_shared_topology.cpp
  src/mother_certificates.cpp
  src/mother_curve_queries.cpp
  src/mother_face_queries.cpp
  src/mother_faces.cpp
  src/mother_publish.cpp
  src/mother_skeleton.cpp
  src/mother_sources.cpp
  src/mother_support.cpp

  # Execution, numerical environments and shared budgets
  src/algebraic_context.cpp
  src/analysis_budget.cpp
  src/core_execution.cpp
  src/native_analysis_lifetime.cpp
  src/numeric_execution.cpp
  src/gaol_lifetime.cpp
  src/parallel_tasks.cpp
  src/shared_analysis_budget.cpp

  # Planar partitions and algebraic intersections
  src/algebraic_joint.cpp
  src/algebraic_joint_native.cpp
  src/bounded_nef.cpp
  src/physical_joint.cpp
  src/planar_affine.cpp
  src/planar_algebraic.cpp
  src/planar_algebraic_box.cpp
  src/planar_algebraic_native.cpp
  src/planar_algebraic_source.cpp
  src/planar_area.cpp
  src/planar_partition.cpp
  src/planar_product.cpp
  src/planar_support.cpp
  src/root_budget.cpp
  src/root_equivalence.cpp
  src/scalar_event_registry.cpp
  src/source_identity.cpp
  src/stratified_selection.cpp
  src/trace_overlay.cpp

  # Finite support, subblocks and curve views
  src/assembled_geometry.cpp
  src/curve_view.cpp
  src/curve_view_clipped.cpp
  src/curve_view_legacy.cpp
  src/curve_view_mother.cpp
  src/curve_view_ordered.cpp
  src/curve_view_segments.cpp
  src/curve_view_transverse.cpp
  src/finite_geometry.cpp
  src/finite_geometry_boundary.cpp
  src/finite_geometry_normals.cpp
  src/finite_geometry_queries.cpp
  src/finite_geometry_sources.cpp
  src/finite_topology_directions.cpp
  src/shared_geometry.cpp
  src/shared_geometry_query.cpp
  src/subblock_aggregation.cpp
  src/subblock_query.cpp

  # Boundary complexes, local connections and shared features
  src/boundary_algebraic.cpp
  src/boundary_atlas.cpp
  src/boundary_auxiliary_cuts.cpp
  src/boundary_chart_support.cpp
  src/boundary_common.cpp
  src/boundary_complex.cpp
  src/boundary_complex_support.cpp
  src/boundary_continuation.cpp
  src/boundary_coverage.cpp
  src/boundary_fragment_query.cpp
  src/boundary_fragments.cpp
  src/boundary_handoff.cpp
  src/boundary_handoff_coverage.cpp
  src/boundary_handoff_product.cpp
  src/boundary_import.cpp
  src/boundary_lift.cpp
  src/boundary_match.cpp
  src/boundary_maximal_graph.cpp
  src/boundary_maximal_scope.cpp
  src/boundary_maximal_uses.cpp
  src/boundary_neighbor_handoff.cpp
  src/boundary_planned_coverage.cpp
  src/boundary_planned_publication.cpp
  src/boundary_preparation.cpp
  src/boundary_refine.cpp
  src/boundary_selected_fans.cpp
  src/boundary_side_binding.cpp
  src/boundary_stars.cpp
  src/boundary_walks.cpp

  # Expressions, predicates and local material rules
  src/bounded_witness.cpp
  src/implicit_affine.cpp
  src/implicit_cell.cpp
  src/implicit_expression.cpp
  src/implicit_input.cpp
  src/implicit_equivalence.cpp
  src/quadratic_domain.cpp
  src/rectilinear_partition.cpp
  src/rectilinear_connectivity.cpp
  src/rectilinear_location.cpp
  src/section_height.cpp
  src/implicit_logic.cpp
  src/implicit_numeric.cpp
  src/implicit_product.cpp
  src/implicit_query.cpp
  src/implicit_roots.cpp
  src/implicit_support.cpp
  src/line_partition.cpp
  src/local_rule_support.cpp

  # Cartesian cells, grids and implicit sections
  src/cartesian_cell.cpp
  src/cartesian_cell_support.cpp
  src/cartesian_face_analysis.cpp
  src/cartesian_face_association.cpp
  src/cartesian_faces.cpp
  src/cartesian_grid.cpp
  src/cartesian_leaf_source.cpp
  src/cartesian_parallel.cpp
  src/curved_rim_queries.cpp
  src/curved_rim_signs.cpp
  src/local_cell_analysis.cpp
  src/regular_cell_section.cpp
  src/regular_double_cap_mother.cpp
  src/signed_factor_plane.cpp
  src/signed_factor_topology.cpp

  # Cylindrical grids and full-turn geometry
  src/cylindrical_active_material_faces.cpp
  src/cylindrical_channel_proof.cpp
  src/cylindrical_channel_topology.cpp
  src/cylindrical_cut_atlas.cpp
  src/cylindrical_cut_queries.cpp
  src/cylindrical_cut_topology.cpp
  src/cylindrical_grid.cpp
  src/cylindrical_height_proof.cpp
  src/cylindrical_height_meridian.cpp
  src/cylindrical_height_sector.cpp
  src/cylindrical_height_sector_order.cpp
  src/cylindrical_height_topology.cpp
  src/cylindrical_material.cpp
  src/cylindrical_angular.cpp
  src/cylindrical_ml.cpp
  src/cylindrical_ml_hierarchy.cpp
  src/cylindrical_ml_layout.cpp
  src/cylindrical_point.cpp
  src/cylindrical_public_queries.cpp
  src/cylindrical_public_topology.cpp
  src/cylindrical_section_proof.cpp
  src/cylindrical_skeleton.cpp

  # Transverse intersections
  src/fiber_root_proof.cpp
  src/transverse_admission.cpp
  src/transverse_atlas.cpp
  src/transverse_builder.cpp
  src/transverse_faces.cpp
  src/transverse_geometry.cpp
  src/transverse_location.cpp
  src/transverse_publish.cpp
  src/transverse_shared.cpp
  src/transverse_skeleton.cpp
  src/transverse_sources.cpp
  src/transverse_support.cpp
  src/transverse_union_aliases.cpp
  src/transverse_union_builder.cpp
  src/transverse_union_components.cpp
  src/transverse_union_faces.cpp
  src/transverse_union_publish.cpp
  src/transverse_union_queries.cpp
  src/transverse_union_skeleton.cpp

  # ML, MG and interlevel provenance
  src/hierarchy_aggregation.cpp
  src/hierarchy_aggregation_query.cpp
  src/hierarchy_cartesian_nested_blocks.cpp
  src/hierarchy_cartesian_stack.cpp
  src/hierarchy_level_queries.cpp
  src/hierarchy_mg_topology.cpp
  src/hierarchy_ml_interface.cpp
  src/hierarchy_ml_layout.cpp
  src/hierarchy_ml_regular.cpp
  src/hierarchy_ml_envelope.cpp
  src/hierarchy_ml_ordered.cpp
  src/hierarchy_ml_topology.cpp

  # Implicit graphs, material topology and shared faces
  src/implicit_topology.cpp
  src/material_shared_face.cpp
  src/material_shared_face_groups.cpp
  src/material_shared_face_query.cpp
  src/material_shared_face_sources.cpp
  src/material_topology.cpp
  src/material_topology_directions.cpp
  src/material_topology_groups.cpp
  src/material_topology_multicell.cpp
  src/material_topology_multicell_publish.cpp
  src/material_topology_publish.cpp
  src/material_topology_skeleton.cpp
  src/material_topology_star.cpp
  src/single_source_material_bridge.cpp
  src/single_source_material_quota.cpp
  src/topology_identity.cpp
  src/topology_material.cpp
  src/topology_publish.cpp
  src/topology_queries.cpp
  src/topology_support_refs.cpp

  # Ordered nonlinear roots
  src/ordered_clip_atlas.cpp
  src/ordered_clip_components.cpp
  src/ordered_clip_faces.cpp
  src/ordered_clip_publish.cpp
  src/ordered_clip_shared.cpp
  src/ordered_clip_skeleton.cpp
  src/ordered_clip_sources.cpp
  src/ordered_clip_support.cpp
  src/ordered_grid_features.cpp
  src/ordered_grid_prepare.cpp
  src/ordered_grid_publish.cpp
  src/ordered_grid_shared.cpp
  src/ordered_grid_stars.cpp
  src/ordered_root_boundary.cpp
  src/ordered_root_faces.cpp
  src/ordered_root_proof.cpp
  src/ordered_root_publish.cpp
  src/ordered_root_relation.cpp
  src/ordered_root_relation_algebra.cpp
  src/ordered_root_relation_interval.cpp
  src/ordered_root_sources.cpp
  src/ordered_root_support.cpp

  # Piecewise and multi-source geometries
  src/piecewise_affine.cpp
  src/piecewise_components.cpp
  src/piecewise_finite_chart.cpp
  src/piecewise_geometry.cpp
  src/piecewise_geometry_query.cpp
  src/piecewise_material.cpp
  src/piecewise_normals.cpp
  src/piecewise_support.cpp
  src/piecewise_support_geometry.cpp
  src/piecewise_support_labels.cpp
  src/piecewise_support_query.cpp
  src/piecewise_support_sources.cpp
)
set_source_files_properties(${_geometry_numeric_sources} PROPERTIES
  COMPILE_OPTIONS "-fno-fast-math;-frounding-math")

target_sources(algoplasma_geometry PRIVATE
  ${_geometry_numeric_sources}

  # Section sweeps and coupled fibers
  src/coupled_fiber_geometry.cpp
  src/coupled_fiber_mosaic.cpp
  src/coupled_fiber_publish.cpp
  src/coupled_fiber_queries.cpp
  src/coupled_fiber_topology.cpp
  src/section_sweep_atlas.cpp
  src/section_sweep_queries.cpp
  src/section_sweep_topology.cpp
  src/material_connectivity_build.cpp
  src/convex_expression.cpp
  src/separable_expression.cpp
  src/separable_partition.cpp
  src/convex_partition.cpp
  src/convex_components.cpp
  src/convex_traces.cpp
  src/convex_location.cpp
  src/convex_connectivity.cpp
  src/quadratic_connectivity.cpp
  src/quadratic_envelope.cpp
  src/material_connectivity.cpp
  src/connectivity_location.cpp
  src/convex_support.cpp
  src/quadratic_support.cpp

  # Cartesian cells, grids and implicit sections
  src/curved_rim_topology.cpp

  # Affine input, exact coordinates and legacy topology
  src/exact.cpp
  src/geometry.cpp
  src/input.cpp
  src/topology.cpp
  src/topology_assemble.cpp
  src/topology_local.cpp
  src/topology_partition.cpp
  src/topology_validate.cpp
)
unset(_geometry_numeric_sources)

# 2026-12-27 13:51 +0800 | Kunpeng Zhong | edit (Codex-assisted)
