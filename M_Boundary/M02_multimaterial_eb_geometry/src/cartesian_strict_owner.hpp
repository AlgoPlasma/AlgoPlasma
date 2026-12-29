// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cartesian_cell_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
// The caller has certified the original sign at a point of this closed
// cell. By continuity a strict point has a same-sign neighbourhood in
// the cell interior. If that sign has exactly one component, it owns
// the point in its closure. A zero or multiple candidates always need
// the finite projection. Pure cells have a separate closed-box proof.
inline std::optional<std::size_t> unique_strict_region(const CellContext& c,Sign sign){
    if((sign!=Sign::Negative&&sign!=Sign::Positive)||c.completeness!=LineCompleteness::Complete||
       !c.range||c.range->domain!=Domain::Valid||c.range->smoothness!=Smoothness::Smooth)return {};
    std::optional<std::size_t> owner;
    for(std::size_t i=0;i<c.regions.size();++i){
        charge_node();
        const auto& region=c.regions[i];
        if(region.sign!=sign)continue;
        if(owner||!region.area)return {};
        owner=i;
    }
    return owner;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-14 15:59 +0800 | Kunpeng Zhong | create (Codex-assisted)
