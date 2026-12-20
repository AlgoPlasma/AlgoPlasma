// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_material_detail.hpp"
#include "cylindrical_section_proof.hpp"

namespace algoplasma::geometry::implicit::detail {
struct AngularFaceBinding {
    std::optional<std::size_t> host_face;
    std::optional<unsigned> source;
    int orientation=1; // Change from increasing angle to original negative -> positive.
};
struct CylindricalAngularSupport {
    CylindricalGrid host;
    std::array<CylindricalSectionPlane,2> planes;
    std::vector<std::size_t> host_cells;
    std::vector<AngularFaceBinding> faces;
};
using AngularCandidate=std::optional<std::shared_ptr<const CylindricalPureTopology>>;
std::optional<CylindricalTurn> exact_cylindrical_direction(const Rational&,const Rational&);
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_partition_with_work(
    const CheckedDefinition&,const CylindricalGridRequest&,std::optional<std::size_t> angular_limit,AnalysisWork&);
Result<AngularCandidate> build_angular_regions_with_work(CylindricalPureTopology&&,std::size_t maximum_fragments,
    const std::vector<SourceId>&,AnalysisWork&);
Result<CylindricalGrid> angular_support_grid_with_work(const CylindricalGridRequest&,
    const CylindricalGrid&,const std::vector<CylindricalTurn>&,AnalysisWork&);
void connect_cylindrical_cells(CylindricalPureTopology&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-20 00:41 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 00:45 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
