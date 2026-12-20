// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_location.hpp"
#include <iterator>
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Q;using geometry_internal::Work;
Q width_value(const std::string& width,Work& w){auto q=geometry_internal::decimal_number(width,w);if(q<=0)support_internal::reject("TRANSVERSE_WIDTH","positive finite-decimal width required");return q;}
}
namespace {
struct LiftAttempt {BoundaryPosition position;bool terminal_unresolved=false;};
LiftAttempt lift_attempt(const TransverseContext& c,std::size_t index,AlgebraicPosition local,
    const std::string& width,AnalysisWork& work,Work& w){
    BoundaryPosition out;out.diagnostics=std::move(local.diagnostics);if(local.lower[0].empty()||local.lower[1].empty())return {std::move(out),false};
    const auto target=width_value(width,w);const auto& chart=c.charts.at(index);auto axes=chart.partition.request().axes;
    std::array<root_relation::Interval,3> physical;
    for(unsigned a=0;a<2;++a)physical[axes[a]]={w.derived(local.lower[a]),w.derived(local.upper[a])};
    if(auto plane=std::get_if<TransversePhysicalEmbedding>(&chart.embedding)){
        auto fixed=geometry_internal::decimal_number(plane->chart.fixed,w);physical[plane->chart.normal_axis]={fixed,fixed};
    }else{
        const auto& lift=std::get<TransverseRootEmbedding>(chart.embedding);const auto& source=c.proof->algebra[lift.source];
        physical[c.proof->axis]={Q(0),Q(0)};RootRelationLimits limits;root_relation::Algebra algebra(limits,w);
        root_relation::Interval numerator,denominator;
        try{
            numerator=root_relation::evaluate(source.constant,physical,algebra);
            denominator=root_relation::evaluate(source.coefficient,physical,algebra);
            numerator={algebra.negate(numerator.upper),algebra.negate(numerator.lower)};
            auto root=root_relation::quotient(numerator,denominator,algebra);
            if(!root){out.diagnostics.push_back({"TRANSVERSE_LIFT_UNRESOLVED","current exact projection enclosure cannot yet separate the original nonzero fiber coefficient","transverse location"});return {std::move(out),false};}
            physical[c.proof->axis]=std::move(*root);
        }catch(const root_relation::NonCertificate& e){
            if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
            out.diagnostics.push_back(e.diagnostic);
            return {std::move(out),true};
        }
    }
    std::array<RationalInterval,3> bounds;out.target_reached=true;
    for(unsigned axis=0;axis<3;++axis){
        const auto& value=physical[axis];w.comparison();support_internal::require(value.lower<=value.upper,"TRANSVERSE_LOCATION_BOUNDS","reliable exact physical bounds must be ordered");
        out.target_reached&=w.add(value.upper,-value.lower)<=target;
        auto lo=w.text(value.lower),hi=w.text(value.upper);w.record(w.sum(4,w.sum(lo.size(),hi.size())));bounds[axis]={std::move(lo),std::move(hi)};
        if(value.lower==value.upper)out.exact[axis]=w.text(value.lower);
        Rational l,h;mpq_set(l.get_mp(),value.lower.mpq());mpq_set(h.get_mp(),value.upper.mpq());out.enclosure[axis]=outward(l,h);
    }
    out.exact_bounds=std::move(bounds);return {std::move(out),false};
}
}
BoundaryPosition transverse_position(const TransverseContext& c,std::size_t index,AlgebraicPosition local,
    const std::string& width,AnalysisWork& work,Work& w){
    return lift_attempt(c,index,std::move(local),width,work,w).position;
}
std::optional<BoundaryPosition> transverse_locate_point(const TransverseContext& c,std::size_t chart,
    const AlgebraicPointSupport& point,const std::string& width,AnalysisWork& work,Work& w,std::vector<Diagnostic>& diagnostics){
    if(geometry_internal::stopped(work))return {};
    auto current=width_value(width,w);AlgebraicJointWorkspace kernel(work,c.charts.at(chart).partition.request());std::optional<BoundaryPosition> best;
    auto unresolved=[&](std::vector<Diagnostic> reasons){
        diagnostics.insert(diagnostics.end(),std::make_move_iterator(reasons.begin()),std::make_move_iterator(reasons.end()));
        if(best){best->target_reached=false;best->diagnostics=diagnostics;}
        return std::move(best);
    };
    std::vector<Diagnostic> latest;
    for(unsigned step=0;step<64;++step){
        if(geometry_internal::stopped(work))return unresolved(work.failure?std::vector<Diagnostic>{*work.failure}:std::vector<Diagnostic>{});
        charge_refinement();
        auto token=finite_internal::exact_decimal(current,w);
        if(!token)return unresolved({{"TRANSVERSE_LOCATION_UNRESOLVED","bounded exact decimal refinement width unavailable","transverse location"}});
        auto local=transverse_accept(kernel.locate_point(point,*token));
        if(local.lower[0].empty())return unresolved(std::move(local.diagnostics));
        auto attempt=lift_attempt(c,chart,std::move(local),width,work,w);
        auto& value=attempt.position;
        if(attempt.terminal_unresolved)return unresolved(std::move(value.diagnostics));
        if(value.exact_bounds){best=std::move(value);if(best->target_reached)return best;}
        else latest=std::move(value.diagnostics);
        current=w.div(current,Q(4));
    }
    latest.push_back({"TRANSVERSE_LOCATION_UNRESOLVED","bounded physical three-axis refinement did not reach the requested width","transverse location"});return unresolved(std::move(latest));
}
Result<BoundaryPosition> transverse_point_position(const TransverseFeatureAddress& ref,const std::string& width,AnalysisWork& work){
    const auto before=work.used;BoundaryPosition out;
    if(geometry_internal::stopped(work)){if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);const auto& feature=ref.owner->features.at(ref.feature);
        support_internal::require(feature.finite.dimension==0&&!feature.points.empty(),"TRANSVERSE_POINT_QUERY","actual owning original vertex required");
        const auto& origin=feature.points.front();const auto& point=*ref.owner->charts[origin.chart].partition.supports()[origin.stratum].point;
        auto location=transverse_locate_point(*ref.owner,origin.chart,point,width,work,ledger.w,out.diagnostics);if(location)out=std::move(*location);
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<BoundaryPosition>(e);out.diagnostics.push_back(*work.failure);out.consumption=difference(work.used,before);return success(std::move(out));}
}
Result<BoundaryCurveLocation> transverse_curve_position(const TransverseFeatureAddress& ref,std::size_t index,
    const std::string& parameter,const std::string& width,AnalysisWork& work){
    const auto before=work.used;BoundaryCurveLocation out;out.chart=index;out.backing_piece=0;
    if(geometry_internal::stopped(work)){if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& feature=c.features.at(ref.feature);
        support_internal::require(feature.finite.dimension==1&&index<feature.arcs.size(),"TRANSVERSE_CURVE_CHART","actual complete curve chart index required");
        const auto& origin=feature.arcs[index];const auto& chart=c.charts[origin.native.chart];const auto& trim=origin.trim;const auto local=trim.vertical?1:0;
        auto value=geometry_internal::decimal_number(parameter,w);auto address=transverse_rational_root(value,w);AlgebraicJointWorkspace kernel(work,chart.partition.request());
        const auto lower=transverse_accept(kernel.compare_coordinate_to_root(trim.endpoints[0],local,address)),upper=transverse_accept(kernel.compare_coordinate_to_root(trim.endpoints[1],local,address));
        if(lower>0||upper<0){out.membership=CurveMembership::Outside;out.state=BoundaryCurveState::Outside;out.consumption=difference(work.used,before);return success(std::move(out));}
        std::optional<unsigned> endpoint;if(!lower)endpoint=0;else if(!upper)endpoint=1;
        std::optional<unsigned> whole;
        if(endpoint&&!feature.closed){if(index==0&&*endpoint==(origin.parameter_direction>0?0u:1u))whole=0;if(index+1==feature.arcs.size()&&*endpoint==(origin.parameter_direction>0?1u:0u))whole=1;}
        out.membership=whole?CurveMembership::Endpoint:CurveMembership::Interior;out.endpoint=whole;
        std::optional<AlgebraicPointSupport> point;
        if(endpoint){w.record(transverse_copy_cost(trim.endpoints[*endpoint],w));point=trim.endpoints[*endpoint];}
        else point=transverse_accept(kernel.point_on_arc_at_parameter(trim,w.text(value)));
        out.position=transverse_locate_point(c,origin.native.chart,*point,width,work,w,out.diagnostics);
        out.state=out.position&&out.position->target_reached?(whole?BoundaryCurveState::Endpoint:BoundaryCurveState::Interior):BoundaryCurveState::Unresolved;
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<BoundaryCurveLocation>(e);out.diagnostics.push_back(*work.failure);out.consumption=difference(work.used,before);return success(std::move(out));}
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
