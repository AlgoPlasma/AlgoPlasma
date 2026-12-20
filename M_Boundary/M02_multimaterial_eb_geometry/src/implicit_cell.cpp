// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_closed_box.hpp"
#include "cartesian_cell_detail.hpp"
#include "exact_quarter_turn.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
FunctionRange evaluate_cell_range(const ::algoplasma::geometry::implicit::Prepared& prepared,const SourceId& source,const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,const CellRequest* partition) {
    auto box=decimal_box(lower,upper);if(!box){rethrow_numeric_environment_failure(box.diagnostics);fail(box.diagnostics.front().code,box.diagnostics.front().message,"cell range");}
    auto workspace=prepared.make_workspace();charge_evaluation();auto range=workspace.evaluate(source,*box.value);
    if(!range){rethrow_numeric_environment_failure(range.diagnostics);fail(range.diagnostics.front().code,range.diagnostics.front().message,"cell range");}
    if(partition&&AdaptiveGridProofs::current()){
        std::array<int,3> order{0,1,2};
        if(partition->preferred_axis)
            std::rotate(order.begin(),order.begin()+*partition->preferred_axis,order.begin()+*partition->preferred_axis+1);
        AdaptiveClosedBox(workspace,source,order).tighten(*range.value,*box.value);
    }
    return std::move(*range.value);
}
}

FunctionRange cell_range(const ::algoplasma::geometry::implicit::Prepared& prepared,const SourceId& source,const std::array<std::string,3>& lower,const std::array<std::string,3>& upper) {
    return evaluate_cell_range(prepared,source,lower,upper,nullptr);
}
FunctionRange partition_cell_range(const ::algoplasma::geometry::implicit::Prepared& prepared,const CellRequest& request){
    return evaluate_cell_range(prepared,request.source,request.lower,request.upper,&request);
}
Sign cell_sign(const CellContext& c,const std::array<std::string,3>& point,AnalysisWork& work) {
    int axis=c.monotone?c.monotone->axis:0;LineBinding binding{axis,point,c.request.lower[axis],c.request.upper[axis]};
    auto restricted=restrict_source(c.definition,c.request.source,binding,remaining_line_budget(work));
    if(!restricted){rethrow_numeric_environment_failure(restricted.diagnostics);fail(restricted.diagnostics.front().code,restricted.diagnostics.front().message,"cell point");}
    auto coordinate=original_coordinate(point[axis]);LineConsumption used;
    if(restricted.value->route()==SupportRoute::GeneralInterval) {
        // Same exact point-structure path as sign_at; the remaining interval
        // fallback uses this cell's immutable Prepared and a private Workspace.
        if(auto exact=point_structure(*restricted.value,coordinate))return sign_at(*exact,coordinate,used,remaining_resource(work,AnalysisResource::Evaluations));
        auto range=cell_range(*c.prepared,c.request.source,point,point);
        if(range.domain!=Domain::Valid)return Sign::Unresolved;
        if(range.sign!=Sign::Unresolved)return range.sign;
        std::array<Rational,3> p;
        for(int a=0;a<3;++a)p[a]=Rational(original_coordinate(point[a]));
        if(auto tight=trigonometric_point_bounds(c.definition,c.request.source,p,remaining_line_budget(work))){
            if(tight->lower>0)return Sign::Positive;
            if(tight->upper<0)return Sign::Negative;
        }
        return Sign::Unresolved;
    }
    return sign_at(*restricted.value,coordinate,used,remaining_resource(work,AnalysisResource::Evaluations));
}
RootSupport cell_root(const CellContext& c,const LineBinding& binding,Sign lower,Sign upper,AnalysisWork& work) {
    charge_line_analysis();auto budget=remaining_line_budget(work);
    if(budget.maximum_roots==0)fail("LINE_ROOT_BUDGET","one certified fiber root requires an available root record","cell root");
    auto source=restrict_source(c.definition,c.request.source,binding,budget);
    if(!source){rethrow_numeric_environment_failure(source.diagnostics);fail(source.diagnostics.front().code,source.diagnostics.front().message,"cell root");}
    rethrow_numeric_environment_failure(source.value->diagnostics());
    if(source.value->route()==SupportRoute::Unsupported) {
        if(!source.value->diagnostics().empty())fail(source.value->diagnostics().front().code,source.value->diagnostics().front().message,"cell root");
        fail("CELL_ROOT_CAPABILITY","original fiber restriction is unsupported within its limits","cell root");
    }
    charge_record();
    if(lower==Sign::Zero||upper==Sign::Zero) {
        auto endpoint=lower==Sign::Zero?binding.lower:binding.upper;
        return sourced_root(coordinate_root(original_coordinate(endpoint),"certified exact original cell endpoint",checked_decimal_bounds(endpoint)),*source.value);
    }
    if((lower!=Sign::Negative&&lower!=Sign::Positive)||(upper!=Sign::Negative&&upper!=Sign::Positive)||lower==upper)
        fail("CELL_ROOT_EXISTENCE","closed original fiber endpoint signs do not prove one root","cell root");
    if(budget.maximum_nodes==0)fail("LINE_NODE_BUDGET","fiber analysis requires an available node","cell root");
    charge_node();
    if(source.value->route()!=SupportRoute::GeneralInterval) {
        LineConsumption used;used.nodes=1;auto known=isolate_known(*source.value,used);
        if(!known.unresolved.empty())fail(known.unresolved,"original fiber isolation retains unresolved coverage","cell root");
        if(known.zero||known.roots.size()!=1)fail("CELL_ROOT_INVARIANT","strict monotonicity and complete fiber root isolation disagree","cell root");
        return known.roots.front().support;
    }
    auto a=checked_decimal_bounds(binding.lower),b=checked_decimal_bounds(binding.upper);
    return sourced_root(monotone_root(*source.value,{a.lower,b.upper},lower==Sign::Negative?-1:1,upper==Sign::Negative?-1:1),*source.value);
}

} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:43 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
