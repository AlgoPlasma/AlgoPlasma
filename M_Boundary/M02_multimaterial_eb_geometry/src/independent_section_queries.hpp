// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "mother_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
Result<FiniteSourceQuery> independent_section_source_with_work(const SectionSweepGeometry&,
    const ExactGridDescriptor&,const SourceId&,const MotherP3&,AnalysisWork&);
Result<FiniteSourceQuery> independent_section_source_with_work(const MotherGeometryContext&,
    const SourceId&,const MotherP3&,AnalysisWork&);
}

// 2026-12-03 13:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)
