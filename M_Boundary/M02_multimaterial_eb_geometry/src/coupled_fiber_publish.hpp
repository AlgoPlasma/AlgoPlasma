// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "coupled_section_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

Result<ImplicitTopologySnapshot> publish_coupled_fiber_with_work(CoupledSectionProof,ExactGridDescriptor,
    const MaterialTopologyRequest&,AnalysisWork&,const AnalysisConsumption&);

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 18:32 +08:00 | Kunpeng Zhong | create (Codex-assisted)
