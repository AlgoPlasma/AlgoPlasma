// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "convex_skeleton.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
struct ShellBody {std::size_t cell,local;unsigned phase;};
struct ShellFace {
    SectionFaceKey key;
    // The first faces are the actual smooth patches, in skeleton order.
    // Remaining faces use the opening index of a physical grid wall.
    std::size_t opening;
    std::array<std::optional<std::size_t>,2> bodies;
};
struct ShellArc {
    // A curved span references its actual supporting triangle. A straight
    // span lies on one physical grid edge, trimmed at every true crossing.
    std::optional<std::size_t> span;
    std::array<std::size_t,2> ends;
    int line_direction=1;
};
struct ShellCurve {
    std::vector<std::size_t> vertices; // Empty on a complete closed curve.
    std::vector<ShellArc> arcs;
};
struct ShellCycle {
    struct Use {std::size_t curve;int direction;};
    std::vector<Use> uses;
    bool inner=false;
};
struct Shell {
    std::shared_ptr<const ConnectivityData> data;
    EnvelopeSkeleton skeleton;
    // Root addresses precede corner addresses in analysis point space.
    // Only physical events survive in vertices. A change of chart, a
    // smooth flag joint or a hidden branch tie is not a vertex.
    std::vector<Point> corners;
    std::vector<ShellBody> bodies;
    std::vector<ShellFace> faces;
    std::vector<std::size_t> vertices;
    std::vector<ShellCurve> curves;
    std::vector<std::vector<ShellCycle>> cycles;
};
Shell build_shell(std::shared_ptr<const ConnectivityData>,const MaterialTopologyLimits&,Work&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 17:55 +0800 | Kunpeng Zhong | create (Codex-assisted)
