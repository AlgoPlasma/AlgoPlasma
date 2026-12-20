// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "ordered_root_relation.hpp"
#include <algoplasma/geometry/cartesian_faces.hpp>

namespace algoplasma::geometry::implicit::detail {
struct Prepared;
class SingleSourceMaterialQuota;
struct RimSignProof {
    CheckedDefinition definition;
    SourceId source;
    std::array<std::string,3> lower,upper;
    std::shared_ptr<const Prepared> prepared;
    std::size_t root;
    std::optional<std::size_t> multiplier;
    int multiplier_sign;
    std::string factor_scale;
    int axis;
    std::string cut,axis_slope,radial_slope;
    std::optional<std::string> radical_root;
    RootRelationPolynomial section;
    bool mixed_low;
    Sign pure_sign;
    // The strict source sign in the mixed slab equals this orientation
    // times the sign of the exact transverse polynomial.
    int radial_sign;
};

std::optional<RimSignProof> prove_curved_rim(const CheckedDefinition&,const SourceId&,
    const std::array<std::string,3>&,const std::array<std::string,3>&,AnalysisWork&);
std::string curved_rim_section_expression(const RimSignProof&,AnalysisWork&);

struct SectionZeroBranch {
    // Exact zero chart of one original factor, with the derivative scale of
    // its original active comparison. Every other factor remains original.
    RootRelationPolynomial polynomial;
    std::string derivative_scale;
    std::optional<std::string> radical_root;
    std::size_t factor,polynomial_node;
    std::string level;
};
struct SectionCapFactor {
    RootRelationPolynomial projected;
    std::size_t factor;
    Sign pure_sign;
    std::string slope;
};
struct SectionAxisCut {
    std::string coordinate;
    bool mixed_low;
    Sign pure_sign;
    std::vector<SectionCapFactor> caps;
};
struct SeparableSectionProof {
    CheckedDefinition definition;
    SourceId source;
    std::array<std::string,3> lower,upper;
    std::shared_ptr<const Prepared> prepared;
    std::size_t root;
    int axis;
    RootRelationPolynomial section;
    int carrier_sign;
    std::string outer_scale;
    std::vector<std::size_t> factors;
    std::vector<SectionZeroBranch> zero_branches;
    std::optional<SectionAxisCut> cut={};
    bool exact_carrier=false; ///< A previously certified exact polynomial restriction is the atlas carrier.
};
std::optional<SeparableSectionProof> prove_strict_section(const CheckedDefinition&,const SourceId&,
    const std::array<std::string,3>&,const std::array<std::string,3>&,AnalysisWork&,bool allow_invariant=false);
std::optional<SeparableSectionProof> prove_section_axis_cut(const CheckedDefinition&,const SourceId&,
    const std::array<std::string,3>&,const std::array<std::string,3>&,AnalysisWork&);
std::string section_polynomial_expression(const RootRelationPolynomial&,AnalysisWork&);
std::string strict_section_carrier_expression(const SeparableSectionProof&,AnalysisWork&);
}

// 2026-12-01 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)
