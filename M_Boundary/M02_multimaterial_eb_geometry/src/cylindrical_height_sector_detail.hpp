// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_grid_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
/// Exact periodic angle doubling on the original full-turn grid.
CylindricalTurn cylindrical_double_turn(CylindricalTurn);
/// Exact sign of the affine form on a symbolic full-turn ray, or a scoped unresolved diagnostic.
int cylindrical_ray_affine_sign(CylindricalTurn,const Rational& x,const Rational& y,const Rational& c,
    AnalysisWork&,const std::string& where);
/// Location of the certified positive root on the given ray, restricted to its real radial interval.
CylindricalExactPosition cylindrical_native_chord_position(CylindricalTurn,const Rational& x,const Rational& y,
    const Rational& offset,const std::array<Rational,2>& radial,const Rational& z,const Rational& width,AnalysisWork&);
/// Certified ray root on the signed fixed-coordinate trace of the original quadratic cap.
CylindricalExactPosition cylindrical_native_parabolic_position(CylindricalTurn,std::size_t coordinate,int sign,
    const Rational& coordinate_squared,const std::array<Rational,2>& radial,const Rational& z,const Rational& width,AnalysisWork&);
}

// 2026-12-13 18:06 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-13 18:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
