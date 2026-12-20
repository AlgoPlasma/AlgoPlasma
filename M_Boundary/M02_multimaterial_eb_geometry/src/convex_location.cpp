// SPDX-License-Identifier: GPL-3.0-only
#include "convex_connectivity.hpp"
#include "separable_partition.hpp"
#include <algorithm>
#include "mother_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
void record(std::optional<std::size_t>& owner,std::size_t i){
    if(owner&&*owner!=i)fail("CONVEX_LOCATION_UNRESOLVED","multiple components of one sign at a regular point",
                            "finite restriction");
    owner=i;
}
}
// Carrier membership selects the finite support only. The point's side
// and every active one-sided gradient come from the exact envelope.
Location locate(const Field& field,const Region& region,const Point& point,Work& w){
    mother_check(w.work);
    AnalysisScope scope(w.work);
    w.location(false);
    Location hit;
    const auto& cell=region.support;
    const auto& layout=region.layout;
    // A point outside this finite cell needs no source-sign proof.
    for(unsigned k=0;k<3;++k){
        w.comparison();
        if(point[k]<cell.walls[2*k].front().corners[0][k]||
           point[k]>cell.walls[2*k+1].front().corners[0][k])return hit;
    }
    Q value=polynomial_part(field,0,point,w);
    w.record(field.terms.size());
    std::vector<std::size_t> winners{0};
    for(std::size_t i=1;i<field.terms.size();++i){
        const Q next=polynomial_part(field,i,point,w);
        w.comparison();
        if(field.maximum?next>value:next<value){value=next;winners.clear();}
        if(next==value)winners.push_back(i);
    }
    const int sign=field.profiles?profile_sign(*field.profiles,value,point,w):mpq_sgn(value.mpq());
    const auto relevant=[&](std::size_t s){return s?sign>=0:sign<=0;};
    const auto meets_domain=[&](const auto& flags,std::optional<std::size_t> term={}){
        for(auto i:flags){
            w.node();
            const auto& f=cell.flags[i];
            if(term&&f.term!=*term)continue;
            if(contains(f.corners,point,w))return true;
        }
        return false;
    };
    if(sign!=0){
        const unsigned side=sign>0;
        const auto begin=side?layout.negative:0,end=side?layout.volumes.size():layout.negative;
        // The original sign plus a unique open component is a complete
        // membership certificate. Inspect subdomains only for siblings.
        for(auto j=begin;j<end;++j)if(end-begin==1||meets_domain(layout.volumes[j])){
            hit.volumes[side]=j;break;
        }
    }else{
        for(std::size_t j=0;j<layout.surfaces.size();++j)
            if(layout.surfaces.size()==1||meets_domain(layout.surfaces[j].flags))record(hit.surface,j);
        if(!hit.surface)fail("CONVEX_LOCATION_UNRESOLVED","zero has no incident material sectors","physical point");
        const auto& surface=layout.surfaces[*hit.surface];
        for(unsigned side=0;side<2;++side)hit.volumes[side]=surface.volumes[side];
        // A tie is active only if the original term owns an incident
        // full-dimensional carrier on this finite interface.
        for(auto i:winners)if(winners.size()==1||meets_domain(surface.flags,i)){
            w.record();hit.active.push_back(i);
        }
        if(hit.active.empty())fail("CONVEX_LOCATION_UNRESOLVED","zero without a physical carrier","physical point");
    }
    if(!hit.volumes[0]&&!hit.volumes[1])
        fail("CONVEX_LOCATION_UNRESOLVED","no physical component at query point","physical point");
    for(unsigned side=0;side<6;++side){
        const auto& wall=cell.walls[side];
        if(wall.front().corners[0][side/2]!=point[side/2])continue;
        const auto meets=[&](const auto& group){
            for(const auto i:group.flags)if(contains(wall[i].corners,side/2,point,w))return true;
            return false;
        };
        const auto& channels=layout.openings[side];
        for(std::size_t i=0;i<channels.size();++i){
            const auto s=channels[i].volume>=layout.negative;
            if(relevant(s)&&meets(channels[i]))record(hit.openings[side][s],i);
        }
        if(sign==0){
            const auto& traces=layout.traces[side];
            for(std::size_t i=0;i<traces.size();++i)if(meets(traces[i]))record(hit.traces[side],i);
            if(!hit.traces[side])fail("CONVEX_LOCATION_UNRESOLVED","zero outside all finite wall curves","wall point");
        }
    }
    return hit;
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:56 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 00:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
