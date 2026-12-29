// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "convex_components.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
// Each axis follows increasing field value. For a wave the half-turn
// phases run from a to b in [0,1], with profile proportional to -cos.
struct ProfileAxis {
    Q first,last;
    std::optional<std::array<Q,2>> phase;
};
struct ProfileBox {
    std::array<ProfileAxis,3> axes;
    std::array<long double,8> magnitude;
    unsigned negative=0;
};
// A carrier vertex or a strict crossing of the named directed edge in
// normalized value coordinates. Each triangle is clipped to its true owner.
using ProfileKnot=std::array<unsigned,2>;
struct ProfileTriangle {
    std::size_t box;
    std::array<ProfileKnot,3> corners;
};
struct ProfileCover {
    using Pieces=std::vector<std::vector<ProfileTriangle>>;
    std::vector<ProfileBox> boxes;
    Pieces interfaces;
    std::array<Pieces,6> openings;
};
std::shared_ptr<const ProfileCover> profile_cover(const Field&,const Cell&,const Layout&,Work&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 17:26 +0800 | Kunpeng Zhong | create (Codex-assisted)
