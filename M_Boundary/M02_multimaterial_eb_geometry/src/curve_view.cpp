// SPDX-License-Identifier: GPL-3.0-only
#include "curve_view_detail.hpp"
#include <stdexcept>
namespace algoplasma::geometry::implicit::detail {
Rational recorded_original_rational(const std::string&,std::size_t);
}
namespace algoplasma::geometry::implicit::detail::curve_view_internal {
Q parameter(const std::string& s,Work& w){
    try{
        if(s.find('/')!=std::string::npos)return w.parse(s);
        const auto exact=recorded_original_rational(s,w.limits.input_bits);
        Q value;
        mpq_set(value.mpq(),exact.get_mp());
        w.number(value,true);
        return value;
    }catch(const Failure& e){if(w.work.failure||is_numeric_environment_failure(e.diagnostic))throw;throw support_internal::InputError{e.diagnostic};}
}
void positive_width(const std::string& s,Work& w){
    if(parameter(s,w)<=0)support_internal::reject("CURVE_VIEW_WIDTH","maximum width must be positive");
}
static void exact_position(BoundaryPosition& p,const Q& target,Work& w){
    if(!p.exact_bounds){
        // These are actual old correlated point/root bounds, never values
        // reconstructed from binary64 enclosures or from a new provenance.
        std::array<const std::string*,3> lower{},upper{};std::size_t size=3;
        for(unsigned a=0;a<3;++a){
            if(p.joint){lower[a]=&p.joint->bounds.lower[a];upper[a]=&p.joint->bounds.upper[a];}
            else if(p.exact[a])lower[a]=upper[a]=&*p.exact[a];
            else if(p.locations[a]){lower[a]=&p.locations[a]->lower;upper[a]=&p.locations[a]->upper;}
            require(lower[a]&&upper[a]&&!lower[a]->empty()&&!upper[a]->empty(),"position needs actual exact bounds on every physical axis");
            size=w.sum(size,w.sum(lower[a]->size(),upper[a]->size()));
        }
        w.record(size);std::array<RationalInterval,3> bounds;
        for(unsigned a=0;a<3;++a)bounds[a]={*lower[a],*upper[a]};
        p.exact_bounds=std::move(bounds);
    }
    bool reached=true;
    for(const auto& b:*p.exact_bounds){auto lo=w.derived(b.lower),hi=w.derived(b.upper);w.comparison();require(lo<=hi,"reliable physical bounds must be ordered");reached&=w.add(hi,-lo)<=target;}
    p.target_reached=p.target_reached&&reached;
}
void exact_position(BoundaryPosition& p,const std::string& width,Work& w){
    exact_position(p,parameter(width,w),w);
}
Result<CurveView> make_view_with_work(const std::string& key,std::optional<CurveViewBackend> backend,AnalysisWork& work){
    const auto before=work.used;std::shared_ptr<CurveViewData> data;
    try{
        if(geometry_internal::stopped(work)){data=std::make_shared<CurveViewData>();data->diagnostics.push_back(*work.failure);return success(CurveViewAccess::view(std::move(data)));}
        AnalysisScope scope(work);Ledger ledger(work);auto& w=ledger.w;
        w.record(w.sum(2,key.size()));data=std::make_shared<CurveViewData>();data->key=key;data->backend=std::move(backend);
        if(!data->backend){data->capability=CurveViewCapability::Unavailable;data->diagnostics.push_back({"CURVE_VIEW_UNAVAILABLE","this object has no one-dimensional curve support","curve view"});}
        else std::visit([&](const auto& support){using T=std::decay_t<decltype(support)>;
            if constexpr(std::is_same_v<T,BoundaryCurveRef>)build_legacy(*data,support,work);
            else if constexpr(std::is_same_v<T,OrderedFeatureRef>)build_ordered(*data,support,work);
            else build_segments(*data,support,work);
        },*data->backend);
        data->consumption=difference(work.used,before);
        return success(CurveViewAccess::view(std::move(data)));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<CurveView>(e);
        // A stopped or unproved factory never exposes a partial usable chain.
        if(!data)data=std::make_shared<CurveViewData>();
        data->capability=CurveViewCapability::Unresolved;data->topology.reset();data->charts.clear();data->ends.reset();
        data->consumption=difference(work.used,before);data->diagnostics.push_back(work.failure?*work.failure:e.diagnostic);
        return success(CurveViewAccess::view(std::move(data)));
    }
}
Result<CurveView> make_view(const std::string& key,std::optional<CurveViewBackend> backend,const AnalysisBudget& budget){
    AnalysisWork work{budget,{}};return make_view_with_work(key,std::move(backend),work);
}
Result<CurveChartLocation> query(const std::shared_ptr<const CurveViewData>& data,std::size_t index,
    const std::string* p,ChartEnd end,const std::string& width,AnalysisWork& work){
    const auto before=work.used;CurveChartLocation out;
    try{
        if(!p){
            if(end!=ChartEnd::Lower&&end!=ChartEnd::Upper)
                support_internal::reject("CURVE_VIEW_END","Lower or Upper chart end required");
            out.membership=end==ChartEnd::Lower?ChartMembership::LowerLimit:ChartMembership::UpperLimit;
        }
        if(geometry_internal::stopped(work)){out.diagnostics.push_back(*work.failure);return success(std::move(out));}
        AnalysisScope scope(work);
        if(data->capability!=CurveViewCapability::Complete||index>=data->charts.size())
            support_internal::reject("CURVE_VIEW_CHART","a chart of a complete owning view is required");
        // Endpoint membership above is immutable evidence, independent of
        // parsing the width or acquiring a numeric execution environment.
        Ledger ledger(work);
        const auto target=parameter(width,ledger.w);
        if(target<=0)support_internal::reject("CURVE_VIEW_WIDTH","maximum width must be positive");
        if(std::holds_alternative<BoundaryCurveRef>(*data->backend))legacy_query(out,*data,index,p,end,width,work);
        else if(std::holds_alternative<OrderedFeatureRef>(*data->backend))ordered_query(out,*data,index,p,end,width,work);
        else segment_query(out,*data,index,p,end,width,work);
        rethrow_numeric_environment_failure(out.diagnostics);
        if(out.position)exact_position(*out.position,target,ledger.w);
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<CurveChartLocation>(e);
        out.position.reset();out.diagnostics.push_back(*work.failure);
    }
    out.consumption=difference(work.used,before);if(out.position)out.position->consumption=out.consumption;
    return success(std::move(out));
}
}
namespace algoplasma::geometry::implicit {
const std::string& CurveView::key()const noexcept{return owner_->key;}
CurveViewCapability CurveView::capability()const noexcept{return owner_->capability;}
std::optional<CurveTopology> CurveView::topology()const noexcept{return owner_->topology;}
std::size_t CurveView::chart_count()const noexcept{return owner_->charts.size();}
CurveChartView CurveView::chart(std::size_t i)const{if(i>=chart_count())throw std::out_of_range("curve view chart");return detail::CurveViewAccess::chart(owner_,i);}
const std::optional<std::array<CurveViewEndOccurrence,2>>& CurveView::end_occurrences()const noexcept{return owner_->ends;}
const AnalysisConsumption& CurveView::consumption()const noexcept{return owner_->consumption;}
const std::vector<Diagnostic>& CurveView::diagnostics()const noexcept{return owner_->diagnostics;}
bool CurveView::same_owner(const CurveView& p)const noexcept{return owner_==p.owner_;}
std::weak_ptr<const void> CurveView::lifetime()const noexcept{return owner_;}
Coordinates CurveChartView::coordinates()const noexcept{return *owner_->coordinates;}
int CurveChartView::parameter_axis()const noexcept{return owner_->charts[index_].axis;}
int CurveChartView::direction()const noexcept{return owner_->charts[index_].direction;}
std::array<CurveEndpointView,2> CurveChartView::domain()const{return {detail::CurveViewAccess::endpoint(owner_,index_,ChartEnd::Lower),detail::CurveViewAccess::endpoint(owner_,index_,ChartEnd::Upper)};}
std::size_t CurveChartView::backing_piece_count()const noexcept{return owner_->charts[index_].backing.size();}
bool CurveChartView::same_owner(const CurveChartView& p)const noexcept{return owner_==p.owner_;}
std::weak_ptr<const void> CurveChartView::lifetime()const noexcept{return owner_;}
const std::optional<std::string>& CurveEndpointView::rational_parameter()const noexcept{return owner_->charts[chart_].rational[end_==ChartEnd::Lower?0:1];}
bool CurveEndpointView::same_owner(const CurveEndpointView& p)const noexcept{return owner_==p.owner_;}
std::weak_ptr<const void> CurveEndpointView::lifetime()const noexcept{return owner_;}
Result<CurveChartLocation> CurveChartView::query(const std::string& p,const std::string& width,const AnalysisBudget& b)const{detail::AnalysisWork work{b,{}};return detail::curve_view_internal::query(owner_,index_,&p,ChartEnd::Lower,width,work);}
Result<CurveChartLocation> CurveChartView::locate_end(ChartEnd e,const std::string& width,const AnalysisBudget& b)const{detail::AnalysisWork work{b,{}};return detail::curve_view_internal::query(owner_,index_,nullptr,e,width,work);}
Result<BoundaryPosition> CurveEndpointView::locate(const std::string& width,const AnalysisBudget& b)const{
    detail::AnalysisWork work{b,{}};auto r=detail::curve_view_internal::query(owner_,chart_,nullptr,end_,width,work);
    if(!r)return {std::nullopt,r.diagnostics};
    if(r.value->position)return detail::success(std::move(*r.value->position));
    auto diagnostics=std::move(r.value->diagnostics);
    if(diagnostics.empty())diagnostics.push_back({"CURVE_VIEW_POSITION_UNRESOLVED","actual endpoint has no complete reliable position","curve endpoint"});
    return {std::nullopt,std::move(diagnostics)};
}
namespace {
Result<BoundaryCurveLocation> whole(const std::shared_ptr<const detail::CurveViewData>& owner,const CurveChartView& chart,
    const std::string* p,ChartEnd e,const std::string& width,const AnalysisBudget& b){
    if(owner!=detail::CurveViewAccess::owner(chart))return {std::nullopt,{{"CURVE_VIEW_FOREIGN_CHART","chart belongs to another view instance","curve view"}}};
    detail::AnalysisWork work{b,{}};const auto index=detail::CurveViewAccess::index(chart);
    auto r=detail::curve_view_internal::query(owner,index,p,e,width,work);if(!r)return {std::nullopt,r.diagnostics};
    BoundaryCurveLocation out;out.chart=index;out.backing_piece=r.value->backing_piece;out.position=std::move(r.value->position);out.consumption=r.value->consumption;out.diagnostics=std::move(r.value->diagnostics);
    auto member=r.value->membership;
    if(member==ChartMembership::Outside){out.membership=CurveMembership::Outside;out.state=BoundaryCurveState::Outside;}
    else if(member!=ChartMembership::Unresolved){
        out.membership=CurveMembership::Interior;
        if(owner->ends)for(std::size_t i=0;i<2;++i){const auto& end=(*owner->ends)[i];if(end.chart==index&&((member==ChartMembership::LowerLimit&&end.end==ChartEnd::Lower)||(member==ChartMembership::UpperLimit&&end.end==ChartEnd::Upper))){out.membership=CurveMembership::Endpoint;out.endpoint=i;}}
        if(out.position&&out.position->target_reached)out.state=out.membership==CurveMembership::Endpoint?BoundaryCurveState::Endpoint:BoundaryCurveState::Interior;
    }
    return detail::success(std::move(out));
}
}
Result<BoundaryCurveLocation> CurveView::query(const CurveChartView& c,const std::string& p,const std::string& width,const AnalysisBudget& b)const{return whole(owner_,c,&p,ChartEnd::Lower,width,b);}
Result<BoundaryCurveLocation> CurveView::locate_chart_end(const CurveChartView& c,ChartEnd e,const std::string& width,const AnalysisBudget& b)const{return whole(owner_,c,nullptr,e,width,b);}
Result<CurveView> BoundaryCurveRef::curve_view(const AnalysisBudget& b)const{return detail::curve_view_internal::make_view(key(),detail::CurveViewBackend{*this},b);}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
