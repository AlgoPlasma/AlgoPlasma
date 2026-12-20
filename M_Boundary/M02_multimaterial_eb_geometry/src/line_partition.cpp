// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/line_partition.hpp>
#include "implicit_support_detail.hpp"
#include <algorithm>
#include <set>

namespace algoplasma::geometry::implicit::detail {
struct LineData {
    LineRequest request;
    LineCompleteness completeness=LineCompleteness::Partial;
    std::vector<RestrictedSource> sources;
    std::vector<RootRecord> roots;
    std::vector<OpenInterval> intervals;
    std::vector<ZeroSpan> zero;
    std::vector<UnresolvedSpan> unresolved;
    std::vector<EndpointEvent> endpoints;
    LineConsumption consumed;
    std::vector<Diagnostic> diagnostics;
};
namespace {
int signed_value(Sign sign){return sign==Sign::Negative?-1:sign==Sign::Positive?1:0;}
struct GeneralResult { std::vector<IsolatedRoot> roots; bool zero=false; std::string unresolved; };
class GeneralAnalysis {
public:
    GeneralAnalysis(const RestrictedSource& source,LineData& data):source(source),data(data),budget(data.request.budget){}
    GeneralResult run(Bounds whole) {
        visit(whole,original_coordinate(source.binding().lower),original_coordinate(source.binding().upper),0,true);
        return std::move(result);
    }
private:
    void visit(Bounds extent,const std::string& lower,const std::string& upper,std::size_t depth,bool whole) {
        if(!result.unresolved.empty())return;
        if(data.consumed.nodes>=budget.maximum_nodes){result.unresolved="LINE_NODE_BUDGET";return;}
        charge_node();++data.consumed.nodes;
        auto range=evaluate(source,extent,data.consumed,budget.maximum_evaluations);
        rethrow_numeric_environment_failure(range.diagnostics);
        if(!range){result.unresolved=range.diagnostics.empty()?"LINE_RANGE_FAILURE":range.diagnostics.front().code;return;}
        const auto& f=*range.value;
        if(f.domain==Domain::Valid) {
            if(f.sign==Sign::Negative||f.sign==Sign::Positive)return;
            if(f.sign==Sign::Zero&&whole){result.zero=true;return;}
            if(f.smoothness==Smoothness::Smooth&&f.derivative) {
                auto derivative=(*f.derivative)[source.binding().axis];
                if(derivative.lower>0||derivative.upper<0) {
                    auto a=sign_at(source,lower,data.consumed,budget.maximum_evaluations);
                    auto b=sign_at(source,upper,data.consumed,budget.maximum_evaluations);
                    if(a!=Sign::Unresolved&&b!=Sign::Unresolved) {
                        if(a!=b||a==Sign::Zero) {
                            if(result.roots.size()>=budget.maximum_roots){result.unresolved="LINE_ROOT_BUDGET";return;}
                            charge_record();
                            RootSupport root=a==Sign::Zero?coordinate_root(lower,"certified monotone endpoint",extent):
                                b==Sign::Zero?coordinate_root(upper,"certified monotone endpoint",extent):
                                monotone_root(source,extent,signed_value(a),signed_value(b));
                            result.roots.push_back({sourced_root(std::move(root),source),std::nullopt});
                        }
                        return;
                    }
                }
            }
        }
        if(depth>=budget.maximum_depth) {
            result.unresolved=f.domain!=Domain::Valid?"LINE_ORIGINAL_DOMAIN_UNRESOLVED":"LINE_CONTACT_OR_SIGN_UNRESOLVED";return;
        }
        double midpoint=extent.lower+(extent.upper-extent.lower)/2;
        if(!(midpoint>extent.lower&&midpoint<extent.upper)){result.unresolved="LINE_ANALYSIS_PRECISION_STAGNATION";return;}
        auto middle=binary_coordinate(midpoint);
        visit({extent.lower,midpoint},lower,middle,depth+1,false);
        visit({midpoint,extent.upper},middle,upper,depth+1,false);
    }
    const RestrictedSource& source;LineData& data;const LineBudget& budget;GeneralResult result;
};
void unresolved(LineData& out,const SourceId& source,Bounds extent,const std::string& reason) {
    if(std::any_of(out.unresolved.begin(),out.unresolved.end(),[&](const auto& x){return x.source==source&&x.reason==reason;}))return;
    out.unresolved.push_back({source,extent,reason,out.consumed});
    out.diagnostics.push_back({reason,"one-dimensional request retains an unresolved coverage span",source.value});
}
RootOrder ordering(const RootRecord& a,const RootSupport& b,const RootLocation& location) {
    const auto& x=SupportAccess::get(a.support);const auto& y=SupportAccess::get(b);
    if(!x.source&&!y.source) {
        auto order=compare_roots(a.support,b);rethrow_numeric_environment_failure(order.diagnostics);return order?*order.value:RootOrder::Unresolved;
    }
    return compare_locations(a.location,location);
}
bool insert_root(LineData& out,const SourceId& source,IsolatedRoot root,Bounds extent) {
    const auto& budget=out.request.budget;
    auto steps=budget.maximum_refinement_steps;
    if(SupportAccess::get(root.support).source)
        steps=std::min(steps,(budget.maximum_evaluations-out.consumed.evaluations)/2);
    auto location=root.support.locate(relative_width(out.request.binding,budget.location_relative_bits),steps);
    rethrow_numeric_environment_failure(location.diagnostics);
    if(!location){unresolved(out,source,extent,"LINE_ROOT_LOCATION_FAILURE");return false;}
    out.consumed.evaluations+=location.value->evaluations;out.consumed.refinement_steps+=location.value->steps;
    std::size_t position=0;
    for(;position<out.roots.size();++position) {
        auto order=ordering(out.roots[position],root.support,*location.value);
        if(order==RootOrder::Equal) {
            auto& contributions=out.roots[position].sources;
            auto same=std::find_if(contributions.begin(),contributions.end(),[&](const auto& c){return c.source==source;});
            if(same==contributions.end())charge_record();
            auto merged=intersect_supports(out.roots[position].support,root.support);
            rethrow_numeric_environment_failure(merged.diagnostics);
            if(!merged){unresolved(out,source,extent,"LINE_ROOT_SCOPE_INTERSECTION_UNRESOLVED");return false;}
            out.roots[position].support=std::move(*merged.value);
            out.roots[position].location=scoped_location(std::move(out.roots[position].location),
                out.roots[position].support.uniqueness_scope(),relative_width(out.request.binding,budget.location_relative_bits));
            if(same==contributions.end())contributions.push_back({source,root.multiplicity});
            return true;
        }
        if(order==RootOrder::Greater)break;
        if(order==RootOrder::Unresolved){unresolved(out,source,extent,"LINE_ROOT_IDENTITY_UNRESOLVED");return false;}
    }
    if(out.roots.size()>=budget.maximum_roots){unresolved(out,source,extent,"LINE_ROOT_BUDGET");return false;}
    charge_record();
    out.roots.insert(out.roots.begin()+static_cast<std::ptrdiff_t>(position),
        RootRecord{0,{{source,root.multiplicity}},std::move(root.support),std::move(*location.value),false,false});
    return true;
}
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
LineCompleteness LinePartition::completeness() const noexcept{return data_->completeness;}
const LineRequest& LinePartition::request() const noexcept{return data_->request;}
const std::vector<RootRecord>& LinePartition::roots() const noexcept{return data_->roots;}
const std::vector<OpenInterval>& LinePartition::open_intervals() const noexcept{return data_->intervals;}
const std::vector<ZeroSpan>& LinePartition::zero_spans() const noexcept{return data_->zero;}
const std::vector<UnresolvedSpan>& LinePartition::unresolved_spans() const noexcept{return data_->unresolved;}
const std::vector<EndpointEvent>& LinePartition::endpoint_events() const noexcept{return data_->endpoints;}
const LineConsumption& LinePartition::consumption() const noexcept{return data_->consumed;}
const std::vector<Diagnostic>& LinePartition::diagnostics() const noexcept{return data_->diagnostics;}
Result<LinePartition> partition_line(const CheckedDefinition& definition,LineRequest request) {
    using namespace detail;
    try {
        NumericExecutionScope numeric_execution;
        if(request.sources.empty())fail("LINE_SOURCES","at least one source is required","line");
        std::set<SourceId> unique;
        auto out=std::make_shared<LineData>();out->request=std::move(request);
        for(const auto& source:out->request.sources) {
            if(!unique.insert(source).second)fail("LINE_SOURCES","duplicate requested source",source.value);
            auto restricted=restrict_source(definition,source,out->request.binding,out->request.budget);
            if(!restricted)return {std::nullopt,restricted.diagnostics};
            out->diagnostics.insert(out->diagnostics.end(),restricted.value->diagnostics().begin(),restricted.value->diagnostics().end());
            out->sources.push_back(std::move(*restricted.value));
        }
        const auto& binding=out->sources.front().binding();
        auto l=checked_decimal_bounds(binding.lower),u=checked_decimal_bounds(binding.upper);
        Bounds extent{l.lower,u.upper};
        for(const auto& source:out->sources) {
            if(source.route()==SupportRoute::GeneralInterval) {
                auto analysis=GeneralAnalysis(source,*out).run(extent);
                if(analysis.zero){charge_record();out->zero.push_back({source.source(),extent,"entire-domain interval is exactly zero and valid"});}
                for(auto& root:analysis.roots)insert_root(*out,source.source(),std::move(root),extent);
                if(!analysis.unresolved.empty())unresolved(*out,source.source(),extent,analysis.unresolved);
            } else {
                if(out->consumed.nodes>=out->request.budget.maximum_nodes){unresolved(*out,source.source(),extent,"LINE_NODE_BUDGET");continue;}
                charge_node();++out->consumed.nodes;
                auto analysis=isolate_known(source,out->consumed);
                if(analysis.zero){charge_record();out->zero.push_back({source.source(),extent,"same-AST exact polynomial or pi-phase zero"});}
                for(auto& root:analysis.roots)insert_root(*out,source.source(),std::move(root),extent);
                if(!analysis.unresolved.empty())unresolved(*out,source.source(),extent,analysis.unresolved);
            }
        }
        for(std::size_t i=0;i<out->roots.size();++i)out->roots[i].id=i;
        charge_record(2);
        auto lower=coordinate_root(original_coordinate(binding.lower),"request endpoint",extent);
        auto upper=coordinate_root(original_coordinate(binding.upper),"request endpoint",extent);
        auto lower_location=lower.locate("1",0);
        rethrow_numeric_environment_failure(lower_location.diagnostics);
        auto upper_location=upper.locate("1",0);
        rethrow_numeric_environment_failure(upper_location.diagnostics);
        if(!lower_location||!upper_location) {
            if(!lower_location)out->diagnostics.insert(out->diagnostics.end(),lower_location.diagnostics.begin(),lower_location.diagnostics.end());
            if(!upper_location)out->diagnostics.insert(out->diagnostics.end(),upper_location.diagnostics.begin(),upper_location.diagnostics.end());
            for(const auto& source:out->sources)unresolved(*out,source.source(),extent,"LINE_ENDPOINT_LOCATION_FAILURE");
        }
        for(auto& root:out->roots) {
            if(!root.support.uniqueness_scope().certified)
                for(const auto& contribution:root.sources)
                    unresolved(*out,contribution.source,extent,"LINE_ROOT_SCOPE_UNRESOLVED");
            if(!lower_location||!upper_location)continue;
            auto a=ordering(root,lower,*lower_location.value),b=ordering(root,upper,*upper_location.value);
            root.request_lower=a==RootOrder::Equal;root.request_upper=b==RootOrder::Equal;
            if(a==RootOrder::Unresolved||b==RootOrder::Unresolved)
                unresolved(*out,root.sources.front().source,extent,"LINE_ENDPOINT_IDENTITY_UNRESOLVED");
        }
        for(bool last:{false,true}) {
            charge_record();
            EndpointEvent endpoint{{last?EndpointKind::RequestUpper:EndpointKind::RequestLower,0},{}};
            auto coordinate=original_coordinate(last?binding.upper:binding.lower);
            for(const auto& source:out->sources) {
                auto s=sign_at(source,coordinate,out->consumed,out->request.budget.maximum_evaluations);
                endpoint.signs.push_back({source.source(),s,"original expression at the exact request endpoint"});
                if(s==Sign::Unresolved)unresolved(*out,source.source(),extent,"LINE_ENDPOINT_SIGN_UNRESOLVED");
            }
            out->endpoints.push_back(std::move(endpoint));
        }
        if(out->unresolved.empty()) {
            const RootSupport* previous=nullptr;EndpointRef start{EndpointKind::RequestLower,0};
            auto add_interval=[&](EndpointRef end,const RootSupport* next) {
                charge_record();
                auto point=witness(previous,next,binding,out->request.budget,out->consumed);
                if(!point){unresolved(*out,out->sources.front().source(),extent,"LINE_INTERIOR_WITNESS_UNRESOLVED");return;}
                OpenInterval interval{start,end,{}};
                for(const auto& source:out->sources) {
                    auto s=sign_at(source,*point,out->consumed,out->request.budget.maximum_evaluations);
                    bool identically_zero=std::any_of(out->zero.begin(),out->zero.end(),[&](const auto& z){return z.source==source.source();});
                    if(s==Sign::Unresolved||(s==Sign::Zero&&!identically_zero))
                        unresolved(*out,source.source(),extent,"LINE_INTERVAL_SIGN_UNRESOLVED");
                    interval.signs.push_back({source.source(),s,"complete zero-set isolation and original-expression interior sign"});
                }
                out->intervals.push_back(std::move(interval));
            };
            bool finished=false;
            for(const auto& root:out->roots) {
                EndpointRef end{EndpointKind::Root,root.id};
                if(!root.request_lower)add_interval(end,&root.support);
                start=end;previous=&root.support;
                if(root.request_upper){finished=true;break;}
            }
            if(!finished)add_interval({EndpointKind::RequestUpper,0},nullptr);
        }
        if(out->unresolved.empty())out->completeness=LineCompleteness::Complete;
        return success(LinePartition(std::move(out)));
    } catch(const Failure& e){return failure<LinePartition>(e);}
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
