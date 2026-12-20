// SPDX-License-Identifier: GPL-3.0-only
#include "connectivity_location.hpp"
#include "convex_connectivity.hpp"
#include "finite_normal_interval_detail.hpp"
#include "separable_partition.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
// Differentiate every *active* carrier, including both sides of a fold.
// An equality hidden by a different branch is absent from the cell proof.
void directions(ConnectivityLocation& at,const convex::Field& field,
                const std::vector<std::size_t>& active,ConnectivityFaceHit& hit){
    auto& w=at.w;
    w.record(active.size());
    if(!field.profiles){
        for(auto term:active)
            hit.reference_normals.push_back(at.normal(convex::gradient(field,term,at.point,w)));
        return;
    }
    // The smooth wave is shared by all active terms. Increase precision
    // only when the requested component width is still out of reach.
    auto request=at.request;
    request.maximum_precision_bits=std::min<std::size_t>(48,at.request.maximum_precision_bits);
    for(;;){
        finite_internal::RationalGradientBounds wave{};
        bool exact=true;
        for(unsigned i=0;i<3;++i)if(const auto& term=field.profiles->wave[i]){
            wave[i]=convex::harmonic_slope(*term,at.point[i],request.maximum_precision_bits,w);
            exact&=wave[i][0]==wave[i][1];
        }
        bool done=true;
        for(auto term:active){
            auto ray=field.terms.at(term).linear;
            auto bounds=wave;
            for(unsigned i=0;i<3;++i){
                for(auto& end:bounds[i])end=w.add(ray[i],end);
                ray[i]=bounds[i][0];
            }
            auto n=exact?at.normal(ray):finite_internal::interval_normal_with_work(bounds,request,w);
            done&=n.target_reached;
            hit.reference_normals.push_back(std::move(n));
        }
        if(done||exact||request.maximum_precision_bits==at.request.maximum_precision_bits)break;
        charge_refinement();
        request.maximum_precision_bits=std::min(2*request.maximum_precision_bits,at.request.maximum_precision_bits);
        hit.reference_normals.clear();
    }
}
} // namespace
void locate_convex(ConnectivityLocation& at){
    const auto& g=*at.data.convex;
    const auto region=g.regions.find(at.data.row(at.index));
    if(region==g.regions.end()){at.whole();return;}
    const auto hit=convex::locate(g.field,region->second,at.point,at.w);
    for(auto local:hit.volumes)if(local)at.volume(*local);
    for(unsigned side=0;side<6;++side)
        for(auto k:hit.openings[side])if(k)at.face(side,*k);
    if(hit.surface){
        auto& face=at.face(6,*hit.surface,&g.source);
        directions(at,g.field,hit.active,face);
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-20 01:42 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 01:50 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
