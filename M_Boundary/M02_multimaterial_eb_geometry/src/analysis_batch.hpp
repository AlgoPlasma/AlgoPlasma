// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
namespace algoplasma::geometry::implicit::detail {
struct AnalysisWork;
// Reserve deterministic batch counts before dispatching immutable work.
void charge_analysis_batch(AnalysisWork&,std::size_t nodes,std::size_t comparisons);
}

// 2026-12-17 16:25 +0800 | Kunpeng Zhong | create (Codex-assisted)
