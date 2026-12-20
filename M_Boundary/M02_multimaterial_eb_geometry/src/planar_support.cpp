// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_closed_box.hpp"
#include "planar_support_detail.hpp"
#include "root_budget_detail.hpp"
#include <sstream>
namespace algoplasma::geometry::implicit::detail {
int compare_parameters(const std::string& a,const std::string& b) {
    auto x=original_rational(a,4096),y=original_rational(b,4096);return x<y?-1:x>y?1:0;
}
bool same_coordinate(const std::string& a,const std::string& b){return compare_parameters(a,b)==0;}
RootOrder compare_parameter_root(const std::string& decimal,const RootSupport& root,const RootLocation* known) {
    auto q=original_rational(decimal,4096);
    if(known) {
        Rational lower(known->lower),upper(known->upper);
        if(q<lower){charge_comparison();return RootOrder::Less;}
        if(q>upper){charge_comparison();return RootOrder::Greater;}
        if(q==lower&&q==upper){charge_comparison();return RootOrder::Equal;}
    }
    auto scalar=rational_root(q,"query parameter",outward(q,q));
    auto order=compare_roots(scalar,root);
    if(!order){rethrow_numeric_environment_failure(order.diagnostics);fail(order.diagnostics.front().code,order.diagnostics.front().message,"parameter");}
    return *order.value;
}
std::string binding_identity(const CheckedDefinition& d,const TraceSpec& t) {
    const auto& b=t.binding;
    if(b.axis<0||b.axis>2)fail("TRACE_AXIS","trace axis must be 0, 1 or 2",t.key.value);
    if(compare_parameters(b.lower,b.upper)>=0)fail("TRACE_INTERVAL","trace requires positive exact interval length",t.key.value);
    bool declared=false;for(const auto& f:d.input().functions)declared|=f.id==t.source;
    if(!declared)fail("TRACE_SOURCE","trace source is not declared",t.key.value);
    std::ostringstream key;key<<t.source.value.size()<<':'<<t.source.value<<':'<<b.axis;
    for(int i=0;i<3;++i)if(i!=b.axis)key<<':'<<original_coordinate(b.fixed[i]);
    key<<':'<<original_coordinate(b.lower)<<':'<<original_coordinate(b.upper);
    if(cylindrical_coordinates(d.input().coordinates)&&original_rational(b.axis==0?b.lower:b.fixed[0],4096)<0)
        fail("TRACE_RADIUS","trace source radius must be nonnegative",t.key.value);
    return key.str();
}
std::pair<int,bool> edge_coordinate(RectangleEdge edge) {
    auto e=static_cast<int>(edge);return {e/2,e%2!=0};
}
TraceSpec boundary_spec(const PlanarRequest& r,RectangleEdge edge) {
    auto [fixed,upper]=edge_coordinate(edge);int active=1-fixed;
    LineBinding b;b.axis=r.axes[active];b.lower=r.lower[active];b.upper=r.upper[active];
    int third=3-r.axes[0]-r.axes[1];b.fixed[third]=r.fixed;b.fixed[r.axes[fixed]]=upper?r.upper[fixed]:r.lower[fixed];
    auto role="edge_"+std::to_string(static_cast<int>(edge));return {{role},r.source,b,role};
}
void validate_planar(const CheckedDefinition& d,const PlanarRequest& r) {
    if(r.axes[0]<0||r.axes[0]>2||r.axes[1]<0||r.axes[1]>2||r.axes[0]==r.axes[1])fail("PLANAR_AXES","requires two distinct source axes","plane");
    if(r.preferred_fiber<0||r.preferred_fiber>1)fail("PLANAR_DIRECTION","preferred fiber is a request-local index 0 or 1","plane");
    for(int i=0;i<2;++i)if(compare_parameters(r.lower[i],r.upper[i])>=0)fail("PLANAR_INTERVAL","both original intervals must have positive exact length","plane");
    original_rational(r.fixed,4096);binding_identity(d,boundary_spec(r,RectangleEdge::FirstLower));
    binding_identity(d,boundary_spec(r,RectangleEdge::FirstUpper));
}
FunctionRange planar_range(const CheckedDefinition& d,const PlanarRequest& r) {
    return planar_range(d,r,PlaneProof::Domain);
}
FunctionRange planar_range(const CheckedDefinition& d,const PlanarRequest& r,PlaneProof use) {
    Box box;auto fixed=checked_decimal_bounds(r.fixed);int third=3-r.axes[0]-r.axes[1];box[third]=fixed;
    for(int i=0;i<2;++i){auto l=checked_decimal_bounds(r.lower[i]),u=checked_decimal_bounds(r.upper[i]);box[r.axes[i]]={l.lower,u.upper};}
    auto prepared=prepare(d);if(!prepared){rethrow_numeric_environment_failure(prepared.diagnostics);fail(prepared.diagnostics.front().code,prepared.diagnostics.front().message,"plane");}
    auto workspace=prepared.value->make_workspace();charge_evaluation();auto range=workspace.evaluate(r.source,box);
    if(!range){rethrow_numeric_environment_failure(range.diagnostics);fail(range.diagnostics.front().code,range.diagnostics.front().message,"plane");}
    if(use!=PlaneProof::Domain&&AdaptiveGridProofs::current()){
        const std::array<int,3> order{r.axes[r.preferred_fiber],r.axes[1-r.preferred_fiber],-1};
        AdaptiveClosedBox(workspace,r.source,order).tighten(*range.value,box,use==PlaneProof::Monotonicity);
    }
    return std::move(*range.value);
}
int parameter_endpoint(const PlanarContext& c,const std::string& parameter,EndpointRef endpoint) {
    if(endpoint.kind==EndpointKind::RequestLower)return compare_parameters(parameter,c.request.lower[c.parameter]);
    if(endpoint.kind==EndpointKind::RequestUpper)return compare_parameters(parameter,c.request.upper[c.parameter]);
    const auto& root=c.overlay->roots().at(endpoint.root).roots.front().root;
    auto order=compare_parameter_root(parameter,root.support,&root.location);
    if(order==RootOrder::Unresolved)return 2;
    return order==RootOrder::Less?-1:order==RootOrder::Greater?1:0;
}
int projection_membership(const PlanarContext& c,const ProjectionComponent& p,const std::string& parameter) {
    int lower=parameter_endpoint(c,parameter,p.lower),upper=parameter_endpoint(c,parameter,p.upper);
    if(lower==2||upper==2)return 2;
    if(lower<0||upper>0)return -1;
    return lower==0||upper==0?0:1;
}
Sign planar_point_sign(const PlanarContext& c,const std::array<std::string,2>& point,AnalysisWork& work) {
    LineBinding b;b.axis=c.request.axes[c.fiber];b.lower=c.request.lower[c.fiber];b.upper=c.request.upper[c.fiber];
    b.fixed[c.request.axes[c.parameter]]=point[c.parameter];b.fixed[3-c.request.axes[0]-c.request.axes[1]]=c.request.fixed;
    auto budget=remaining_line_budget(work);
    auto source=restrict_source(c.definition,c.request.source,b,budget);
    if(!source){rethrow_numeric_environment_failure(source.diagnostics);fail(source.diagnostics.front().code,source.diagnostics.front().message,"point");}
    LineConsumption consumed;auto sign=sign_at(*source.value,original_coordinate(point[c.fiber]),consumed,budget.maximum_evaluations);
    if(sign==Sign::Unresolved&&budget.maximum_evaluations==0) {
        if(remaining_resource(work,AnalysisResource::Evaluations)==0)fail_analysis_budget("ANALYSIS_EVALUATION_BUDGET");
        fail("LINE_EVALUATION_BUDGET","point evaluation requires an available child engine call","point");
    }
    return sign;
}
RootSupport fiber_root(const PlanarContext& c,const std::string& parameter,AnalysisWork& work) {
    LineBinding b;b.axis=c.request.axes[c.fiber];b.lower=c.request.lower[c.fiber];b.upper=c.request.upper[c.fiber];
    b.fixed[c.request.axes[c.parameter]]=parameter;b.fixed[3-c.request.axes[0]-c.request.axes[1]]=c.request.fixed;
    auto source=restrict_source(c.definition,c.request.source,b,work.budget.line);
    if(!source){rethrow_numeric_environment_failure(source.diagnostics);fail(source.diagnostics.front().code,source.diagnostics.front().message,"fiber");}
    auto lo=checked_decimal_bounds(b.lower),hi=checked_decimal_bounds(b.upper);bool increasing=c.monotone->increasing;
    // Existence is inherited from the complete trim domain; strict monotonicity
    // is inherited from the whole rectangle, not inferred from a contraction.
    return sourced_root(monotone_root(*source.value,{lo.lower,hi.upper},increasing?-1:1,increasing?1:-1),*source.value);
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
std::size_t CurveSupport::id() const noexcept{return data_->id;}
int CurveSupport::parameter_axis() const noexcept{return data_->context->request.axes[data_->context->parameter];}
int CurveSupport::fiber_axis() const noexcept{return data_->context->request.axes[data_->context->fiber];}
const ProjectionComponent& CurveSupport::projection() const noexcept{return data_->projection;}
Result<CurveQuery> detail::curve_query_with_work(const CurveSupport& curve,const std::string& parameter,const std::string& width,AnalysisWork& work) {
    using namespace detail;
    try {
        original_rational(parameter,4096);const auto& data=PlanarAccess::get(curve);auto before=work.used;AnalysisScope scope(work);CurveQuery out;
        try {
            int membership=projection_membership(*data.context,data.projection,parameter);
            if(membership<0)out.state=CurveQueryState::OutsideTrim;
            else if(membership==0)out.state=CurveQueryState::BoundaryParameter;
            else if(membership==1) {
                // Trim membership has its own parent work. The new fiber's
                // child evaluation allowance starts before root construction.
                const auto fiber_evaluation_start=work.used.evaluations;
                charge_record();out.root=fiber_root(*data.context,parameter,work);
                const auto& root_scope=out.root->uniqueness_scope();
                out.location=RootLocation{root_scope.enclosure,root_scope.lower,root_scope.upper,false,0,0,{}};
                auto allowance=root_location_allowance(*out.root,fiber_evaluation_start,work);
                auto location=out.root->locate(width,allowance.steps);
                if(location){
                    out.location=std::move(*location.value);out.state=out.location->target_reached?CurveQueryState::InteriorRoot:CurveQueryState::Unresolved;out.diagnostics=out.location->diagnostics;
                    if(!out.location->target_reached) {
                        if(allowance.line_evaluation_limited)out.diagnostics.push_back({"LINE_EVALUATION_BUDGET","remaining fiber evaluation allowance cannot support the requested general-root refinement","curve"});
                        if(allowance.parent_evaluation_limited)out.diagnostics.push_back({"ANALYSIS_EVALUATION_BUDGET","remaining parent evaluation allowance cannot support the requested general-root refinement","curve"});
                    }
                } else out.diagnostics=location.diagnostics;
            } else out.diagnostics.push_back({"CURVE_PARAMETER_UNRESOLVED","cannot establish exact trim membership","curve"});
        }catch(const Failure& e){out.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));
    }catch(const Failure& e){return failure<CurveQuery>(e);}
}
Result<CurveQuery> CurveSupport::locate_at(const std::string& parameter,const std::string& width,const AnalysisBudget& budget) const {detail::AnalysisWork work{budget,{}};return detail::curve_query_with_work(*this,parameter,width,work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
