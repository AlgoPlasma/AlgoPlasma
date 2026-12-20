// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ordered_root_relation.hpp"
#include "piecewise_geometry_detail.hpp"
#include "implicit_support_detail.hpp"
namespace algoplasma::geometry::implicit::detail::root_relation {
using Q=geometry_internal::Q;
using Exponent=std::array<unsigned,3>;
using Polynomial=std::map<Exponent,Q>;
struct Fraction {Polynomial numerator,denominator;};
struct Interval {Q lower,upper;};
struct Divisor {std::size_t node=0;Polynomial numerator;};
struct NonCertificate {Diagnostic diagnostic;};
class Algebra {
public:
    const RootRelationLimits& limits;
    geometry_internal::Work& work;
    Algebra(const RootRelationLimits& l,geometry_internal::Work& w):limits(l),work(w){}
    [[noreturn]] void unavailable(const char*,const char*)const;
    std::size_t bits(const Q&)const;
    Q add(const Q&,const Q&);
    Q multiply(const Q&,const Q&);
    Q divide(const Q&,const Q&);
    Q negate(const Q&);
    Q original(const std::string&);
    std::string text(const Q&);
    void insert(Polynomial&,const Exponent&,const Q&);
    Polynomial copy(const Polynomial&);
    Fraction copy(const Fraction&);
    Polynomial one();
    Polynomial plus(const Polynomial&,const Polynomial&,int sign=1);
    Polynomial times(const Polynomial&,const Polynomial&);
    Polynomial scale(const Polynomial&,const Q&);
    unsigned degree(const Polynomial&)const;
    void normalize(Fraction&);
    RootRelationPolynomial save(const Polynomial&);
};
class Lowering {
    const Definition& definition;
    Algebra& algebra;
    std::map<std::size_t,Fraction> memo;
    Fraction get(std::size_t);
public:
    std::vector<Divisor> divisors;
    Lowering(const CheckedDefinition& d,Algebra& a):definition(SupportAccess::definition(d)),algebra(a){}
    Fraction source(const SourceId&);
    Fraction checked_node(std::size_t node){return get(node);}
};
Interval product(const Interval&,const Interval&,Algebra&);
Interval power(const Interval&,unsigned,Algebra&);
Interval evaluate(const Polynomial&,const std::array<Interval,3>&,Algebra&);
std::optional<Interval> quotient(const Interval&,const Interval&,Algebra&);
RootRelationInterval save(const Interval&,Algebra&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
