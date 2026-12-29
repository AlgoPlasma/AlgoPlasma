// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_union_detail.hpp"
#include <numeric>
namespace algoplasma::geometry::implicit::detail {
namespace {
struct Candidate {std::size_t original=0;std::array<std::optional<std::size_t>,2> sides;int tau=1;FaceRole role=FaceRole::PhysicalExterior;};
bool compatible(const TransverseContext& a,const Candidate& x,const Candidate& y){
    const auto& f=a.faces[x.original];const auto& g=a.faces[y.original];
    if(x.role!=y.role||x.sides!=y.sides||f.finite.tags!=g.finite.tags||f.cell!=g.cell)return false;
    if(bool(f.finite.plane)!=bool(g.finite.plane))return false;
    if(f.finite.plane){
        const auto& p=std::get<TransversePhysicalEmbedding>(a.charts[*f.finite.plane].embedding);
        const auto& q=std::get<TransversePhysicalEmbedding>(a.charts[*g.finite.plane].embedding);
        return p.grid_face==q.grid_face;
    }
    return true;
}
}
void transverse_union_faces(TransverseUnionBuilder& b){
    auto& c=*b.context;const auto& a=*c.atomic;auto& w=b.w();
    w.record(w.product(a.faces.size(),12));std::vector<Candidate> candidates;std::vector<std::optional<std::size_t>> positions(a.faces.size());
    c.face_map.resize(a.faces.size());
    for(std::size_t i=0;i<a.faces.size();++i){
        Candidate item;item.original=i;item.role=a.faces[i].role;
        for(unsigned s=0;s<2;++s)if(a.faces[i].components[s])item.sides[s]=c.component_map[*a.faces[i].components[s]];
        if(item.sides[0]&&item.sides[0]==item.sides[1])continue;
        if(item.role==FaceRole::MaterialInterface&&a.faces[i].finite.plane&&item.sides[0]&&item.sides[1]&&c.components[*item.sides[0]].material==c.components[*item.sides[1]].material){
            item.role=FaceRole::OrdinaryChannel;
            if(a.proof->sources[*a.faces[i].finite.source].increasing<0){std::swap(item.sides[0],item.sides[1]);item.tau=-1;}
        }
        if(item.role==FaceRole::MaterialInterface&&item.sides[0]&&item.sides[1]&&*item.sides[0]>*item.sides[1]){std::swap(item.sides[0],item.sides[1]);item.tau=-1;}
        positions[i]=candidates.size();candidates.push_back(item);
    }
    w.record(candidates.size());std::vector<std::size_t> roots(candidates.size());std::iota(roots.begin(),roots.end(),0);
    auto root=[&](std::size_t i){while(roots[i]!=i){w.node();i=roots[i];}return i;};
    // Positive-length common atomic boundary, actual component pair, complete
    // tags and physical tile/cell all agree before two patches are glued.
    for(std::size_t representative=0;representative<a.features.size();++representative){
        if(c.curve_aliases[representative].empty())continue;
        std::vector<std::size_t> actual_faces;
        for(auto alias:c.curve_aliases[representative])for(auto face:a.features[alias].faces){w.node();if(std::find(actual_faces.begin(),actual_faces.end(),face)==actual_faces.end()){w.record();actual_faces.push_back(face);}}
        for(auto fi:actual_faces)if(positions[fi])for(auto fj:actual_faces)if(fi<fj&&positions[fj]){
            w.node();auto x=*positions[fi],y=*positions[fj];if(!compatible(a,candidates[x],candidates[y]))continue;
            auto rx=root(x),ry=root(y);if(rx!=ry)roots[std::max(rx,ry)]=std::min(rx,ry);
        }
    }
    std::map<std::size_t,std::size_t> groups;
    for(std::size_t i=0;i<candidates.size();++i){
        const auto& candidate=candidates[i];auto r=root(i);auto found=groups.find(r);
        if(found==groups.end()){
            b.parent.limit(c.faces.size(),b.parent.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
            const auto& original=a.faces[candidate.original];std::size_t payload=w.sum(32,original.finite.tags.size());for(const auto& tag:original.finite.tags)payload=w.sum(payload,tag.value.size());w.record(payload);
            TransverseUnionFace face;face.role=candidate.role;face.cell=original.cell;face.components=candidate.sides;face.finite.key=b.key("face/"+std::to_string(c.faces.size()));
            face.finite.tags=original.finite.tags;face.finite.plane=original.finite.plane;
            auto ordinal=c.faces.size();groups.emplace(r,ordinal);c.faces.push_back(std::move(face));found=groups.find(r);
        }
        auto face=found->second;c.face_map[candidate.original]=face;w.record();c.faces[face].pieces.push_back({candidate.original,candidate.tau});
    }
    for(std::size_t fi=0;fi<c.faces.size();++fi)for(auto component:c.faces[fi].components)if(component){w.record();c.components[*component].faces.push_back(fi);}
}
OrderedFaceRef transverse_union_piece(const TransverseUnionFaceAddress& ref,std::size_t piece){return OrderedFaceRef(TransverseFaceAddress{ref.owner->atomic,ref.owner->faces[ref.face].pieces[piece].atomic_face});}
int transverse_union_tau(const TransverseUnionFaceAddress& ref,std::size_t piece)noexcept{return ref.owner->faces[ref.face].pieces[piece].tau;}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
