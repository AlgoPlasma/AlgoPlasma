// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/level_set.hpp>

namespace algoplasma::geometry::implicit {

/// Compare two already constructed nodal geometries on the same lattice.
/// This consumes G.T witnesses only. Identifiers remain local to each graph.
struct LevelSetChange {
    std::string previous_geometry_version,geometry_version;
    std::size_t changed_node_signs=0; ///< Count changes among negative, zero and positive.
    /// Upper bound in metres between the two discrete material interfaces
    /// for matching simplex sign patterns, rounded outwards. A changed
    /// pattern leaves the bound empty, even during a legitimate translation.
    /// No estimate of the PDE or the original surface error is implied.
    std::optional<double> displacement_bound;
    AnalysisConsumption consumption;
};

/// Requires unchanged source, tags, phases, grid and layer, with a new
/// geometry version. Pass the candidate topology request's budget for
/// this separate comparison. Never reuse moments or physical state on
/// the basis of a matching sign pattern alone.
Result<LevelSetChange> compare_level_sets(const MaterialConnectivity& previous,
    const MaterialConnectivity& candidate,const AnalysisBudget&);
Result<LevelSetChange> compare_level_sets(const ImplicitTopologySnapshot& previous,
    const ImplicitTopologySnapshot& candidate,const AnalysisBudget&);
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
