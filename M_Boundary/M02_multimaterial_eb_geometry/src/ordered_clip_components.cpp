// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_clip_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
    void clipped_components(ClipBuilder& b){
        auto& c=*b.context;
        for(std::size_t ci=0;ci<c.cells.size();++ci){
            auto& cell=c.cells[ci];
            for(unsigned layer=0;layer<3;++layer)for(auto& projection:cell.pending_components[layer]){
                b.limit(c.components.size(),b.request.limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
                b.w().record(32);
                cell.components[layer].push_back(c.components.size());
                c.components.push_back({
                    ci,layer,std::move(projection)
                });
            }
            for(auto& group:cell.pending_components)group.clear();
        }
    }
    std::optional<std::size_t> clip_projection_component(const OrderedClipContext& c,std::size_t cell,std::size_t layer,const std::array<std::string,2>& point,AnalysisWork& work,bool closure){
        std::optional<std::size_t> selected;
        for(auto id:c.cells.at(cell).components.at(layer)){
            const auto& area=c.components[id].projection.area;
            auto q=clip_accept(area_query_with_work(area,point,work));
            if(q.state==AreaPointState::Unresolved){
                if(!q.diagnostics.empty()){
                    const auto& d=q.diagnostics.front();
                    fail(d.code,d.message,d.location);
                }
                fail("ORDERED_CLIP_COMPONENT_QUERY","projection membership unresolved","ordered clip");
            }
            if(q.state==AreaPointState::Interior||(closure&&q.state==AreaPointState::Boundary)){
                support_internal::require(!selected,"ORDERED_CLIP_GERM_AMBIGUOUS","a single donor lookup requires a proved unique relative-open germ; closure stars use complete incident inventories");
                selected=id;
            }
        }
        return selected;
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
