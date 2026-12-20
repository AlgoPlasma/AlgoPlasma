// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit::detail {
struct AnalysisWork;
Result<FiniteDirectionBindings> finite_direction_bindings_with_work(const FiniteFaceDirectionRef&,AnalysisWork&);
Result<OutwardNormalQuery> finite_outward_normals(const FiniteFaceDirectionRef&,int,
    const ExactPhysicalPoint&,NormalQueryRequest);
}

// 2026-12-03 11:23 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 23:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
