// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/// Explicit exact-support adapter; ordinary graph consumers need only topology.hpp.
#include "topology.hpp"
#include "exact_adapter.hpp"
namespace algoplasma::geometry {
struct ConvexSupport2 {
    std::vector<Point2> vertices; ///< Canonical CCW convex closure, exact SI coordinates.
    Point2 interior; ///< Equal positive-weight vertex mean, proved strictly inside every edge.
    RegionSide region;
};
struct FaceSupport2 {
    Point2 first, second; ///< Lexicographically ordered, distinct exact endpoints.
    std::optional<FaceAxis> positive_grid_axis;
    std::vector<InterfaceUse> interface_uses; ///< Per-piece effective normals; never averaged.
    std::array<std::optional<std::size_t>,2> adjacent_volumes; ///< Local exact convex side witnesses.
};
struct FeatureSupport2 { std::vector<Point2> points; };
class TopologyAccess {
public:
    /// Borrowed supports survive with the view. Sequential exact queries only; graph IDs/indices
    /// may be shared, but concurrent exact consumers must create their own backend operands.
    static const std::vector<ConvexSupport2>& volumes(const TopologyView&);
    static const std::vector<FaceSupport2>& faces(const TopologyView&);
    static const std::vector<FeatureSupport2>& features(const TopologyView&);
    static const std::vector<Box2>& boxes(const TopologyView&);
    static const PreparedGeometry& geometry(const TopologyView&);
};
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
