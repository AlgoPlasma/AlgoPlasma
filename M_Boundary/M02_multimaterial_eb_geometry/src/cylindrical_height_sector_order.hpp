// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_height_arithmetic.hpp"

namespace algoplasma::geometry::implicit::detail {
/// Sign of det(first,second) when at least one direction is a native grid ray.
int cylindrical_native_chord_order(const CylindricalHeightChordPoint& first,const Rational& first_discriminant,
    const CylindricalHeightChordPoint& second,const Rational& second_discriminant,const height_arithmetic::Exact&);
}

// 2026-12-13 18:16 +0800 | Kunpeng Zhong | create (Codex-assisted)
