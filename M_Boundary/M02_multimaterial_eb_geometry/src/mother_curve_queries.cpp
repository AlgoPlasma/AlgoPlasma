// SPDX-License-Identifier: GPL-3.0-only
#include "mother_geometry_detail.hpp"
#include "curve_view_detail.hpp"
#include "boundary_planned_detail.hpp"
#include "planar_support_detail.hpp"
#include "signed_factor_plane.hpp"
#include "section_sweep_detail.hpp"
#include "coupled_fiber_queries.hpp"
#include "convex_queries.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::P3;using geometry_internal::Q;using geometry_internal::Work;
template<class T>T accept(Result<T> r){rethrow_numeric_environment_failure(r.diagnostics);if(!r){if(r.diagnostics.empty())fail("MOTHER_QUERY_UNRESOLVED","original geometry returned no result","mother feature");const auto& e=r.diagnostics.front();fail(e.code,e.message,e.location);}return std::move(*r.value);}
bool matches_point(const std::array<BoundaryCoordinate,3>& original,const P3& point,
                   RootEquivalence& roots,Work& w,bool& unresolved){
    bool unknown=false;
    for(int axis=0;axis<3;++axis){
        const auto coordinate=BoundaryAccess::rational(w.text(point[axis]));
        const auto order=roots.compare(original[axis],coordinate);
        if(order==RootOrder::Unresolved)unknown=true;
        else if(order!=RootOrder::Equal)return false;
    }
    unresolved|=unknown;
    return !unknown;
}
AlgebraicPointSupport rational_point(const Q& u,const Q& v,Work& w){
    w.record(12);
    const auto parameter=w.text(u);
    AlgebraicRootAddress root{{w.text(-Q(u.numerator())),w.text(Q(u.denominator()))},parameter,parameter};
    AlgebraicPolynomial carrier;
    carrier.terms.push_back({0,1,"1"});
    if(v!=0)carrier.terms.push_back({0,0,w.text(-v)});
    return {std::move(carrier),std::move(root),0};
}
bool curve_interior(const CurveQuerySource& raw,int axis,const P3& p,RootEquivalence& roots,
                    Work& w,AnalysisWork& work,bool& unresolved,std::vector<Diagnostic>& diagnostics){
    if(raw.kind==CurveQueryKind::Product){
        const auto order=roots.compare(*raw.constant_coordinate,BoundaryAccess::rational(w.text(p[raw.constant_axis])));
        unresolved|=order==RootOrder::Unresolved;
        return order==RootOrder::Equal;
    }
    if(raw.kind==CurveQueryKind::Affine){
        const int local=raw.chart.axes[0]==axis?0:1;
        const auto& coefficient=raw.affine->coefficients;
        const auto first=w.mul(w.derived(coefficient[0]),p[raw.chart.axes[0]]);
        const auto second=w.mul(w.derived(coefficient[1]),p[raw.chart.axes[1]]);
        mother_require(raw.chart.axes[local]==axis,"MOTHER_CHART_PARAMETER","actual affine chart parameter required");
        return w.add(w.add(first,second),w.derived(coefficient[2]))==0;
    }
    if(raw.kind==CurveQueryKind::Algebraic){
        const auto& support=raw.algebraic->support;
        const auto& axes=support.chart().axes;
        AlgebraicJointWorkspace kernel(work,support.effective_limits());
        auto hit=kernel.classify_point(support.fragment().support(),rational_point(p[axes[0]],p[axes[1]],w));
        rethrow_numeric_environment_failure(hit.diagnostics);
        mother_check(work);
        if(!hit.value){
            unresolved=true;
            if(diagnostics.empty())diagnostics=std::move(hit.diagnostics);
            return false;
        }
        return *hit.value==JointContainment::Interior;
    }
    const auto& context=*PlanarAccess::get(*raw.ordinary).context;
    const auto fiber=context.request.axes[context.fiber];
    const auto lower=geometry_internal::decimal_number(context.request.lower[context.fiber],w);
    const auto upper=geometry_internal::decimal_number(context.request.upper[context.fiber],w);
    if(p[fiber]<lower||p[fiber]>upper)return false;
    // The exact chart trim supplies existence. The original strict monotone
    // fiber through this point has only one zero in its certified rectangle.
    mother_require(context.monotone&&context.request.axes[context.parameter]==axis&&
        (context.monotone->derivative.lower>0||context.monotone->derivative.upper<0),
        "MOTHER_CHART_FIBER_UNRESOLVED","original ordinary chart needs its strict fiber proof");
    const auto value=accept(finite_internal::original_point_with_work(context.definition,context.request.source,p,work));
    mother_check(work);
    if(value.state==GeometryQueryState::Complete&&value.domain==Domain::Valid){
        if(value.exact_value)return w.derived(*value.exact_value)==0;
        if(value.value){
            if(value.value->lower>0||value.value->upper<0)return false;
            if(value.value->lower==0&&value.value->upper==0)return true;
        }
    }
    unresolved=true;
    if(diagnostics.empty())diagnostics=value.diagnostics;
    return false;
}
bool original_curve(const BoundaryCurveRef& curve,const P3& p,RootEquivalence& roots,Work& w,AnalysisWork& work,
                    bool& unresolved,std::vector<Diagnostic>& diagnostics){
    for(const auto& chart:curve.charts()){
        charge_node();
        const auto& raw=ComplexAccess::get(chart).query;
        const auto axis=chart.parameter_axis();
        if(raw.kind==CurveQueryKind::GridEdge){
            bool on_edge=true;
            for(int a=0;a<3;++a)if(a!=axis)on_edge&=p[a]==w.derived(raw.edge->analysis.exact_fixed()[a]);
            if(!on_edge)continue;
        }else if(p[raw.chart.normal_axis]!=geometry_internal::decimal_number(raw.chart.fixed,w))continue;

        const auto parameter=BoundaryAccess::rational(w.text(p[axis]));
        const auto lo=roots.compare(parameter,chart.domain()[0]),hi=roots.compare(parameter,chart.domain()[1]);
        if(lo==RootOrder::Less||hi==RootOrder::Greater)continue;
        if(lo==RootOrder::Unresolved||hi==RootOrder::Unresolved){unresolved=true;continue;}
        if(raw.kind==CurveQueryKind::GridEdge)return true;
        if(lo==RootOrder::Equal||hi==RootOrder::Equal){
            const auto& geometry=chart.endpoints()[lo==RootOrder::Equal?0:1];
            if(matches_point(planned_coordinates(geometry),p,roots,w,unresolved))return true;
            continue;
        }
        if(curve_interior(raw,axis,p,roots,w,work,unresolved,diagnostics))return true;
    }
    return false;
}
}
Result<PiecewiseFeatureQuery> mother_feature_query(const MotherFeatureAddress& address,const P3& p,AnalysisWork& work){
    if(address.owner->section_sweep)return sweep_feature_query(address,p,work);
    if(address.owner->coupled_fiber)return fiber_feature_query(address,p,work);
    if(address.owner->envelope)return convex::feature_query(address,p,work);
    if(address.owner->adaptive)return adaptive_mother_feature_query(address,p,work);
    const auto before=work.used;PiecewiseFeatureQuery out;
    if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*address.owner;const auto& feature=c.features.at(address.feature);
        RootEquivalence roots(ComplexAccess::get(*c.source).input->comparisons,work,262144);bool unresolved=false;
        if(feature.finite.dimension==0)out.hit=matches_point(feature.point->coordinates(),p,roots,w,unresolved);
        else for(const auto& span:feature.spans)if(original_curve(c.source->curves().at(span.source_curve),p,roots,w,work,unresolved,out.diagnostics)){out.hit=true;break;}
        if(out.hit){
            unresolved=false;
            out.diagnostics.clear();
            for(auto endpoint:feature.source_ends)if(matches_point(c.source->vertices().at(endpoint).coordinates(),p,roots,w,unresolved)){out.boundary=true;unresolved=false;break;}
            w.record(4);out.position.exact=geometry_internal::point(p,w);out.position.target_reached=true;
        }
        out.state=unresolved?GeometryQueryState::Unresolved:GeometryQueryState::Complete;
        if(unresolved&&out.diagnostics.empty())out.diagnostics.push_back({"MOTHER_FEATURE_QUERY_UNRESOLVED","original finite chart did not certify this exact point","mother feature"});
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(!work.failure)return failure<PiecewiseFeatureQuery>(e);out=finite_internal::stopped<PiecewiseFeatureQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<BoundaryPosition> mother_point_position(const MotherFeatureAddress& address,const std::string& width,AnalysisWork& work){
    if(address.owner->section_sweep)return sweep_point_position(address,width,work);
    if(address.owner->coupled_fiber)return fiber_vertex_position(address,width,work);
    if(address.owner->envelope){
        const auto before=work.used;
        try{
            mother_check(work);AnalysisScope scope(work);curve_view_internal::Ledger ledger(work);auto& w=ledger.w;
            curve_view_internal::positive_width(width,w);
            auto out=convex::locate_node(*address.owner->envelope,address.feature,curve_view_internal::parameter(width,w),w);
            out.consumption=difference(work.used,before);return success(std::move(out));
        }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
        catch(const Failure& e){return failure<BoundaryPosition>(e);}
    }
    if(address.owner->adaptive){
        auto result=adaptive_mother_point_position(address,width,work);
        if(result&&address.owner->private_carrier())forget_signed_factor_carrier(*result.value);
        return result;
    }
    const auto before=work.used;
    try{
        mother_check(work);AnalysisScope scope(work);geometry_internal::Ledger ledger(work);curve_view_internal::positive_width(width,ledger.w);
        const auto& c=*address.owner;const auto& feature=c.features.at(address.feature);mother_require(feature.point.has_value(),"MOTHER_POINT_ADDRESS","actual source vertex required");
        RootEquivalence roots(ComplexAccess::get(*c.source).input->comparisons,work,262144);auto result=point_position_with_work(feature.point->coordinates(),roots,width,work);
        if(result){
            curve_view_internal::exact_position(*result.value,width,ledger.w);
            if(c.private_carrier())forget_signed_factor_carrier(*result.value);
            result.value->consumption=difference(work.used,before);
        }
        return result;
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<BoundaryPosition>(e);}
}
Result<BoundaryCurveLocation> mother_curve_position(const MotherFeatureAddress& address,std::size_t chart,const std::string* parameter,ChartEnd end,const std::string& width,AnalysisWork& work){
    const auto before=work.used;BoundaryCurveLocation out;
    try{
        mother_check(work);AnalysisScope scope(work);const auto& feature=address.owner->features.at(address.feature);
        auto view=accept(curve_view_internal::make_view_with_work(feature.finite.key,CurveViewBackend{OrderedFeatureRef(address)},work));const auto& data=CurveViewAccess::owner(view);
        auto result=curve_view_internal::query(data,chart,parameter,end,width,work);if(!result)return {std::nullopt,result.diagnostics};auto& q=*result.value;
        out.chart=chart;out.position=std::move(q.position);out.backing_piece=q.backing_piece;out.diagnostics=std::move(q.diagnostics);
        if(q.membership==ChartMembership::Outside){out.membership=CurveMembership::Outside;out.state=BoundaryCurveState::Outside;}
        else if(q.membership!=ChartMembership::Unresolved){out.membership=CurveMembership::Interior;if(data->ends)for(std::size_t i=0;i<2;++i){const auto& e=(*data->ends)[i];if(e.chart==chart&&((q.membership==ChartMembership::LowerLimit&&e.end==ChartEnd::Lower)||(q.membership==ChartMembership::UpperLimit&&e.end==ChartEnd::Upper))){out.endpoint=i;out.membership=CurveMembership::Endpoint;}}
            if(out.position&&out.position->target_reached)out.state=out.endpoint?BoundaryCurveState::Endpoint:BoundaryCurveState::Interior;
        }
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<BoundaryCurveLocation>(e);out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
}

// 2026-12-26 18:06 +0800 | Kunpeng Zhong | edit (Codex-assisted)
