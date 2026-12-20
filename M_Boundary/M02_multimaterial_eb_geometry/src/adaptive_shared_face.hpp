// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit::detail {
struct AnalysisWork;

struct AdaptiveSharedOpeningSide {
    ImplicitFaceId face;
    ImplicitFragmentId fragment;
    std::vector<FacePatchSupport> pieces;
};

struct AdaptiveSharedOpening {
    Sign sign;
    std::array<AdaptiveSharedOpeningSide,2> sides; // Physical low and high cells.
    std::optional<PlanarAreaSupport> area_authority; // Present when one whole-face partition supplies the proof.
};

struct AdaptiveSharedFace {
    GridFaceKey key;
    FaceChart chart;
    std::size_t publication_side; // Original mother face and finite occurrences published by the join.
    std::optional<std::size_t> whole_area_side; // Present when a donor supplies the whole-face partition.
    std::vector<AdaptiveSharedOpening> openings;
    bool oriented_tangents=false; // The original closed face has weakly signed derivatives in both tangent axes.
};

struct AdaptiveSharedFaceOutcome {
    std::optional<AdaptiveSharedFace> face;
    std::optional<CellKey> failed_cell;
    std::optional<ImplicitFaceId> failed_opening;
    std::optional<FaceChart> failed_chart;
    std::optional<std::vector<std::size_t>> failed_path;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
};

/// Both snapshots are actual complete one-cell graphs from the same original request geometry.
Result<AdaptiveSharedFaceOutcome> match_adaptive_shared_face_with_work(
    const ImplicitTopologySnapshot& low,const ImplicitTopologySnapshot& high,const GridFaceKey&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
