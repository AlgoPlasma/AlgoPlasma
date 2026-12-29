// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_topology_detail.hpp"
#include "finite_geometry_detail.hpp"
#include "piecewise_support_internal.hpp"

namespace algoplasma::geometry::implicit::detail {

// Only populated after an unguarded, single-term proof for the original AST.
// The signed coefficients include the constant term, without normalization.
struct ObliquePlane {
    SourceId source;
    SupportAffine3 coefficients;
};
struct ObliqueFeature {
    std::shared_ptr<const ObliquePlane> plane;
    int dimension=0;
    std::array<SupportPoint3,2> endpoints{};
};
struct ObliqueUse {
    std::shared_ptr<const FeatureGeometryData> geometry;
    int direction;
};
struct ObliqueRing {
    // The original restrictions remain accessible from the graph's uses.
    // Keeping a finite face alive does not retain the full complex.
    GeometricFaceRef original;
    std::vector<ObliqueUse> edges,vertices;
    explicit ObliqueRing(GeometricFaceRef g):original(std::move(g)){}
};

namespace oblique_internal {
using geometry_internal::P3;
using geometry_internal::Q;
using geometry_internal::Work;
// The G.B owner is the original, undecorated face. Parent construction
// and all original occurrence lookups require this exact object.
inline const GeometricFaceRef& original(const GeometricFaceRef& face)noexcept{
    const auto& data=BoundaryAccess::get(face);
    return data.oblique?data.oblique->original:face;
}
inline const ObliqueRing* ring(const FiniteFaceSupportRef& face)noexcept{
    return BoundaryAccess::get(FiniteAccess::geometry(face)).oblique.get();
}
inline const ObliqueUse* use(const FiniteBoundaryOccurrenceRef& u)noexcept{
    const auto* r=ring(u.face());
    if(!r)return nullptr;
    const auto i=FiniteAccess::use(u);
    if(FiniteAccess::kind(u)==0&&i<r->edges.size())return &r->edges[i];
    if(FiniteAccess::kind(u)==4&&i<r->vertices.size())return &r->vertices[i];
    return nullptr;
}
inline auto data(const FiniteFeatureRef& f)noexcept{
    return std::get_if<std::shared_ptr<const FeatureGeometryData>>(&FiniteAccess::support(f));
}
inline bool hit(const ObliqueFeature& f,const P3& point,AnalysisWork& work,bool* endpoint=nullptr){
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    w.node();
    if(f.dimension==0){w.comparison();return point==f.endpoints[0];}
    return geometry_internal::on_segment(point,f.endpoints[0],f.endpoints[1],w,endpoint);
}
inline Result<PiecewiseFeatureQuery> feature_at(const ObliqueFeature& f,const P3& point,AnalysisWork& work){
    const auto before=work.used;
    PiecewiseFeatureQuery out;
    out.hit=hit(f,point,work,&out.boundary);
    if(out.hit){
        geometry_internal::Ledger ledger(work);
        out.position.exact=geometry_internal::point(point,ledger.w);
        out.position.target_reached=true;
        if(f.dimension==1){charge_record();out.segments.push_back(0);}
        if(f.dimension==0||out.boundary){
            charge_record();out.point_occurrences.push_back(point==f.endpoints[0]?0:1);
        }
    }
    out.state=GeometryQueryState::Complete;
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}

// An open half-space intersected with the open original cell is convex.
// Hence each admitted side has only one local volume in this cell.
inline Result<FragmentPointQuery> volume_at(const FragmentVolumeData& body,const P3& p,AnalysisWork& work){
    const auto before=work.used;
    FragmentPointQuery out;
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    bool boundary=false;
    for(unsigned i=0;i<3;++i){
        w.node();
        const auto lo=finite_internal::native_decimal(body.scope.lower[i],w);
        const auto hi=finite_internal::native_decimal(body.scope.upper[i],w);
        w.comparison();
        if(p[i]<lo||p[i]>hi){
            out.state=FragmentPointState::Outside;
            out.consumption=difference(work.used,before);
            return success(std::move(out));
        }
        boundary|=p[i]==lo||p[i]==hi;
    }
    const Q value=support_internal::equation(body.oblique->coefficients,p,w);
    const auto sign=std::get<VolumeSupport>(body.support).sign();
    if(value!=0&&((value<0)!=(sign==Sign::Negative)))out.state=FragmentPointState::Outside;
    else out.state=(value==0||boundary)?FragmentPointState::Boundary:FragmentPointState::Interior;
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}
} // namespace oblique_internal
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-14 13:37 +0800 | Kunpeng Zhong | create (Codex-assisted)
