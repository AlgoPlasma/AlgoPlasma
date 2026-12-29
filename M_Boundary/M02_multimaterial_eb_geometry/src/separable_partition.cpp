// SPDX-License-Identifier: GPL-3.0-only
#include "separable_partition.hpp"
#include "scoped_mpfr_detail.hpp"
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
[[noreturn]] void unresolved(const char* why){
    fail("PROFILE_PARTITION_UNRESOLVED",why,"separable profiles");
}
Q floor_integer(const Q& q,Work& w){
    w.node();
    Q whole=0;
    mpz_fdiv_q(mpq_numref(whole.mpq()),mpq_numref(q.mpq()),mpq_denref(q.mpq()));
    w.number(whole);
    return whole;
}
bool odd(const Q& whole){return mpz_odd_p(mpq_numref(whole.mpq()))!=0;}
Q phase(const Harmonic& wave,const Q& x,Work& w){
    return w.add(w.mul(wave.rate,x),wave.phase);
}
struct Number {
    mpfr_t n;
    explicit Number(mpfr_prec_t prec){mpfr_init2(n,prec);}
    ~Number(){mpfr_clear(n);}
    Number(const Number&)=delete;
    Number& operator=(const Number&)=delete;
};
// Fold the exact phase before rounding. On [0,pi/2] cosine is decreasing.
// The rounded upper angle can exceed pi/2 slightly but remains below pi.
int directed_sign(const Q& offset,const std::map<Q,Q>& waves,mpfr_prec_t prec,Work& w,
                  long double* distance){
    Number lo(prec),hi(prec),a(prec),b(prec),left(prec),right(prec);
    mpfr_set_q(lo.n,offset.mpq(),MPFR_RNDD);
    mpfr_set_q(hi.n,offset.mpq(),MPFR_RNDU);
    for(const auto& [t,weight]:waves){
        if(weight==0)continue;
        charge_evaluation();
        mpfr_const_pi(a.n,MPFR_RNDD);
        mpfr_const_pi(b.n,MPFR_RNDU);
        mpfr_mul_q(a.n,a.n,t.mpq(),MPFR_RNDD);
        mpfr_mul_q(b.n,b.n,t.mpq(),MPFR_RNDU);
        mpfr_cos(left.n,b.n,MPFR_RNDD);
        mpfr_cos(right.n,a.n,MPFR_RNDU);
        mpfr_mul_q(a.n,weight>0?left.n:right.n,weight.mpq(),MPFR_RNDD);
        mpfr_mul_q(b.n,weight>0?right.n:left.n,weight.mpq(),MPFR_RNDU);
        mpfr_add(lo.n,lo.n,a.n,MPFR_RNDD);
        mpfr_add(hi.n,hi.n,b.n,MPFR_RNDU);
    }
    w.comparison();
    if(!mpfr_number_p(lo.n)||!mpfr_number_p(hi.n)||mpfr_cmp(lo.n,hi.n)>0)
        unresolved("invalid directed enclosure");
    const int sign=mpfr_sgn(lo.n)>0?1:mpfr_sgn(hi.n)<0?-1:0;
    if(sign&&distance){
        const auto lower=mpfr_get_ld(lo.n,MPFR_RNDD);
        const auto upper=mpfr_get_ld(hi.n,MPFR_RNDU);
        const auto scale=std::max(std::abs(lower),std::abs(upper));
        if(std::isfinite(scale)&&upper-lower<=std::ldexp(scale,-56))
            *distance=std::abs(lower/2+upper/2);
    }
    return sign;
}
std::optional<Q> turning_point(const Profiles& p,unsigned k,const Box& box,Work& w){
    const auto& lo=box.lower[k];const auto& hi=box.upper[k];
    w.comparison();
    if(p.fold==k&&lo<p.center&&p.center<hi)return p.center;
    if(!p.wave[k])return {};
    const auto& wave=*p.wave[k];
    auto l=phase(wave,lo,w),h=phase(wave,hi,w);
    if(l>h)std::swap(l,h);
    const auto first=w.add(floor_integer(l,w),1);
    if(first>=h)return {};
    if(w.add(first,1)<h)unresolved("more than one interior turning point on a grid interval");
    return w.div(w.add(first,-wave.phase),wave.rate);
}
}
// Differentiate the original wave. Fold the rational sine argument to
// [0,1/2] before rounding. cos(pi*(1/2-t)) is monotone on that interval.
std::array<Q,2> harmonic_slope(const Harmonic& wave,const Q& x,std::size_t precision,Work& w){
    const auto angle=phase(wave,x,w);
    const auto whole=floor_integer(angle,w);
    auto t=w.add(angle,-whole);
    if(t==0||wave.weight==0||wave.rate==0)return {Q(0),Q(0)};
    auto scale=w.mul(wave.weight,wave.rate);
    if(!odd(whole))scale=-scale;
    if(t>Q(1,2))t=w.add(1,-t);
    t=w.add(Q(1,2),-t);
    ScopedMpfrEnvironment scope("profile direction","gradient bounds require thread-local MPFR state");
    // Normalization validates the caller's precision cap. Keep sufficient
    // guard bits here even for a deliberately coarse final unit vector.
    const auto prec=std::max<std::size_t>(96,precision);
    w.record(w.product(8,prec));charge_evaluation();
    Number lo(prec),hi(prec),a(prec),b(prec);
    mpfr_const_pi(lo.n,MPFR_RNDD);mpfr_const_pi(hi.n,MPFR_RNDU);
    mpfr_mul_q(a.n,lo.n,t.mpq(),MPFR_RNDD);mpfr_mul_q(b.n,hi.n,t.mpq(),MPFR_RNDU);
    mpfr_cos(a.n,a.n,MPFR_RNDU);mpfr_cos(b.n,b.n,MPFR_RNDD);
    if(!mpfr_number_p(a.n)||!mpfr_number_p(b.n))unresolved("invalid derivative enclosure");
    if(mpfr_sgn(b.n)<0)mpfr_set_zero(b.n,1);
    mpfr_mul(lo.n,lo.n,b.n,MPFR_RNDD);mpfr_mul(hi.n,hi.n,a.n,MPFR_RNDU);
    Q l,h;
    mpfr_get_q(l.mpq(),lo.n);mpfr_get_q(h.mpq(),hi.n);
    if(scale<0)std::swap(l,h);
    return {w.mul(scale,l),w.mul(scale,h)};
}

// The common trigonometric part is shared by all branches. Exact rational
// values and identical reduced phases are combined before interval tests.
int profile_sign(const Profiles& p,const Q& affine,const Point& x,Work& w,long double* distance){
    Q offset=affine;
    std::map<Q,Q> waves;
    for(unsigned k=0;k<3;++k)if(p.wave[k]){
        const auto& wave=*p.wave[k];
        const auto angle=phase(wave,x[k],w);
        const auto whole=floor_integer(angle,w);
        Q t=w.add(angle,-whole);
        Q weight=odd(whole)?-wave.weight:wave.weight;
        w.comparison();
        if(t>Q(1,2)){t=w.add(1,-t);weight=-weight;}
        if(t==0)offset=w.add(offset,weight);
        else if(t==Q(1,3))offset=w.add(offset,w.div(weight,2));
        else if(t!=Q(1,2)){
            w.record();
            auto& factor=waves[t];
            factor=w.add(factor,weight);
            if(factor==0)waves.erase(t);
        }
    }
    if(waves.empty()&&!distance)return mpq_sgn(offset.mpq());
    ScopedMpfrEnvironment scope("profile sign","directed cosine bounds require thread-local MPFR state");
    const auto retries=refinement_limit(w.work.budget.line.maximum_refinement_steps);
    std::size_t step=0;
    for(int precision=96;precision<=768;precision*=2){
        const int sign=directed_sign(offset,waves,precision,w,distance);
        if(waves.empty())return sign;
        if(sign)return sign;
        if(precision==768||step==retries)break;
        charge_refinement();
        ++step;
    }
    unresolved("cosine enclosure includes zero without an exact identity");
}
Cell profile_partition(const Field& f,const Box& box,Work& w){
    const auto& p=*f.profiles;
    std::array<std::optional<Q>,3> knots;
    unsigned split=0;
    for(unsigned k=0;k<3;++k){
        knots[k]=turning_point(p,k,box,w);
        if(knots[k])split|=1u<<k;
    }
    Cell cell;
    for(unsigned i=0;i<8;++i)if((i&split)==i){
        auto sub=box;
        Point mid;
        for(unsigned k=0;k<3;++k){
            if(knots[k])((i>>k)&1u?sub.lower:sub.upper)[k]=*knots[k];
            mid[k]=w.div(w.add(sub.lower[k],sub.upper[k]),2);
        }
        // On this whole box the branch difference is affine in the fold
        // coordinate alone and any interior switch was already split.
        unsigned term=0;
        if(p.fold){
            const auto a=polynomial_part(f,0,mid,w),b=polynomial_part(f,1,mid,w);
            w.comparison();
            if(a==b)unresolved("non-strict branch order");
            term=f.maximum?b>a:b<a;
        }
        unsigned low=0;
        for(unsigned k=0;k<3;++k){
            bool decreasing=f.terms[term].linear[k]<0;
            if(p.wave[k]){
                const auto& wave=*p.wave[k];
                const auto t=phase(wave,mid[k],w);
                const auto n=floor_integer(t,w);
                if(n==t)unresolved("unresolved turn inside a monotone interval");
                decreasing=((wave.weight>0)==(wave.rate>0))!=odd(n);
            }
            if(decreasing)low|=1u<<k;
        }
        // In an order simplex each point of the negative vertex hull is
        // coordinatewise below each point of the positive hull (in directed
        // coordinates). Each joining segment thus has one continuous root.
        append_monotone_box(f,box,sub,term,low,cell,w);
    }
    for(auto& wall:cell.walls){
        if(wall.empty())unresolved("missing wall");
        std::sort(wall.begin(),wall.end(),[&](const auto& a,const auto& b){
            w.comparison();return a.corners<b.corners;
        });
    }
    return cell;
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 17:26 +0800 | Kunpeng Zhong | edit (Codex-assisted)
