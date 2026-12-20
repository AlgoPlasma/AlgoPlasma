// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_complex_detail.hpp"
#include "boundary_planned_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
void width_check(const std::string& width) {
    if(affine_coordinate(width,4096)<=0) fail("ROOT_WIDTH","maximum width must be positive","complex query");
}
void rational_axis(BoundaryPosition& result,int axis,const std::string& value) {
    Rational q(value);
    result.exact[axis]=text(q);
    result.enclosure[axis]=outward(q,q);
}
void root_axis(BoundaryPosition& result,int axis,const ScalarRootRef& root,const RootLocation& location) {
    result.original_roots[axis]=root;
    result.bindings[axis]=root.analysis().binding();
    result.locations[axis]=location;
    result.enclosure[axis]=location.enclosure;
    result.target_reached&=location.target_reached;
    result.diagnostics.insert(result.diagnostics.end(),location.diagnostics.begin(),location.diagnostics.end());
}
int membership(const BoundaryCoordinate& parameter,const std::array<BoundaryCoordinate,2>& domain,RootEquivalence& roots) {
    auto lo=roots.compare(parameter,domain[0]),hi=roots.compare(parameter,domain[1]);
    if(lo==RootOrder::Unresolved || hi==RootOrder::Unresolved) return 2;
    if(lo==RootOrder::Less || hi==RootOrder::Greater) return -1;
    return lo==RootOrder::Equal?0:hi==RootOrder::Equal?3:1;
}
}
Result<BoundaryPosition> point_position_with_work(const std::array<BoundaryCoordinate,3>& coordinates,
    RootEquivalence& roots,const std::string& width,AnalysisWork& work) {
    const auto before=work.used;
    try {
        if(std::any_of(coordinates.begin(),coordinates.end(),[](const auto& c){return c.joint()!=nullptr;})){
            if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
            if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
        }
        AnalysisScope scope(work);
        width_check(width);
        for(const auto& coordinate:coordinates)if(auto joint=coordinate.joint()){
            for(int axis=0;axis<3;++axis){const auto& actual=coordinates[axis];
                if(auto other=actual.joint()){
                    if(other->physical_axis!=axis||BoundaryAccess::joint_owner(other->point)!=BoundaryAccess::joint_owner(joint->point))fail("COMPLEX_JOINT_POSITION","position coordinates do not share one correlated point","vertex query");
                }else if(roots.compare(BoundaryAccess::coordinate(JointCoordinateView{joint->point,axis}),actual)!=RootOrder::Equal)
                    fail("COMPLEX_JOINT_POSITION","independent coordinate is not proved equal to the same joint point","vertex query");
            }
            auto position=joint_boundary_position_with_work(joint->point,width,work);
            if(position)position.value->consumption=difference(work.used,before);
            return position;
        }
        charge_record(4);
        BoundaryPosition result;
        result.target_reached=true;
        for(int axis=0;axis<3;++axis) {
            const auto& coordinate=coordinates[axis];
            if(auto q=coordinate.rational()) rational_axis(result,axis,*q);
            else {
                auto location=roots.locate(*coordinate.root(),width);
                if(!location) fail("COMPLEX_POSITION_UNRESOLVED","cannot report a reliable bound on all three original coordinates","vertex query");
                root_axis(result,axis,*coordinate.root(),*location);
            }
        }
        result.consumption=difference(work.used,before);
        return success(std::move(result));
    } catch(const Failure& e) {return failure<BoundaryPosition>(e);}
}
namespace {
Result<BoundaryPosition> geometry_position(const CurvePointGeometry& geometry,RootEquivalence& roots,
                                           const std::string& width,AnalysisWork& work){
    if(auto original=std::get_if<BoundaryPointRef>(&geometry))
        return point_position_with_work(original->coordinates(),roots,width,work);
    return joint_boundary_position_with_work(std::get<JointPointRef>(geometry),width,work);
}
}
Result<CurveChartLocation> chart_query_with_work(const CurveChartRef& chart,const std::string& parameter,
    const std::string& width,RootEquivalence& roots,AnalysisWork& work){
    const auto before=work.used;CurveChartLocation result;
    const auto& query=ComplexAccess::get(chart).query;
    if(query.kind==CurveQueryKind::Algebraic){
        auto observed=fragment_query_with_work(query.algebraic->support,parameter,width,work);
        result.diagnostics=std::move(observed.diagnostics);
        if(observed.value){result.membership=observed.value->membership;result.position=std::move(observed.value->position);
            if(result.membership==ChartMembership::Interior)result.backing_piece=0;}
        result.consumption=difference(work.used,before);if(result.position)result.position->consumption=result.consumption;
        return success(std::move(result));
    }
    try {AnalysisScope scope(work);if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        auto value=original_rational(parameter,4096);
        width_check(width);
        auto coordinate=BoundaryAccess::rational(text(value));
        const auto& data=ComplexAccess::get(chart);
        const auto& domain=data.domain;
        int member=membership(coordinate,domain,roots);
        if(member<0) result.membership=ChartMembership::Outside;
        else if(member==2) result.diagnostics.push_back({"COMPLEX_PARAMETER_UNRESOLVED","canonical parameter cannot be compared with the exact feature limits","curve query"});
        else if(member==0 || member==3) {
            result.membership=member==0?ChartMembership::LowerLimit:ChartMembership::UpperLimit;
            auto position=geometry_position(data.endpoints[member==0?0:1],roots,width,work);
            if(position) result.position=std::move(*position.value);
            else result.diagnostics=position.diagnostics;
        } else {
            for(std::size_t i=0;i<data.backing.size();++i) {
                auto inside=membership(coordinate,data.backing[i].chart_domain,roots);
                if(inside==2) fail("COMPLEX_BACKING_UNRESOLVED","cannot prove query coverage by an actual original support piece","curve query");
                if(inside>=0) {result.backing_piece=i;break;}
            }
            if(!result.backing_piece) fail("COMPLEX_QUERY_COVERAGE","interior parameter has no complete original backing","curve query");
            result.membership=ChartMembership::Interior;
            charge_record(4);
            BoundaryPosition position;
            position.target_reached=true;
            const auto& source=data.query;
            rational_axis(position,data.axis,text(value));
            if(source.kind==CurveQueryKind::GridEdge) {
                const auto& line=source.edge->analysis;
                for(int axis=0;axis<3;++axis) if(axis!=data.axis) rational_axis(position,axis,line.exact_fixed()[axis]);
            } else {
                rational_axis(position,source.chart.normal_axis,original_coordinate(source.chart.fixed));
                int other=source.chart.axes[0]==data.axis?source.chart.axes[1]:source.chart.axes[0];
                if(source.kind==CurveQueryKind::Product) {
                    auto location=roots.locate(*source.constant_root,width);
                    if(!location) fail("COMPLEX_POSITION_UNRESOLVED","factor root has no reliable location","curve query");
                    root_axis(position,other,*source.constant_root,*location);
                } else if(source.kind==CurveQueryKind::Affine) {
                    int local=source.chart.axes[0]==data.axis?0:1;
                    const auto& a=source.affine->coefficients;
                    auto sum=affine_add(affine_mul(Rational(a[local]),value,4096),Rational(a[2]),4096);
                    auto dependent=affine_div(-sum,Rational(a[1-local]),4096);
                    rational_axis(position,other,text(dependent));
                } else {
                    auto located=detail::curve_query_with_work(*source.ordinary,parameter,width,work);
                    if(!located){rethrow_numeric_environment_failure(located.diagnostics);fail(located.diagnostics.front().code,located.diagnostics.front().message,"curve query");}
                    result.diagnostics=located.value->diagnostics;
                    if(!located.value->root || !located.value->location)
                        fail("COMPLEX_POSITION_UNRESOLVED","original curve did not provide a reliable dynamic root location","curve query");
                    const auto& root=*located.value->root;
                    const auto& root_data=SupportAccess::get(root);
                    auto binding=root_data.source?root_data.source:root_data.provenance;
                    if(!binding) fail("COMPLEX_DYNAMIC_BINDING","dynamic root has no actual original fiber binding","curve query");
                    position.dynamic_roots[other]=root;
                    position.bindings[other]=binding->binding;
                    position.locations[other]=*located.value->location;
                    position.enclosure[other]=located.value->location->enclosure;
                    position.target_reached&=located.value->location->target_reached;
                    position.diagnostics=located.value->diagnostics;
                }
            }
            position.consumption=difference(work.used,before);
            result.position=std::move(position);
        }
    }catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
    if(work.failure)result.diagnostics.push_back(*work.failure);
    result.consumption=difference(work.used,before);
    if(result.position)result.position->consumption=result.consumption;
    return success(std::move(result));
}
Result<CurveChartLocation> chart_end_with_work(const CurveChartRef& chart,ChartEnd end,const std::string& width,
    RootEquivalence& roots,AnalysisWork& work){
    const auto before=work.used;CurveChartLocation result;
    const auto& query=ComplexAccess::get(chart).query;
    if(query.kind==CurveQueryKind::Algebraic){
        auto observed=fragment_end_with_work(query.algebraic->support,end,width,work);
        result.diagnostics=std::move(observed.diagnostics);
        if(observed.value){result.membership=observed.value->membership;result.position=std::move(observed.value->position);}
        result.consumption=difference(work.used,before);if(result.position)result.position->consumption=result.consumption;
        return success(std::move(result));
    }
    try{AnalysisScope scope(work);if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        if(end!=ChartEnd::Lower&&end!=ChartEnd::Upper)fail("COMPLEX_CHART_END","expected a Lower or Upper chart end","chart endpoint");
        width_check(width);
        // The immutable chart constructor already proves this endpoint geometry.
        result.membership=end==ChartEnd::Lower?ChartMembership::LowerLimit:ChartMembership::UpperLimit;
        auto located=geometry_position(chart.endpoints()[end==ChartEnd::Lower?0:1],roots,width,work);
        if(located)result.position=std::move(*located.value);else result.diagnostics=std::move(located.diagnostics);
    }catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
    if(work.failure)result.diagnostics.push_back(*work.failure);
    result.consumption=difference(work.used,before);if(result.position)result.position->consumption=result.consumption;
    return success(std::move(result));
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
int CurveChartRef::parameter_axis()const noexcept{return data_->axis;}
const std::array<BoundaryCoordinate,2>& CurveChartRef::domain()const noexcept{return data_->domain;}
const std::array<CurvePointGeometry,2>& CurveChartRef::endpoints()const noexcept{return data_->endpoints;}
int CurveChartRef::direction()const noexcept{return data_->direction;}
const std::vector<CurveBackingPiece>& CurveChartRef::backing_pieces()const noexcept{return data_->backing;}
Result<CurveChartLocation> CurveChartRef::query(const std::string& p,const std::string& width,const AnalysisBudget& budget)const{
    detail::AnalysisWork work{budget,{}};detail::RootEquivalence roots(data_->input->comparisons,work,data_->input->request.maximum_proofs);
    return detail::chart_query_with_work(*this,p,width,roots,work);
}
Result<CurveChartLocation> CurveChartRef::locate_end(ChartEnd end,const std::string& width,const AnalysisBudget& budget)const{
    detail::AnalysisWork work{budget,{}};detail::RootEquivalence roots(data_->input->comparisons,work,data_->input->request.maximum_proofs);
    return detail::chart_end_with_work(*this,end,width,roots,work);
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
