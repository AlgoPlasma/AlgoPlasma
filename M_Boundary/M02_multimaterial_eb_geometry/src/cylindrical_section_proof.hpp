// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_point_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct CylindricalSectionPlane {
    SourceId source;
    std::array<Rational,3> coefficients; ///< Original physical a*x+b*y+c, including its magnitude and sign.
};
Result<CylindricalSectionPlane> cylindrical_section_plane_with_work(
    const CheckedDefinition&,const SourceId&,AnalysisWork&);
}

// 2026-12-02 17:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
