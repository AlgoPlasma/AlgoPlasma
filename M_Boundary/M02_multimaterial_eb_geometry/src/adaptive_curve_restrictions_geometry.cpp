// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_curve_restrictions_detail.hpp"
#include "core_execution.hpp"
#include "planar_algebraic_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail::adaptive_curve_internal {
void require(bool value,const char* code,const char* message){
    if(!value)fail(code,message,"adaptive finite curve");
}

AlgebraicRootAddress rational_root(const std::string& exact){
    const Rational q(exact);
    charge_record(4);
    return {{text(-Integer(mpq_numref(q.get_mp()))),text(Integer(mpq_denref(q.get_mp())))},exact,exact};
}

namespace {
AlgebraicPointSupport scalar_witness(const AlgebraicRootAddress& coordinate){
    charge_record(coordinate.polynomial.size()+4);
    return {{{{0,1,"1"}}},coordinate,0};
}
}

ScalarAnalysisRef own_scalar_analysis(const LinePartition& line){
    const auto& b=line.request().binding;
    std::array<std::string,3> fixed;
    for(int a=0;a<3;++a)if(a!=b.axis)fixed[a]=original_coordinate(b.fixed[a]);
    charge_record(8);
    return BoundaryAccess::analysis(std::make_shared<const ScalarAnalysisData>(ScalarAnalysisData{
        {},line,std::move(fixed),original_coordinate(b.lower),original_coordinate(b.upper)}));
}
AlgebraicRootAddress line_root(const LinePartition& line,std::size_t root,AnalysisWork& work,JointMetrics& metrics){
    return require_joint(scalar_address_with_work(actual_root(own_scalar_analysis(line),root),{},work),metrics);
}

int order_roots(const AlgebraicRootAddress& a,const AlgebraicRootAddress& b,AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    charge_comparison();
    if(Rational(a.upper)<Rational(b.lower))return -1;
    if(Rational(b.upper)<Rational(a.lower))return 1;
    if(a.lower==a.upper&&b.lower==b.upper)return 0;
    return require_joint(kernel.compare_coordinate_to_root(scalar_witness(a),0,b),metrics);
}

AlgebraicRootAddress overlay_coordinate(const ProductPartition& partition,int axis,EndpointRef endpoint,AnalysisWork& work,JointMetrics& metrics){
    if(endpoint.kind!=EndpointKind::Root)
        return rational_root(original_coordinate(endpoint.kind==EndpointKind::RequestLower?partition.request().lower[axis]:partition.request().upper[axis]));
    const auto& overlay=partition.axes()[axis].overlay;
    require(overlay.has_value(),"ADAPTIVE_CURVE_PRODUCT","product endpoint must have its original overlay");
    const auto& event=overlay->roots().at(endpoint.root);
    for(const auto& root:event.roots)for(const auto& trace:overlay->traces()){
        charge_node();
        if(trace.spec.key==root.trace)return line_root(overlay->analyses().at(trace.analysis),root.root.id,work,metrics);
    }
    fail("ADAPTIVE_CURVE_PRODUCT","product endpoint must own an actual corresponding scalar root","adaptive finite curve");
}

AlgebraicRootAddress ordinary_coordinate(const PlanarPartition& partition,std::size_t point,int axis,AnalysisWork& work,JointMetrics& metrics){
    const auto& p=partition.boundary_points().at(point);
    if(const auto& decimal=p.coordinates[axis].decimal)
        return rational_root(original_coordinate(*decimal));
    for(const auto& root:p.roots)for(const auto& trace:partition.boundary_traces()){
        charge_node();
        if(trace.trace==root.trace&&trace.partition.request().binding.axis==partition.request().axes[axis])
            return line_root(trace.partition,root.root.id,work,metrics);
    }
    fail("ADAPTIVE_CURVE_POINT","ordinary coordinate must have an actual closed-face line root","adaptive finite curve");
}

JointArcSupport original_arc(const AlgebraicPartition& partition,std::size_t stratum){
    const auto& arc=*partition.supports().at(stratum).arc;
    const auto& lower=*partition.supports().at(arc.endpoints[0]).point;
    const auto& upper=*partition.supports().at(arc.endpoints[1]).point;
    charge_record(arc.carrier.terms.size()+lower.carrier.terms.size()+upper.carrier.terms.size()+
        lower.x.polynomial.size()+upper.x.polynomial.size()+7);
    return {arc.carrier,{lower,upper},arc.vertical,arc.interior_branch,arc.endpoint_branches};
}

AlgebraicPointSupport encode_point(std::array<AlgebraicRootAddress,2> addresses,AnalysisWork& work){
    // The Cartesian product of two exact scalar roots is a coordinate witness.
    // Source membership is proved later on the whole two-coordinate point.
    CoreKernelScope core;
    const auto& y=addresses[1];
    const auto roots=solve(y.polynomial);
    const Rational lo(y.lower),hi(y.upper);
    std::optional<std::size_t> ordinal;
    for(std::size_t i=0;i<roots.size();++i){
        charge_node();
        const auto& root=roots[i].first;
        if(root<lo||root>hi)continue;
        require(!ordinal,"ADAPTIVE_CURVE_POINT","ordinate witness isolates more than one root");
        ordinal=i;
    }
    require(ordinal.has_value(),"ADAPTIVE_CURVE_POINT","ordinate witness does not isolate a root");
    AlgebraicPolynomial carrier;
    charge_record(y.polynomial.size()+4);
    for(std::size_t i=0;i<y.polynomial.size();++i)if(Integer(y.polynomial[i])!=0)
        carrier.terms.push_back({0,static_cast<unsigned>(i),y.polynomial[i]});
    check_leaf_source_work(work);
    return {std::move(carrier),std::move(addresses[0]),*ordinal};
}

std::array<AlgebraicRootAddress,2> embedded_coordinates(const AreaBoundaryRef& boundary,std::size_t entity,
                                                      AlgebraicJointWorkspace& kernel,AnalysisWork& work,JointMetrics& metrics){
    if(const auto* ordinary=boundary.ordinary_partition())
        return {ordinary_coordinate(*ordinary,entity,0,work,metrics),ordinary_coordinate(*ordinary,entity,1,work,metrics)};
    if(const auto* product=boundary.product_partition()){
        std::array<AlgebraicRootAddress,2> out;
        const auto& point=product->supports().at(entity);
        for(int i=0;i<2;++i){
            const auto& axis=product->axes()[i].parts.at(point.axis_parts[i]);
            require(axis.dimension==0,"ADAPTIVE_CURVE_POINT","projected endpoint must be a point on both original axes");
            out[i]=overlay_coordinate(*product,i,axis.lower,work,metrics);
        }
        return out;
    }
    if(const auto* affine=boundary.affine_partition()){
        const auto& vertices=affine->supports().at(entity).vertices;
        require(vertices.size()==1,"ADAPTIVE_CURVE_POINT","affine endpoint must retain its exact original vertex");
        return {rational_root(vertices[0].coordinates[0]),rational_root(vertices[0].coordinates[1])};
    }
    const auto* algebraic=boundary.algebraic_partition();
    const auto& point=algebraic->supports().at(entity).point;
    require(point.has_value(),"ADAPTIVE_CURVE_POINT","algebraic endpoint must retain its exact original stratum");
    return {require_joint(kernel.coordinate_address(*point,0),metrics),require_joint(kernel.coordinate_address(*point,1),metrics)};
}

OriginalDomain projection_domain(const AreaBoundaryRef& boundary,const std::array<int,2>& axes,
                                 AlgebraicJointWorkspace& kernel,AnalysisWork& work,JointMetrics& metrics){
    if(const auto* curve=boundary.ordinary_curve()){
        const auto phys=curve->support.parameter_axis();
        const auto axis=axes[0]==phys?0:1;
        const auto& partition=*boundary.ordinary_partition();
        return {phys,{ordinary_coordinate(partition,curve->endpoints[0],axis,work,metrics),
                      ordinary_coordinate(partition,curve->endpoints[1],axis,work,metrics)}};
    }
    if(const auto* product=boundary.product_partition()){
        const auto& support=*boundary.product_support();
        const int axis=product->axes()[0].parts.at(support.axis_parts[0]).dimension==1?0:1;
        const auto& part=product->axes()[axis].parts.at(support.axis_parts[axis]);
        require(part.dimension==1,"ADAPTIVE_CURVE_PARAMETER","product edge requires one varying original axis");
        return {axes[axis],{overlay_coordinate(*product,axis,part.lower,work,metrics),
                            overlay_coordinate(*product,axis,part.upper,work,metrics)}};
    }
    if(const auto* affine=boundary.affine_support()){
        const auto& vertices=affine->vertices;
        require(vertices.size()==2,"ADAPTIVE_CURVE_PARAMETER","affine edge must have two actual endpoint supports");
        const int axis=vertices[0].coordinates[0]==vertices[1].coordinates[0]?1:0;
        auto a=rational_root(vertices[0].coordinates[axis]),b=rational_root(vertices[1].coordinates[axis]);
        if(order_roots(a,b,kernel,metrics)>0)std::swap(a,b);
        return {axes[axis],{std::move(a),std::move(b)}};
    }
    if(const auto* interval=boundary.ordinary_interval()){
        const auto& trace=*boundary.ordinary_trace();
        auto endpoint=[&](EndpointRef e){
            const auto& line=trace.partition;
            if(e.kind==EndpointKind::Root)return line_root(line,e.root,work,metrics);
            const auto& b=line.request().binding;
            return rational_root(original_coordinate(e.kind==EndpointKind::RequestLower?b.lower:b.upper));
        };
        return {trace.partition.request().binding.axis,{endpoint(interval->lower),endpoint(interval->upper)}};
    }
    const auto* p=boundary.algebraic_partition();
    require(p&&boundary.algebraic_support()->arc,"ADAPTIVE_CURVE_PARAMETER","open original occurrence requires its certified native arc");
    const auto& arc=*boundary.algebraic_support()->arc;
    const int axis=arc.vertical?1:0;
    const auto coordinate=[&](std::size_t end){
        return require_joint(kernel.coordinate_address(*p->supports().at(arc.endpoints[end]).point,axis),metrics);
    };
    return {axes[axis],{coordinate(0),coordinate(1)}};
}

int compare_points(const AdaptiveCurvePoint& first,const AdaptiveCurvePoint& second,
                   AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    const auto local=[](const FaceChart& chart,int axis){
        return axis==chart.normal_axis?-1:chart.axes[0]==axis?0:1;
    };
    for(int axis=0;axis<3;++axis){
        charge_comparison();
        const auto& a=first.plane->chart;const auto& b=second.plane->chart;
        const int i=local(a,axis),j=local(b,axis);
        int order;
        if(i<0&&j<0){
            const auto u=original_rational(a.fixed,4096),v=original_rational(b.fixed,4096);
            order=u<v?-1:u>v?1:0;
        }else if(i<0){
            order=-require_joint(kernel.compare_coordinate_to_root(second.point,j,rational_root(original_coordinate(a.fixed))),metrics);
        }else if(j<0){
            order=require_joint(kernel.compare_coordinate_to_root(first.point,i,rational_root(original_coordinate(b.fixed))),metrics);
        }else order=require_joint(kernel.compare_coordinates(first.point,i,second.point,j),metrics);
        if(order!=0)return order;
    }
    return 0;
}
}

namespace algoplasma::geometry::implicit::detail {
namespace {
AdaptiveCurvePosition physical_position(const AlgebraicPointSupport& point,const FaceChart& chart,
                                       const std::string& width,AlgebraicJointWorkspace& kernel,JointMetrics& metrics,
                                       std::vector<Diagnostic>& diagnostics){
    auto located=kernel.locate_point(point,width);
    if(located.value)diagnostics=located.diagnostics;
    auto at=require_joint(std::move(located),metrics);
    AdaptiveCurvePosition out;out.target_reached=at.target_reached;
    out.lower[chart.normal_axis]=out.upper[chart.normal_axis]=original_coordinate(chart.fixed);
    for(int axis=0;axis<2;++axis){
        out.lower[chart.axes[axis]]=std::move(at.lower[axis]);
        out.upper[chart.axes[axis]]=std::move(at.upper[axis]);
    }
    return out;
}
}
JointOperation<bool> equal_adaptive_curve_points_with_work(const AdaptiveCurvePoint& a,const AdaptiveCurvePoint& b,AnalysisWork& work){
    return physical_operation<bool>(work,[&](JointMetrics& metrics){
        adaptive_curve_internal::require(a.plane&&b.plane,"ADAPTIVE_CURVE_POINT","joint points must retain finite physical planes");
        AlgebraicJointWorkspace kernel(work,JointLimits{});
        return adaptive_curve_internal::compare_points(a,b,kernel,metrics)==0;
    });
}

JointOperation<AdaptiveCurvePosition> locate_adaptive_curve_end_with_work(
    const AdaptiveCurvePiece& piece,bool upper,const std::string& width,AnalysisWork& work){
    std::vector<Diagnostic> diagnostics;
    auto result=physical_operation<AdaptiveCurvePosition>(work,[&](JointMetrics& metrics){
        AlgebraicJointWorkspace kernel(work,JointLimits{});
        const auto& end=piece.endpoints[upper?1:0];
        return physical_position(end.point,end.plane->chart,width,kernel,metrics,diagnostics);
    });
    if(result.value)result.diagnostics=std::move(diagnostics);
    return result;
}

JointOperation<AdaptiveCurvePosition> locate_adaptive_curve_with_work(
    const AdaptiveCurvePiece& piece,const std::string& parameter,const std::string& width,AnalysisWork& work){
    std::vector<Diagnostic> diagnostics;
    auto result=physical_operation<AdaptiveCurvePosition>(work,[&](JointMetrics& metrics){
        AlgebraicJointWorkspace kernel(work,JointLimits{});
        const auto point=require_joint(kernel.point_on_arc_at_parameter(piece.arc,parameter),metrics);
        auto chart=piece.plane->chart;
        if(piece.swapped)std::swap(chart.axes[0],chart.axes[1]);
        return physical_position(point,chart,width,kernel,metrics,diagnostics);
    });
    if(result.value)result.diagnostics=std::move(diagnostics);
    return result;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
