// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Private finite chart operations shared with C4. These retain C4's exact
// construction, charging and locator semantics; no native owner is imported here.
#include "piecewise_support_internal.hpp"
namespace algoplasma::geometry::implicit::detail::support_internal {
void add_origin(Geometry&,std::size_t,SplitOrigin,Work&);
std::vector<P2> section(const Geometry&,const PlaneRecord&,Work&);
std::vector<P2> cut(const PlaneRecord&,const PlaneRecord&,const std::vector<P2>&,Work&);
void initial_arrangements(Geometry&,Work&);
void freeze_chart(Geometry&,std::size_t,Work&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
