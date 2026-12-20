// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_support_detail.hpp"
#include <gmp.h>
#include <optional>

namespace algoplasma::geometry::implicit::detail {
// Optional enclosure of the original value at one fixed point only.
std::optional<Bounds> trigonometric_point_bounds(const CheckedDefinition&,const SourceId&,
    const std::array<Rational,3>& point,const LineBudget&);

struct QuarterTurn {int sine,cosine;};

// q is a canonical rational in the original argument pi*q. Reduction
// modulo four works for negative and arbitrarily large coefficients.
inline std::optional<QuarterTurn> exact_quarter_turn(mpq_srcptr q){
    const auto denominator=mpq_denref(q);
    if(mpz_cmp_ui(denominator,2)>0)return {};
    const auto n=mpz_fdiv_ui(mpq_numref(q),4);
    const auto index=mpz_cmp_ui(denominator,1)==0?(2*n)%4:n;
    constexpr QuarterTurn turns[]={{0,1},{1,0},{0,-1},{-1,0}};
    return turns[index];
}
}

// 2026-12-14 11:30 +0800 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-14 11:43 +0800 | Kunpeng Zhong | edit (Codex-assisted)
