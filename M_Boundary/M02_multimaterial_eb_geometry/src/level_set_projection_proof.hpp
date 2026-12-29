// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/level_set_projection.hpp>
#include "analysis_budget_detail.hpp"
#include "implicit_detail.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace algoplasma::geometry::implicit::detail::projection {
using Interval=ibex::Interval;
using FieldWorkspace=::algoplasma::geometry::implicit::Workspace;

[[noreturn]] inline void raise(const Diagnostic& d){
    fail(d.code,d.message,d.location);
}
template<class T>
T unwrap(Result<T> result){
    if(!result)raise(result.diagnostics.front());
    return std::move(*result.value);
}

inline double span(double high,double low){
    return (Interval(high)-Interval(low)).ub();
}
inline int direction(Bounds b){
    if(b.lower>0)return 1;
    if(b.upper<0)return -1;
    return 0;
}

struct Sample { double value=0,error=0; };
struct Cell {
    // Bit d selects the upper knot of source coordinate d. In RZ bit
    // one is always clear and coordinate one is the angle fixed at zero.
    std::array<Sample,8> corners{};
    std::array<Box,2> ends{};
    unsigned active=7;
    bool analytic=false;
    Box box(unsigned lo,unsigned hi) const{
        Box result;
        for(unsigned d=0;d<3;++d)
            result[d]={ends[(lo>>d)&1][d].lower,ends[(hi>>d)&1][d].upper};
        return result;
    }
};

/// Certify one closed cell. A coordinate subface is represented by the
/// bitmasks of its lower and upper corners. Its free axes are lo XOR hi.
class Evidence {
public:
    Evidence(const Cell& cell,FieldWorkspace& workspace,const SourceId& source,std::size_t nodes)
        :cell_(cell),workspace_(workspace),source_(source),nodes_(nodes){}

    FunctionRange range(const Box& box) const{
        charge_node();charge_record(nodes_);charge_evaluation();
        auto range=unwrap(workspace_.evaluate(source_,box));
        if(range.domain!=Domain::Valid||!range.value)
            fail("PROJECTION_DOMAIN","the complete closed field domain must be valid",source_.value);
        return range;
    }

    CellProjection inspect(){
        const auto box=cell_.box(0,cell_.active);
        const auto field=range(box);
        const auto value=samples(0,cell_.active);
        if(value.lower==0&&value.upper==0)
            fail("PROJECTION_ZERO_CELL","all vertices of one cell are zero","level set projection");
        const double error=bound(field,box,value);
        if(!std::isfinite(error))
            fail("PROJECTION_ERROR_RANGE","no finite field error enclosure","level set projection");
        if(auto sign=strict(field,value,error))
            return {error,sign<0?ProjectionProof::Negative:ProjectionProof::Positive};
        if(!field.derivative||field.smoothness!=Smoothness::Smooth)
            return {error,ProjectionProof::Unresolved};
        for(unsigned d=0;d<3;++d){
            const unsigned step=1u<<d;
            if(!(cell_.active&step))continue;
            const auto slope=direction((*field.derivative)[d]);
            if(!slope||!increasing(0,cell_.active,step,slope))continue;
            if(classify(0,cell_.active^step)==-slope&&classify(step,cell_.active)==slope)
                return {error,ProjectionProof::Bracketed};
        }
        return {error,regular(0,cell_.active,field)?ProjectionProof::RegularTrace:ProjectionProof::Unresolved};
    }
private:
    const Cell& cell_;
    FieldWorkspace& workspace_;
    const SourceId& source_;
    std::size_t nodes_;

    Bounds samples(unsigned lo,unsigned hi) const{
        Bounds values{cell_.corners[lo].value,cell_.corners[lo].value};
        for(unsigned i=lo;i<=hi;++i)if((i&lo)==lo&&(i|hi)==hi){
            const auto y=cell_.corners[i].value;
            values.lower=std::min(values.lower,y);
            values.upper=std::max(values.upper,y);
        }
        return values;
    }

    double bound(const FunctionRange& f,const Box& box,Bounds values) const{
        // Convex combinations stay inside the sampled min/max. This bound
        // remains available for a valid field without a usable derivative.
        const double coarse=std::max(span(f.value->upper,values.lower),span(values.upper,f.value->lower));
        if(!f.derivative||f.smoothness!=Smoothness::Smooth)return coarse;
        double rounding=0;
        for(const auto& v:cell_.corners)rounding=std::max(rounding,v.error);
        Interval result(rounding);
        // Subtract the affine function with gradient at each derivative
        // interval's midpoint. Simplex interpolation is exact on that part.
        // In axis d the mean barycentric vertex distance is 2t(1-t)h <= h/2.
        for(unsigned d=0;d<3;++d)if(cell_.active&(1u<<d)){
            const auto gradient=(*f.derivative)[d];
            if(gradient.lower==gradient.upper)continue;
            const auto width=span(box[d].upper,box[d].lower);
            const auto variation=span(gradient.upper,gradient.lower);
            if(!std::isfinite(width)||!std::isfinite(variation))return coarse;
            result+=Interval(width)*Interval(variation)/Interval(4);
        }
        return std::min(coarse,result.ub());
    }

    static int strict(const FunctionRange& f,Bounds values,double error=std::numeric_limits<double>::max()){
        if(values.lower>0&&(f.value->lower>0||values.lower>error))return 1;
        if(values.upper<0&&(f.value->upper<0||values.upper< -error))return -1;
        return 0;
    }
    bool increasing(unsigned lo,unsigned hi,unsigned step,int sign) const{
        // The derivative of each simplex along this axis is the sampled
        // difference of one parallel edge divided by the positive cell width.
        for(unsigned i=lo;i<=hi;++i)if((i&lo)==lo&&(i|hi)==hi&&!(i&step)){
            if(sign*cell_.corners[i|step].value<=sign*cell_.corners[i].value)return false;
        }
        return true;
    }

    // Cache the 3^d coordinate strata within this cell. Vertices already
    // carry independently certified signs, including exact zeroes.
    enum { zero=2,regular_cut=3,uncertain=4 };
    std::array<int,64> status_{};
    int classify(unsigned lo,unsigned hi){
        if(lo==hi){
            const auto value=cell_.corners[lo].value;
            return value<0?-1:value>0?1:zero;
        }
        auto& proof=status_[8*lo+hi];
        if(proof)return proof;
        const auto field=range(cell_.box(lo,hi));
        const auto values=samples(lo,hi);
        if(auto sign=strict(field,values))return proof=sign;
        if(values.lower==0&&values.upper==0){
            if(field.sign==Sign::Zero)return proof=zero;
            // An exact decimal knot can widen to two binary endpoints.
            // Zero tangential derivatives propagate a proved vertex zero
            // across the exact physical trace despite that widening.
            if(field.derivative&&field.smoothness==Smoothness::Smooth){
                bool constant=true;
                for(unsigned d=0;d<3;++d)if((lo^hi)&(1u<<d)){
                    const auto slope=(*field.derivative)[d];
                    if(slope.lower!=0||slope.upper!=0)constant=false;
                }
                if(constant)return proof=zero;
            }
        }
        return proof=regular(lo,hi,field)?regular_cut:uncertain;
    }
    int strict_increase(unsigned lo,unsigned hi,unsigned axis,Bounds slope)const{
        if(auto sign=direction(slope))return sign;
        if(!cell_.analytic||(slope.lower<0&&slope.upper>0)||slope.lower==slope.upper)return 0;
        // A one-sided derivative may include zero at a tangent endpoint.
        // On each analytic fibre a nontrivial derivative cannot vanish
        // on an interval. One strictly signed transverse section proves
        // nontriviality for every fibre, including boundary fibres.
        const auto a=cell_.ends[0][axis].upper,b=cell_.ends[1][axis].lower;
        const auto t=.5*a+.5*b;
        if(!(t>a&&t<b))return 0;
        auto section=cell_.box(lo,hi);
        section[axis]={t,t};
        const auto probe=range(section);
        if(!probe.derivative||probe.smoothness!=Smoothness::Smooth)return 0;
        const int sign=slope.lower==0?1:-1;
        return direction((*probe.derivative)[axis])==sign?sign:0;
    }
    bool regular(unsigned lo,unsigned hi,const FunctionRange& f){
        if(!f.derivative||f.smoothness!=Smoothness::Smooth)return false;
        const auto free=lo^hi;
        bool monotone=false;
        for(unsigned d=0;d<3;++d)if(free&(1u<<d)){
            const auto sign=strict_increase(lo,hi,d,(*f.derivative)[d]);
            if(sign&&increasing(lo,hi,1u<<d,sign)){monotone=true;break;}
        }
        if(!monotone)return false;
        for(unsigned step=1;step<=4;step*=2)if(free&step){
            if(classify(lo,hi^step)==uncertain||classify(lo|step,hi)==uncertain)return false;
        }
        return true;
    }
};
} // namespace algoplasma::geometry::implicit::detail::projection

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
