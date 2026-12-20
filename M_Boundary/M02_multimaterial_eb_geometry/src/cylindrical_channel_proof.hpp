// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_support_detail.hpp"
#include <algoplasma/geometry/material_logic.hpp>

namespace algoplasma::geometry::implicit::detail {

using CylindricalRZPoint = std::array<Rational,2>;
struct CylindricalRZProgram;
struct CylindricalGrid;
struct CylindricalCapProbe;
struct CylindricalRZProof {
    CheckedDefinition definition;
    // Complete finite threshold partition. Indices 0,1 are radius,height.
    std::array<std::vector<Rational>,2> knots;
    std::shared_ptr<const CylindricalRZProgram> program;
};
struct CylindricalRZPointEvidence {
    std::vector<SourceEvidence> sources;
    MaterialQuery material;
};
struct CylindricalRZBranch {
    std::size_t node,operand;
    int factor=1;
};
struct CylindricalRZDerivative {
    CylindricalRZPoint gradient;
    std::vector<CylindricalRZBranch> original_branches;
};
struct CylindricalRZJet {
    Rational value;
    std::vector<CylindricalRZDerivative> derivatives;
};

Result<CylindricalRZProof> prove_cylindrical_rz_with_work(const CheckedDefinition&,
    const CylindricalRZPoint& lower,const CylindricalRZPoint& upper,AnalysisWork&,
    const CylindricalGrid* radial_square_host=nullptr,CylindricalCapProbe* cap_probe=nullptr);
Result<CylindricalRZPointEvidence> cylindrical_rz_point_with_work(const CylindricalRZProof&,
    const CylindricalRZPoint&,AnalysisWork&);
Result<CylindricalRZJet> cylindrical_rz_jet_with_work(const CylindricalRZProof&,const SourceId&,
    const CylindricalRZPoint&,AnalysisWork&);
/// The point represents the relative interior of a facet in the threshold
/// partition. Certifies the orientation throughout that entire open facet.
Result<bool> cylindrical_rz_regular_facet_with_work(const CylindricalRZProof&,const SourceId&,
    const CylindricalRZPoint&,std::size_t axis,int orientation,AnalysisWork&);
/// Ordered negative-side and positive-side partials, both against the
/// increasing coordinate. The witness is in the relative open facet. Choices
/// along the corresponding open side remain in force at its closure point.
Result<std::array<Rational,2>> cylindrical_rz_axis_limits_with_work(const CylindricalRZProof&,const SourceId&,
    const CylindricalRZPoint& point,const CylindricalRZPoint& witness,std::size_t axis,AnalysisWork&);
}

// 2026-12-02 23:36 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-02 23:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)
