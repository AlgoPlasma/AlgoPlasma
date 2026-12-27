// SPDX-License-Identifier: GPL-3.0-only
#include "analysis_batch.hpp"
#include "analysis_budget_detail.hpp"
#include "shared_analysis_budget.hpp"
#include "implicit_detail.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
thread_local AnalysisWork* current=nullptr;
constexpr AnalysisResource resources[]={AnalysisResource::Nodes,AnalysisResource::Evaluations,AnalysisResource::Records,
    AnalysisResource::Comparisons,AnalysisResource::Locations,AnalysisResource::Refinements,AnalysisResource::Traces,AnalysisResource::CacheHits};
void charge(AnalysisWork& work,AnalysisResource resource,std::size_t count) {
    auto& used=analysis_counter(work.used,resource);
    const char* code=nullptr;
    const bool local_overflow=count>std::numeric_limits<std::size_t>::max()-used;
    // The gate preserves its first reason even if this later local operation
    // would also overflow. Its total includes every valid local increment.
    if(work.shared)code=work.shared->reserve(resource,count);
    else if(local_overflow)code=resource_failure_code(resource);
    else {
        auto limit=resource_limit(work.budget,resource);
        if(used>limit||count>limit-used)code=resource_failure_code(resource);
    }
    if(code) {
        work.failure=analysis_failure_diagnostic(code);
        // A shared phase latches one canonical diagnostic for every worker.
        // Only a serial ledger knows the exact rejected increment here.
        if(!work.shared)
            work.failure->message+=" (used="+std::to_string(used)+", requested="+std::to_string(count)+
                ", limit="+std::to_string(resource_limit(work.budget,resource))+")";
        fail(work.failure->code,work.failure->message,work.failure->location);
    }
    if(local_overflow)fail("ANALYSIS_PHASE_ACCOUNTING","local counter exceeds its shared total","analysis");
    used+=count;
}
void charge(AnalysisResource resource,std::size_t count=1){if(current)charge(*current,resource,count);}
}
std::size_t& analysis_counter(AnalysisConsumption& used,AnalysisResource resource) noexcept {
    switch(resource) {
    case AnalysisResource::Nodes:return used.nodes;
    case AnalysisResource::Evaluations:return used.evaluations;
    case AnalysisResource::Records:return used.records;
    case AnalysisResource::Comparisons:return used.comparisons;
    case AnalysisResource::Locations:return used.location_calls;
    case AnalysisResource::Refinements:return used.refinement_steps;
    case AnalysisResource::Traces:return used.line_analyses;
    case AnalysisResource::CacheHits:return used.cache_hits;
    }
    std::terminate();
}
std::size_t resource_limit(const AnalysisBudget& budget,AnalysisResource resource) noexcept {
    switch(resource) {
    case AnalysisResource::Nodes:return budget.maximum_nodes;
    case AnalysisResource::Evaluations:return budget.maximum_evaluations;
    case AnalysisResource::Records:return budget.maximum_records;
    case AnalysisResource::Comparisons:return budget.maximum_comparisons;
    case AnalysisResource::Locations:return budget.maximum_location_calls;
    case AnalysisResource::Refinements:return budget.maximum_refinement_steps;
    case AnalysisResource::Traces:return budget.maximum_traces;
    case AnalysisResource::CacheHits:return std::numeric_limits<std::size_t>::max();
    }
    std::terminate();
}
const char* resource_failure_code(AnalysisResource resource) noexcept {
    switch(resource) {
    case AnalysisResource::Nodes:return "ANALYSIS_NODE_BUDGET";
    case AnalysisResource::Evaluations:return "ANALYSIS_EVALUATION_BUDGET";
    case AnalysisResource::Records:return "ANALYSIS_RECORD_BUDGET";
    case AnalysisResource::Comparisons:return "ANALYSIS_COMPARISON_BUDGET";
    case AnalysisResource::Locations:return "ANALYSIS_LOCATION_BUDGET";
    case AnalysisResource::Refinements:return "ANALYSIS_REFINEMENT_BUDGET";
    case AnalysisResource::Traces:return "ANALYSIS_TRACE_BUDGET";
    case AnalysisResource::CacheHits:return "ANALYSIS_CACHE_OVERFLOW";
    }
    std::terminate();
}
Diagnostic analysis_failure_diagnostic(const char* code) {
    struct Description {const char* code;const char* message;const char* location;};
    static constexpr Description descriptions[]={
        {"ANALYSIS_NODE_BUDGET","shared analysis work budget exhausted","analysis"},
        {"ANALYSIS_EVALUATION_BUDGET","shared analysis work budget exhausted","analysis"},
        {"ANALYSIS_RECORD_BUDGET","shared analysis work budget exhausted","analysis"},
        {"ANALYSIS_COMPARISON_BUDGET","shared analysis work budget exhausted","analysis"},
        {"ANALYSIS_LOCATION_BUDGET","shared analysis work budget exhausted","analysis"},
        {"ANALYSIS_REFINEMENT_BUDGET","shared analysis work budget exhausted","analysis"},
        {"ANALYSIS_TRACE_BUDGET","shared analysis work budget exhausted","analysis"},
        {"ANALYSIS_CACHE_OVERFLOW","cache hit counter overflow","analysis"},
        {"FACE_PATCH_BUDGET","strict patch count exceeds the assembly limit","face"},
        {"TOPOLOGY_PIECE_BUDGET","single-source owning quota before materialization","single-source material quota"},
        {"TOPOLOGY_SOURCE_BINDING_BUDGET","single-source owning quota before materialization","single-source material quota"}
    };
    for(const auto& d:descriptions)if(code&&std::strcmp(code,d.code)==0)return {d.code,d.message,d.location};
    // Only static codes emitted by this private gate are valid here.
    std::terminate();
}
[[noreturn]] void fail_analysis_budget(const char* code) {
    const auto d=analysis_failure_diagnostic(code);fail(d.code,d.message,d.location);
}
AnalysisScope::AnalysisScope(AnalysisWork& w):previous(current){current=&w;}
AnalysisScope::~AnalysisScope(){current=previous;}
const AnalysisWork* current_analysis_work() noexcept{return current;}
void charge_node(){charge(AnalysisResource::Nodes);}
void charge_analysis_batch(AnalysisWork& work,std::size_t nodes,std::size_t comparisons){
    charge(work,AnalysisResource::Nodes,nodes);
    charge(work,AnalysisResource::Comparisons,comparisons);
}
void charge_evaluation(){charge(AnalysisResource::Evaluations);}
void charge_comparison(){charge(AnalysisResource::Comparisons);}
void charge_location(){charge(AnalysisResource::Locations);}
void charge_refinement(){charge(AnalysisResource::Refinements);}
void charge_record(std::size_t n){charge(AnalysisResource::Records,n);}
void charge_line_analysis(){charge(AnalysisResource::Traces);}
void record_cache_hit(AnalysisWork& work,std::size_t count){charge(work,AnalysisResource::CacheHits,count);}
std::size_t remaining_resource(const AnalysisWork& work,AnalysisResource resource) {
    if(work.shared)return work.shared->remaining(resource);
    auto used=work.used;auto count=analysis_counter(used,resource);auto limit=resource_limit(work.budget,resource);
    return count>=limit?0:limit-count;
}
std::size_t refinement_limit(std::size_t requested) {
    return current?std::min(requested,current->budget.line.maximum_refinement_steps):requested;
}
bool equal_consumption(const AnalysisConsumption& a,const AnalysisConsumption& b) noexcept {
    auto x=a,y=b;
    for(auto resource:resources)if(analysis_counter(x,resource)!=analysis_counter(y,resource))return false;
    return true;
}
void add_consumption(AnalysisConsumption& a,const AnalysisConsumption& b) {
    auto copy=b;
    for(auto resource:resources)if(analysis_counter(copy,resource)>std::numeric_limits<std::size_t>::max()-analysis_counter(a,resource))
        fail("ANALYSIS_COUNT_OVERFLOW","analysis consumption sum overflows size_t","analysis");
    for(auto resource:resources)analysis_counter(a,resource)+=analysis_counter(copy,resource);
}
AnalysisConsumption difference(const AnalysisConsumption& a,const AnalysisConsumption& b) {
    auto result=a,copy=b;
    for(auto resource:resources) {
        if(analysis_counter(result,resource)<analysis_counter(copy,resource))fail("ANALYSIS_COUNT_UNDERFLOW","analysis consumption is not monotone","analysis");
        analysis_counter(result,resource)-=analysis_counter(copy,resource);
    }
    return result;
}
LineBudget remaining_line_budget(const AnalysisWork& w) {
    auto b=w.budget.line;
    b.maximum_nodes=std::min(b.maximum_nodes,remaining_resource(w,AnalysisResource::Nodes));
    b.maximum_evaluations=std::min(b.maximum_evaluations,remaining_resource(w,AnalysisResource::Evaluations));
    return b;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 16:49 +0800 | Kunpeng Zhong | edit (Codex-assisted)
