// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algoplasma/geometry/cylindrical_ml.hpp>
#include <stdexcept>
#include <utility>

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

// Write native graph records and the display samples to standard output as JSON.
void write_hall(const eb::CylindricalMLHierarchy& hierarchy, const std::vector<eb::CylindricalGridView>& grids,
                const eb::HierarchyLevel& coarse);
void write_four(const eb::CheckedDefinition& definition, const eb::ImplicitTopologySnapshot& graph,
                const eb::AnalysisBudget& budget);
}

// 2026-12-07 12:20 +08:00 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-07 12:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
