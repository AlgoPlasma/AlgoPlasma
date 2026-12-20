// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "transverse_geometry.hpp"
namespace algoplasma::geometry::implicit::detail {
std::optional<BoundaryPosition> transverse_locate_point(const TransverseContext&,std::size_t,
    const AlgebraicPointSupport&,const std::string&,AnalysisWork&,geometry_internal::Work&,
    std::vector<Diagnostic>&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
