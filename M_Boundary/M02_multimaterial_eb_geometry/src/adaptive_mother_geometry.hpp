// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_mother_topology.hpp"
#include "mother_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveMotherGeometry {
    AdaptiveMotherFacesOutcome faces;
    AdaptiveCurveOutcome restrictions;
    AdaptiveMotherSkeleton skeleton;
    // The root box has a query tree over all its real dyadic nodes.
    struct Box {MotherP3 lower,upper;};
    std::vector<Box> boxes;
    std::optional<std::variant<ImplicitTopologyRequest,MaterialTopologyRequest>> public_request;
};

const AdaptiveMotherCurve& adaptive_mother_curve(const MotherFeatureAddress&);
std::vector<std::size_t> adaptive_incident_leaves(const AdaptiveMotherGeometry&,const MotherP3&,AnalysisWork&);
Result<CurveChartLocation> adaptive_mother_chart_location(const MotherFeatureAddress&,std::size_t,
    const std::string*,ChartEnd,const std::string&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
