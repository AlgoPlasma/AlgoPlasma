// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "coupled_section_detail.hpp"
#include "piecewise_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct CoupledSectionBoundsIssue {
    SourceId source;
    int profile,axial;
    std::string first_profile,first_height; ///< One exact profile witness at the earliest failing height.
    bool quadratic_profile;
};
Result<CoupledSectionProof> prove_coupled_section_with_work(const CheckedDefinition&,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork&,
    std::optional<CoupledSectionBoundsIssue>&);

struct CoupledSourceJet {
    geometry_internal::Q value;
    geometry_internal::P3 gradient;
};
CoupledSourceJet coupled_section_source_jet(const CoupledSectionProof&,const geometry_internal::P3&,geometry_internal::Work&);
geometry_internal::Q coupled_section_shift(const CoupledSectionProof&,const geometry_internal::Q& axial,geometry_internal::Work&);
/// Transport within the strictly root-containing host interval, fixing its
/// walls and every coordinate outside it.
geometry_internal::Q coupled_section_transport_x(const CoupledSectionProof&,
    const std::array<geometry_internal::Q,2>& walls,const geometry_internal::Q& x,
    const geometry_internal::Q& y,const geometry_internal::Q& z,bool to_physical,geometry_internal::Work&);
}

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 16:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
