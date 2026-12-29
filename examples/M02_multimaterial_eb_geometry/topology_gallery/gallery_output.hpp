// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algoplasma/geometry/cylindrical_ml.hpp>
#include <stdexcept>
#include <utility>
#include <vector>

namespace gallery {
namespace eb = algoplasma::geometry::implicit;

template<class T>
T checked(algoplasma::geometry::Result<T> result) {
    if (!result) {
        const auto& d = result.diagnostics.at(0);
        throw std::runtime_error(d.code + " at " + d.location + ": " + d.message);
    }
    return std::move(*result.value);
}

// Both Hall examples use the same grids, active interfaces and MG parent.
struct HallLevels {
    std::vector<eb::CylindricalGridView> grids;
    eb::CylindricalMLHierarchy hierarchy;
    eb::HierarchyLevel coarse;
};
HallLevels hall_levels();

void write_four(const eb::CheckedDefinition& definition, const eb::ImplicitTopologySnapshot& graph,
                const eb::AnalysisBudget& budget);
}

// 2026-12-27 14:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)
