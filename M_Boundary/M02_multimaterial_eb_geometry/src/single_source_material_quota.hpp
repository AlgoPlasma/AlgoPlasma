// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "analysis_budget_detail.hpp"
#include <atomic>
#include <mutex>
#include <utility>
namespace algoplasma::geometry::implicit::detail {
enum class SharedOwningQuota;
/// Build-local quota only. Geometry never retains this object or a work pointer.
/// Each actual finite support reserves once, before its owning area is created.
class SingleSourceMaterialQuota {
public:
    SingleSourceMaterialQuota(std::size_t pieces,std::size_t bindings)
        :maximum_pieces_(pieces),maximum_bindings_(bindings){}
    void reserve_piece(AnalysisWork&);
    void reserve_binding(AnalysisWork&);
    /// The entry counter observes this actual factory invocation, not a later
    /// container append. It is not a count/bound of native heap allocations.
    template<class Factory>auto create_piece(AnalysisWork& work,Factory&& factory)
        ->decltype(std::forward<Factory>(factory)()){
        reserve_piece(work);
        ++piece_factory_entries_;
        return std::forward<Factory>(factory)();
    }
    template<class Factory>auto create_binding(AnalysisWork& work,Factory&& factory)
        ->decltype(std::forward<Factory>(factory)()){
        reserve_binding(work);
        ++binding_factory_entries_;
        return std::forward<Factory>(factory)();
    }
    void materialize_piece() noexcept {++pieces_materialized_;}
    void materialize_binding() noexcept {++bindings_materialized_;}
    std::size_t pieces()const noexcept{return pieces_.load();}
    std::size_t bindings()const noexcept{return bindings_.load();}
    std::size_t pieces_materialized()const noexcept{return pieces_materialized_.load();}
    std::size_t bindings_materialized()const noexcept{return bindings_materialized_.load();}
    std::size_t piece_factory_entries()const noexcept{return piece_factory_entries_.load();}
    std::size_t binding_factory_entries()const noexcept{return binding_factory_entries_.load();}
    std::optional<Diagnostic> failure()const;
private:
    void reserve(std::atomic<std::size_t>&,std::size_t,SharedOwningQuota,AnalysisWork&);
    const std::size_t maximum_pieces_,maximum_bindings_;
    std::atomic<std::size_t> pieces_{0},bindings_{0};
    std::atomic<std::size_t> pieces_materialized_{0},bindings_materialized_{0};
    std::atomic<std::size_t> piece_factory_entries_{0},binding_factory_entries_{0};
    mutable std::mutex mutex_;
    std::optional<Diagnostic> failure_;
};
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
