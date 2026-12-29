// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_geometry.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Q;using geometry_internal::Work;
const AlgebraicPointSupport& native_point(const TransverseContext& c,const TransverseNativeAddress& p){return *c.charts.at(p.chart).partition.supports().at(p.stratum).point;}
Sign sign(const TransverseChart& chart,std::size_t stratum,const TraceKey& trace){
    for(const auto& fact:chart.partition.strata().at(stratum).signs)if(fact.trace==trace)return fact.sign;
    fail("TRANSVERSE_NATIVE_FACT","actual owning native source fact required","transverse geometry");
}
int integer(Sign s){return s==Sign::Negative?-1:s==Sign::Positive?1:s==Sign::Zero?0:2;}
Sign original_sign(const TransverseContext& c,const TransverseNativeAddress& p,std::size_t source){
    const auto& chart=c.charts.at(p.chart);
    if(std::holds_alternative<TransverseRootEmbedding>(chart.embedding)){
        const auto& lift=std::get<TransverseRootEmbedding>(chart.embedding);
        if(source==lift.source)return Sign::Zero;
        auto equality=integer(sign(chart,p.stratum,chart.partition.planes().at(4).spec.key));
        support_internal::require(equality!=2,"TRANSVERSE_ORIGINAL_FACT","complete original-root equality fact required");
        return transverse_sign(equality*c.proof->other_source_factor[lift.source]);
    }
    for(const auto& plane:chart.partition.planes())if(plane.spec.source==c.proof->sources[source].id)return sign(chart,p.stratum,plane.spec.key);
    fail("TRANSVERSE_ORIGINAL_FACT","physical native point must retain both original source facts","transverse geometry");
}
struct Height {std::optional<std::size_t> source;std::optional<Q> rational;};
Height height(const TransverseContext& c,const TransverseNativeAddress& p,AnalysisWork& work,Work& w){
    const auto& chart=c.charts.at(p.chart);
    if(auto lift=std::get_if<TransverseRootEmbedding>(&chart.embedding))return {lift->source,{}};
    for(unsigned source=0;source<2;++source)if(original_sign(c,p,source)==Sign::Zero)return {source,{}};
    auto coordinate=transverse_coordinate(c,p,c.proof->axis,work,w);
    support_internal::require(coordinate.has_value(),"TRANSVERSE_POINT_HEIGHT_UNSUPPORTED","actual physical coordinate support required");
    if(coordinate->lower==coordinate->upper)return {{},w.derived(coordinate->lower)};
    if(coordinate->polynomial.size()==2){auto a=w.derived(coordinate->polynomial[0]),b=w.derived(coordinate->polynomial[1]);if(b!=0)return {{},w.div(-a,b)};}
    fail("TRANSVERSE_POINT_HEIGHT_UNSUPPORTED","an auxiliary non-source physical point needs a certified rational grid height","transverse geometry");
}
int root_to_rational(const TransverseContext& c,const TransverseNativeAddress& p,std::size_t source,const Q& value,AnalysisWork& work,Work& w){
    const auto& chart=c.charts.at(p.chart);
    if(auto physical=std::get_if<TransversePhysicalEmbedding>(&chart.embedding)){
        auto local=transverse_local_axis(physical->chart.axes,c.proof->axis);
        if(local<0){auto q=geometry_internal::decimal_number(physical->chart.fixed,w);return q<value?-1:q>value?1:0;}
        AlgebraicJointWorkspace kernel(work,chart.partition.request());return transverse_accept(kernel.compare_coordinate_to_root(native_point(c,p),local,transverse_rational_root(value,w)));
    }
    const auto& lift=std::get<TransverseRootEmbedding>(chart.embedding);const auto& cell=c.cells.at(lift.cell);
    auto lo=geometry_internal::decimal_number(cell.lower[c.proof->axis],w),hi=geometry_internal::decimal_number(cell.upper[c.proof->axis],w);
    if(value<lo)return 1;
    if(value>hi)return -1;
    for(const auto& plane:chart.partition.planes())if(plane.spec.source==c.proof->sources[source].id&&geometry_internal::decimal_number(plane.spec.fixed,w)==value){
        auto s=integer(sign(chart,p.stratum,plane.spec.key));support_internal::require(s!=2,"TRANSVERSE_POINT_HEIGHT_UNSUPPORTED","original endpoint sign must be decided");return -s*c.proof->sources[source].increasing;
    }
    fail("TRANSVERSE_POINT_HEIGHT_UNSUPPORTED","a real grid cut inside this atomic cell cannot be invented","transverse geometry");
}
AlgebraicPointSupport fixed_second(const AlgebraicRootAddress& first,const Q& second,Work& w){
    std::size_t cost=w.sum(first.lower.size(),first.upper.size());for(const auto& term:first.polynomial)cost=w.sum(cost,term.size()+1);w.record(cost);
    AlgebraicPolynomial carrier;w.record(8);carrier.terms.push_back({0,1,"1"});if(second!=0)carrier.terms.push_back({0,0,w.text(-second)});
    return {std::move(carrier),first,0};
}
}
std::size_t transverse_copy_cost(const AlgebraicPointSupport& p,Work& w){
    std::size_t out=w.sum(8,w.sum(p.x.lower.size(),p.x.upper.size()));
    for(const auto& term:p.x.polynomial){w.node();out=w.sum(out,term.size()+1);}
    for(const auto& term:p.carrier.terms){w.node();out=w.sum(out,term.coefficient.size()+4);}
    return out;
}
std::size_t transverse_copy_cost(const JointArcSupport& arc,Work& w){
    std::size_t out=w.sum(16,w.sum(transverse_copy_cost(arc.endpoints[0],w),transverse_copy_cost(arc.endpoints[1],w)));
    for(const auto& term:arc.carrier.terms){w.node();out=w.sum(out,term.coefficient.size()+4);}
    return out;
}
int transverse_local_axis(const std::array<int,2>& axes,int physical){return axes[0]==physical?0:axes[1]==physical?1:-1;}
AlgebraicRootAddress transverse_rational_root(const Q& q,Work& w){w.record(4);auto text=w.text(q);w.record(w.product(2,text.size()));return {{w.text(-Q(q.numerator())),w.text(Q(q.denominator()))},text,text};}
JointArcSupport transverse_native_arc(const TransverseContext& c,const TransverseNativeAddress& origin,Work& w){
    const auto& atlas=c.charts.at(origin.chart).partition;const auto& arc=*atlas.supports().at(origin.stratum).arc;
    const auto& a=*atlas.supports().at(arc.endpoints[0]).point;const auto& z=*atlas.supports().at(arc.endpoints[1]).point;
    std::size_t cost=w.sum(16,w.sum(transverse_copy_cost(a,w),transverse_copy_cost(z,w)));for(const auto& t:arc.carrier.terms)cost=w.sum(cost,t.coefficient.size()+4);w.record(cost);
    return {arc.carrier,{a,z},arc.vertical,arc.interior_branch,arc.endpoint_branches};
}
std::optional<AlgebraicRootAddress> transverse_coordinate(const TransverseContext& c,const TransverseNativeAddress& p,int axis,AnalysisWork& work,Work& w){
    const auto& chart=c.charts.at(p.chart);const auto& request=chart.partition.request();
    auto local=transverse_local_axis(request.axes,axis);
    if(local>=0){AlgebraicJointWorkspace kernel(work,request);return transverse_accept(kernel.coordinate_address(native_point(c,p),local));}
    if(auto physical=std::get_if<TransversePhysicalEmbedding>(&chart.embedding))return transverse_rational_root(geometry_internal::decimal_number(physical->chart.fixed,w),w);
    return {};
}
AlgebraicPointSupport transverse_projected_point(const TransverseContext& c,const TransverseNativeAddress& p,AnalysisWork& work,Work& w){
    const auto& chart=c.charts.at(p.chart);const auto& request=chart.partition.request();
    if(std::holds_alternative<TransverseRootEmbedding>(chart.embedding)||request.axes==c.proof->axes){w.record(transverse_copy_cost(native_point(c,p),w));return native_point(c,p);}
    const auto& physical=std::get<TransversePhysicalEmbedding>(chart.embedding);
    int free=c.proof->axes[0]==physical.chart.normal_axis?c.proof->axes[1]:c.proof->axes[0];
    auto coordinate=transverse_coordinate(c,p,free,work,w);support_internal::require(coordinate.has_value(),"TRANSVERSE_PROJECT_POINT","actual free-coordinate root address required");
    auto temporary=fixed_second(std::move(*coordinate),geometry_internal::decimal_number(physical.chart.fixed,w),w);
    if(c.proof->axes[0]==free)return temporary;
    AlgebraicJointWorkspace kernel(work,request);return transverse_accept(kernel.swap_point(temporary)).swapped;
}
int transverse_compare_points(const TransverseContext& c,const TransverseNativeAddress& a,const TransverseNativeAddress& b,AnalysisWork& work,Work& w){
    w.comparison();if(a.chart==b.chart&&a.stratum==b.stratum)return 0;
    auto first=transverse_projected_point(c,a,work,w),second=transverse_projected_point(c,b,work,w);
    AlgebraicJointWorkspace kernel(work,c.charts.at(a.chart).partition.request());
    auto order=transverse_accept(kernel.compare_points(first,second));if(order)return order;
    auto ah=height(c,a,work,w),bh=height(c,b,work,w);
    if(ah.rational&&bh.rational)return *ah.rational<*bh.rational?-1:*ah.rational>*bh.rational?1:0;
    if(ah.source&&bh.rational)return root_to_rational(c,a,*ah.source,*bh.rational,work,w);
    if(ah.rational&&bh.source)return -root_to_rational(c,b,*bh.source,*ah.rational,work,w);
    if(ah.source==bh.source)return 0;
    const auto other=integer(original_sign(c,a,*bh.source));
    support_internal::require(other!=2,"TRANSVERSE_POINT_ORDER_UNSUPPORTED","actual original other-source sign required for exact different-height identity");
    // On source a, the sign of source b is its monotonic direction times
    // (root_a-root_b); zero proves equality by the global uniqueness owners.
    return other*c.proof->sources[*bh.source].increasing;
}
TransverseCarrier transverse_carrier(const TransverseContext& c,std::size_t fi,std::size_t stratum,Work& w){
    const auto& face=c.faces.at(fi);const auto& chart=c.charts.at(face.chart);const auto& support=chart.partition.supports().at(stratum);TransverseCarrier out;
    std::array<bool,2> zero{};
    if(auto lift=std::get_if<TransverseRootEmbedding>(&chart.embedding)){
        zero[lift->source]=true;zero[1-lift->source]=sign(chart,stratum,chart.partition.planes().at(4).spec.key)==Sign::Zero;
        if(!(zero[0]&&zero[1])){
            out.source=lift->source;out.kind=TransverseCarrierKind::OriginalRootOnPlane;
            if(!support.request_edges.empty()){
                auto edge=static_cast<unsigned>(support.request_edges.front());auto axis=chart.partition.request().axes[edge/2];out.fixed[axis]=edge%2?chart.partition.request().upper[edge/2]:chart.partition.request().lower[edge/2];
            }else{
                for(unsigned end=0;end<2;++end)if(sign(chart,stratum,chart.partition.planes().at(2*lift->source+end).spec.key)==Sign::Zero)out.fixed[c.proof->axis]=end?c.cells[lift->cell].upper[c.proof->axis]:c.cells[lift->cell].lower[c.proof->axis];
                support_internal::require(out.fixed[c.proof->axis].has_value(),"TRANSVERSE_ROOT_BOUNDARY_UNSUPPORTED","a root-patch boundary must have real grid-plane or true rho evidence");
            }
        }
    }else{
        const auto& physical=std::get<TransversePhysicalEmbedding>(chart.embedding);
        for(unsigned source=0;source<2;++source)for(const auto& trace:chart.partition.planes())if(trace.spec.source==c.proof->sources[source].id)zero[source]=sign(chart,stratum,trace.spec.key)==Sign::Zero;
        out.fixed[physical.chart.normal_axis]=physical.chart.fixed;
        if(zero[0]!=zero[1]){out.kind=TransverseCarrierKind::OriginalRootOnPlane;out.source=zero[0]?0u:1u;}
        else if(!zero[0]){
            out.kind=TransverseCarrierKind::GridLine;support_internal::require(!support.request_edges.empty(),"TRANSVERSE_BOUNDARY_CARRIER","a source-free actual boundary arc must be a real grid edge");
            auto edge=static_cast<unsigned>(support.request_edges.front());auto local=edge/2;out.fixed[physical.chart.axes[local]]=edge%2?physical.chart.upper[local]:physical.chart.lower[local];
        }
    }
    if(zero[0]&&zero[1]){out.kind=TransverseCarrierKind::SourceIntersection;out.source.reset();out.fixed={};}
    std::vector<std::string> parts{std::to_string(static_cast<unsigned>(out.kind)),out.source?std::to_string(*out.source):"two-original-sources"};
    for(unsigned axis=0;axis<3;++axis)if(out.fixed[axis])parts.push_back(std::to_string(axis)+"="+w.text(geometry_internal::decimal_number(*out.fixed[axis],w)));
    std::size_t size=16;for(const auto& p:parts)size=w.sum(size,p.size()+8);w.record(w.product(2,size));out.key=checked_key(parts,65536);return out;
}
std::optional<AlgebraicPointSupport> transverse_point_on_arc(const TransverseContext& c,const TransverseNativeAddress& arc,const TransverseNativeAddress& p,AnalysisWork& work,Work& w){
    const auto& chart=c.charts.at(arc.chart);AlgebraicJointWorkspace kernel(work,chart.partition.request());auto raw=transverse_native_arc(c,arc,w);
    if(arc.chart==p.chart){
        // Reuse only the actual same owning chart and embedding; the native
        // classifier still proves membership in this real finite raw trim.
        const auto& actual=*chart.partition.supports().at(p.stratum).point;
        if(transverse_accept(kernel.classify_point(raw,actual))==JointContainment::Outside)return {};
        w.record(transverse_copy_cost(actual,w));return actual;
    }
    if(std::holds_alternative<TransverseRootEmbedding>(chart.embedding)||chart.partition.request().axes==c.proof->axes){
        auto projected=transverse_projected_point(c,p,work,w);auto hit=transverse_accept(kernel.classify_point(raw,projected));if(hit==JointContainment::Outside)return {};return projected;
    }
    const auto& physical=std::get<TransversePhysicalEmbedding>(chart.embedding);
    int free=c.proof->axes[0]==physical.chart.normal_axis?c.proof->axes[1]:c.proof->axes[0];
    auto local=transverse_local_axis(physical.chart.axes,free);
    if(transverse_accept(kernel.compare_coordinates(raw.endpoints[0],local,raw.endpoints[1],local))==0)free=c.proof->axis;
    // Intersect with the independently restorable exact coordinate fiber.
    // This is an encoding carrier, not a new original source or physical face.
    auto coordinate=transverse_coordinate(c,p,free,work,w);if(!coordinate)return {};
    auto other=physical.chart.axes[0]==free?1u:0u;
    auto lo=w.add(geometry_internal::decimal_number(physical.chart.lower[other],w),Q(-1)),hi=w.add(geometry_internal::decimal_number(physical.chart.upper[other],w),Q(1));
    AlgebraicPolynomial cut;w.record(coordinate->polynomial.size());for(std::size_t i=0;i<coordinate->polynomial.size();++i)if(w.derived(coordinate->polynomial[i])!=0)cut.terms.push_back({static_cast<unsigned>(i),0,coordinate->polynomial[i]});
    JointArcSupport line{cut,{fixed_second(*coordinate,lo,w),fixed_second(*coordinate,hi,w)},true,-1,{-1,-1}};
    if(chart.partition.request().axes[0]!=free){auto swap=transverse_accept(kernel.swap_arc(line));auto simple=std::get_if<JointArcTransport>(&swap);support_internal::require(simple,"TRANSVERSE_COORDINATE_CUT","straight coordinate fiber has a complete actual transport");line=std::move(simple->swapped);}
    auto intersections=transverse_accept(kernel.intersect(raw,line));std::optional<AlgebraicPointSupport> result;
    for(auto& value:intersections)if(auto point=std::get_if<JointPointContact>(&value)){
        if(result)support_internal::require(transverse_accept(kernel.compare_points(*result,point->point))==0,"TRANSVERSE_POINT_ASSOCIATION_UNSUPPORTED","one true original root at the actual transverse parameter required");else result=std::move(point->point);
    }
    return result;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
