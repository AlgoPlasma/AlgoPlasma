// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_height_meridian.hpp"
#include "cylindrical_height_arithmetic.hpp"
#include "cylindrical_numeric_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
using WaveRange=CylindricalHeightInterval;
using WaveExact=height_arithmetic::Exact;
struct WaveNumber {
    mpfr_t n;
    explicit WaveNumber(std::size_t prec){mpfr_init2(n,prec);}
    WaveNumber(const WaveNumber&)=delete;
    ~WaveNumber(){mpfr_clear(n);}
};
Rational wave_exact(mpfr_srcptr x){
    if(!mpfr_number_p(x))fail("CYLINDRICAL_HEIGHT_WAVE_RANGE","nonfinite radial profile enclosure","RZ wave");
    Rational q;mpfr_get_q(q.get_mp(),x);return q;
}
WaveRange reduce_cosine(const Rational& cycles,std::size_t precision,AnalysisWork& work){
    charge_node();charge_evaluation();charge_record(3);
    Rational q;
    const auto bits=work.budget.line.maximum_coefficient_bits;
    const WaveExact exact(bits);
    mpz_mul_ui(mpq_denref(q.get_mp()),mpq_denref(cycles.get_mp()),2);
    mpz_fdiv_r(mpq_numref(q.get_mp()),mpq_numref(cycles.get_mp()),mpq_denref(q.get_mp()));
    mpz_set(mpq_denref(q.get_mp()),mpq_denref(cycles.get_mp()));
    if(q>1)q=exact.add(2,-q);
    // The complete rational-value cases for rational turns. In particular
    // these events include all exact radial extrema and zeros.
    charge_comparison();charge_comparison();charge_comparison();
    if(q==0)return {1,1};
    if(q==1)return {-1,-1};
    if(q==Rational(1)/2)return {};
    if(q==Rational(1)/3)return {Rational(1)/2,Rational(1)/2};
    if(q==Rational(2)/3)return {Rational(-1)/2,Rational(-1)/2};
    WaveNumber lo(precision),hi(precision);
    mpfr_set_q(lo.n,q.get_mp(),MPFR_RNDD);
    mpfr_set_q(hi.n,q.get_mp(),MPFR_RNDU);
    mpfr_cospi(lo.n,lo.n,MPFR_RNDU);
    mpfr_cospi(hi.n,hi.n,MPFR_RNDD);
    return {wave_exact(hi.n),wave_exact(lo.n)};
}
}
CylindricalHeightInterval meridian_pi_bounds(std::size_t precision,AnalysisWork&){
    charge_evaluation();
    WaveNumber lo(precision),hi(precision);
    mpfr_const_pi(lo.n,MPFR_RNDD);mpfr_const_pi(hi.n,MPFR_RNDU);
    return {wave_exact(lo.n),wave_exact(hi.n)};
}
CylindricalHeightInterval meridian_trigonometric(const Rational& angle,bool cosine,std::size_t precision,AnalysisWork& work){
    const WaveExact exact(work.budget.line.maximum_coefficient_bits);
    return reduce_cosine(cosine?angle:exact.add(Rational(1)/2,-angle),precision,work);
}
CylindricalHeightInterval meridian_wave_bounds(const MeridianLevel::Inverse& event,
    std::size_t precision,AnalysisWork& work){
    const WaveExact exact(work.budget.line.maximum_coefficient_bits);
    const auto shift=cylindrical_rational_value(event.shift);
    const WaveRange offset{shift,shift};
    if(!event.radius)return exact.sum(offset,exact.scale(event.scale,reduce_cosine(event.arg,precision,work)));
    charge_evaluation();charge_record(3);
    WaveNumber lo(precision),hi(precision);
    mpfr_set_q(lo.n,event.arg.get_mp(),MPFR_RNDD);
    mpfr_set_q(hi.n,event.arg.get_mp(),MPFR_RNDU);
    mpfr_acospi(lo.n,lo.n,MPFR_RNDU);
    mpfr_acospi(hi.n,hi.n,MPFR_RNDD);
    return exact.scale(exact.div(1,event.scale),exact.sum(offset,{wave_exact(hi.n),wave_exact(lo.n)}));
}
}

// 2026-12-27 16:45 +0800 | Kunpeng Zhong | create (Codex-assisted)
