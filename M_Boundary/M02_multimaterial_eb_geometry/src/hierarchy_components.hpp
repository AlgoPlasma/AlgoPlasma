// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "shared_analysis_budget.hpp"
#include <algorithm>
#include <numeric>

namespace algoplasma::geometry::implicit::detail {

class HierarchyComponents {
public:
    explicit HierarchyComponents(std::size_t count) {
        charge_record(count);
        roots_.resize(count);
        std::iota(roots_.begin(),roots_.end(),0);
    }
    std::size_t root(std::size_t i) {
        while(i!=roots_[i]){
            charge_node();
            roots_[i]=roots_[roots_[i]];
            i=roots_[i];
        }
        return i;
    }
    void join(std::size_t i,std::size_t j) {
        const auto a=root(i),b=root(j);
        if(a!=b)roots_[std::max(a,b)]=std::min(a,b);
    }
private:
    std::vector<std::size_t> roots_;
};

}

// 2026-12-02 21:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
