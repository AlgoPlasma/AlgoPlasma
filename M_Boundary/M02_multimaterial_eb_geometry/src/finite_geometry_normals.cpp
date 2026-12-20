// SPDX-License-Identifier: GPL-3.0-only
#include "finite_geometry_detail.hpp"
#include "coupled_fiber_queries.hpp"
#include "finite_normal_interval_detail.hpp"
#include "ordered_root_support_detail.hpp"
#include "transverse_union_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "signed_factor_plane.hpp"
#include "curved_rim_topology.hpp"
#include "section_sweep_detail.hpp"
#include <mpfr.h>
namespace algoplasma::geometry::implicit::detail::finite_internal {
FiniteNormalValue normal_value(const CertifiedNormal& n,Work& w){
    std::size_t size=4;for(const auto& s:n.exact_ray)size=w.sum(size,s.size());
    if(n.unit_components)for(const auto& b:*n.unit_components)size=w.sum(size,w.sum(b.lower.size(),b.upper.size()));
    w.record(size);
    FiniteNormalValue out;out.state=n.state;out.exact_ray=n.exact_ray;out.unit_components=n.unit_components;
    out.binary64_enclosure=n.binary64_enclosure;out.target_reached=n.target_reached;return out;
}
namespace {
struct Number {mpfr_t x;explicit Number(std::size_t p){mpfr_init2(x,static_cast<mpfr_prec_t>(p));}~Number(){mpfr_clear(x);}Number(const Number&)=delete;};
Q binary_q(double x){Q out;mpq_set_d(out.mpq(),x);return out;}
Q dyadic(mpfr_srcptr x,std::size_t precision,mpfr_rnd_t rounding,Work& w){
    w.record(w.product(2,precision+16));Number scaled(precision+8);mpfr_mul_2ui(scaled.x,x,precision,rounding);
    Q q;mpfr_get_z(mpq_numref(q.mpq()),scaled.x,rounding);mpz_set_ui(mpq_denref(q.mpq()),1);mpz_mul_2exp(mpq_denref(q.mpq()),mpq_denref(q.mpq()),precision);mpq_canonicalize(q.mpq());w.number(q);return q;
}
}
FiniteNormalValue interval_normal_with_work(const std::array<Bounds,3>& gradient,const NormalQueryRequest& request,Work& w){
    RationalGradientBounds exact;
    for(std::size_t k=0;k<exact.size();++k){
        const auto& b=gradient[k];
        if(!std::isfinite(b.lower)||!std::isfinite(b.upper)||b.lower>b.upper){
            FiniteNormalValue out;
            out.state=CertifiedNormalState::Unresolved;
            return out;
        }
        exact[k]={binary_q(b.lower),binary_q(b.upper)};
    }
    return interval_normal_with_work(exact,request,w);
}
FiniteNormalValue interval_normal_with_work(const RationalGradientBounds& gradient,const NormalQueryRequest& request,Work& w){
    FiniteNormalValue out;Q minimum=0,maximum=0;
    for(const auto& b:gradient){
        const auto& lo=b[0];const auto& hi=b[1];
        if(lo>hi){out.state=CertifiedNormalState::Unresolved;return out;}
        auto nearest=lo>0?lo:hi<0?-hi:Q(0);auto farthest=std::max(lo<0?-lo:lo,hi<0?-hi:hi);
        minimum=w.add(minimum,w.mul(nearest,nearest));maximum=w.add(maximum,w.mul(farthest,farthest));
    }
    if(maximum==0){out.state=CertifiedNormalState::Undefined;return out;}
    if(minimum==0){out.state=CertifiedNormalState::Unresolved;return out;}
    auto precision=std::min<std::size_t>(64,request.maximum_precision_bits);
    for(;;){
        w.node();charge_refinement();w.record(w.product(32,precision+16));
        Number nl(precision),nu(precision),a(precision),b(precision),c(precision),d(precision),lower(precision),upper(precision),target(precision+8),width(precision+8);
        mpfr_set_q(nl.x,minimum.mpq(),MPFR_RNDD);mpfr_sqrt(nl.x,nl.x,MPFR_RNDD);
        mpfr_set_q(nu.x,maximum.mpq(),MPFR_RNDU);mpfr_sqrt(nu.x,nu.x,MPFR_RNDU);
        support_internal::require(mpfr_number_p(nl.x)&&mpfr_sgn(nl.x)>0&&mpfr_number_p(nu.x),"FINITE_NORMAL_RANGE","reliable positive norm is not representable");
        w.record(request.maximum_component_width.size()+1);mpfr_set_str(target.x,request.maximum_component_width.c_str(),10,MPFR_RNDD);
        std::array<RationalInterval,3> bounds;bool reached=true;
        for(unsigned k=0;k<3;++k){
            mpfr_set_q(a.x,gradient[k][0].mpq(),MPFR_RNDD);mpfr_set_q(b.x,gradient[k][1].mpq(),MPFR_RNDU);
            mpfr_div(c.x,a.x,nl.x,MPFR_RNDD);mpfr_div(d.x,a.x,nu.x,MPFR_RNDD);mpfr_min(lower.x,c.x,d.x,MPFR_RNDD);
            mpfr_div(c.x,b.x,nl.x,MPFR_RNDU);mpfr_div(d.x,b.x,nu.x,MPFR_RNDU);mpfr_max(upper.x,c.x,d.x,MPFR_RNDU);
            auto lo=dyadic(lower.x,precision,MPFR_RNDD,w),hi=dyadic(upper.x,precision,MPFR_RNDU,w);auto span=w.add(hi,-lo);
            mpfr_set_q(width.x,span.mpq(),MPFR_RNDU);reached&=mpfr_zero_p(target.x)?span==0:mpfr_cmp(width.x,target.x)<=0;
            bounds[k]={w.text(lo),w.text(hi)};
        }
        out.unit_components=std::move(bounds);out.target_reached=reached;out.state=reached?CertifiedNormalState::Certified:CertifiedNormalState::Unresolved;
        if(reached||precision==request.maximum_precision_bits)return out;
        precision=std::min(request.maximum_precision_bits,precision*2);
    }
}
PiecewiseDifferentiability source_differentiability(Smoothness s)noexcept{
    return s==Smoothness::Smooth?PiecewiseDifferentiability::Differentiable:PiecewiseDifferentiability::NotProven;
}
Result<FiniteOriginalNormalQuery> normals_with_work(const FiniteFaceSupportRef& ref,const P3& point,const NormalQueryRequest& request,AnalysisWork& work){
    auto before=work.used;if(geometry_internal::stopped(work))return success(stopped<FiniteOriginalNormalQuery>(work,before));FiniteOriginalNormalQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;auto g=ref.original_geometry();
        if(const auto* ordered=ordered_face(g);ordered&&ordered->mother()&&ordered->mother()->owner->coupled_fiber)
            return fiber_original_normals(ref,*ordered->mother(),point,request,1,work);
        geometry_internal::validate_normal_request(request,w);
        if(const auto* ordered=ordered_face(g);ordered&&ordered->mother()){
            const auto& address=*ordered->mother();const auto& c=*address.owner;const auto& face=c.faces.at(address.face);
            if(c.section_sweep)return sweep_normals_with_work(ref,address,point,request,work);
            if(c.curved_rim)return curved_rim_normals_with_work(ref,address,point,request,work);
            auto hit=query_with_work(ref,point,work);if(!hit)return {std::nullopt,hit.diagnostics};
            if(hit.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
            out.state=hit.value->state;out.diagnostics=std::move(hit.value->diagnostics);
            if(out.state==GeometryQueryState::Complete)for(const auto& h:hit.value->pieces){
                if(c.signed_factor){
                    if(!face.source_zero)continue;
                    support_internal::require(signed_factor_plane_sign(*c.signed_factor,point,w)==Sign::Zero,
                        "SIGNED_FACTOR_NORMAL_SCOPE","an effective source normal requires the proved finite zero plane");
                    auto evaluation=signed_factor_source_with_work(*c.signed_factor,point,work);
                    if(!evaluation)return {std::nullopt,evaluation.diagnostics};
                    if(evaluation.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
                    if(evaluation.value->smoothness!=Smoothness::Smooth){
                        out.state=GeometryQueryState::Unresolved;out.diagnostics=std::move(evaluation.value->diagnostics);
                        FiniteNormalValue normal;normal.state=CertifiedNormalState::Unresolved;
                        w.record();out.uses.push_back({h.piece,h.piece.source(0),normal,PiecewiseDifferentiability::NotProven});
                        continue;
                    }
                    P3 ray;for(int a=0;a<3;++a)ray[a]=w.derived(c.signed_factor->plane[a]);
                    const auto normal=geometry_internal::normalize(ray,request,w);
                    if(!normal.target_reached)out.state=GeometryQueryState::Unresolved;
                    w.record();out.uses.push_back({h.piece,h.piece.source(0),normal_value(normal,w),PiecewiseDifferentiability::Differentiable});
                    continue;
                }
                if(c.strict_section){
                    if(!face.source_zero)continue;
                    const auto source=h.piece.source(0);
                    auto evaluated=section_source_with_work(*c.strict_section,point,work);
                    if(!evaluated)return {std::nullopt,evaluated.diagnostics};
                    if(evaluated.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
                    const auto& original=*evaluated.value;
                    FiniteNormalValue value;value.state=CertifiedNormalState::Unresolved;
                    if(original.smoothness==Smoothness::Smooth&&original.gradient){
                        if(original.exact_gradient){
                            P3 ray;for(std::size_t a=0;a<3;++a)ray[a]=w.derived((*original.exact_gradient)[a]);
                            value=normal_value(geometry_internal::normalize(ray,request,w),w);
                        }else value=interval_normal_with_work(*original.gradient,request,w);
                    }
                    if(value.state!=CertifiedNormalState::Certified){
                        out.state=GeometryQueryState::Unresolved;
                        out.diagnostics=original.diagnostics;
                    }
                    w.record();out.uses.push_back({h.piece,source,std::move(value),source_differentiability(original.smoothness)});
                    continue;
                }
                const auto index=h.piece.index();auto child=c.source_faces.at(face.children.at(index)).finite_support();
                auto result=normals_with_work(child,point,request,work);if(!result)return {std::nullopt,result.diagnostics};
                if(result.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
                if(result.value->state!=GeometryQueryState::Complete){out.state=result.value->state;out.diagnostics=std::move(result.value->diagnostics);}
                for(auto& n:result.value->uses){w.record();out.uses.push_back({h.piece,h.piece.source(n.source.index()),std::move(n.normal),n.differentiability});}
            }
            w.record();out.owner=ref;
        }else if(auto original=g.piecewise_support()){
            auto result=geometry_internal::original_normals_with_work(*original,point,request,work);if(!result)return {std::nullopt,result.diagnostics};
            if(result.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
            out.state=result.value->state;
            out.diagnostics=std::move(result.value->diagnostics);
            for(const auto& r:result.value->pieces){auto piece=ref.piece(piece_position(ref,r.piece,w));for(const auto& n:r.normals){w.record();out.uses.push_back({piece,piece.source(r.source),normal_value(n,w),r.differentiability});}}
        }else if(auto original=g.shared_support()){
            auto result=shared_geometry_internal::normals_with_work(*original,point,request,work);if(!result)return {std::nullopt,result.diagnostics};
            if(result.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
            out.state=result.value->state;
            out.diagnostics=std::move(result.value->diagnostics);
            for(const auto& r:result.value->pieces){auto piece=ref.piece(piece_position(ref,r.piece,w));for(const auto& n:r.normals){w.record();out.uses.push_back({piece,piece.source(r.source),normal_value(n,w),r.differentiability});}}
        }else if(const auto* united=ordered_face(g);united&&united->material_union()){
            auto hit=query_with_work(ref,point,work);if(!hit)return {std::nullopt,hit.diagnostics};
            if(hit.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
            out.state=hit.value->state;out.diagnostics=std::move(hit.value->diagnostics);
            if(out.state==GeometryQueryState::Complete)for(const auto& h:hit.value->pieces){
                const auto piece=h.piece;auto anchor=piece.source(0);if(!anchor.effective())continue;
                auto original=ordered_piece_face(*united,piece.index());
                auto result=source_with_work(anchor,point,work);if(!result)return {std::nullopt,result.diagnostics};const auto& q=*result.value;
                if(q.state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
                FiniteNormalValue normal;auto differentiability=source_differentiability(q.smoothness);
                if(q.domain!=Domain::Valid||q.smoothness!=Smoothness::Smooth||!q.gradient){normal.state=CertifiedNormalState::Unresolved;out.state=GeometryQueryState::Unresolved;}
                else if(q.exact_gradient){P3 gradient;for(unsigned k=0;k<3;++k)gradient[k]=w.derived((*q.exact_gradient)[k]);normal=normal_value(geometry_internal::normalize(gradient,request,w),w);}
                else normal=interval_normal_with_work(*q.gradient,request,w);
                if(normal.state==CertifiedNormalState::Unresolved)out.state=GeometryQueryState::Unresolved;
                for(std::size_t slot=0;slot<piece.source_count();++slot){
                    auto source=piece.source(slot);if(!source.effective())continue;
                    support_internal::require(&ordered_source(original,slot)==&ordered_source(original,0),"FINITE_SOURCE_DIRECTION","each effective original donor must retain this piece's carrier");
                    std::size_t size=4;if(normal.exact_ray)for(const auto& x:*normal.exact_ray)size=w.sum(size,x.size());if(normal.unit_components)for(const auto& x:*normal.unit_components)size=w.sum(size,w.sum(x.lower.size(),x.upper.size()));
                    w.record(size);out.uses.push_back({piece,source,normal,differentiability});
                }
            }
        }else if(const auto* ordered=ordered_face(g);ordered&&(ordered->clipped()||ordered->transverse())){
            // Query the complete finite domain before evaluating its one original
            // carrier. Donor multiplicity is provenance, not repeated geometry.
            auto hit=query_with_work(ref,point,work);
            if(!hit)return {std::nullopt,hit.diagnostics};
            if(hit.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
            out.state=hit.value->state;
            out.diagnostics=std::move(hit.value->diagnostics);
            if(out.state==GeometryQueryState::Complete&&hit.value->location&&hit.value->location!=FacePointState::Outside){
                auto piece=ref.piece(0);
                auto anchor=piece.source(0);
                if(anchor.effective()){
                    auto result=source_with_work(anchor,point,work);
                    if(!result)return {std::nullopt,result.diagnostics};
                    const auto& q=*result.value;
                    if(q.state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
                    FiniteNormalValue normal;
                    const auto differentiability=source_differentiability(q.smoothness);
                    if(q.domain!=Domain::Valid||q.smoothness!=Smoothness::Smooth||!q.gradient){
                        normal.state=CertifiedNormalState::Unresolved;
                        out.state=GeometryQueryState::Unresolved;
                    }else if(q.exact_gradient){
                        P3 gradient;
                        for(unsigned k=0;k<3;++k)gradient[k]=w.derived((*q.exact_gradient)[k]);
                        normal=normal_value(geometry_internal::normalize(gradient,request,w),w);
                    }else normal=interval_normal_with_work(*q.gradient,request,w);
                    if(normal.state==CertifiedNormalState::Unresolved)out.state=GeometryQueryState::Unresolved;
                    for(std::size_t slot=0;slot<piece.source_count();++slot){
                        auto source=piece.source(slot);
                        if(!source.effective())continue;
                        support_internal::require(source.piece().same_object(piece)&& &ordered_source(*ordered,slot)==&ordered_source(*ordered,0),"FINITE_SOURCE_DIRECTION","clipped effective occurrence must own the actual original carrier");
                        std::size_t size=4;
                        if(normal.exact_ray)for(const auto& text:*normal.exact_ray)size=w.sum(size,text.size());
                        if(normal.unit_components)for(const auto& bound:*normal.unit_components)size=w.sum(size,w.sum(bound.lower.size(),bound.upper.size()));
                        w.record(size); // Reserve all variable text before copying the value.
                        out.uses.push_back({piece,source,normal,differentiability});
                    }
                }
            }
        }else{
            // A closed-cell source gradient is not itself a finite-face hit.
            auto hit=query_with_work(ref,point,work);if(!hit)return {std::nullopt,hit.diagnostics};
            if(hit.value->state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
            out.state=hit.value->state;
            out.diagnostics=std::move(hit.value->diagnostics);
            if(out.state==GeometryQueryState::Complete&&hit.value->location!=FacePointState::Outside){
                auto piece=ref.piece(0);auto source=piece.source(0);
                if(source.effective()){
                    auto result=source_with_work(source,point,work);if(!result)return {std::nullopt,result.diagnostics};const auto& q=*result.value;
                    if(q.state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
                    FiniteNormalValue normal;
                    auto differentiability=source_differentiability(q.smoothness);
                    if(q.domain!=Domain::Valid||q.smoothness!=Smoothness::Smooth||!q.gradient){normal.state=CertifiedNormalState::Unresolved;out.state=GeometryQueryState::Unresolved;}
                    else if(q.exact_gradient){P3 gradient;for(unsigned k=0;k<3;++k)gradient[k]=w.derived((*q.exact_gradient)[k]);normal=normal_value(geometry_internal::normalize(gradient,request,w),w);}
                    else normal=interval_normal_with_work(*q.gradient,request,w); // No fabricated exact rational ray.
                    if(normal.state==CertifiedNormalState::Unresolved)out.state=GeometryQueryState::Unresolved;
                    w.record();out.uses.push_back({piece,source,std::move(normal),differentiability});
                }
            }
        }
        if(geometry_internal::stopped(work))return success(stopped<FiniteOriginalNormalQuery>(work,before));
        w.record();
        out.owner=ref;
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=stopped<FiniteOriginalNormalQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 01:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
