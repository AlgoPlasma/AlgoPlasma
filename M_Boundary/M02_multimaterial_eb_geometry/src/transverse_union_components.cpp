// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_union_detail.hpp"
#include <numeric>
namespace algoplasma::geometry::implicit::detail {
TransverseUnionBuilder::TransverseUnionBuilder(TransverseBuilder& b):parent(b),request(b.request){
    b.w().record(32);
    context=std::make_shared<TransverseUnionContext>();
    context->atomic=b.context;
    b.w().record(b.w().product(2,b.w().sum(b.context->identity->size(),128)));
    context->identity=std::make_shared<const std::string>(checked_key({*b.context->identity,"material-union-v1"},b.request.limits.maximum_identity_characters));
}
std::string TransverseUnionBuilder::key(const std::string& local){
    auto& work=w();auto size=work.sum(context->identity->size(),work.sum(local.size(),128));
    support_internal::require(size<=parent.request.limits.maximum_identity_characters,"TOPOLOGY_KEY_BUDGET","bounded complete union identity required");
    work.record(work.product(2,size));
    return checked_key({*context->identity,local},parent.request.limits.maximum_identity_characters);
}
void transverse_union_components(TransverseUnionBuilder& b){
    auto& c=*b.context;const auto& a=*c.atomic;auto& w=b.w();
    w.record(w.product(a.components.size(),4));
    std::vector<std::size_t> roots(a.components.size());std::iota(roots.begin(),roots.end(),0);
    auto root=[&](std::size_t i){while(roots[i]!=i){w.node();i=roots[i];}return i;};
    // Every atomic root sheet is a real positive-area interface between its
    // two open sign germs. No point/curve contact participates in this union.
    for(const auto& face:a.faces){
        if(face.role!=FaceRole::MaterialInterface||!face.cell||!face.components[0]||!face.components[1])continue;
        auto x=*face.components[0],y=*face.components[1];
        const auto& p=a.components[x];const auto& q=a.components[y];
        if(p.cell!=q.cell)continue;
        w.node();
        if(a.regions[p.region].interpretation.query.material!=a.regions[q.region].interpretation.query.material)continue;
        auto rx=root(x),ry=root(y);if(rx!=ry)roots[std::max(rx,ry)]=std::min(rx,ry);
    }
    c.component_map.resize(roots.size());std::map<std::size_t,std::size_t> groups;
    for(std::size_t i=0;i<roots.size();++i){
        auto r=root(i);auto found=groups.find(r);
        if(found==groups.end()){
            const auto& source=a.components[i];const auto& query=a.regions[source.region].interpretation.query;
            w.record(w.sum(16,query.material->value.size()));
            auto ordinal=c.components.size();groups.emplace(r,ordinal);
            c.components.push_back({source.cell,*query.material,{},{},{}});found=groups.find(r);
        }
        auto ordinal=found->second;c.component_map[i]=ordinal;auto& out=c.components[ordinal];w.record();out.atomic.push_back(i);
        for(const auto& tag:a.regions[a.components[i].region].interpretation.query.confirmed_regions){
            bool exists=false;for(const auto& old:out.confirmed){w.node();exists|=old==tag;}
            if(!exists){w.record(w.sum(1,tag.value.size()));out.confirmed.push_back(tag);}
        }
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
