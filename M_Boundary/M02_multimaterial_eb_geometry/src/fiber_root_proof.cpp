// SPDX-License-Identifier: GPL-3.0-only
#include "fiber_root_proof.hpp"
#include "ordered_root_proof.hpp"
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
template<class T>T accept(Result<T> r){
    rethrow_numeric_environment_failure(r.diagnostics);
    if(!r){const auto& e=r.diagnostics.at(0);fail(e.code,e.message,e.location);}
    return std::move(*r.value);
}
void stop(AnalysisWork& work){
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
}
std::size_t bounds_copy_cost(const FiberRootProofContext& c,geometry_internal::Work& w){
    std::size_t cost=8;
    for(unsigned axis=0;axis<3;++axis){
        cost=w.sum(cost,w.sum(c.lower[axis].size(),c.upper[axis].size()));
    }
    return cost;
}
}
AlgebraicPartition fiber_endpoint_plane(const FiberRootProofContext& c,const SourceId& source,
    const std::string& height,AnalysisWork& work){
    stop(work);AnalysisScope scope(work);geometry_internal::Ledger ledger(work);
    ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    constexpr char trace[]="original-fiber-endpoint";
    constexpr char description[]="neutral original whole-projection endpoint";
    std::size_t payload=ledger.w.sum(8,ledger.w.sum(sizeof(trace)-1,sizeof(description)-1));
    payload=ledger.w.sum(payload,ledger.w.sum(source.value.size(),height.size()));
    for(unsigned a=0;a<2;++a)payload=ledger.w.sum(payload,ledger.w.sum(c.lower[c.axes[a]].size(),c.upper[c.axes[a]].size()));
    ledger.w.record(payload);
    AlgebraicRequest r;r.budget=work.budget;r.axes=c.axes;
    for(unsigned a=0;a<2;++a){r.lower[a]=c.lower[c.axes[a]];r.upper[a]=c.upper[c.axes[a]];}
    r.planes.push_back({{trace},source,height,description});
    return accept(algebraic_with_work(c.definition,std::move(r),work));
}
void prove_fiber_root_sources(FiberRootProofContext& c,const MaterialTopologyRequest&,
    AnalysisWork& work,std::optional<int> preferred,const std::function<void()>& reserve,bool strict_endpoints){
    stop(work);AnalysisScope scope(work);geometry_internal::Ledger ledger(work);
    ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();auto& w=ledger.w;
    auto actual=accept(rule_sources_with_work(c.definition,work));
    support_internal::require(actual.complete&&actual.sources.size()==2,"ORDERED_SOURCE_COUNT_UNSUPPORTED","exactly two actual original rule sources required");
    w.record(w.product(4,SupportAccess::definition(c.definition).nodes.size()));
    auto prepared=accept(prepare(c.definition));std::vector<FunctionRange> ranges;w.record(2);
    for(const auto& source:actual.sources){
        auto range=cell_range(prepared,source,c.lower,c.upper);
        rethrow_numeric_environment_failure(range.diagnostics);stop(work);
        support_internal::require(range.domain==Domain::Valid,"ORDERED_ORIGINAL_DOMAIN","original source must be valid throughout the closed physical cell");
        support_internal::require(range.smoothness==Smoothness::Smooth&&range.derivative.has_value(),"ORDERED_SMOOTHNESS_UNRESOLVED","closed-box original smooth derivative proof required");
        ranges.push_back(std::move(range));
    }
    bool common=false;
    for(int axis=0;axis<3&&!common;++axis){
        if(preferred&&axis!=*preferred)continue;
        w.node();common=true;
        for(const auto& range:ranges){const auto d=range.derivative->at(axis);common&=d.lower>0||d.upper<0;}
        if(common)c.axis=axis;
    }
    support_internal::require(common,"ORDERED_AXIS_UNRESOLVED","no common strictly monotone original source axis was proved");
    unsigned next=0;for(int axis=0;axis<3;++axis)if(axis!=c.axis)c.axes[next++]=axis;
    if(strict_endpoints){
        w.record(4);c.endpoints.resize(2);
        for(unsigned s=0;s<2;++s)for(unsigned end=0;end<2;++end){
            stop(work);
            const auto& height=end?c.upper[c.axis]:c.lower[c.axis];
            w.record(w.sum(bounds_copy_cost(c,w),w.product(2,height.size())));
            auto lower=c.lower,upper=c.upper;
            lower[c.axis]=upper[c.axis]=height;
            auto range=cell_range(prepared,actual.sources[s],lower,upper);
            rethrow_numeric_environment_failure(range.diagnostics);stop(work);
            support_internal::require(range.domain==Domain::Valid,"ORDERED_ORIGINAL_DOMAIN","original endpoint must be valid on its complete closed projection");
            const int direction=ranges[s].derivative->at(c.axis).lower>0?1:-1;
            const auto wanted=(end?direction:-direction)>0?Sign::Positive:Sign::Negative;
            bool proved=range.value&&(wanted==Sign::Positive?range.value->lower>0:range.value->upper<0);
            auto& evidence=c.endpoints[s][end];evidence.original_range=std::move(range);
            if(!proved){
                evidence.exact_plane=fiber_endpoint_plane(c,actual.sources[s],height,work);
                rethrow_numeric_environment_failure(evidence.exact_plane->diagnostics());stop(work);
                support_internal::require(evidence.exact_plane->completeness()==LineCompleteness::Complete,"TRANSVERSE_ENDPOINT_UNSUPPORTED","single original endpoint projection proof must be complete");
                proved=ordered_plane_sign(*evidence.exact_plane,0,w)==wanted;
            }
            support_internal::require(proved,"TRANSVERSE_ENDPOINT_UNSUPPORTED","strict opposite original signs on both complete endpoint planes, including edges and corners, required");
            evidence.strict_sign=wanted;
        }
    }
    for(unsigned s=0;s<2;++s){
        stop(work);
        w.record(w.sum(bounds_copy_cost(c,w),w.sum(4,actual.sources[s].value.size())));
        CellRequest r;r.source=actual.sources[s];r.lower=c.lower;r.upper=c.upper;r.preferred_axis=c.axis;r.budget=work.budget;
        reserve();auto cell=accept(cell_with_work(c.definition,std::move(r),work));
        rethrow_numeric_environment_failure(cell.diagnostics());stop(work);
        support_internal::require(cell.completeness()==LineCompleteness::Complete&&cell.monotonicity()&&cell.monotonicity()->axis==c.axis&&cell.root_surfaces().size()==1,"ORDERED_ROOT_UNRESOLVED","each original source requires one complete root graph on the common axis");
        int increasing=cell.monotonicity()->increasing?1:-1;auto root=cell.root_surfaces()[0].support;
        w.record(w.sum(1,actual.sources[s].value.size()));
        c.sources.push_back({actual.sources[s],std::move(cell),std::move(root),increasing,std::move(ranges[s])});
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
