// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cmath>

namespace solver_rows {
using Point=std::array<double,3>;
using Power=std::array<unsigned,3>;
constexpr unsigned fact(unsigned n){return n?n*fact(n-1):1;}

// Translate a stored central moment to an independently chosen origin and
// length scale. Form the differences of centres before taking powers.
template<class Value>
double shifted(const Point& center,const Point& origin,const Point& scale,Power p,Value value){
    long double sum=0;
    for(unsigned i=0;i<=p[0];++i)
    for(unsigned j=0;j<=p[1];++j)
    for(unsigned k=0;k<=p[2];++k){
        const Power q{i,j,k};
        long double v=value(q);
        for(unsigned d=0;d<3;++d){
            const auto m=p[d]-q[d];
            const long double x=static_cast<long double>(center[d])-origin[d];
            v*=fact(p[d])/(fact(m)*fact(q[d]))*std::pow(x,int(m))/
               std::pow(static_cast<long double>(scale[d]),int(p[d]));
        }
        sum+=v;
    }
    return double(sum);
}
} // namespace solver_rows

// 2026-12-27 13:55 +0800 | Kunpeng Zhong | create (Codex-assisted)
