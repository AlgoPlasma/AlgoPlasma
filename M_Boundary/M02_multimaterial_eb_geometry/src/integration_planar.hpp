// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "integration_support.hpp"

namespace algoplasma::geometry::implicit::detail::integration {
// Coordinates retained by a finite Cartesian support or an ML tile.
// Preserve the exact differences until after translation into its chart.
using RecordedPoint=std::array<std::string,3>;
void recorded_polygon(Surface&,const std::vector<RecordedPoint>&,Vec ray,int weight=1);
Surface recorded_rectangle(const RecordedPoint& low,const RecordedPoint& high,int axis,int sign=1);
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-27 14:09 +0800 | Kunpeng Zhong | create (Codex-assisted)
