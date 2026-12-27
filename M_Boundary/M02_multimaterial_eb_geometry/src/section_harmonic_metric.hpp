// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "section_height.hpp"
#include "integration_support.hpp"
#include "scoped_mpfr_detail.hpp"
#include <gmpxx.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace algoplasma::geometry::implicit::detail::integration::section::harmonic {
using Q=mpq_class;
using Bound=height::Bound;
struct Number {
    mpfr_t x;
    Number(){mpfr_init2(x,256);}
    ~Number(){mpfr_clear(x);}
    Number(const Number&)=delete;
};
inline Q exact(mpfr_srcptr x){
    if(!mpfr_number_p(x))throw MissingSupport("invalid harmonic chart enclosure");
    Q value;mpfr_get_q(value.get_mpq_t(),x);return value;
}
inline Q exact(Real t){
    Number n;
    mpfr_set_ld(n.x,t,MPFR_RNDN);
    return exact(n.x);
}
struct Range {
    Q low,high;
    Range shift(const Q& a)const{return {low+a,high+a};}
    Range scale(const Q& a)const{
        if(a<0)return {a*high,a*low};
        return {a*low,a*high};
    }
    Range widen(const Q& radius)const{return {low-radius,high+radius};}
    Real rounded()const{
        // The chart is exported in long double. Refuse an uncertain
        // opening even if both quadrature orders would make the same error.
        // Retain fifty relative bits before exporting to the moment
        // engine (its strictest requested tolerance is 1e-14).
        const Q magnitude=abs(low);
        if(high<low||((high-low)<<50)>magnitude)
            throw MissingSupport("harmonic coordinate exceeds chart precision");
        Number n;
        mpfr_set_q(n.x,low.get_mpq_t(),MPFR_RNDN);
        const auto value=mpfr_get_ld(n.x,MPFR_RNDN);
        if(!std::isfinite(value)||(std::abs(value)<std::numeric_limits<Real>::min()&&low!=0))
            throw MissingSupport("harmonic chart coordinate outside working range");
        return value;
    }
    Range difference(const Range& r)const{return {low-r.high,high-r.low};}
    Range product(const Range& r)const{
        const std::array<Q,4> p{low*r.low,low*r.high,high*r.low,high*r.high};
        const auto extremes=std::minmax_element(p.begin(),p.end());
        return {*extremes.first,*extremes.second};
    }
};

// Reduce in rational half-turns before the first rounding. Cosine is
// decreasing on [0,pi]. Handle its rational values exactly, including
// the zeros which fix the endpoints of a wall polygon.
inline Range cosine(Q phase){
    Q whole=0;
    mpz_fdiv_q(whole.get_num_mpz_t(),phase.get_num_mpz_t(),phase.get_den_mpz_t());
    phase-=whole;
    Q sign=mpz_odd_p(whole.get_num_mpz_t())?-1:1;
    if(phase>Q(1,2)){phase=1-phase;sign=-sign;}
    if(phase==0)return {sign,sign};
    if(phase==Q(1,2))return {};
    if(phase==Q(1,3))return {sign/2,sign/2};
    // Near a zero use sin(pi*(1/2-phase)). Near a peak retain the
    // decrement 2*sin(pi*phase/2)^2 before adding the affine term.
    const bool peak=phase<=Q(1,4);
    const Q residual=peak?Q(phase/2):Q(Q(1,2)-phase);
    Number a,b;
    mpfr_set_q(a.x,residual.get_mpq_t(),MPFR_RNDD);
    mpfr_set_q(b.x,residual.get_mpq_t(),MPFR_RNDU);
    mpfr_sinpi(a.x,a.x,MPFR_RNDD);
    mpfr_sinpi(b.x,b.x,MPFR_RNDU);
    const auto lo=exact(a.x),hi=exact(b.x);
    if(peak)return Range{1-2*hi*hi,1-2*lo*lo}.scale(sign);
    return Range{lo,hi}.scale(sign);
}

struct Wave {
    Q offset,drift,slope,weight,rate,phase;
    Q width,depth,start;
    int x,y,z,axis,orientation;
    Wave(const height::Law& h,int fixed,const geometry_internal::P3& origin,
         const geometry_internal::P3& extent)
        :x(h.x),y(h.y),z(h.z),axis(fixed),orientation(h.scale>0?1:-1){
        const auto& a=*h.wave();
        const Q u(origin[x].mpq()),v(origin[y].mpq());
        drift=Q(h.p[1].mpq());slope=Q(h.b[0].mpq());
        offset=Q(h.p[0].mpq())-Q(origin[z].mpq())+drift*u+slope*v;
        weight=Q(a.weight.mpq());rate=Q(a.rate.mpq());
        phase=rate*u+Q(a.phase.mpq());
        width=Q(extent[y].mpq());depth=Q(extent[z].mpq());start=u;
    }
    // The graph ordinates and the analytic derivative come from the saved
    // coefficients. Never convert a large oscillatory term separately from
    // a cancelling affine offset. Keep the signed trim numerator exact too.
    struct Sample {
        const Wave& h;
        Range value;
        Range bound(Bound end,int fibre)const{
            if(end==Bound::Lower)return {};
            if(end==Bound::Upper){
                const auto& size=fibre==h.y?h.width:h.depth;
                return {size,size};
            }
            if(end==Bound::Graph)return value;
            if(h.slope==0)throw MissingSupport("collapsed harmonic transverse trim");
            const Q level=end==Bound::Top?h.depth:Q(0);
            return value.shift(-level).scale(-1/h.slope);
        }
        Range ordinate(Bound end)const{
            if(end==Bound::Bottom)return {};
            if(end==Bound::Top)return {h.depth,h.depth};
            return end==Bound::Upper?value.shift(h.slope*h.width):value;
        }
    };
    Sample sample(const Q& u,const Q& error)const{
        const auto wave=cosine(phase+rate*u).scale(weight);
        const Q lipschitz=abs(drift)+4*abs(rate*weight);
        return {*this,wave.shift(offset+drift*u).widen(error*lipschitz)};
    }
    Real derivative(const Q& u,const Q& error)const{
        const auto sine=cosine(Q(1,2)-phase-rate*u).scale(-rate*weight);
        Number lo,hi;
        mpfr_const_pi(lo.x,MPFR_RNDD);mpfr_const_pi(hi.x,MPFR_RNDU);
        const auto a=exact(lo.x),b=exact(hi.x);
        const Range d{sine.low*(sine.low<0?b:a),sine.high*(sine.high>0?b:a)};
        return d.shift(drift).widen(16*abs(weight*rate*rate)*error).rounded();
    }
    struct Slab {
        Q first,span,error0,error1;
        Real start,length;
        Slab(const Wave& graph,const height::Trim& left,const height::Trim& right){
            ScopedMpfrEnvironment scope("height chart","harmonic metric requires thread-local MPFR state");
            first=Q(left.low.mpq())-graph.start;
            span=Q(right.low.mpq())-Q(left.low.mpq());
            error0=Q(left.high.mpq())-Q(left.low.mpq());
            error1=Q(right.high.mpq())-Q(right.low.mpq());
            start=left.offset;
            // Subtract the certified endpoints before exporting the span.
            length=Range{span-error0,span+error1}.rounded();
        }
    };
    // Every retained fibre is affine, with constant signed measure in t.
    struct Line {
        Metric metric{};
        int fibre,height;
        Real gap,ceiling;
        Metric at(Real t)const{
            auto value=metric;
            value.x[fibre]+=t*gap;
            if(height>=0)value.x[height]=(1-t)*metric.x[height]+t*ceiling;
            return value;
        }
    };
    // On the end plane each opening clips one rectangle by a line.
    // Its cyclic polygon is convex. Subtract vertices and enclose each
    // triangle determinant before rounding, including tiny upper clearances.
    void wall(Surface& out,const height::Opening& face)const{
        ScopedMpfrEnvironment scope("height chart","harmonic metric requires thread-local MPFR state");
        const auto row=sample(0,0);
        using Pair=std::array<Range,2>;
        const auto vertex=[&](const std::array<Bound,2>& p){
            return Pair{row.bound(p[0],y),p[1]==Bound::Graph?row.ordinate(p[0]):row.bound(p[1],z)};
        };
        const auto& ring=face.polygon;
        if(ring.size()<3)throw MissingSupport("incomplete harmonic end plane");
        const auto first=vertex(ring.front());
        const auto delta=[&](const auto& p){
            const auto v=vertex(p);
            auto u=v[0].difference(first[0]);
            auto w=v[1].difference(first[1]);
            // A pair of graph corners shares the same harmonic value.
            // Two level cuts also share one affine intercept.
            if(p[1]==Bound::Graph&&ring.front()[1]==Bound::Graph)w=u.scale(slope);
            const auto level=[](Bound b){return b==Bound::Bottom||b==Bound::Top;};
            if(level(p[0])&&level(ring.front()[0]))u=w.scale(1/slope);
            return Pair{u,w};
        };
        const auto vec=[&](const Pair& point){
            Vec v{};v[y]=point[0].rounded();v[z]=point[1].rounded();return v;
        };
        const auto anchor=vec(first);
        auto a=delta(ring[1]);
        for(std::size_t i=2;i<ring.size();++i){
            const auto b=delta(ring[i]);
            const auto det=a[0].product(b[1]).difference(a[1].product(b[0]));
            const auto jacobian=std::abs(det.rounded());
            if(!jacobian)throw MissingSupport("collapsed harmonic wall triangle");
            const auto u=vec(a),v=vec(b);
            const auto fixed=x;
            out.charts.push_back({[=](Real s,Real t){
                Metric m{};
                for(int k=0;k<3;++k)m.x[k]=s*u[k]+(1-s)*t*v[k];
                m.normal[fixed]=(1-s)*jacobian;
                return m;
            },true,1,anchor});
            a=b;
        }
    }
    Line line(const height::Tile& tile,const Slab& slab,Real s)const{
        ScopedMpfrEnvironment scope("height chart","harmonic metric requires thread-local MPFR state");
        // G.T stored isolating intervals. Interpolate their exact lower
        // coordinates and propagate the remaining uncertainty by |H'| and
        // |H''|, using pi < 4. No equation is solved in this chart.
        const Q a=exact(s);
        const Q u=slab.first+a*slab.span;
        const Q error=(1-a)*slab.error0+a*slab.error1;
        const auto row=sample(u,error);
        const int fibre=axis==y?z:y;
        const auto low=row.bound(tile.lower,fibre),high=row.bound(tile.upper,fibre);
        const auto gap=high.difference(low);
        if(gap.low<=0)throw MissingSupport("unresolved harmonic aperture");
        Line line{{},fibre,axis==3?z:-1,gap.rounded(),0};
        const Real area=line.gap*slab.length;
        auto& m=line.metric;
        m.x[x]=slab.start+s*slab.length;
        m.x[fibre]=low.rounded();
        if(axis!=3)m.normal[axis]=area;
        else{
            // Neither endpoint subtraction may follow floating conversion.
            // The height is a convex combination of bounded ordinates.
            m.x[z]=row.ordinate(tile.lower).rounded();
            line.ceiling=row.ordinate(tile.upper).rounded();
            m.normal[z]=orientation*area;
            m.normal[x]=-m.normal[z]*derivative(u,error);
            m.normal[y]=-m.normal[z]*Range{slope,slope}.rounded();
        }
        return line;
    }
};
} // namespace algoplasma::geometry::implicit::detail::integration::section::harmonic

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
