// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "integration_support.hpp"
#include <algoplasma/geometry/planar_algebraic.hpp>
#include <gmpxx.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace algoplasma::geometry::implicit::detail::integration::section {
using Q=mpq_class;
inline Real real(const Q& q) { return number(q.get_str()); }

// Evaluate an identified coordinate of the form m + cbrt(d). Check the
// coefficient identity and the certified enclosure before converting. The
// rationalized difference retains a small displacement from a local origin.
inline Real cubic_coordinate(const AlgebraicRootAddress& address,const Q& origin){
    const auto& p=address.polynomial;
    const Q a(p[3]),b(p[2]),c(p[1]),e(p[0]);
    if(!a||b*b!=3*a*c)throw MissingSupport("unsupported section cubic address");
    const Q center=-b/(3*a);
    const Q d=-e/a-center*center*center;
    const Q lo=Q(address.lower)-center,hi=Q(address.upper)-center;
    if(lo*lo*lo>d||hi*hi*hi<d)throw MissingSupport("inconsistent section cubic trim");
    const Q shift=center-origin;
    const Real m=real(shift),root=std::cbrt(real(d));
    if(sgn(shift)*sgn(d)>=0)return m+root;
    return real(shift*shift*shift+d)/(m*m-m*root+root*root);
}

// Evaluate a quadratic at a certified trim x=m+r, r^2=d. The distinction
// between a zero and a small positive radicand matters at a vertical tangent.
// Compare conjugates before converting any coefficient to working precision.
struct Trim {
    Q m,d;
    int direction;

    explicit Trim(const AlgebraicRootAddress& x) : direction(1) {
        if (x.lower==x.upper) {
            m=Q(x.lower);
            return;
        }
        const auto& p=x.polynomial;
        if (p.size()<2 || p.size()>3) throw MissingSupport("unsupported section vertex degree");
        const Q a(p.size()==2 ? "0" : p[2]), b(p[1]), c(p[0]);
        if (!a) {
            if (!b) throw MissingSupport("missing section vertex coordinate");
            m=-c/b;
            return;
        }
        m=-b/(2*a);
        d=m*m-c/a;
        if (d<0) throw MissingSupport("invalid real section vertex");
        const Q lo=Q(x.lower)-m, hi=Q(x.upper)-m;
        if (lo<=0 && lo*lo>=d && (hi>=0 || hi*hi<=d)) direction=-1;
    }
    struct Quantity {
        Q center,scale,square;
        Q norm() const { return center*center-scale*scale*square; }
        int sign() const {
            if (!scale || !square) return sgn(center);
            if (sgn(center)*sgn(scale)>=0) return sgn(scale);
            return sgn(center)*sgn(norm());
        }
        Real approximate() const {
            if (!scale || !square) return real(center);
            const Real offset=real(scale)*std::sqrt(real(square));
            if (sgn(center)*sgn(scale)>=0) return real(center)+offset;
            // Rationalize subtraction, including the exactly vanishing case.
            return real(norm())/(real(center)-offset);
        }
    };
    Quantity at(const Q& a,const Q& b,const Q& c) const {
        return {a*(m*m+d)+b*m+c,direction*(2*a*m+b),d};
    }
};

// Admitted carriers are a conic C or a pair of levels C^2-k^2. Check
// that identity over Q before using either of the ordered square roots.
// Completing the square gives (v-center-slope*u)^2 = a*u^2+b*u+c +/- k.
struct Fiber {
    Q center,slope,a,b,c,gap;

    explicit Fiber(const AlgebraicPolynomial& carrier) {
        std::array<std::array<Q,5>,5> p{};
        unsigned degree=0;
        for (const auto& t : carrier.terms) {
            if (t.u+t.v>4) throw MissingSupport("unsupported compact section carrier degree");
            p[t.u][t.v]=Q(t.coefficient);
            degree=std::max(degree,t.v);
        }
        if ((degree!=2 && degree!=4) || !p[0][degree])
            throw MissingSupport("compact section needs a quadratic fiber");
        const Q scale=p[0][degree];
        for (auto& row : p) for (auto& t : row) t/=scale;
        if (degree==4) {
            // Recover the monic square from its leading three v coefficients.
            std::array<std::array<Q,3>,3> q{};
            q[0][2]=1;
            q[0][1]=p[0][3]/2;
            q[1][1]=p[1][3]/2;
            q[0][0]=(p[0][2]-q[0][1]*q[0][1])/2;
            q[1][0]=p[1][2]/2-q[0][1]*q[1][1];
            q[2][0]=(p[2][2]-q[1][1]*q[1][1])/2;
            for (int i=0;i<=2;++i) for (int j=0;j<=2-i;++j)
                for (int k=0;k<=2;++k) for (int l=0;l<=2-k;++l)
                    p[i+k][j+l]-=q[i][j]*q[k][l];
            const Q square=-p[0][0];
            p[0][0]=0;
            for (const auto& row : p) for (const auto& t : row)
                if (t) throw MissingSupport("compact section carrier is not a pair of quadratic levels");
            if (square<=0 || !mpz_perfect_square_p(square.get_num_mpz_t()) ||
                !mpz_perfect_square_p(square.get_den_mpz_t()))
                throw MissingSupport("compact section requires distinct rational levels");
            gap=Q(sqrt(square.get_num()),sqrt(square.get_den()));
            for (int i=0;i<=2;++i) for (int j=0;j<=2-i;++j) p[i][j]=q[i][j];
        } else {
            for (int i=0;i<=4;++i) for (int j=0;j<=4-i;++j)
                if (i+j>2 && p[i][j]) throw MissingSupport("nonconic compact section fiber");
        }
        center=-p[0][1]/2;
        slope=-p[1][1]/2;
        a=slope*slope-p[2][0];
        b=2*center*slope-p[1][0];
        c=center*center-p[0][0];
    }

    Real ordinate(const Trim& x,std::size_t ordinal) const {
        const auto outer=x.at(a,b,c+gap);
        if (outer.sign()<0) throw MissingSupport("nonreal compact section point");
        // Point ordinals count each repeated root once. A point may be
        // encoded on a different carrier from either incident open arc.
        const auto inner=x.at(a,b,c-gap);
        const int inside=gap ? inner.sign() : -1;
        const unsigned count=!outer.sign() ? 1 : inside<0 ? 2 : inside==0 ? 3 : 4;
        if (ordinal>=count) throw MissingSupport("invalid section point ordinal");
        const Real mid=x.at(0,slope,center).approximate();
        if (2*ordinal==count-1) return mid;
        const bool outside=ordinal==0 || ordinal==count-1;
        const Real root=std::sqrt((outside ? outer : inner).approximate());
        const int sign=2*ordinal<count-1 ? -1 : 1;
        if (sign*mid>=0) return mid+sign*root;
        const Q level=c+(outside ? 1 : -1)*gap;
        return x.at(slope*slope-a,2*center*slope-b,center*center-level).approximate()/(mid-sign*root);
    }

    struct Branch {
        Real left,right;
        int sign;
        Q level;
    };
    Branch arc(const Trim& left,const Trim& right,int ordinal) const {
        int count=2;
        if (gap) {
            // The atlas has already split every change of fiber order. At a
            // pair of zero trims, q(u)=a*(u-from)*(u-to) fixes the open sign.
            const Q inner=c-gap;
            const int l=left.at(a,b,inner).sign(),r=right.at(a,b,inner).sign();
            if (l>0 || r>0 || (!l && !r && a<0)) count=4;
        }
        if (ordinal<0 || ordinal>=count) throw MissingSupport("invalid compact section branch ordinal");
        const Q level=c+(ordinal==0 || ordinal==count-1 ? 1 : -1)*gap;
        const auto lo=left.at(a,b,level),hi=right.at(a,b,level);
        if (lo.sign()<0 || hi.sign()<0 || (!lo.sign() && !hi.sign() && a>=0))
            throw MissingSupport("invalid compact section branch trim");
        return {lo.approximate(),hi.approximate(),2*ordinal<count ? -1 : 1,level};
    }
};
} // namespace algoplasma::geometry::implicit::detail::integration::section

// 2026-12-26 17:17 +0800 | Kunpeng Zhong | update (Codex-assisted)
