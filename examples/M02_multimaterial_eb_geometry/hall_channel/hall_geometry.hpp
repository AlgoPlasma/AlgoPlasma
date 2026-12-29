// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit.hpp>
#include <string>
#include <vector>

namespace hall_channel {
namespace eb = algoplasma::geometry::implicit;

// SI units. R is the wall midpoint. Its outer edge 2*R-a = 100 mm clears the box corners.
inline std::vector<eb::Parameter> parameters() {
    return {{"a", ".050"}, {"b", ".035"}, {"c", ".025"}, {"R", ".075"}};
}

inline std::string expression(eb::Coordinates coordinates) {
    const std::string r = coordinates == eb::Coordinates::XYZ ? "sqrt(x*x+y*y)" : "r";
    return "(max(abs(z/c),abs(" + r + "/b))-1)"
           "*(-max(abs(z/c),abs((" + r + "-R)/(R-a)))+1)";
}
} // namespace hall_channel

// 2026-12-17 13:56 +0800 | Kunpeng Zhong | create (Codex-assisted)
