// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "convex_connectivity.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
// These are addresses of actual carrier restrictions, not public feature
// IDs. Analysis cuts may subdivide a smooth curve into many internal spans.
struct EdgeCrossing {
    Point negative,positive;
    // q(negative+t*(positive-negative))=a*t^2+b*t+c. Strict endpoint
    // signs and positive curvature identify the unique root in (0,1).
    Q a,b,c;
};
struct BranchFace {
    std::size_t cell,surface,term;
    std::vector<std::size_t> flags;
};
struct GridTrace {
    SectionFaceKey key;
    std::array<std::size_t,2> openings;
    LoopInterior interior;
};
struct CarrierSpan {
    Triangle trim;
    std::array<std::size_t,2> ends;
    // Use directions follow the negative-to-positive EB normal. A wall
    // carries one EB on each incident cell. A crease has two on one cell.
    struct Use {std::size_t face;int direction;};
    std::vector<Use> uses;
    std::optional<GridTrace> grid;
};
struct EnvelopeSkeleton {
    std::vector<BranchFace> patches;
    std::vector<EdgeCrossing> roots;
    std::vector<CarrierSpan> spans;
};
EnvelopeSkeleton trace_envelope(const ConnectivityData&,Work&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 17:48 +0800 | Kunpeng Zhong | create (Codex-assisted)
