// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "analysis_budget_detail.hpp"
#include <algoplasma/geometry/implicit.hpp>

namespace algoplasma::geometry::implicit::detail {
/// Private algebraic view on a closed source-coordinate box. Only the selected
/// root may change. Keep the original owner for publication and value queries.
CheckedDefinition equivalent_field(const CheckedDefinition&,const SourceId&,const Box&,AnalysisWork&);
/// Original value, derivative and provenance owner of a geometry view.
const CheckedDefinition& field_owner(const CheckedDefinition&)noexcept;
}

// 2026-12-26 18:29 +0800 | Kunpeng Zhong | create (Codex-assisted)
