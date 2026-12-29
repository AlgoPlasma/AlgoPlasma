// SPDX-License-Identifier: GPL-3.0-only
#include "connectivity_location.hpp"
#include "nodal_complex.hpp"
#include "section_height.hpp"
#include "rectilinear_geometry.hpp"
#include "scoped_mpfr_detail.hpp"
#include <stdexcept>

namespace algoplasma::geometry::implicit::detail {
bool ConnectivityLocation::prepare(ConnectivityIndex physical){
    result.cell=physical;
    w.location(false);
    for(unsigned k=0;k<3;++k){
        const auto& knots=data.grid.exact_edges[k];
        const auto low=w.derived(knots[index[k]]),high=w.derived(knots[index[k]+1]);
        w.comparison();w.comparison();
        if(point[k]<low||point[k]>high)return false;
        if(point[k]==low)walls|=1u<<(2*k);
        if(point[k]==high)walls|=1u<<(2*k+1);
    }
    result.on_cell_boundary=walls!=0;
    return true;
}
void ConnectivityLocation::volume(std::size_t local){
    w.record();
    result.fragments.push_back(local);
}
ConnectivityFaceHit& ConnectivityLocation::face(unsigned side,std::size_t local,const SourceId* source){
    support_internal::require(side==6||(side<6&&(walls&(1u<<side))),"CONNECTIVITY_LOCATION_WALL",
                              "hit must be on the actual host wall");
    auto anchor=result.cell;
    if(side%2)++anchor[side/2];
    w.record();
    if(source)w.record(w.sum(1,source->value.size()));
    result.faces.push_back({{anchor,int(side/2),local},source?std::optional<SourceId>(*source):std::nullopt,{}});
    return result.faces.back();
}
void ConnectivityLocation::whole(){
    volume(0);
    for(unsigned side=0;side<6;++side)if(walls&(1u<<side))face(side,0);
}
FiniteNormalValue ConnectivityLocation::normal(const geometry_internal::P3& ray)const{
    // A coordinate ray has an exact unit vector even at the lowest
    // precision. Keep the original magnitude in the rational ray.
    unsigned nonzero=0;
    for(const auto& x:ray){w.comparison();nonzero+=x!=0;}
    if(nonzero==1){
        FiniteNormalValue unit;
        unit.exact_ray=w.codec(ray);
        auto& components=unit.unit_components.emplace();
        for(unsigned i=0;i<3;++i){
            const auto sign=w.text(ray[i]<0?-1:ray[i]>0?1:0);
            w.record(w.sum(1,sign.size()));
            components[i]={sign,sign};
        }
        unit.state=CertifiedNormalState::Certified;
        unit.target_reached=true;
        return unit;
    }
    return finite_internal::normal_value(geometry_internal::normalize(ray,request,w),w);
}
void ConnectivityLocation::resolve(){
    if(data.uniform)whole();
    else if(data.nodal)locate_nodal(*this);
    else if(data.height)height::locate(*this);
    else if(data.rectilinear)locate_rectilinear(*this);
    else if(data.convex)locate_convex(*this);
    else if(data.quadratic)locate_quadratic(*this);
    else locate_section(*this);
    support_internal::require(!result.fragments.empty(),"CONNECTIVITY_LOCATION_MISSING",
                              "a point in the closed box must have a material closure");
    for(const auto& hit:result.faces)if(hit.source)
        support_internal::require(!hit.reference_normals.empty(),"CONNECTIVITY_DIRECTION_MISSING",
                                  "an EB hit must retain its source directions");
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
Result<ConnectivityPoint> MaterialConnectivity::locate(ConnectivityIndex cell,const ExactPhysicalPoint& p,
                                                        NormalQueryRequest req) const{
    detail::AnalysisWork work{req.budget,{}};
    try{
        detail::ScopedMpfrEnvironment environment("connectivity point","normal bounds require thread-local MPFR state");
        detail::AnalysisScope scope(work);
        detail::geometry_internal::Ledger ledger(work);
        auto& w=ledger.w;
        detail::geometry_internal::validate_normal_request(req,w);
        const auto point=detail::geometry_internal::parse_point(p,w);
        detail::LocalIndex index;
        try{index=data_->checked(cell);}
        catch(const std::out_of_range&){
            return {std::nullopt,{{"CONNECTIVITY_LOCATION_ADDRESS","point query requires a cell in this graph","cell"}}};
        }
        detail::ConnectivityLocation at{*data_,index,point,req,w};
        if(at.prepare(cell))at.resolve();
        if(detail::geometry_internal::stopped(work))return {std::nullopt,{*work.failure}};
        at.result.consumption=work.used;
        return detail::success(std::move(at.result));
    }catch(const detail::support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const detail::Failure& e){return {std::nullopt,{work.failure?*work.failure:e.diagnostic}};}
}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
