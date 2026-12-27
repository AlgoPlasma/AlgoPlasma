// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_mother_geometry.hpp"
#include "curve_view_detail.hpp"
#include "signed_factor_plane.hpp"
#include "section_sweep_detail.hpp"
#include "coupled_fiber_queries.hpp"
#include "convex_queries.hpp"
namespace algoplasma::geometry::implicit::detail {
std::size_t mother_chart_count(const MotherFeatureAddress& address){
    const auto& context=*address.owner;
    const auto& feature=context.features.at(address.feature);
    if(feature.finite.dimension!=1)return 0;
    if(context.section_sweep)return context.section_sweep->features.at(address.feature).spans.size();
    if(context.coupled_fiber)return context.coupled_fiber->curves.at(address.feature-context.coupled_fiber->vertices.size()).spans.size();
    if(context.envelope)return context.envelope->charts.at(address.feature-context.envelope->shell.vertices.size()).size();
    if(context.adaptive)return adaptive_mother_curve(address).charts.size();
    std::size_t count=0;
    for(const auto& span:feature.spans)
        count=mother_sum(count,context.source->curves().at(span.source_curve).charts().size());
    return count;
}
}
namespace algoplasma::geometry::implicit::detail::curve_view_internal {
namespace {
void build_adaptive(CurveViewData& out,const MotherFeatureAddress& ref,Work& w){
    const auto& curve=adaptive_mother_curve(ref);
    require(!curve.charts.empty(),"actual adaptive mother curve requires at least one owning chart");
    for(std::size_t i=0;i<curve.charts.size();++i){
        w.node();w.record(8);
        const auto& source=curve.charts[i];
        CurveViewChartData c;
        c.address_kind=CurveViewChartAddressKind::MotherNative;
        c.mother_chart=MotherViewChartAddress{i,0};c.original=i;
        c.axis=source.axis;c.direction=source.direction;c.endpoints=source.points;c.backing={0};
        for(std::size_t end=0;end<2;++end){
            const auto& limit=ref.owner->adaptive->skeleton.points[source.points[end]].coordinates[source.axis];
            if(limit.lower==limit.upper){w.record(limit.lower.size()+1);c.rational[end]=limit.lower;}
        }
        out.charts.push_back(std::move(c));
    }
    out.topology=curve.ends.empty()?CurveTopology::Closed:CurveTopology::Open;
    if(!curve.ends.empty()){
        const auto first=out.charts.front().direction>0?ChartEnd::Lower:ChartEnd::Upper;
        const auto last=out.charts.back().direction>0?ChartEnd::Upper:ChartEnd::Lower;
        out.ends=std::array<CurveViewEndOccurrence,2>{{{0,first},{out.charts.size()-1,last}}};
    }
    out.capability=CurveViewCapability::Complete;
}
}
void build_mother(CurveViewData& out,const MotherFeatureAddress& ref,AnalysisWork& work){
    Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& feature=c.features.at(ref.feature);
    out.coordinates=c.definition.input().coordinates;
    if(feature.finite.dimension!=1){out.capability=CurveViewCapability::Unavailable;return;}
    if(c.section_sweep){sweep_build_curve_view(out,ref,work);return;}
    if(c.coupled_fiber){fiber_build_curve_view(out,ref,work);return;}
    if(c.envelope){convex::curve_view(out,*c.envelope,ref.feature-c.envelope->shell.vertices.size(),w);return;}
    if(c.adaptive){build_adaptive(out,ref,w);return;}
    require(*out.coordinates==Coordinates::XYZ&&!feature.spans.empty(),"mother curve owns actual complete XYZ source spans");
    for(std::size_t span=0;span<feature.spans.size();++span){
        const auto& piece=feature.spans[span];const auto& curve=c.source->curves().at(piece.source_curve);CurveViewData child;build_legacy(child,curve,work);
        require(child.capability==CurveViewCapability::Complete,"every actual source span must keep its complete charts");
        w.record(w.product(child.charts.size(),8));
        for(std::size_t i=0;i<child.charts.size();++i){
            const auto index=piece.direction>0?i:child.charts.size()-1-i;auto chart=std::move(child.charts[index]);
            chart.original=out.charts.size();chart.direction*=piece.direction;
            // The actual child chart remains recoverable from span and index.
            chart.address_kind=CurveViewChartAddressKind::MotherNative;chart.mother_chart=MotherViewChartAddress{span,index};out.charts.push_back(std::move(chart));
        }
    }
    out.topology=feature.closed?CurveTopology::Closed:CurveTopology::Open;
    if(!feature.closed){
        require(feature.source_ends.size()==2,"complete Open mother curve preserves two end occurrences");
        const auto first=out.charts.front().direction>0?ChartEnd::Lower:ChartEnd::Upper;
        const auto last=out.charts.back().direction>0?ChartEnd::Upper:ChartEnd::Lower;
        out.ends=std::array<CurveViewEndOccurrence,2>{{{0,first},{out.charts.size()-1,last}}};
    }
    out.capability=CurveViewCapability::Complete;
}
void mother_query(CurveChartLocation& out,const CurveViewData& data,std::size_t index,const std::string* parameter,ChartEnd end,const std::string& width,AnalysisWork& work){
    const auto& ref=*std::get<OrderedFeatureRef>(*data.backend).mother();
    if(ref.owner->section_sweep){sweep_chart_location(out,ref,index,parameter,end,width,work);return;}
    if(ref.owner->coupled_fiber){fiber_chart_location(out,ref,index,parameter,end,width,work);return;}
    if(const auto& atlas=ref.owner->envelope){
        Ledger ledger(work);
        convex::chart_location(out,*atlas,ref.feature-atlas->shell.vertices.size(),index,parameter,end,width,ledger.w);
        return;
    }
    if(ref.owner->adaptive){
        out=accept(adaptive_mother_chart_location(ref,index,parameter,end,width,work));
        if(ref.owner->private_carrier()&&out.position)forget_signed_factor_carrier(*out.position);
        return;
    }
    const auto& feature=ref.owner->features.at(ref.feature);const auto& chart=data.charts.at(index);
    require(chart.address_kind==CurveViewChartAddressKind::MotherNative&&chart.mother_chart.has_value(),"actual typed mother chart address required");const auto span=chart.mother_chart->span,native=chart.mother_chart->chart;const auto& curve=ref.owner->source->curves().at(feature.spans.at(span).source_curve);
    if(parameter){
        if(parameter->find('/')!=std::string::npos)
            support_internal::reject("CURVE_VIEW_PARAMETER_ENCODING","legacy source charts require a finite-decimal token; locate original ends directly");
        Ledger ledger(work);
        (void)geometry_internal::decimal_number(*parameter,ledger.w);
    }
    const auto& actual=curve.charts().at(native);const auto& input=*ComplexAccess::get(actual).input;
    RootEquivalence roots(input.comparisons,work,input.request.maximum_proofs);
    auto value=accept(parameter?chart_query_with_work(actual,*parameter,width,roots,work):chart_end_with_work(actual,end,width,roots,work));
    if(!parameter&&value.membership==ChartMembership::Unresolved)value.membership=out.membership;
    if(ref.owner->private_carrier()&&value.position){
        Ledger ledger(work);exact_position(*value.position,width,ledger.w);
        forget_signed_factor_carrier(*value.position);
    }
    out=std::move(value);
}
}

// 2026-12-26 18:06 +0800 | Kunpeng Zhong | edit (Codex-assisted)
