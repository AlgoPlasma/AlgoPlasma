// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "transverse_union_detail.hpp"
#include <set>
namespace algoplasma::geometry::implicit::detail {
template<class Allocator=std::allocator<std::size_t>>
std::set<std::size_t,std::less<std::size_t>,Allocator> transverse_union_remaining(
    const std::vector<std::size_t>& members,AnalysisWork& work,geometry_internal::Work& w){
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    w.record(w.product(members.size(),3));
    return {members.begin(),members.end()};
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
