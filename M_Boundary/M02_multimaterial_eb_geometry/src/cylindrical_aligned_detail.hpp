// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_material_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

enum class CylindricalAlignedVariable { Radius, RadiusSquared, Height };

/// Original function, including magnitude and sign. The independent coordinate
/// is a physical radius, its squared value, or a physical height.
struct CylindricalAlignedLaw {
    SourceId source;
    CylindricalAlignedVariable variable;
    Rational slope,intercept;
    CylindricalAxis axis()const noexcept{
        return variable==CylindricalAlignedVariable::Height?CylindricalAxis::Axial:CylindricalAxis::Radial;
    }
};
struct CylindricalAlignedSupport {
    CylindricalAlignedLaw law;
    CylindricalGrid host;
    std::vector<std::size_t> host_cells; ///< Private support cell -> original caller cell.
    std::vector<std::optional<std::size_t>> host_faces; ///< Empty only on an inserted physical interface.
    std::vector<bool> interfaces;
    bool zero_on_axis=false;
};

/// A caller-owned hint for an interior horizontal contact. Only the full
/// host proof may certify a chord. Never retain the borrowed axial knot.
struct CylindricalCapProbe {
    const Rational& height;
    bool possible=false;
};

Result<std::optional<CylindricalAlignedLaw>> cylindrical_aligned_law_with_work(
    const CheckedDefinition&,const SourceId&,AnalysisWork&,CylindricalCapProbe* cap_probe=nullptr);
Result<std::optional<std::shared_ptr<const CylindricalPureTopology>>> build_cylindrical_aligned_with_work(
    const CheckedDefinition&,const CylindricalGridRequest&,std::size_t maximum_fragments,AnalysisWork&);
Result<CylindricalGrid> build_cylindrical_support_grid_with_work(const CylindricalGridRequest&,
    const std::vector<Rational>& radii,const std::vector<Rational>& heights,AnalysisWork&);
}

// 2026-12-02 23:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-03 12:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)
