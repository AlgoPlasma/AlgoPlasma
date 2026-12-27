// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_ml_regular_detail.hpp"
#include "convex_charts.hpp"
#include "mother_geometry_detail.hpp"
#include "implicit_topology_detail.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail {
namespace {
using Work=geometry_internal::Work;
using Q=geometry_internal::Q;
using Point=convex::Point;
using Id=std::size_t;

void check(bool ok,const MLInterfaceJoin& join,const char* why){
    if(!ok)fail("ML_INTERFACE_COVERAGE",why,join.location);
}
const MotherFaceAddress* address(const GeometricFaceRef& g)noexcept{
    const auto* o=ordered_face(g);
    const auto* p=o?o->mother():nullptr;
    return p&&p->owner->envelope?p:nullptr;
}

// One finite connected opening, with the adjacent body chosen on the
// original grid. Shell ordinals never serve as cross-level addresses.
struct Opening {
    const MLInterfaceSide* side;
    const convex::Shell* shell;
    const convex::ShellFace* wall;
    const convex::Region* region;
    unsigned phase,orientation;
    MLInterfaceRectangle bounds;
    Id count()const{return region?region->layout.openings[orientation].size():1;}
    const convex::Geometry& geometry()const{return *shell->data->convex;}
    Point witness(const MLInterfaceJoin& join,Work& w)const{
        if(region){
            const auto& parts=region->layout.openings[orientation].at(wall->opening);
            for(auto k:parts.flags){
                w.node();
                const auto& flag=region->support.walls[orientation].at(k);
                for(const auto& p:flag.corners){
                    w.comparison();
                    const int sign=region->support.values.at(p).sign;
                    if(sign&&(sign>0)==bool(phase))return p;
                }
            }
            fail("ML_INTERFACE_COVERAGE","no strict corner in the certified child opening",join.location);
        }
        Point p{};
        for(int a=0,i=0;a<3;++a){
            if(a==join.axis)p[a]=join.plane;
            else{p[a]=w.div(w.add(bounds[0][i],bounds[1][i]),2);++i;}
        }
        return p;
    }
};

Opening inspect(const MLInterfaceJoin& join,const MLInterfaceSide& side,Work& w,
                const MLInterfaceDonor* donor=nullptr){
    const auto ref=side.donor.face();
    const auto* p=address(ref.original_geometry());
    const auto* key=ref.grid_face();
    const auto axis=join.axis;
    const auto sigma=side.donor_grid_sigma;
    check(p&&key&&side.donor.index()==0&&ref.piece_count()==1&&
          (sigma==1||sigma==-1)&&key->axis==axis,join,"missing physical envelope wall");
    const auto& shell=p->owner->envelope->shell;
    const auto& face=shell.faces.at(p->face);
    const auto& grid=shell.data->grid;
    const auto& original=grid.original;
    check(face.key.second==axis&&key->grid==original.id&&key->version==original.version&&
          ml_same_layer(key->layer,original.layer),join,"envelope donor grid differs from its carrier");
    const auto adjacent=face.bodies[sigma<0];
    check(adjacent.has_value(),join,"envelope opening has no original inward volume");
    const auto& body=shell.bodies.at(*adjacent);
    const auto& geom=*shell.data->convex;
    const auto it=geom.regions.find(body.cell);
    Opening out{&side,&shell,&face,it==geom.regions.end()?nullptr:&it->second,
                body.phase,unsigned(2*axis+(sigma>0)),{}};
    for(int a=0,i=0;a<3;++a){
        const auto k=face.key.first[a];
        const auto absolute=original.first_cell[a]+static_cast<std::int64_t>(k);
        const auto lo=w.parse(grid.exact_edges[a].at(k));
        if(a==axis){
            check(key->fixed_index==absolute&&lo==join.plane,join,"envelope donor plane mismatch");
        }else{
            check(key->tangent_index[i]==absolute,join,"envelope donor tangent index mismatch");
            out.bounds[0][i]=lo;
            out.bounds[1][i++]=w.parse(grid.exact_edges[a].at(k+1));
        }
    }
    check(face.opening<out.count(),join,"invalid envelope opening ordinal");
    if(donor){
        const auto* volume=donor->original_volume?
            std::get_if<OrderedVolumeRef>(&ImplicitTopologyAccess::get(*donor->original_volume).support):nullptr;
        const auto* m=volume?volume->mother():nullptr;
        check(m&&m->owner==p->owner&&m->volume==*adjacent&&sigma==side.sigma&&
              shell.data->labels.at(body.phase).material==donor->material,
              join,"envelope donor lost its body, direction or material");
    }
    return out;
}

bool contains(const Opening& p,const Opening& c,const MLInterfaceJoin& join,Work& w){
    if(p.phase!=c.phase)return false;
    const auto& a=p.geometry();
    const auto& b=c.geometry();
    check(a.source==b.source&&
          &SupportAccess::definition(a.definition)==&SupportAccess::definition(b.definition),
          join,"different original envelope restrictions");
    for(int k=0;k<2;++k){
        w.comparison();
        if(p.bounds[0][k]>c.bounds[0][k]||p.bounds[1][k]<c.bounds[1][k])return false;
    }
    if(!p.region)return true;
    // Restriction and continuity put the entire connected strict child
    // in one parent component. Only multiple openings need a witness.
    const auto& layout=p.region->layout;
    for(const auto& component:layout.openings[p.orientation]){
        w.node();
        if((component.volume>=layout.negative)!=bool(p.phase)||
           &component==&layout.openings[p.orientation][p.wall->opening])continue;
        const auto hit=convex::locate(a.field,*p.region,c.witness(join,w),w);
        const auto match=hit.openings[p.orientation][p.phase];
        check(match.has_value(),join,"child witness is outside the parent restriction");
        return *match==p.wall->opening;
    }
    return true;
}
struct Tile {
    std::map<Id,Opening> openings;
    void add(const MLInterfaceDonor& donor,const CheckedDefinition& def,const MLInterfaceRectangle& bounds,
             const MLInterfaceJoin& join,Work& w){
        auto row=inspect(join,donor.side,w,&donor);
        check(&SupportAccess::definition(row.geometry().definition)==&SupportAccess::definition(def)&&
              row.bounds==bounds,join,"incorrect physical domain for envelope opening");
        if(!openings.empty()){
            const auto& first=openings.begin()->second;
            check(first.shell==row.shell&&first.wall->key==row.wall->key&&
                  first.orientation==row.orientation&&first.count()==row.count(),
                  join,"one tile must use a single envelope partition");
        }
        w.record();
        check(openings.emplace(row.wall->opening,row).second,join,"duplicated physical envelope opening");
    }
    void complete(const MLInterfaceJoin& join)const{
        check(!openings.empty()&&openings.size()==openings.begin()->second.count(),
              join,"incomplete inventory of physical envelope openings");
    }
};
} // namespace

bool envelope_ml_face(const GeometricFaceRef& g)noexcept{return address(g)!=nullptr;}
bool envelope_ml_contains_patch(const MLInterfaceJoin& join,const MLInterfacePiece& parent,
                                const MLInterfacePiece& child,Work& w){
    const auto inspect_piece=[&](const MLInterfacePiece& pc){
        const auto& side=pc.sides[1];
        const auto* native=pc.geometry.native_support();
        check(native&&native->finite_support().same_owner(side.donor.face()),join,"missing original envelope support");
        return inspect(join,side,w);
    };
    return contains(inspect_piece(parent),inspect_piece(child),join,w);
}

std::vector<MLInterfacePiece> join_envelope_ml_interface(const CheckedDefinition& def,const MLInterfaceJoin& join,
    const MLGrid& fine,Work& w,const MLInterfaceRectangle* fine_rectangle){
    Tile coarse;
    for(const auto& left:join.coarse)coarse.add(left,def,join.rectangle,join,w);
    coarse.complete(join);
    const auto tiling=ml_fine_tiling(join,fine,fine_rectangle,w);
    std::map<std::array<std::int64_t,2>,Tile> pieces;
    for(const auto& right:join.fine){
        const auto rect=ml_fine_rectangle(join,fine,tiling,right);
        w.record();
        pieces[right.side.donor.face().grid_face()->tangent_index].add(right,def,rect,join,w);
    }
    check(pieces.size()==tiling.count,join,"incomplete tiling of the original envelope rectangle");
    w.record(coarse.openings.size());
    std::vector<bool> used(coarse.openings.size());
    std::vector<MLInterfacePiece> result;
    for(const auto& entry:pieces){
        entry.second.complete(join);
        for(const auto& item:entry.second.openings){
            const auto& child=item.second;
            const MLInterfaceSide* parent=nullptr;
            for(const auto& candidate:coarse.openings){
                w.node();
                if(!contains(candidate.second,child,join,w))continue;
                check(!parent,join,"ambiguous parent opening");
                parent=candidate.second.side;
                used.at(candidate.first)=true;
            }
            check(parent,join,"missing original enclosing component");
            w.record();
            auto support=HierarchyFaceSupportAccess::native(child.side->donor.face().original_geometry());
            result.push_back({{*parent,*child.side},std::move(support)});
        }
    }
    if(!fine_rectangle)for(bool hit:used)check(hit,join,"coarse opening receives no fine component");
    return result;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 18:29 +0800 | Kunpeng Zhong | create (Codex-assisted)
