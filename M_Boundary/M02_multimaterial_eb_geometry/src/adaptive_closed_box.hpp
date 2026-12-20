// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "adaptive_grid_proofs.hpp"
#include <algoplasma/geometry/implicit.hpp>
#include <algoplasma/geometry/cartesian_cell.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

namespace algoplasma::geometry::implicit::detail {

enum class PlaneProof { Domain, Sign, Monotonicity };
FunctionRange planar_range(const CheckedDefinition&,const PlanarRequest&,PlaneProof);
FunctionRange partition_cell_range(const ::algoplasma::geometry::implicit::Prepared&,const CellRequest&);

/// Optional range tightening for adaptive Cartesian joins. This is a proof
/// over closed boxes, independent of the topology depth and of leaf ownership.
class AdaptiveClosedBox {
public:
    AdaptiveClosedBox(::algoplasma::geometry::implicit::Workspace& workspace,const SourceId& source,std::array<int,3> axes)
        :workspace_(workspace),source_(source),axes_(axes),dimensions_(axes[2]<0?2:3){}

    void tighten(FunctionRange& range,const Box& box,bool need_derivative=true){
        if(!AdaptiveGridProofs::current()||range.sign!=Sign::Unresolved||!regular(range))return;
        for(int i=0;i<dimensions_;++i)if(strict((*range.derivative)[axes_[i]]))return;
        Box middle;
        if(!center(box,middle))return;
        const auto sample=evaluate(middle);
        if(!sample)return;
        // The sample only proposes a sign. A successful proof must cover
        // every child, including internal split planes and the outer rim.
        const auto attempt=[&](int field)->std::optional<Bounds>{
            const auto value=component(*sample,field);
            if(!strict(value))return {};
            return cover(box,range,field,value.lower>0,4,&*sample);
        };
        if(auto value=attempt(function)){
            range.value=*value;
            range.sign=value->lower>0?Sign::Positive:Sign::Negative;
            return;
        }
        if(!need_derivative)return;
        for(int i=0;i<dimensions_&&remaining_;++i){
            const int axis=axes_[i];
            if(auto derivative=attempt(axis)){
                (*range.derivative)[axis]=*derivative;
                return;
            }
        }
    }
private:
    static constexpr int function=3;
    ::algoplasma::geometry::implicit::Workspace& workspace_;
    const SourceId& source_;
    std::array<int,3> axes_;
    int dimensions_;
    unsigned remaining_=3072; // Extra evaluations, shared by all sign attempts.

    static bool valid(Bounds b){
        return std::isfinite(b.lower)&&std::isfinite(b.upper)&&b.lower<=b.upper;
    }
    static bool regular(const FunctionRange& x){
        return x.domain==Domain::Valid&&x.smoothness==Smoothness::Smooth&&x.value&&valid(*x.value)&&
               x.derivative&&std::all_of(x.derivative->begin(),x.derivative->end(),valid);
    }
    static bool strict(Bounds x){return x.lower>0||x.upper<0;}
    static Bounds component(const FunctionRange& x,int field){
        return field==function?*x.value:(*x.derivative)[field];
    }
    static bool center(const Box& b,Box& middle){
        for(int i=0;i<3;++i){
            if(!valid(b[i]))return false;
            const double m=b[i].lower+0.5*(b[i].upper-b[i].lower);
            if(!(m>=b[i].lower&&m<=b[i].upper))return false;
            middle[i]={m,m};
        }
        return true;
    }
    std::optional<FunctionRange> evaluate(const Box& b){
        if(!remaining_)return {};
        --remaining_;
        charge_evaluation();
        auto result=workspace_.evaluate(source_,b);
        if(!result)rethrow_numeric_environment_failure(result.diagnostics);
        if(!result||!regular(*result.value))return {};
        return std::move(result.value);
    }
    static double up(double x){return std::nextafter(x,std::numeric_limits<double>::infinity());}
    static Bounds intersect_mean_value(Bounds value,const Box& b,const Box& middle,
                                       const FunctionRange& range,Bounds sample){
        // Bound |f(x)-f(m)| by sum_i radius_i * sup |partial_i f|.
        // Even a fixed decimal face may span two adjacent doubles. Include
        // that third width in the estimate although it is never subdivided.
        double radius=0;
        for(int i=0;i<3;++i){
            const auto d=(*range.derivative)[i];
            const double width=up(std::max(b[i].upper-middle[i].lower,middle[i].lower-b[i].lower));
            radius=up(radius+up(width*std::max(std::abs(d.lower),std::abs(d.upper))));
        }
        if(!std::isfinite(radius))return value;
        return {std::max(value.lower,-up(radius-sample.lower)),std::min(value.upper,up(sample.upper+radius))};
    }

    std::optional<Bounds> cover(const Box& box,const FunctionRange& range,int field,bool positive,
                                int depth,const FunctionRange* known_center=nullptr){
        charge_node();
        auto value=component(range,field);
        if(strict(value))return (value.lower>0)==positive?std::optional<Bounds>(value):std::nullopt;
        Box middle;
        if(!center(box,middle))return {};
        std::optional<FunctionRange> local;
        if(!known_center){
            local=evaluate(middle);
            if(!local)return {};
            known_center=&*local;
        }
        const auto sample=component(*known_center,field);
        if(positive?sample.upper<=0:sample.lower>=0)return {};
        if(field==function){
            value=intersect_mean_value(value,box,middle,range,sample);
            if(!valid(value))return {};
            if(strict(value))return (value.lower>0)==positive?std::optional<Bounds>(value):std::nullopt;
        }
        if(!depth||!remaining_)return {};
        Bounds hull{};
        for(int mask=0;mask<(1<<dimensions_);++mask){
            Box part=box;
            for(int j=0;j<dimensions_;++j){
                const int a=axes_[j];const auto m=middle[a].lower;
                if(!(box[a].lower<m&&m<box[a].upper))return {};
                if(mask&(1<<j))part[a].lower=m;else part[a].upper=m;
            }
            auto child=evaluate(part);
            if(!child)return {};
            const auto proof=cover(part,*child,field,positive,depth-1);
            if(!proof)return {};
            if(!mask)hull=*proof;
            else hull={std::min(hull.lower,proof->lower),std::max(hull.upper,proof->upper)};
        }
        return hull;
    }
};

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | create (Codex-assisted)
