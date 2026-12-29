// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/planar_algebraic.hpp>

namespace algoplasma::geometry::implicit::detail {

struct AnalysisWork;

/// Locate a known finite stratum without regenerating its certified metadata.
/// The location and dimension are returned; the caller uses the stored signs.
StratifiedPointQuery algebraic_query_stratum(const AlgebraicData&,const std::array<std::string,2>&,AnalysisWork&);

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 18:43 +08:00 | Kunpeng Zhong | create (Codex-assisted)
