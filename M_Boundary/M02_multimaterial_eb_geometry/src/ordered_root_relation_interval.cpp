// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_relation_algebra.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail::root_relation {
Interval product(const Interval& a,const Interval& b,Algebra& algebra){
    auto& w=algebra.work;w.record(4);
    std::array<Q,4> values{algebra.multiply(a.lower,b.lower),algebra.multiply(a.lower,b.upper),algebra.multiply(a.upper,b.lower),algebra.multiply(a.upper,b.upper)};
    std::size_t lo=0,hi=0;for(std::size_t i=1;i<4;++i){w.comparison();if(values[i]<values[lo])lo=i;w.comparison();if(values[i]>values[hi])hi=i;}
    w.record(2);return {values[lo],values[hi]};
}
namespace {
Q scalar_power(const Q& value,unsigned exponent,Algebra& algebra){
    algebra.work.record(2);Q result(1),base=value;
    while(exponent){algebra.work.node();if(exponent&1u)result=algebra.multiply(result,base);exponent>>=1u;if(exponent)base=algebra.multiply(base,base);}return result;
}
}
Interval power(const Interval& interval,unsigned exponent,Algebra& algebra){
    algebra.work.node();if(!exponent){algebra.work.record(2);return {Q(1),Q(1)};}
    auto lower=scalar_power(interval.lower,exponent,algebra),upper=scalar_power(interval.upper,exponent,algebra);
    if(exponent&1u)return {std::move(lower),std::move(upper)};
    algebra.work.record(2);return {interval.lower<=0&&interval.upper>=0?Q(0):std::min(lower,upper),std::max(lower,upper)};
}
Interval evaluate(const Polynomial& polynomial,const std::array<Interval,3>& box,Algebra& algebra){
    algebra.work.record(2);Interval result{Q(0),Q(0)};
    for(const auto& term:polynomial){
        algebra.work.record(2);Interval value{term.second,term.second};
        for(unsigned axis=0;axis<3;++axis)value=product(value,power(box[axis],term.first[axis],algebra),algebra);
        result.lower=algebra.add(result.lower,value.lower);result.upper=algebra.add(result.upper,value.upper);
    }return result;
}
std::optional<Interval> quotient(const Interval& numerator,const Interval& denominator,Algebra& algebra){
    algebra.work.comparison();if(denominator.lower<=0&&denominator.upper>=0)return std::nullopt;
    Interval inverse{algebra.divide(Q(1),denominator.upper),algebra.divide(Q(1),denominator.lower)};return product(numerator,inverse,algebra);
}
RootRelationInterval save(const Interval& interval,Algebra& algebra){return {algebra.text(interval.lower),algebra.text(interval.upper)};}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
