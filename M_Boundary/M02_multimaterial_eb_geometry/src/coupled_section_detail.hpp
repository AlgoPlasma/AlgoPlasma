// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "independent_section_proof.hpp"

namespace algoplasma::geometry::implicit::detail {

struct CoupledSectionProof {
    CheckedDefinition definition;
    IndependentSectionAxis plane;
    SourceId source;
    std::array<int,3> axes; ///< Root coordinate, profile coordinate, axial coordinate.
    std::array<std::string,3> lower,upper;
    std::array<std::string,3> profile; ///< Constant, linear and quadratic coefficients in the physical profile coordinate.
    std::string root_slope,axial_slope; ///< Original q coefficients along the root and axial coordinates.
    std::array<std::string,2> root_bounds; ///< Exact extrema over the actual closed physical domain, strictly between the root-axis walls.
    std::array<MaterialQuery,4> materials; ///< Original plane/graph signs --, -+, +-, ++.
    std::shared_ptr<const Prepared> prepared;
    std::size_t original_root;
};
struct CoupledSectionPatch {
    std::size_t axial_cell;
    std::array<std::string,2> axial;
    Sign plane_side;
};
struct CoupledSectionPoint {
    std::array<Sign,2> signs;
    std::array<std::string,2> values;
    std::array<ExactVector3,2> gradients;
    FacePointState surface;
    std::optional<MaterialId> strict_material; ///< Original signs over the certified box; surface membership is patch-local.
};
Result<CoupledSectionProof> prove_coupled_section_with_work(const CheckedDefinition&,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork&);
Result<std::vector<CoupledSectionPatch>> coupled_section_patches_with_work(const CoupledSectionProof&,
    const std::vector<std::string>& axial_edges,AnalysisWork&);
Result<std::optional<ExactPhysicalPoint>> coupled_section_lift_with_work(const CoupledSectionProof&,
    const CoupledSectionPatch&,const std::string& profile,const std::string& axial,AnalysisWork&);
Result<std::optional<CoupledSectionPoint>> coupled_section_point_with_work(const CoupledSectionProof&,
    const CoupledSectionPatch&,const ExactPhysicalPoint&,AnalysisWork&);
/// Actual section of the original graph source on a single physical axial plane.
Result<RootRelationPolynomial> coupled_section_slice_with_work(const CoupledSectionProof&,const std::string& axial,AnalysisWork&);

}

// 2026-12-03 15:19 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
