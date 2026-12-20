// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_curve_restrictions.hpp"
#include "physical_joint_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveCurveInventoryAccess {
    static void seal(AdaptiveCurveOutcome&);
    static const AdaptiveCurveInventory* original(const AdaptiveCurveOutcome& out){return out.inventory_.get();}
};
}

namespace algoplasma::geometry::implicit::detail::adaptive_curve_internal {
void require(bool,const char*,const char*);

AlgebraicRootAddress rational_root(const std::string& exact);
ScalarAnalysisRef own_scalar_analysis(const LinePartition&);
AlgebraicRootAddress line_root(const LinePartition&,std::size_t,AnalysisWork&,JointMetrics&);
int order_roots(const AlgebraicRootAddress&,const AlgebraicRootAddress&,AlgebraicJointWorkspace&,JointMetrics&);
AlgebraicRootAddress overlay_coordinate(const ProductPartition&,int axis,EndpointRef,AnalysisWork&,JointMetrics&);
AlgebraicRootAddress ordinary_coordinate(const PlanarPartition&,std::size_t point,int axis,AnalysisWork&,JointMetrics&);
JointArcSupport original_arc(const AlgebraicPartition&,std::size_t);
/// Exact axis transports, in increasing native parameter order of the original finite arc.
std::vector<JointArcTransport> split_native_curve_projection(JointArcSupport,AlgebraicJointWorkspace&,JointMetrics&);
int compare_points(const AdaptiveCurvePoint&,const AdaptiveCurvePoint&,AlgebraicJointWorkspace&,JointMetrics&);
AlgebraicPointSupport encode_point(std::array<AlgebraicRootAddress,2>,AnalysisWork&);

struct OriginalDomain {
    int axis; // Physical increasing parameter.
    std::array<AlgebraicRootAddress,2> limits;
};

OriginalDomain projection_domain(const AreaBoundaryRef&,const std::array<int,2>& axes,
                                 AlgebraicJointWorkspace&,AnalysisWork&,JointMetrics&);
std::array<AlgebraicRootAddress,2> embedded_coordinates(
    const AreaBoundaryRef&,std::size_t,AlgebraicJointWorkspace&,AnalysisWork&,JointMetrics&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
