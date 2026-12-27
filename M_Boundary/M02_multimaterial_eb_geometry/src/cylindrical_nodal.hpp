// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_height_meridian.hpp"
#include <algoplasma/geometry/level_set.hpp>

namespace algoplasma::geometry::implicit::detail {
// Physical affine coefficients on the lower (u >= v) and upper triangles.
// Keep them separate from the finite rotated charts used by moments.
struct NodalMeridian {
    struct Plane {Rational dr,dz,constant;};
    std::vector<std::array<Plane,2>> cells;
    std::vector<signed char> signs;
    // Include diagonal crossings of merged affine triangles. They are
    // witnesses for comparing two fields, not additional physical events.
    std::vector<std::pair<std::array<std::size_t,2>,std::array<Rational,2>>> cuts;
};
struct NodalTrace {
    CylindricalHeightLaw plane;
    bool smooth;
};
struct CylindricalSkeleton;
bool cylindrical_nodal(const CylindricalSkeleton&) noexcept;
NodalTrace nodal_trace(const CylindricalPureTopology&,const CylindricalPointAddress&,AnalysisWork&);
CylindricalLocation nodal_location(const CylindricalMeridian&,std::size_t,
    const CylindricalPointAddress&,AnalysisWork&);
std::shared_ptr<const CylindricalMeridian> build_nodal_meridian(CylindricalPureTopology&,
    CylindricalHeightSupport&,const NodalLevelSet&,AnalysisWork&);
std::shared_ptr<const CylindricalPureTopology> nodal_meridian(
    const NodalLevelSet&,CylindricalGrid,std::size_t maximum_identity_characters,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
