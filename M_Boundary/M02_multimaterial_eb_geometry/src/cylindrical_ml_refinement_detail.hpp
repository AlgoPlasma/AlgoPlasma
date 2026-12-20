// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_grid_detail.hpp"
#include <algoplasma/geometry/cylindrical_ml.hpp>

namespace algoplasma::geometry::implicit::detail {
struct CylindricalMLWindowEnd;
/// Contribute exact non-host tangential boundaries at a real oriented window end.
void append_cylindrical_ml_end_splits(std::vector<Rational>&,const ImplicitTopologySnapshot&,
    unsigned normal_axis,std::size_t physical_side,const CylindricalMLWindowEnd* selection=nullptr);
void sort_cylindrical_ml_end_splits(std::vector<Rational>&);
std::vector<Rational> cylindrical_ml_ordinary_end_splits(const ImplicitTopologySnapshot&,const ImplicitTopologySnapshot&,
    bool fine_high,unsigned normal_axis=2);
ImplicitTopologySnapshot publish_cylindrical_ml_refined_window(const CheckedDefinition&,const CylindricalGridRequest&,
    const std::vector<Rational>&,const MaterialTopologyOptions&,AnalysisWork&,unsigned support_axis=0);
}

// 2026-12-03 14:57 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 22:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
