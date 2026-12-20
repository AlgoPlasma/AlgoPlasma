// SPDX-License-Identifier: GPL-3.0-only
#include "material_shared_face_internal.hpp"
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/connected_components.hpp>
namespace algoplasma::geometry::implicit::detail::shared_internal {
namespace {
template<class T>void append(std::vector<T>& out,const T& value,Work& w){for(const auto& x:out){w.comparison();if(x==value)return;}w.record();out.push_back(value);}
std::vector<std::size_t> incident(const SharedFaceData& d,const std::vector<std::size_t>& faces,Work& w){std::vector<std::size_t> atoms;for(auto f:faces){w.node();if(d.face_atoms[f])append(atoms,*d.face_atoms[f],w);}return atoms;}
SharedClosureFact closure(SharedFaceData& d,int dimension,std::size_t ordinal,const P3& p,std::vector<std::size_t> atoms,Work& w){
    SharedClosureFact out;out.dimension=dimension;out.overlay_ordinal=ordinal;out.incident_atoms=std::move(atoms);
    for(unsigned side=0;side<2;++side){
        const auto& owner=d.owners[side].support;
        auto components=closure_components(owner.component_owners(),p,w);w.record(components.size());for(auto a:components)out.components[side].push_back({side,a});
        auto q=piecewise_support_query_with_work(owner,p,w.work,&owner.material_owner());if(!q)dependency(q.diagnostics);if(!q.value->complete)dependency(q.value->diagnostics);
        for(auto c:q.value->box_cells)append(out.donor_incident_surface_cells[side],c,w);
        for(auto c:q.value->interface_cells)append(out.donor_incident_surface_cells[side],c,w);
    }
    for(const auto& a:out.components[0])for(const auto& b:out.components[1]){
        w.node();bool represented=false;for(auto i:out.incident_atoms){w.comparison();represented|=d.atoms[i].components[0]==a&&d.atoms[i].components[1]==b;}
        if(!represented){w.record();out.independent_contacts.push_back({a,b});}
    }return out;
}
bool regular_fan(const SharedClosureFact& edge,const SharedFaceAtom& atom,Work& w){
    for(unsigned side=0;side<2;++side){w.comparison();if(edge.components[side].size()!=1||!(edge.components[side][0]==atom.components[side]))return false;}return true;
}
bool compatible(const SharedFaceAtom& a,const SharedFaceAtom& b,Work& w){w.comparison();return a.role==b.role&&same_pair(a.components,b.components)&&a.tags==b.tags;}
}
void group_shared_face(SharedFaceData& d,Work& w){
    const auto& c=d.geometry.charts[0];std::map<std::size_t,std::size_t> edge_index;
    for(std::size_t h=0;h<c.halfedges.size();++h){
        const auto& e=c.halfedges[h];if(h>e.twin)continue;
        auto p=scale3(add3(c.vertices[e.source].point3,c.vertices[e.target].point3,w),Q(1,2),w);
        auto atoms=incident(d,{e.face,c.halfedges[e.twin].face},w);auto fact=closure(d,1,h,p,std::move(atoms),w);
        w.record(2);edge_index.emplace(h,d.edges.size());d.edges.push_back(std::move(fact));
    }
    w.record(c.vertices.size());d.vertices.reserve(c.vertices.size());
    for(std::size_t v=0;v<c.vertices.size();++v){
        const auto& point=c.vertices[v];std::vector<std::size_t> faces;w.record(point.outgoing_halfedges.size()+point.isolated_in_faces.size());
        for(auto h:point.outgoing_halfedges)faces.push_back(c.halfedges[h].face);
        for(auto f:point.isolated_in_faces)faces.push_back(f);
        auto atoms=incident(d,faces,w);d.vertices.push_back(closure(d,0,v,point.point3,std::move(atoms),w));
    }
    using Graph=boost::adjacency_list<boost::vecS,boost::vecS,boost::undirectedS>;
    w.record(d.atoms.size());Graph graph(d.atoms.size());
    for(const auto& e:d.edges){
        if(e.incident_atoms.size()!=2)continue;
        auto a=e.incident_atoms[0],b=e.incident_atoms[1];
        if(compatible(d.atoms[a],d.atoms[b],w)&&regular_fan(e,d.atoms[a],w)){w.record();boost::add_edge(a,b,graph);}
    }
    w.record(d.atoms.size());std::vector<std::size_t> labels(d.atoms.size());auto count=boost::connected_components(graph,labels.data());w.record(static_cast<std::size_t>(count));d.groups.resize(static_cast<std::size_t>(count));
    for(std::size_t a=0;a<d.atoms.size();++a){
        auto& group=d.groups[labels[a]];if(group.atoms.empty()){group.role=d.atoms[a].role;group.components=d.atoms[a].components;std::size_t chars=d.atoms[a].tags.size();for(const auto& t:d.atoms[a].tags)chars=w.sum(chars,t.value.size());w.record(chars);group.tags=d.atoms[a].tags;}w.record();group.atoms.push_back(a);
    }
    auto group_of=[&](std::size_t f)->std::optional<std::size_t>{if(!d.face_atoms[f])return {};return labels[*d.face_atoms[f]];};
    // Only cancel a real paired one-dimensional occurrence with the full two-
    // sided component fan. A slit keeps both directed banks, even in one group.
    for(std::size_t gi=0;gi<d.groups.size();++gi){
        auto& group=d.groups[gi];w.record(2*c.halfedges.size());std::vector<bool> boundary(c.halfedges.size(),false),visited(c.halfedges.size(),false);
        for(std::size_t h=0;h<c.halfedges.size();++h){
            const auto& e=c.halfedges[h];auto left=group_of(e.face);if(!left||*left!=gi)continue;auto right=group_of(c.halfedges[e.twin].face);
            const auto& fact=d.edges[edge_index.at(std::min(h,e.twin))];boundary[h]=!right||*right!=gi||!regular_fan(fact,d.atoms[group.atoms[0]],w);
        }
        for(std::size_t h=0;h<c.halfedges.size();++h){
            if(!boundary[h]||visited[h])continue;
            SharedBoundaryCycle cycle;cycle.group=gi;auto cur=h;Q area=0;std::size_t steps=0;
            do{
                w.node();require(++steps<=c.halfedges.size()&&!visited[cur]&&boundary[cur],"SHARED_BOUNDARY_CYCLE","group boundary occurrence does not close exactly once");visited[cur]=true;w.record();cycle.halfedges.push_back(cur);
                const auto& edge=c.halfedges[cur];const auto& a=c.vertices[edge.source].point2;const auto& b=c.vertices[edge.target].point2;area=w.add(area,w.add(w.mul(a[0],b[1]),-w.mul(a[1],b[0])));
                auto next=edge.next;std::size_t turns=0;
                while(!boundary[next]){w.node();require(++turns<=c.halfedges.size(),"SHARED_BOUNDARY_FAN","boundary fan fails to reach its next true occurrence");auto left=group_of(c.halfedges[next].face);require(left&&*left==gi,"SHARED_BOUNDARY_FAN","fan escapes selected group");next=c.halfedges[c.halfedges[next].twin].next;}
                cur=next;
            }while(cur!=h);
            cycle.inner=area<=0;w.record(2);group.boundary_cycles.push_back(d.cycles.size());d.cycles.push_back(std::move(cycle));
        }
        for(std::size_t v=0;v<d.vertices.size();++v){
            const auto& fact=d.vertices[v];bool belongs=false;for(auto a:fact.incident_atoms){w.comparison();belongs|=labels[a]==gi;}if(!belongs)continue;
            bool already_on_edge=false;for(auto h:c.vertices[v].outgoing_halfedges){w.node();already_on_edge|=boundary[h]||boundary[c.halfedges[h].twin];}
            bool extra=false;for(unsigned side=0;side<2;++side)for(const auto& p:fact.components[side]){w.comparison();extra|=!(p==group.components[side]);}
            if(!already_on_edge&&(extra||!fact.independent_contacts.empty())){w.record();group.isolated_boundary_vertices.push_back(v);}
        }
    }
}
void validate_shared_face(const SharedFaceData& d,Work& w){
    const auto& c=d.geometry.charts[0];require(d.origins.size()==d.coverage.size()&&d.vertex_origins.size()==c.vertices.size(),"SHARED_FREEZE","incomplete donor provenance tables");
    w.record(d.atoms.size());std::vector<unsigned> visits(d.atoms.size(),0);Q area=0;
    for(std::size_t f=0;f<c.faces.size();++f){
        const auto& face=c.faces[f];require(face.unbounded?!d.face_atoms[f]:d.face_atoms[f].has_value(),"SHARED_FREEZE","finite face coverage incomplete");if(face.unbounded)continue;
        const auto& atom=d.atoms[*d.face_atoms[f]];require(atom.overlay_face==f&&atom.certificate<d.certificates.size(),"SHARED_FREEZE","atom/certificate face identity mismatch");const auto& certificate=d.certificates[atom.certificate];require(certificate.overlay_face==f&&same_pair(certificate.components,atom.components),"SHARED_FREEZE","paired component ownership mismatch");
        for(const auto* cycles:{&face.outer_cycles,&face.inner_cycles})for(auto cy:*cycles)for(auto h:c.cycles[cy].halfedges){const auto& e=c.halfedges[h];const auto& a=c.vertices[e.source].point2;const auto& b=c.vertices[e.target].point2;area=w.add(area,w.add(w.mul(a[0],b[1]),-w.mul(a[1],b[0])));}
        for(unsigned side=0;side<2;++side){const auto& p=atom.components[side];require(p.cell_side==side&&p.local.owner_slot<d.owners[side].support.component_owners().size()&&p.local.component<d.owners[side].support.component_owners()[p.local.owner_slot].components().size(),"SHARED_FREEZE","foreign scoped component address");}
        require((atom.role==SharedFaceRole::Opening)==(material(d,atom.components[0])==material(d,atom.components[1])),"SHARED_FREEZE","opening/interface role disagrees with actual material sides");require((atom.role==SharedFaceRole::MaterialInterface)==certificate.rule_support.has_value(),"SHARED_FREEZE","paired C3 belongs exactly to true material interfaces");
        if(certificate.rule_support)require(certificate.rule_support->matches_definition(d.owners[0].support.material_owner().definition()),"SHARED_FREEZE","paired C3 definition ownership mismatch");
        for(const auto& source:certificate.sources)for(const auto& candidate:source.candidates)for(auto ri:candidate.restrictions){
            w.node();require(ri<certificate.restrictions.size(),"SHARED_FREEZE","paired restriction index out of domain");const auto& r=certificate.restrictions[ri];require(r.cell_side==candidate.cell_side&&r.overlay_face==f,"SHARED_FREEZE","paired restriction owner/overlay domain mismatch");const auto& original=d.owners[r.cell_side].support.root_guard_occurrences().at(r.original_root_guard);require(original.candidate==candidate.original_candidate&&original.c1_source_index==source.original_c1_sources[r.cell_side],"SHARED_FREEZE","original candidate address was renumbered");for(const auto& v:r.boundary_vertex_values)require(v.first<c.vertices.size(),"SHARED_FREEZE","restriction vertex is not overlay-owned");
        }
    }
    const auto& p=d.geometry.planes[0];auto expected=w.mul(Q(2),w.mul(w.add(d.geometry.upper[p.kept_axes[0]],-d.geometry.lower[p.kept_axes[0]]),w.add(d.geometry.upper[p.kept_axes[1]],-d.geometry.lower[p.kept_axes[1]])));require(area==expected,"SHARED_FREEZE","complete overlay rectangle coverage failed");
    for(const auto& group:d.groups){require(!group.atoms.empty(),"SHARED_FREEZE","empty group");for(auto a:group.atoms){require(a<visits.size(),"SHARED_FREEZE","group atom outside owner");++visits[a];require(same_pair(group.components,d.atoms[a].components)&&group.role==d.atoms[a].role&&group.tags==d.atoms[a].tags,"SHARED_FREEZE","group mixed incompatible atom facts");}for(auto cy:group.boundary_cycles)require(cy<d.cycles.size(),"SHARED_FREEZE","group cycle outside owner");}
    for(auto n:visits)require(n==1,"SHARED_FREEZE","atom is not grouped exactly once");
}
} // namespace algoplasma::geometry::implicit::detail::shared_internal

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
