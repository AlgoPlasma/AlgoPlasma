// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_handoff_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
/// Handles own the accepted original proof, never a builder, ledger or Snapshot.
struct ProductRootRectangleProof {
    RootSurfaceSupport root;
    ProductPartition partition;
    ProductSelection selection;
    std::size_t component;
    std::array<std::size_t,2> endpoint_planes;
    std::array<int,2> axes;
    CellMonotonicity fiber;
    int orientation;
};
struct ProductRootFanEnd {
    FacePointBranch branch;
    BoundaryAtomRef atom;
    std::size_t atom_end,edge_stratum;
    SideArcBindingRef canonical_side;
    int boundary_direction; ///< Increasing native parameter relative to source-oriented boundary.
    int complete_curve_direction;
};
struct ProductRootFanData {
    ProductRootRectangleProof rectangle;
    std::size_t corner;
    std::vector<ProductRootFanEnd> ends;
};
/// Caller has installed the same AnalysisScope as execution.work().
ProductRootRectangleProof product_root_rectangle_with_work(
    const RootSurfaceSupport&,const CellPartition&,RefinementExecution&);
/// Optional addresses are a negative-control input, not an alternate inventory:
/// they must equal the complete real endpoint set before any proof is issued.
std::shared_ptr<const ProductRootFanData> product_root_fan_with_work(
    ComplexBuilder&,const GeometricFaceRef&,const BoundaryVertexRef&,
    const std::vector<FacePointBranch>&,
    const std::vector<HandoffAtomEnd>* checked_endpoint_addresses=nullptr);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
