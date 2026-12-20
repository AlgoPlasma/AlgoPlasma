// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/analysis_budget.hpp>
namespace algoplasma::geometry::implicit {
struct PhysicalPoint {
    Coordinates coordinates=Coordinates::XYZ;
    std::array<std::string,3> values; ///< Original finite SI decimals (m, rad).
};
struct ExactPhysicalPoint {
    Coordinates coordinates=Coordinates::XYZ;
    std::array<std::string,3> values; ///< Integer or numerator/positive-denominator; reduced coordinates bounded to 65536 bits.
};
struct RationalInterval {std::string lower,upper;};
struct GeometryPosition {
    std::optional<ExactPhysicalPoint> exact;
    std::optional<std::array<RationalInterval,3>> bounds;
    std::optional<Box> binary64_enclosure;
    bool target_reached=false;
};
enum class GeometryQueryState {Complete,Unresolved,Stopped};
enum class FacePointState {Interior,Boundary,Outside};
enum class SupportRelation {RelativeDomain,ClosureOnly};
struct NormalQueryRequest {
    std::string maximum_component_width="1e-12";
    std::size_t maximum_precision_bits=4096;
    AnalysisBudget budget;
};
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
