// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "analysis_budget_detail.hpp"
#include <atomic>
#include <limits>
#include <mutex>

namespace algoplasma::geometry::implicit::detail {
enum class SharedOwningQuota { Pieces, SourceBindings };
const char* owning_quota_failure_code(SharedOwningQuota) noexcept;
/// Only plain counters and a stop reason are shared. No parent work, numerical
/// scratch object or mutable diagnostic string is accessible to tasks.
class SharedAnalysisBudget {
public:
    explicit SharedAnalysisBudget(const AnalysisWork&,std::size_t maximum_patches=std::numeric_limits<std::size_t>::max());
    /// Null on success; otherwise a static original resource diagnostic code.
    const char* reserve(AnalysisResource,std::size_t);
    const char* reserve_patch();
    /// Owning admission and stop share the same serialization point as work
    /// charges. No geometry/factory callback is invoked while holding the lock.
    /// The caller's node entry is separately charged before this admission.
    const char* reserve_owning(SharedOwningQuota,std::atomic<std::size_t>& count,std::size_t maximum);
    /// Under the same lock, propagate an existing complete first diagnostic or
    /// return this resource's actual remaining count, which can legally be zero.
    std::size_t remaining(AnalysisResource) const;
    bool stopped() const noexcept{return stopped_.load(std::memory_order_acquire);}
    const std::atomic<bool>* stop_signal() const noexcept{return &stopped_;}
    AnalysisConsumption increment() const;
    std::size_t patches_reserved() const;
    const char* failure_code() const;
    /// Called once after every worker has joined. All local increments, including
    /// coordinator work, must exactly match the gate. The parent was frozen.
    void merge(AnalysisWork&,const AnalysisConsumption&);
private:
    AnalysisBudget budget_;
    AnalysisConsumption prefix_,used_;
    std::size_t maximum_patches_,patches_=0;
    mutable std::mutex mutex_;
    std::atomic<bool> stopped_{false};
    const char* failure_=nullptr;
    bool merged_=false;
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
