// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_topology_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

// Call only after the real, unique face and volume closures of each
// feature have been assembled. A pair may occur on several features.
// No connectivity edge is added, even if the two materials coincide.
template<class Emit>
void for_each_feature_contact(const ImplicitTopologyData& graph,const ImplicitFeatureRecord& feature,Emit emit){
    const auto& bodies=feature.fragments;
    for(std::size_t i=0;i<bodies.size();++i){
        for(std::size_t j=i+1;j<bodies.size();++j){
            charge_node();
            bool adjacent=false;
            for(auto id:feature.faces){
                charge_node();
                const auto& side=graph.faces.at(id.ordinal()).sides;
                if((side[0].fragment==bodies[i]&&side[1].fragment==bodies[j])||
                   (side[0].fragment==bodies[j]&&side[1].fragment==bodies[i])){
                    adjacent=true;
                    break;
                }
            }
            if(!adjacent){
                const bool forward=bodies[i].ordinal()<bodies[j].ordinal();
                emit(forward?bodies[i]:bodies[j],forward?bodies[j]:bodies[i]);
            }
        }
    }
}

template<class Reserve>
void publish_feature_contacts(ImplicitTopologyData& graph,Reserve reserve){
    for(auto& feature:graph.features){
        for_each_feature_contact(graph,feature,[&](const auto& a,const auto& b){
            reserve();
            feature.contact_pairs.emplace_back(a,b);
        });
    }
}

inline void publish_formal_contacts(TopologyBuilder& builder){
    // An independent contact can span cells. Never report a stale face.
    builder.location.face.reset();
    builder.location.cell.reset();
    builder.location.region.reset();
    builder.location.stage="independent contacts";
    publish_feature_contacts(builder.out,[&]{builder.relation();});
}

// Isolated point occurrences are face-local, even if the opposing cell
// only sees the opening. They cannot be inferred from the curve cycles.
template<class Add>
void append_isolated_contacts(const ImplicitTopologyData& graph,const Add& add){
    bool tagged=false;
    for(const auto& use:graph.point_uses){
        charge_node();
        if(!use.isolated)continue;
        if(!tagged){add("isolated-face-points-v1");tagged=true;}
        add(std::to_string(use.face.ordinal()));add(std::to_string(use.feature.ordinal()));
    }
}

// The optional tail is unambiguous after the complete old field stream.
// Preserve the old bytes when this graph has no independent contacts.
template<class Add>
void append_feature_contacts(const ImplicitTopologyData& graph,const Add& add){
    bool tagged=false;
    for(const auto& feature:graph.features){
        if(feature.contact_pairs.empty())continue;
        if(!tagged){add("independent-contacts-v1");tagged=true;}
        add(std::to_string(feature.id.ordinal()));
        add(std::to_string(feature.contact_pairs.size()));
        for(const auto& pair:feature.contact_pairs){
            add(std::to_string(pair.first.ordinal()));
            add(std::to_string(pair.second.ordinal()));
        }
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-14 13:09 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-14 14:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 17:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)
