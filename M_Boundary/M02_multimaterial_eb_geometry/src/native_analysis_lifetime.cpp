// SPDX-License-Identifier: GPL-3.0-only
#include "native_analysis_lifetime.hpp"
#include "algebraic_context.hpp"
#include "analysis_budget_detail.hpp"
#include "shared_analysis_budget.hpp"
#include "implicit_detail.hpp"
#include <list>
#include <memory>
#include <type_traits>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Curve=AlgebraicContext::Kernel::Curve_analysis_2;
using Pair=AlgebraicContext::Kernel::Curve_pair_analysis_2;
thread_local NativeAnalysisLifetime* active=nullptr;
thread_local NativeLifetimeCounts live;
thread_local NativeLifetimeProfile metrics;
void preserve_stop() {
    // Never keep this pointer beyond the active call or modify the ledger.
    const auto* work=current_analysis_work();
    if (!work) return;
    if (work->failure) fail(work->failure->code,work->failure->message,work->failure->location);
    if (work->shared && work->shared->stopped()) {
        const auto* code=work->shared->failure_code();
        if (code) {const auto d=analysis_failure_diagnostic(code);fail(d.code,d.message,d.location);}
    }
}
}
struct NativeAnalysisLifetime::State {
    std::list<Curve> curves;
    std::list<Pair> pairs;
};
NativeAnalysisLifetime::NativeAnalysisLifetime(const void* kernel) noexcept
    :kernel_(kernel),previous_(active) {active=this;++metrics.scopes;}
NativeAnalysisLifetime::~NativeAnalysisLifetime() noexcept {
    if (active!=this) std::terminate();
    if (state_) {
        if(state_->curves.size()>metrics.maximum_curves_per_scope) metrics.maximum_curves_per_scope=state_->curves.size();
        if(state_->pairs.size()>metrics.maximum_pairs_per_scope) metrics.maximum_pairs_per_scope=state_->pairs.size();
        // Keep all CA and CPA handles alive during both disconnection passes.
        for (const auto& owner:state_->pairs) owner.algoplasma_release_status_cycles();
        for (const auto& owner:state_->curves) owner.algoplasma_release_status_cycles();
        live.pairs-=state_->pairs.size();
        live.curves-=state_->curves.size();
        delete state_;
    }
    active=previous_;
}
NativeLifetimeCounts NativeAnalysisLifetime::live_keepers() noexcept {return live;}
NativeLifetimeProfile NativeAnalysisLifetime::profile() noexcept {return metrics;}
template<class Owner> void retain_native_analysis(const Owner& owner) {
    preserve_stop();
    auto* scope=active;
    while (scope && scope->kernel_!=owner.kernel()) scope=scope->previous_;
    if (!scope) fail("NATIVE_ANALYSIS_SCOPE","status owner has no matching live kernel workspace","native analysis lifetime");
    // A typed list avoids an uncharged hash table/reallocation. Nodes and the
    // copied handle are reserved before materialization. IDs are never cast.
    auto add=[&](auto& list) {
        for (const auto& saved:list) {
            ++metrics.comparisons;
            if (saved.id()==owner.id()) return false;
        }
        charge_record(1+sizeof(Owner)+4*sizeof(void*));
        list.push_back(owner);
        return true;
    };
    if (!scope->state_) {
        charge_record(1+sizeof(NativeAnalysisLifetime::State));
        auto fresh=std::make_unique<NativeAnalysisLifetime::State>();
        if constexpr (std::is_same_v<Owner,Curve>) {add(fresh->curves);++live.curves;++metrics.registered_curves;}
        else {static_assert(std::is_same_v<Owner,Pair>);add(fresh->pairs);++live.pairs;++metrics.registered_pairs;}
        scope->state_=fresh.release();
    } else {
        if constexpr (std::is_same_v<Owner,Curve>) {if(add(scope->state_->curves)){++live.curves;++metrics.registered_curves;}}
        else {static_assert(std::is_same_v<Owner,Pair>);if(add(scope->state_->pairs)){++live.pairs;++metrics.registered_pairs;}}
    }
}
// These are the only audited native kernel/owner types in this component.
// Calls from every overlay TU resolve to these definitions and the same TLS.
template void retain_native_analysis<Curve>(const Curve&);
template void retain_native_analysis<Pair>(const Pair&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
