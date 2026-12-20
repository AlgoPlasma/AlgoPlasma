// SPDX-License-Identifier: GPL-3.0-only
#include "planar_support_detail.hpp"
#include <algorithm>
#include <map>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
void issue(TraceOverlayData& out,const std::string& code,const std::string& message,std::optional<TraceKey> trace={}) {
    out.completeness=LineCompleteness::Partial;
    const auto& b=out.request.traces.front().binding;
    auto lo=checked_decimal_bounds(b.lower),hi=checked_decimal_bounds(b.upper);
    out.unresolved.push_back({trace,{lo.lower,hi.upper},code});out.diagnostics.push_back({code,message,trace?trace->value:"overlay"});
}
RootOrder order(const RootSupport& a,const RootSupport& b) {
    auto result=compare_roots(a,b);
    if(!result){rethrow_numeric_environment_failure(result.diagnostics);fail(result.diagnostics.front().code,result.diagnostics.front().message,"overlay");}
    if(*result.value==RootOrder::Unresolved)fail("TRACE_ROOT_ORDER_UNRESOLVED","cannot prove common-root identity or order","overlay");
    return *result.value;
}
void build(TraceOverlayData& out,const CheckedDefinition& definition,const std::vector<std::string>& keys,
    AnalysisWork& work,const TraceKey*& active_trace) {
    if(out.request.traces.size()>work.budget.maximum_traces)fail("ANALYSIS_TRACE_BUDGET","trace role count exceeds budget","overlay");
    std::map<std::string,std::size_t> cache;
    for(std::size_t i=0;i<out.request.traces.size();++i) {
        const auto& trace=out.request.traces[i];auto found=cache.find(keys[i]);std::size_t analysis;
        active_trace=&trace.key;
        if(found==cache.end()) {
            charge_line_analysis();analysis=out.analyses.size();
            auto result=partition_line(definition,{{trace.source},trace.binding,remaining_line_budget(work)});
            if(!result){rethrow_numeric_environment_failure(result.diagnostics);fail(result.diagnostics.front().code,result.diagnostics.front().message,trace.key.value);}
            if(result.value->completeness()!=LineCompleteness::Complete){
                const auto& diagnostics=result.value->diagnostics();
                rethrow_numeric_environment_failure(diagnostics);
                const auto budget=std::find_if(diagnostics.begin(),diagnostics.end(),[](const auto& diagnostic){
                    return diagnostic.code.find("_BUDGET")!=std::string::npos;
                });
                if(budget!=diagnostics.end()){
                    issue(out,budget->code,budget->message,trace.key);
                    return;
                }
            }
            charge_record();out.analyses.push_back(std::move(*result.value));cache.emplace(keys[i],analysis);
        } else {analysis=found->second;record_cache_hit(work);}
        charge_record();out.traces.push_back({trace,analysis});
        if(out.analyses[analysis].completeness()!=LineCompleteness::Complete) {
            const auto& diagnostics=out.analyses[analysis].diagnostics();
            out.diagnostics.insert(out.diagnostics.end(),diagnostics.begin(),diagnostics.end());
            issue(out,"TRACE_ANALYSIS_PARTIAL","a required original trace is incomplete",trace.key);
        }
        if(!out.analyses[analysis].zero_spans().empty()){charge_record();out.zero.push_back(trace.key);}
    }
    active_trace=nullptr;
    if(!out.unresolved.empty())return;
    // Merge already ordered root streams. Only current stream heads are compared.
    std::vector<std::size_t> cursor(out.analyses.size(),0);
    std::vector<std::vector<std::size_t>> root_event;
    for(const auto& a:out.analyses){charge_record(a.roots().size());root_event.emplace_back(a.roots().size(),0);}
    while(true) {
        std::optional<std::size_t> best;
        for(std::size_t a=0;a<cursor.size();++a)if(cursor[a]<out.analyses[a].roots().size()) {
            if(!best||order(out.analyses[a].roots()[cursor[a]].support,out.analyses[*best].roots()[cursor[*best]].support)==RootOrder::Less)best=a;
        }
        if(!best)break;
        const auto representative=out.analyses[*best].roots()[cursor[*best]].support;
        TraceRootEvent event;event.id=out.roots.size();
        for(std::size_t a=0;a<cursor.size();++a)if(cursor[a]<out.analyses[a].roots().size()) {
            const auto& root=out.analyses[a].roots()[cursor[a]];
            if(a!=*best&&order(root.support,representative)!=RootOrder::Equal)continue;
            root_event[a][cursor[a]]=event.id;event.request_lower|=root.request_lower;event.request_upper|=root.request_upper;
            for(const auto& trace:out.traces)if(trace.analysis==a){charge_record();event.roots.push_back({trace.spec.key,root});}
            ++cursor[a];
        }
        charge_record();out.roots.push_back(std::move(event));
    }
    std::vector<EndpointRef> nodes;
    charge_record(out.roots.size());std::vector<std::size_t> root_node(out.roots.size(),0);
    charge_record();
    nodes.push_back({EndpointKind::RequestLower,0});
    for(const auto& root:out.roots) {
        if(root.request_lower){root_node[root.id]=0;nodes[0]={EndpointKind::Root,root.id};}
        else {root_node[root.id]=nodes.size();charge_record();nodes.push_back({EndpointKind::Root,root.id});}
    }
    if(out.roots.empty()||!out.roots.back().request_upper){charge_record();nodes.push_back({EndpointKind::RequestUpper,0});}
    const auto last=nodes.size()-1;
    charge_record(last);std::vector<std::vector<Sign>> interval_sign(last,std::vector<Sign>(out.traces.size(),Sign::Unresolved));
    charge_record(nodes.size());
    std::vector<std::vector<Sign>> node_sign(nodes.size(),std::vector<Sign>(out.traces.size(),Sign::Unresolved));
    auto assign=[](Sign& target,Sign value) {
        if(value==Sign::Unresolved||(target!=Sign::Unresolved&&target!=value))fail("TRACE_SIGN_CONFLICT","complete trace signs disagree at a common event or interval","overlay");
        target=value;
    };
    for(std::size_t t=0;t<out.traces.size();++t) {
        auto a=out.traces[t].analysis;const auto& source=out.analyses[a];
        auto node_for=[&](EndpointRef ref){return ref.kind==EndpointKind::RequestLower?std::size_t(0):
            ref.kind==EndpointKind::RequestUpper?last:root_node[root_event[a].at(ref.root)];};
        for(const auto& interval:source.open_intervals()) {
            auto lower=node_for(interval.lower),upper=node_for(interval.upper);auto sign=interval.signs.front().sign;
            for(std::size_t i=lower;i<upper;++i)assign(interval_sign[i][t],sign);
            for(std::size_t i=lower+1;i<upper;++i)assign(node_sign[i][t],sign);
        }
        assign(node_sign[0][t],source.endpoint_events()[0].signs.front().sign);
        assign(node_sign[last][t],source.endpoint_events()[1].signs.front().sign);
        for(std::size_t r=0;r<source.roots().size();++r)assign(node_sign[root_node[root_event[a][r]]][t],Sign::Zero);
    }
    auto signs=[&](const std::vector<Sign>& values) {
        std::vector<TraceSign> result;
        for(std::size_t t=0;t<values.size();++t){if(values[t]==Sign::Unresolved)fail("TRACE_SIGN_UNRESOLVED","a complete overlay must account for every trace sign","overlay");result.push_back({out.traces[t].spec.key,values[t]});}
        return result;
    };
    for(std::size_t i=0;i<last;++i){charge_record();out.intervals.push_back({nodes[i],nodes[i+1],signs(interval_sign[i])});}
    for(auto& root:out.roots)root.signs=signs(node_sign[root_node[root.id]]);
    charge_record(2);out.endpoints={{{nodes.front()},signs(node_sign.front())},{{nodes.back()},signs(node_sign.back())}};
    out.completeness=LineCompleteness::Complete;
}
}
Result<TraceOverlay> overlay_with_work(const CheckedDefinition& definition,TraceOverlayRequest request,AnalysisWork& work) {
    try {
        if(request.traces.empty()||request.traces.size()>Limits::declarations)fail("TRACE_REQUEST","requires a nonempty bounded trace list","overlay");
        std::set<TraceKey> unique;std::vector<std::string> keys;const auto& first=request.traces.front().binding;
        for(const auto& t:request.traces) {
            if(t.key.value.empty()||!unique.insert(t.key).second)fail("TRACE_KEY","trace keys must be nonempty and unique","overlay");
            keys.push_back(binding_identity(definition,t));
            if(t.binding.axis!=first.axis||!same_coordinate(t.binding.lower,first.lower)||!same_coordinate(t.binding.upper,first.upper))
                fail("TRACE_COMMON_DOMAIN","trace axes and exact intervals must agree","overlay");
        }
        auto out=std::make_shared<TraceOverlayData>();out->request=std::move(request);auto before=work.used;AnalysisScope scope(work);
        const TraceKey* active_trace=nullptr;
        try {build(*out,definition,keys,work,active_trace);}catch(const Failure& e){
            if(is_numeric_environment_failure(e.diagnostic))throw;
            const auto& reason=e.diagnostic;
            const auto role=active_trace&&reason.code.find("_BUDGET")!=std::string::npos?std::optional(*active_trace):std::nullopt;
            issue(*out,reason.code,reason.message,role);
        }
        if(work.failure)issue(*out,work.failure->code,work.failure->message);
        out->used=difference(work.used,before);return success(PlanarAccess::overlay(std::move(out)));
    }catch(const Failure& e){return failure<TraceOverlay>(e);}
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
LineCompleteness TraceOverlay::completeness() const noexcept{return data_->completeness;}
const TraceOverlayRequest& TraceOverlay::request() const noexcept{return data_->request;}
const std::vector<TraceEntry>& TraceOverlay::traces() const noexcept{return data_->traces;}
const std::vector<LinePartition>& TraceOverlay::analyses() const noexcept{return data_->analyses;}
const std::vector<TraceRootEvent>& TraceOverlay::roots() const noexcept{return data_->roots;}
const std::vector<TraceInterval>& TraceOverlay::open_intervals() const noexcept{return data_->intervals;}
const std::vector<TraceEndpointEvent>& TraceOverlay::endpoint_events() const noexcept{return data_->endpoints;}
const std::vector<TraceKey>& TraceOverlay::zero_traces() const noexcept{return data_->zero;}
const std::vector<TraceUnresolved>& TraceOverlay::unresolved_spans() const noexcept{return data_->unresolved;}
const AnalysisConsumption& TraceOverlay::consumption() const noexcept{return data_->used;}
const std::vector<Diagnostic>& TraceOverlay::diagnostics() const noexcept{return data_->diagnostics;}
Result<TraceOverlay> overlay_traces(const CheckedDefinition& d,TraceOverlayRequest r){detail::AnalysisWork work{r.budget,{}};return detail::overlay_with_work(d,std::move(r),work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
