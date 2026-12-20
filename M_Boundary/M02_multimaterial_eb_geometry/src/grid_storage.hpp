// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_detail.hpp"
#include <vector>

namespace algoplasma::geometry::implicit::detail {
// Grid products may fit size_t while a dense table cannot be addressed.
// Check the actual representation (including active subsets) before its
// first allocation. Execution budgets and allocation failures stay separate.
template<class T> void require_grid_storage(std::size_t count,const char* table){
    if(count>std::vector<T>{}.max_size())
        fail("TOPOLOGY_STORAGE_BUDGET","grid table exceeds the addressable element count",table);
}
}

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | create (Codex-assisted)
