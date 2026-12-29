// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "finite_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail::finite_internal {
using RationalGradientBounds=std::array<std::array<Q,2>,3>;
/// Normalize an existing directed enclosure without reducing its precision to binary64.
FiniteNormalValue interval_normal_with_work(const RationalGradientBounds&,const NormalQueryRequest&,Work&);
}

// 2026-12-03 01:08 +08:00 | Kunpeng Zhong | create (Codex-assisted)
