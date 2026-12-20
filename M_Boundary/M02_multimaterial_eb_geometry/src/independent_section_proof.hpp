// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "curved_rim_signs.hpp"
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit::detail {

struct IndependentSectionAxis {
    SourceId source;
    std::string cut,slope; ///< Exact rational position and original physical gradient component.
};
/// Signs belong to the original sources. Zero and unknown evidence must
/// never alias a strict quadrant, including after an axis reversal.
struct SectionSigns {
    Sign axial,transverse;
    std::optional<std::size_t> quadrant()const noexcept{
        const auto strict=[](Sign s){return s==Sign::Negative||s==Sign::Positive;};
        if(!strict(axial)||!strict(transverse))return {};
        return (axial==Sign::Positive?2u:0u)+(transverse==Sign::Positive?1u:0u);
    }
};
/// Both original domains must have been certified on the closed box.
/// Keep the rule interpreter's state for seams and their intersections.
MaterialQuery interpret_section_signs(const CheckedDefinition&,const SourceId& axial,
    const SourceId& transverse,SectionSigns,AnalysisWork&);
/// A passage certifies the *original* rule on the zero sheet, not just
/// equal materials in its two adjacent strict regions. Index by the sign
/// of the other source, negative first.
struct SectionMaterials {
    std::array<MaterialQuery,4> strict; ///< (axial, transverse) in order --, -+, +-, ++.
    bool repeated=false;
    std::array<bool,2> across_axial{},across_transverse{};
};
struct IndependentSectionProof {
    SeparableSectionProof transverse; ///< Original polynomial independent of the axial source coordinate.
    IndependentSectionAxis axial;
    SectionMaterials materials;
};

/// Certifies original source dependence, domain, regular directions and the
/// strict sign material table. An actual bounded atlas still has to prove
/// which transverse regions and finite curves occur in the supplied box.
Result<IndependentSectionProof> prove_independent_section_with_work(const CheckedDefinition&,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork&);
std::optional<Result<ImplicitTopologyOutcome>> independent_section_try_with_work(const CheckedDefinition&,
    const MaterialTopologyRequest&,AnalysisWork&,const AnalysisConsumption&);
}

// 2026-12-03 13:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:12 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)
