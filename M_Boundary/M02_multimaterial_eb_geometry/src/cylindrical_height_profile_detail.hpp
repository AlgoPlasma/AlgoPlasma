// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "cylindrical_height_proof.hpp"
#include "cylindrical_height_arithmetic.hpp"

namespace algoplasma::geometry::implicit::detail {

// Original signed axial graph with a single active transverse coordinate.
// H(u) = bias + amplitude*(u-shift)^3 or bias + amplitude*cos(pi*(rate*u+phase)).
// In the latter case the rational phase and the integer half-period are
// kept separately. All evaluation and trim identities refer to this graph.
struct CylindricalSectionProfile {
    unsigned coordinate;
    Rational bias,amplitude,shift;
    Rational rate,phase;
    bool harmonic()const{return rate!=0;}
};
struct CylindricalSectionContact {
    std::shared_ptr<const CylindricalSectionProfile> law;
    Rational level;
    Rational branch;
    int orientation; // height increase in signed physical u
    CylindricalHeightInterval u;
    std::array<CylindricalHeightInterval,2> xy;
    // At a fixed radius (circle), the other coordinate is given by its
    // signed square root. At a fixed turn, its ratio to u is fixed instead.
    std::optional<Rational> circle;
    Rational transverse_ratio_squared;
    int transverse_sign;
};

namespace height_profile {
using Range=CylindricalHeightInterval;
using Exact=height_arithmetic::Exact;
using Pair=std::array<Range,2>;
std::optional<CylindricalHeightLaw> extract(const CheckedDefinition&,const SourceId&,AnalysisWork&);
CylindricalHeightChordPartition partition(const CylindricalHeightLaw&,const CylindricalGrid&,AnalysisWork&);
Range term(const CylindricalHeightLaw&,const Pair&,const Exact&);
std::array<Range,3> gradient(const CylindricalHeightLaw&,const Pair&,const Exact&);
/// Compare an exact or certified Cartesian coordinate with the unique event.
int order(const CylindricalSectionContact&,const Range&,const Exact&);
/// Resolve the vertex of the requested original branch to the caller's width.
CylindricalExactPosition position(const CylindricalSectionContact&,const Rational& z,const Rational& width,AnalysisWork&);
} // namespace height_profile
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 17:40 +0800 | Kunpeng Zhong | create (Codex-assisted)
