// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_mother_topology.hpp"
#include "mother_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct QuadraticDomain;
struct AdaptiveMotherGeometry {
    AdaptiveMotherFacesOutcome faces;
    AdaptiveCurveOutcome restrictions;
    AdaptiveMotherSkeleton skeleton;
    // The root box has a query tree over all its real dyadic nodes.
    struct Box {MotherP3 lower,upper;};
    std::vector<Box> boxes;
    std::optional<std::variant<ImplicitTopologyRequest,MaterialTopologyRequest>> public_request;
    std::shared_ptr<const QuadraticDomain> quadratic{};
};

const AdaptiveMotherCurve& adaptive_mother_curve(const MotherFeatureAddress&);
std::vector<std::size_t> adaptive_incident_leaves(const AdaptiveMotherGeometry&,const MotherP3&,AnalysisWork&);
Result<CurveChartLocation> adaptive_mother_chart_location(const MotherFeatureAddress&,std::size_t,
    const std::string*,ChartEnd,const std::string&,AnalysisWork&);
}

// 2026-12-26 18:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)
