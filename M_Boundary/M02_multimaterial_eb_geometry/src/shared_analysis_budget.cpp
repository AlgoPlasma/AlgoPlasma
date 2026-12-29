// SPDX-License-Identifier: GPL-3.0-only
#include "shared_analysis_budget.hpp"
#include "implicit_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
constexpr AnalysisResource resources[]={AnalysisResource::Nodes,AnalysisResource::Evaluations,AnalysisResource::Records,
    AnalysisResource::Comparisons,AnalysisResource::Locations,AnalysisResource::Refinements,AnalysisResource::Traces,AnalysisResource::CacheHits};
}
const char* owning_quota_failure_code(SharedOwningQuota kind) noexcept {
    switch(kind){
    case SharedOwningQuota::Pieces:return "TOPOLOGY_PIECE_BUDGET";
    case SharedOwningQuota::SourceBindings:return "TOPOLOGY_SOURCE_BINDING_BUDGET";
    }
    std::terminate();
}
SharedAnalysisBudget::SharedAnalysisBudget(const AnalysisWork& parent,std::size_t patches)
    :budget_(parent.budget),prefix_(parent.used),used_(parent.used),maximum_patches_(patches) {
    if(parent.shared)fail("ANALYSIS_NESTED_PHASE","a phase cannot create another shared gate","analysis phase");
    for(auto resource:resources)if(analysis_counter(used_,resource)>resource_limit(budget_,resource))
        fail("ANALYSIS_PREFIX_BUDGET","parent prefix already exceeds its original limit","analysis phase");
}
const char* SharedAnalysisBudget::reserve(AnalysisResource resource,std::size_t count) {
    std::lock_guard<std::mutex> lock(mutex_);
    if(failure_)return failure_;
    auto& used=analysis_counter(used_,resource);auto limit=resource_limit(budget_,resource);
    if(used>limit || count>limit-used) {
        failure_=resource_failure_code(resource);stopped_.store(true,std::memory_order_release);return failure_;
    }
    used+=count;return nullptr;
}
const char* SharedAnalysisBudget::reserve_patch() {
    std::lock_guard<std::mutex> lock(mutex_);
    if(failure_)return failure_;
    if(patches_>=maximum_patches_) {
        failure_="FACE_PATCH_BUDGET";stopped_.store(true,std::memory_order_release);return failure_;
    }
    ++patches_;return nullptr;
}
const char* SharedAnalysisBudget::reserve_owning(SharedOwningQuota kind,
    std::atomic<std::size_t>& count,std::size_t maximum) {
    std::lock_guard<std::mutex> lock(mutex_);
    if(failure_)return failure_;
    auto used=count.load(std::memory_order_relaxed);
    for(;;){
        if(used>=maximum){
            failure_=owning_quota_failure_code(kind);
            stopped_.store(true,std::memory_order_release);
            return failure_;
        }
        if(count.compare_exchange_weak(used,used+1,std::memory_order_relaxed))return nullptr;
    }
}
std::size_t SharedAnalysisBudget::remaining(AnalysisResource resource) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if(failure_)fail_analysis_budget(failure_);
    auto copy=used_;auto used=analysis_counter(copy,resource);auto limit=resource_limit(budget_,resource);
    return used>=limit?0:limit-used;
}
AnalysisConsumption SharedAnalysisBudget::increment() const {
    std::lock_guard<std::mutex> lock(mutex_);return difference(used_,prefix_);
}
std::size_t SharedAnalysisBudget::patches_reserved() const {std::lock_guard<std::mutex> lock(mutex_);return patches_;}
const char* SharedAnalysisBudget::failure_code() const {std::lock_guard<std::mutex> lock(mutex_);return failure_;}
void SharedAnalysisBudget::merge(AnalysisWork& parent,const AnalysisConsumption& local) {
    std::lock_guard<std::mutex> lock(mutex_);
    if(merged_)fail("ANALYSIS_PHASE_MERGE","shared phase was already merged","analysis phase");
    if(!equal_consumption(parent.used,prefix_))fail("ANALYSIS_PARENT_MUTATED","parent work changed before all tasks joined","analysis phase");
    if(!equal_consumption(local,difference(used_,prefix_)))fail("ANALYSIS_PHASE_ACCOUNTING","local increments disagree with the shared gate","analysis phase");
    parent.used=used_;merged_=true;
    if(failure_ && !parent.failure)parent.failure=analysis_failure_diagnostic(failure_);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
