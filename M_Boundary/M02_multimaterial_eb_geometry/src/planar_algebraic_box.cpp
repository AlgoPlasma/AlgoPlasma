// SPDX-License-Identifier: GPL-3.0-only
#include "planar_algebraic_box.hpp"
#include "ordered_root_relation_algebra.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
using root_relation::Q;
using root_relation::Algebra;
struct Axis {Q lo,hi;};

// Transform a line of power coefficients into those of
// (1+t)^n p((lo + hi*t)/(1+t)). These are the Bernstein coefficients on
// [lo,hi] multiplied by positive binomials. All operations are rational.
void transform(Q* a,std::size_t stride,std::size_t n,const Axis& x,Algebra& math){
    const auto width=math.add(x.hi,math.negate(x.lo));
    auto at=[&](std::size_t i)->Q&{return a[i*stride];};
    // Translate to lo, then rescale the variable to [0,1].
    for(std::size_t j=0;j<n;++j)for(auto i=n;i>j;--i)
        at(i-1)=math.add(at(i-1),math.multiply(x.lo,at(i)));
    Q power(1);
    for(std::size_t i=1;i<=n;++i){
        power=math.multiply(power,width);
        at(i)=math.multiply(at(i),power);
    }
    // Substitute t/(1+t) and clear the positive denominator.
    for(std::size_t j=1;j<=n;++j)for(auto i=j;i>0;--i)
        at(i)=math.add(at(i),at(i-1));
}

// A mixed or zero coefficient is inconclusive, including all possible
// contacts with the closed rectangle. Leave those cases to the native kernel.
int strict_sign(const AlgebraicPolynomial& p,const std::array<Axis,2>& box,Algebra& math){
    if(p.terms.empty())return 0;
    auto& w=math.work;
    std::size_t u=0,v=0;
    for(const auto& term:p.terms){
        w.node();u=std::max<std::size_t>(u,term.u);v=std::max<std::size_t>(v,term.v);
    }
    const auto stride=v+1;
    w.record((u+1)*stride);
    std::vector<Q> a((u+1)*stride,Q(0));
    // Native reconstruction clears all denominators before querying a
    // carrier. The product bounds the LCM, including constant polynomials.
    std::size_t scale_bits=1,numerator_bits=0;
    for(const auto& term:p.terms){
        auto& q=a[term.u*stride+term.v];q=w.derived(term.coefficient);
        scale_bits+=w.denominator_bits(q);
        numerator_bits=std::max(numerator_bits,w.numerator_bits(q));
    }
    if(scale_bits+numerator_bits>math.limits.derived_bits)return 0;
    if(u)for(std::size_t j=0;j<=v;++j)transform(a.data()+j,stride,u,box[0],math);
    if(v)for(std::size_t i=0;i<=u;++i)transform(a.data()+i*stride,1,v,box[1],math);
    const int sign=mpq_sgn(a.front().mpq());
    for(const auto& value:a){w.comparison();if(mpq_sgn(value.mpq())!=sign)return 0;}
    return sign;
}

AlgebraicPolynomial wall(const Q& q,bool vertical,geometry_internal::Work& w){
    AlgebraicPolynomial line;
    if(q!=0)line.terms.push_back({0,0,w.text(-Q(q.numerator()))});
    line.terms.push_back({vertical?1u:0u,vertical?0u:1u,w.text(Q(q.denominator()))});
    return line;
}

// Preserve Native::build's lexicographic corner order, sorted endpoint
// pairs and positively oriented face walk. A later exact point/curve query
// can therefore reconstruct the original partition with identical indices.
void rectangle(AlgebraicData& out,const std::array<Axis,2>& box,std::array<std::string,2> interior,
               const std::vector<TraceSign>& signs,geometry_internal::Work& w){
    w.record(9*(signs.size()+2)+4*12+4*8+24+4*5+5);
    out.strata.reserve(9);out.supports.resize(9);out.events.resize(4);
    for(std::size_t i=0;i<9;++i){
        out.supports[i].stratum=i;
        out.strata.push_back({i,i<4?0:i<8?1:2,i==8,signs,{},{}});
    }
    for(std::size_t p=0;p<4;++p){
        const auto& x=p<2?box[0].lo:box[0].hi;
        const auto& y=p%2?box[1].hi:box[1].lo;
        const auto u=w.text(x);
        AlgebraicRootAddress root{{w.text(-Q(x.numerator())),w.text(Q(x.denominator()))},u,u};
        out.supports[p].point=AlgebraicPointSupport{wall(y,false,w),std::move(root),0};
        out.supports[p].request_edges={RectangleEdge(p/2),RectangleEdge(2+p%2)};
        out.events[p].point=p;
    }
    auto& face=out.supports[8].face.emplace();
    face.interior_point=std::move(interior);
    // Canonical orientation is increasing coordinate. The interior lies
    // to the left of each of these directed uses.
    face.walks={{{4,-1},{5,1},{7,1},{6,-1}}};
    auto edge=[&](std::size_t i,std::size_t start,std::size_t end,RectangleEdge side,int ccw){
        const bool vertical=start/2==end/2;
        const auto& axis=box[vertical?0:1];
        auto& support=out.supports[i];
        support.request_edges={side};
        auto& arc=support.arc.emplace();
        arc.vertical=vertical;arc.endpoints={start,end};
        arc.carrier=wall(static_cast<unsigned>(side)%2?axis.hi:axis.lo,vertical,w);
        if(!vertical){arc.interior_branch=0;arc.endpoint_branches={0,0};}
        out.strata[i].boundary={start,end};out.strata[i].cofaces={8};
        out.strata[8].boundary.push_back(i);
        for(auto p:{start,end}){
            const int direction=p==start?1:-1;
            out.strata[p].cofaces.push_back(i);
            out.events[p].branches.push_back({i,direction});
            out.events[p].sectors.push_back({direction==ccw?std::optional<std::size_t>(8):std::nullopt});
        }
    };
    edge(4,0,1,RectangleEdge::FirstLower,-1);
    edge(5,0,2,RectangleEdge::SecondLower,1);
    edge(6,1,3,RectangleEdge::SecondUpper,-1);
    edge(7,2,3,RectangleEdge::FirstUpper,1);
    out.used.points=4;out.used.arcs=4;out.used.faces=1;
}
}

bool certify_strict_box(AlgebraicData& out,AnalysisWork& work){
    const auto& r=out.request;
    if(r.maximum_entities<9||!out.zero.empty())return false;
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    RootRelationLimits limits;
    limits.derived_bits=r.maximum_derived_bits;limits.input_bits=r.maximum_input_bits;
    Algebra math(limits,w);
    try{
        std::array<Axis,2> box;
        std::array<std::string,2> interior;
        for(unsigned i=0;i<2;++i){
            box[i]={math.original(r.lower[i]),math.original(r.upper[i])};
            const auto& x=box[i];
            // Each wall reconstructs as (coordinate - knot) with one
            // rational constant and one unit coefficient. Check the cleared
            // carrier and the sample before writing any part of the result.
            if(std::max(math.bits(x.lo),math.bits(x.hi))+2>limits.derived_bits)return false;
            interior[i]=math.text(math.divide(math.add(x.lo,x.hi),Q(2)));
        }
        w.record(out.analyses.size()+out.planes.size());
        std::vector<Sign> signs;
        for(const auto& analysis:out.analyses){
            const int n=strict_sign(analysis.numerator,box,math);
            if(!n)return false;
            const int d=strict_sign(analysis.denominator,box,math);
            if(!d)return false;
            for(const auto& original:analysis.original_denominators)
                if(!strict_sign(original,box,math))return false;
            signs.push_back(n==d?Sign::Positive:Sign::Negative);
        }
        std::vector<TraceSign> traces;
        for(const auto& plane:out.planes)traces.push_back({plane.spec.key,signs.at(plane.analysis)});
        rectangle(out,box,std::move(interior),traces,w);
        return true;
    }catch(const root_relation::NonCertificate&){
        // A forecast beyond the exact arithmetic capability is inconclusive.
        // Actual work-budget stops and numerical failures propagate unchanged.
        return false;
    }
}
}

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | create (Codex-assisted)
