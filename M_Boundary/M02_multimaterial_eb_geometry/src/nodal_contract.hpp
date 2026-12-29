// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/level_set.hpp>
#include "analysis_budget_detail.hpp"
#include "implicit_detail.hpp"
#include "implicit_support_detail.hpp"
#include <cmath>
#include <set>
#include <string_view>

namespace algoplasma::geometry::implicit::detail {
struct LevelSetLattice {
    std::array<std::vector<Rational>,3> coordinates;
    std::array<std::int64_t,3> first;
    std::size_t sectors;
};

inline void check_lattice(const NodalLevelSet& f,const std::array<std::int64_t,3>& first,
                         std::size_t sectors,const std::array<const std::vector<std::string>*,3>& axes){
    if(!f.lattice)return;
    const auto& binding=*f.lattice;
    const auto reject=[](){fail("LEVEL_SET_GRID","the projected field requires its original lattice","level_set");};
    if(binding.first!=first||binding.sectors!=sectors)reject();
    for(unsigned i=0;i<3;++i){
        const auto& x=binding.coordinates[i];
        if(!axes[i]){if(!x.empty())reject();continue;}
        if(x.size()!=axes[i]->size())reject();
        for(std::size_t n=0;n<x.size();++n){
            charge_comparison();
            if(x[n]!=original_rational(axes[i]->at(n),4096))reject();
        }
    }
}

inline void validate_nodal(const NodalLevelSet& f,const std::string& grid_id,
        const std::string& grid_version,LayerKey layer,const std::string& version,
        std::size_t count,AnalysisWork& work){
    AnalysisScope scope(work);
    if(f.grid_id!=grid_id||f.grid_version!=grid_version||version.empty()||f.geometry_version!=version||
       f.layer.ml!=layer.ml||f.layer.mg!=layer.mg||grid_id.empty()||grid_version.empty())
        fail("LEVEL_SET_VERSION","expected the same grid, layer and geometry version","level_set");
    if(f.values.size()!=count||!count)
        fail("LEVEL_SET_SHAPE","supply one sample per physical node","level_set");
    if(f.negative==f.positive||f.negative_region==f.positive_region)
        fail("LEVEL_SET_LABEL","the two open phases need distinct materials and regions","level_set");
    const auto label=[](const std::string& text){
        if(text.empty())fail("LEVEL_SET_LABEL","empty identifier","level_set");
        charge_record(text.size());
    };
    label(f.source.value);label(f.negative.value);label(f.positive.value);
    label(f.negative_region.value);label(f.positive_region.value);
    charge_record(f.tags.size());
    std::set<std::string_view> tags;
    for(const auto& tag:f.tags){
        label(tag.value);
        if(!tags.insert(tag.value).second)
            fail("LEVEL_SET_LABEL","duplicate surface tag","level_set");
    }
    charge_record(count);
    for(const auto v:f.values)if(!std::isfinite(v))
        fail("LEVEL_SET_SAMPLE","a node is not finite","level_set");
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
