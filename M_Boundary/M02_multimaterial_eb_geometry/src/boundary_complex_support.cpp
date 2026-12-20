// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_complex_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
Result<BoundaryCurveLocation> curve_chart_with_work(const BoundaryCurveRef& curve,std::size_t index,
    const std::string* parameter,ChartEnd end,const std::string& width,RootEquivalence& roots,AnalysisWork& work){
    const auto before=work.used;BoundaryCurveLocation result;
    try{if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        if(index>=curve.charts().size())fail("COMPLEX_CHART_INDEX","chart ordinal is outside this complete curve","curve query");
        result.chart=index;
        auto local=parameter?chart_query_with_work(curve.charts()[index],*parameter,width,roots,work):chart_end_with_work(curve.charts()[index],end,width,roots,work);
        if(!local){result.diagnostics=std::move(local.diagnostics);}
        else {auto& q=*local.value;result.position=std::move(q.position);result.backing_piece=q.backing_piece;result.diagnostics=std::move(q.diagnostics);
            switch(q.membership){
            case ChartMembership::Outside:result.membership=CurveMembership::Outside;result.state=BoundaryCurveState::Outside;break;
            case ChartMembership::Unresolved:break;
            case ChartMembership::Interior:result.membership=CurveMembership::Interior;break;
            case ChartMembership::LowerLimit:case ChartMembership::UpperLimit:{
                result.membership=CurveMembership::Interior;
                const auto limit=q.membership==ChartMembership::LowerLimit?ChartEnd::Lower:ChartEnd::Upper;
                if(auto ends=curve.end_occurrences())for(std::size_t i=0;i<2;++i)if((*ends)[i].chart==index&&(*ends)[i].end==limit){result.membership=CurveMembership::Endpoint;result.endpoint=i;}
                break;}}
            if(result.position){if(result.membership==CurveMembership::Endpoint)result.state=BoundaryCurveState::Endpoint;else if(result.membership==CurveMembership::Interior&&result.position->target_reached)result.state=BoundaryCurveState::Interior;}
        }
    }catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
    result.consumption=difference(work.used,before);if(result.position)result.position->consumption=result.consumption;
    return success(std::move(result));
}
Result<BoundaryCurveLocation> curve_query_with_work(const BoundaryCurveRef& curve,const std::string& parameter,
    const std::string& width,RootEquivalence& roots,AnalysisWork& work){
    if(!curve.single_chart())return {std::nullopt,{{"COMPLEX_SINGLE_CHART_UNSUPPORTED","an explicit chart is required for this complete curve","curve query"}}};
    return curve_chart_with_work(curve,0,&parameter,ChartEnd::Lower,width,roots,work);
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
BoundaryVertexId BoundaryVertexRef::id() const noexcept{return data_->id;}
const std::string& BoundaryVertexRef::key() const noexcept{return data_->key;}
const BoundaryCarrier& BoundaryVertexRef::carrier() const noexcept{return data_->carrier;}
const std::array<BoundaryCoordinate,3>& BoundaryVertexRef::coordinates() const noexcept{return data_->coordinates;}
const std::vector<BoundaryPointRef>& BoundaryVertexRef::origins() const noexcept{return data_->origins;}
const std::vector<EventEquality>& BoundaryVertexRef::equalities() const noexcept{return data_->equalities;}
Result<BoundaryPosition> BoundaryVertexRef::locate(const std::string& width,const AnalysisBudget& budget) const {
    detail::AnalysisWork work{budget,{}};
    detail::RootEquivalence roots(data_->input->comparisons,work,data_->input->request.maximum_proofs);
    return detail::point_position_with_work(data_->coordinates,roots,width,work);
}
BoundaryCurveId BoundaryCurveRef::id() const noexcept{return data_->id;}
const std::string& BoundaryCurveRef::key() const noexcept{return data_->key;}
const BoundaryCarrier& BoundaryCurveRef::carrier() const noexcept{return data_->carrier;}
const std::string& BoundaryCurveRef::branch_key() const noexcept{return data_->branch;}
CurveTopology BoundaryCurveRef::topology()const noexcept{return data_->topology;}
const std::vector<CurveChartRef>& BoundaryCurveRef::charts()const noexcept{return data_->charts;}
const CurveChartRef* BoundaryCurveRef::single_chart()const noexcept{return data_->topology==CurveTopology::Open&&data_->charts.size()==1?&data_->charts.front():nullptr;}
const std::optional<std::array<CurveEndOccurrence,2>>& BoundaryCurveRef::end_occurrences()const noexcept{return data_->ends;}
Result<BoundaryCurveLocation> BoundaryCurveRef::query(const std::string& p,const std::string& width,const AnalysisBudget& budget) const {
    detail::AnalysisWork work{budget,{}};
    detail::RootEquivalence roots(data_->input->comparisons,work,data_->input->request.maximum_proofs);
    return detail::curve_query_with_work(*this,p,width,roots,work);
}
BoundaryRestrictionId BoundaryRestriction::id() const noexcept{return data_->id;}
const BoundaryAtomRef& BoundaryRestriction::atom() const noexcept{return data_->atom;}
const BoundaryCurveRef& BoundaryRestriction::curve() const noexcept{return data_->curve;}
std::size_t BoundaryRestriction::chart_index()const noexcept{return data_->chart_index;}
const CurveChartRef& BoundaryRestriction::chart()const noexcept{return data_->chart;}
const std::array<BoundaryCoordinate,2>& BoundaryRestriction::chart_domain() const noexcept{return data_->canonical;}
const std::array<BoundaryCoordinate,2>& BoundaryRestriction::original_domain() const noexcept{return data_->original;}
int BoundaryRestriction::parameter_direction() const noexcept{return data_->direction;}
const std::array<CurvePointGeometry,2>& BoundaryRestriction::endpoint_geometry() const noexcept{return data_->endpoints;}
const std::optional<SupportMatchCertificate>& BoundaryRestriction::correspondence() const noexcept{return data_->correspondence;}
Result<BoundaryCurveLocation> BoundaryCurveRef::query(std::size_t chart,const std::string& p,const std::string& width,const AnalysisBudget& budget)const{
    detail::AnalysisWork work{budget,{}};detail::RootEquivalence roots(data_->input->comparisons,work,data_->input->request.maximum_proofs);
    return detail::curve_chart_with_work(*this,chart,&p,ChartEnd::Lower,width,roots,work);
}
Result<BoundaryCurveLocation> BoundaryCurveRef::locate_chart_end(std::size_t chart,ChartEnd end,const std::string& width,const AnalysisBudget& budget)const{
    detail::AnalysisWork work{budget,{}};detail::RootEquivalence roots(data_->input->comparisons,work,data_->input->request.maximum_proofs);
    return detail::curve_chart_with_work(*this,chart,nullptr,end,width,roots,work);
}
Result<BoundaryCurveLocation> BoundaryRestriction::query(const std::string& parameter,const std::string& width,const AnalysisBudget& budget)const{
    detail::AnalysisWork work{budget,{}};BoundaryCurveLocation out;
    try{detail::AnalysisScope scope(work);
        const auto& input=detail::ComplexAccess::get(data_->curve).input;
        detail::RootEquivalence roots(input->comparisons,work,input->request.maximum_proofs);
        auto q=detail::BoundaryAccess::rational(detail::text(detail::original_rational(parameter,4096)));
        if(detail::affine_coordinate(width,4096)<=0)detail::fail("ROOT_WIDTH","maximum width must be positive","restriction query");
        auto lower=roots.compare(q,data_->canonical[0]),upper=roots.compare(q,data_->canonical[1]);
        if(lower==RootOrder::Unresolved||upper==RootOrder::Unresolved)out.diagnostics.push_back({"COMPLEX_RESTRICTION_UNRESOLVED","cannot prove exact open restriction membership","restriction query"});
        else if(lower!=RootOrder::Greater||upper!=RootOrder::Less){out.state=BoundaryCurveState::Outside;out.membership=CurveMembership::Outside;out.chart=data_->chart_index;}
        else {
            out.membership=CurveMembership::Interior;out.chart=data_->chart_index;
            auto located=detail::curve_chart_with_work(data_->curve,data_->chart_index,&parameter,ChartEnd::Lower,width,roots,work);
            if(located){out=std::move(*located.value);out.membership=CurveMembership::Interior;out.endpoint.reset();}
            else out.diagnostics=std::move(located.diagnostics);
        }
    }catch(const detail::Failure& e){return detail::failure<BoundaryCurveLocation>(e);}
    out.consumption=work.used;if(out.position)out.position->consumption=work.used;
    return detail::success(std::move(out));
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
