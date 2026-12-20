// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_mother_faces.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveMotherLinePoint {LinePartition analysis;EndpointRef endpoint;};
using AdaptiveMotherPointOrigin=std::variant<AdaptiveCurvePoint,AdaptiveMotherLinePoint>;
// This is local evidence on one side of an interior grid face. Publication
// requires a bijective opposite point with the complementary role.
enum class AdaptivePointRole { Ordinary, WallOnly, WallAndSurface };
struct AdaptiveMotherPoint {
    std::array<AlgebraicRootAddress,3> coordinates;
    std::vector<AdaptiveMotherPointOrigin> origins;
    unsigned physical_planes=0;
    bool physical=false;
    AdaptivePointRole role=AdaptivePointRole::Ordinary;
};

struct AdaptiveMotherLineChart {
    LinePartition analysis;
    EndpointRef lower,upper;
};

struct AdaptiveMotherBoundaryUse {
    std::size_t face,patch,boundary;
    int original_direction;
    std::array<AlgebraicRootAddress,2> domain;
};

struct AdaptiveMotherChart {
    int axis;
    int direction=1;
    std::array<std::size_t,2> points; // Ascending chart parameter.
    std::variant<std::size_t,AdaptiveMotherLineChart> source; // Restriction ID or physical box edge.
    std::vector<AdaptiveMotherBoundaryUse> original;
};

struct AdaptiveMotherCurve {
    std::vector<AdaptiveMotherChart> charts; // Canonical traversal.
    std::vector<std::size_t> ends; // Two for Open, zero for Closed.
    std::vector<std::pair<std::size_t,int>> face_directions; // Face traversal relative to this curve.
};

struct AdaptiveMotherCycle {
    std::vector<std::pair<std::size_t,int>> edges;
    bool inner=false;
};

struct AdaptiveIsolatedUse {
    std::size_t point,patch,boundary;
};

// Sparse, cell-local evidence installed only by the shared publisher.
struct AdaptiveBankIndex {
    struct Entry {std::size_t feature;bool point;std::optional<std::size_t> other;};
    std::map<std::size_t,std::vector<Entry>> faces;
};

struct AdaptiveMotherSkeleton {
    std::vector<std::size_t> bank_points;
    std::vector<std::size_t> bank_curves;
    std::vector<AdaptiveIsolatedUse> isolated; // Exact source patch and 0D boundary index.
    std::vector<AdaptiveMotherPoint> points; // Includes actual suppressed chart/leaf subdivision ends.
    std::vector<AdaptiveMotherCurve> curves;
    std::vector<std::vector<AdaptiveMotherCycle>> cycles; // One complete finite cycle list per mother face.
};

struct AdaptiveMotherSkeletonOutcome {
    std::optional<AdaptiveMotherSkeleton> skeleton;
    std::optional<std::size_t> failed_face,failed_curve;
    std::optional<std::size_t> failed_finite_face;
    std::optional<LineBinding> failed_edge;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
};
/// A build-local inventory of the original physical-grid scalar analyses.
/// Exact bindings index the original Cartesian keys and their accepted lines.
struct AdaptiveMotherEdgeInventory {
    struct Edge {GridEdgeKey key;LinePartition line;};
    const BoundaryPreparationRequest& request;
    std::map<std::string,Edge> lines;
};
void register_shared_tensor_edges(const CheckedDefinition&,const FaceAssemblyCell&,AdaptiveMotherEdgeInventory&,AnalysisWork&);
Result<AdaptiveMotherSkeletonOutcome> build_adaptive_mother_skeleton_with_work(
    const AdaptiveMotherFacesOutcome&,const AdaptiveCurveOutcome&,const MotherTopologyRequest&,AnalysisWork&,
    const BoundaryPreparationRequest* =nullptr,AdaptiveMotherEdgeInventory* =nullptr);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
