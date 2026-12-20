// SPDX-License-Identifier: GPL-3.0-only
#include "curve_view_detail.hpp"
namespace algoplasma::geometry::implicit::detail::curve_view_internal {
void build_legacy(CurveViewData& out,const BoundaryCurveRef& curve,AnalysisWork& work){
    Ledger ledger(work);auto& w=ledger.w;const auto& original=ComplexAccess::get(curve);
    out.coordinates=FacesAccess::get(original.input->preparation.assembly()).input->definition.input().coordinates;
    require(*out.coordinates==Coordinates::XYZ,"legacy curve has no XYZ physical-coordinate proof");
    require(!curve.charts().empty(),"complete legacy curve must have a nonempty chart inventory");
    w.record(w.product(curve.charts().size(),8));out.charts.reserve(curve.charts().size());
    for(std::size_t i=0;i<curve.charts().size();++i){const auto& chart=curve.charts()[i];CurveViewChartData c;c.axis=chart.parameter_axis();c.direction=chart.direction();c.original=i;
        require(c.axis>=0&&c.axis<3&&(c.direction==1||c.direction==-1),"actual legacy chart metadata required");
        for(unsigned end=0;end<2;++end)if(auto p=chart.domain()[end].rational()){w.record(p->size()+1);c.rational[end]=*p;}
        w.record(chart.backing_pieces().size());c.backing.reserve(chart.backing_pieces().size());for(std::size_t p=0;p<chart.backing_pieces().size();++p)c.backing.push_back(p);
        out.charts.push_back(std::move(c));
    }
    out.topology=curve.topology();
    if(curve.end_occurrences()){std::array<CurveViewEndOccurrence,2> ends;for(unsigned i=0;i<2;++i){const auto& e=(*curve.end_occurrences())[i];require(e.chart<out.charts.size(),"legacy end occurrence must name its actual chart");ends[i]={e.chart,e.end};}out.ends=ends;}
    require((curve.topology()==CurveTopology::Closed)==!out.ends,"actual open/closed occurrence invariant required");out.capability=CurveViewCapability::Complete;
}
void legacy_query(CurveChartLocation& out,const CurveViewData& data,std::size_t i,const std::string* p,ChartEnd e,const std::string& width,AnalysisWork& work){
    Ledger ledger(work);
    if(p){
        if(p->find('/')!=std::string::npos)
            support_internal::reject("CURVE_VIEW_PARAMETER_ENCODING","legacy charts require an original finite-decimal token; locate exact endpoints directly");
        (void)geometry_internal::decimal_number(*p,ledger.w);
    }
    const auto& curve=std::get<BoundaryCurveRef>(*data.backend);const auto& chart=curve.charts()[data.charts[i].original];
    const auto& input=*ComplexAccess::get(chart).input;RootEquivalence roots(input.comparisons,work,input.request.maximum_proofs);
    auto observed=accept(p?chart_query_with_work(chart,*p,width,roots,work):chart_end_with_work(chart,e,width,roots,work));
    if(!p&&observed.membership==ChartMembership::Unresolved)observed.membership=out.membership;
    out=std::move(observed);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
