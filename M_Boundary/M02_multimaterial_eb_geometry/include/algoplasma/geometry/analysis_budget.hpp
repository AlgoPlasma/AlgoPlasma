// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit_support.hpp>
namespace algoplasma::geometry::implicit {
struct AnalysisBudget {
    LineBudget line; ///< Per-line protections, including the per-root refinement limit.
    /// Global construction/query limits. Traces bound both roles and unique line analyses.
    std::size_t maximum_traces=16,maximum_nodes=4096,maximum_evaluations=65536;
    std::size_t maximum_records=8192,maximum_comparisons=4096;
    std::size_t maximum_location_calls=8192,maximum_refinement_steps=1048576; ///< Total project loop entries, not a per-root limit.
};
struct AnalysisConsumption {
    /// nodes: accepted analysis-node entries; evaluations: actual interval engine calls,
    /// including domain failures. records: cumulative project geometry records,
    /// including temporary scalar candidates, child results and work references;
    /// fixed provenance/AST and bounded failure-report metadata are excluded.
    /// comparisons: project root-comparison entries (including cached-bound proofs),
    /// including nested comparisons, not primitive arithmetic inside CGAL.
    std::size_t nodes=0,evaluations=0,records=0,comparisons=0;
    /// The active line refinement limit also caps nested compatibility locators.
    /// Refinement attempts include a failed/stagnating loop entry. Kernel-internal
    /// work is additionally bounded by degree/bit/root limits, not reported as free.
    std::size_t location_calls=0,refinement_steps=0,line_analyses=0,cache_hits=0;
};
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
