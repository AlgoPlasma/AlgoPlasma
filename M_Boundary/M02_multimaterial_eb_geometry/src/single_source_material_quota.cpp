// SPDX-License-Identifier: GPL-3.0-only
#include "single_source_material_quota.hpp"
#include "piecewise_support_internal.hpp"
namespace algoplasma::geometry::implicit::detail {
void SingleSourceMaterialQuota::reserve(std::atomic<std::size_t>& count,std::size_t maximum,
    SharedOwningQuota kind,AnalysisWork& work){
    // An existing local/shared first cause precedes numeric setup and charges.
    if(support_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    if(auto stopped=failure()){
        support_internal::latch(work,*stopped);
        fail(work.failure->code,work.failure->message,work.failure->location);
    }
    AnalysisScope scope(work);
    charge_node();
    const char* code=nullptr;
    if(work.shared){
        // Both successful count admission and a new owning stop happen under
        // the gate mutex. A stop between charge_node and this call therefore
        // cannot admit another piece. The gate never acquires the quota mutex.
        code=work.shared->reserve_owning(kind,count,maximum);
        if(!code)return;
    }else{
        std::lock_guard<std::mutex> lock(mutex_);
        if(failure_)code=owning_quota_failure_code(kind);
        else{
            auto used=count.load(std::memory_order_relaxed);
            if(used<maximum){count.store(used+1,std::memory_order_relaxed);return;}
            code=owning_quota_failure_code(kind);
            failure_=analysis_failure_diagnostic(code);
        }
    }
    // No gate lock remains while storing/copying fixed failure metadata.
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if(!failure_)failure_=analysis_failure_diagnostic(code);
        support_internal::latch(work,*failure_);
    }
    fail(work.failure->code,work.failure->message,work.failure->location);
}
void SingleSourceMaterialQuota::reserve_piece(AnalysisWork& w){reserve(pieces_,maximum_pieces_,SharedOwningQuota::Pieces,w);}
void SingleSourceMaterialQuota::reserve_binding(AnalysisWork& w){reserve(bindings_,maximum_bindings_,SharedOwningQuota::SourceBindings,w);}
std::optional<Diagnostic> SingleSourceMaterialQuota::failure()const{
    std::lock_guard<std::mutex> lock(mutex_);return failure_;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
