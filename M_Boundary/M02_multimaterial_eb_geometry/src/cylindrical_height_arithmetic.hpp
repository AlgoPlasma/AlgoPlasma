// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_height_proof.hpp"
#include "planar_affine_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail::height_arithmetic {
using Range=CylindricalHeightInterval;
class Exact {
public:
    explicit Exact(std::size_t bits):bits(bits){}
    Rational add(const Rational& a,const Rational& b)const{return affine_add(a,b,bits);}
    Rational mul(const Rational& a,const Rational& b)const{return affine_mul(a,b,bits);}
    Rational div(const Rational& a,const Rational& b)const{return affine_div(a,b,bits);}
    Range sum(const Range& a,const Range& b)const{return {add(a[0],b[0]),add(a[1],b[1])};}
    Range scale(const Rational& a,const Range& b)const{
        if(a==0)return {};
        const auto low=a>0?0:1;
        return {mul(a,b[low]),mul(a,b[1-low])};
    }
    Range multiply(const Range& a,const Range& b)const{
        const std::array<Rational,4> products{mul(a[0],b[0]),mul(a[0],b[1]),mul(a[1],b[0]),mul(a[1],b[1])};
        const auto pair=std::minmax_element(products.begin(),products.end());
        return {*pair.first,*pair.second};
    }
private:
    std::size_t bits;
};

inline int quadratic_sign(const Rational& base,const Rational& radical,const Rational& discriminant,const Exact& exact){
    charge_comparison();
    const int a=CORE::sign(base),b=CORE::sign(radical);
    if(discriminant==0)return a;
    if(a==0||b==0||a==b)return a==0?b:a;
    const auto square=exact.mul(base,base);
    const auto transformed=exact.mul(exact.mul(radical,radical),discriminant);
    charge_comparison();
    return square==transformed?0:square>transformed?a:b;
}
}

// 2026-12-13 18:16 +0800 | Kunpeng Zhong | create (Codex-assisted)
