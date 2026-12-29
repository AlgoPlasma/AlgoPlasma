// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "physical_joint_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveSharedArcChart {
    const JointArcSupport& arc;
    std::array<int,2> axes;
    std::array<AlgebraicPointSupport,2> ends; // Actual trim, ascending in the native parameter.
};

struct AdaptiveSharedArcOverlap {
    std::array<std::array<AlgebraicRootAddress,2>,2> ranges; // Ascending in each original chart.
    int parameter_direction; // Relation between increasing first and second parameters.
};

/// The two native charts must already be bound to the same physical plane.
std::vector<AdaptiveSharedArcOverlap> overlap_adaptive_shared_arcs(const AdaptiveSharedArcChart&,
    const AdaptiveSharedArcChart&,AlgebraicJointWorkspace&,JointMetrics&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
