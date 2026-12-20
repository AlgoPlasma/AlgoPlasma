// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/analysis_budget.hpp>
#include "numeric_execution.hpp"
#include <memory>
namespace algoplasma::geometry::implicit::detail {
enum class AnalysisResource { Nodes, Evaluations, Records, Comparisons, Locations, Refinements, Traces, CacheHits };
class SharedAnalysisBudget;
struct AnalysisWork {
    AnalysisBudget budget;
    AnalysisConsumption used;
    std::optional<Diagnostic> failure=std::nullopt;
    std::shared_ptr<SharedAnalysisBudget> shared=nullptr; ///< Phase gate; each work retains its own mutable counters.
};
/// Scoped per-thread ledger; every nested compatibility API uses the same work.
class AnalysisScope {
public:
    explicit AnalysisScope(AnalysisWork&);
    ~AnalysisScope();
    AnalysisScope(const AnalysisScope&)=delete;
private:
    NumericExecutionScope numeric_execution;
    AnalysisWork* previous;
};
/// Read the current TLS ledger only during this call; never retain it.
const AnalysisWork* current_analysis_work() noexcept;
void charge_node();
void charge_evaluation();
void charge_comparison();
void charge_location();
void charge_refinement();
void charge_record(std::size_t count=1);
void charge_line_analysis();
void record_cache_hit(AnalysisWork&,std::size_t count=1);
std::size_t remaining_resource(const AnalysisWork&,AnalysisResource);
std::size_t& analysis_counter(AnalysisConsumption&,AnalysisResource) noexcept;
std::size_t resource_limit(const AnalysisBudget&,AnalysisResource) noexcept;
const char* resource_failure_code(AnalysisResource) noexcept;
/// Construct the complete immutable description for the gate's seven work
/// limits, cache overflow or patch limit. No shared mutable strings are used.
Diagnostic analysis_failure_diagnostic(const char* code);
[[noreturn]] void fail_analysis_budget(const char* code);
bool equal_consumption(const AnalysisConsumption&,const AnalysisConsumption&) noexcept;
void add_consumption(AnalysisConsumption&,const AnalysisConsumption&);
std::size_t refinement_limit(std::size_t requested);
LineBudget remaining_line_budget(const AnalysisWork&);
AnalysisConsumption difference(const AnalysisConsumption&,const AnalysisConsumption&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
