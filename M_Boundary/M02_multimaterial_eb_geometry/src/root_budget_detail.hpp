// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "analysis_budget_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct RootLocationAllowance {std::size_t steps=0;bool interval=false,line_evaluation_limited=false,parent_evaluation_limited=false;};
/// The fiber starts before constructing its root, after unrelated projection
/// evidence. Ordinary interval iterations need up to two actual engine calls.
RootLocationAllowance root_location_allowance(const RootSupport&,std::size_t fiber_evaluation_start,const AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
