// SPDX-License-Identifier: GPL-3.0-only
#include "curve_view_detail.hpp"
#include "transverse_location.hpp"
#include "transverse_union_detail.hpp"
namespace algoplasma::geometry::implicit::detail::curve_view_internal {
namespace {
void build_actual(CurveViewData& out,const TransverseContext& c,const TransverseFeature& feature,AnalysisWork& work){
    Ledger ledger(work);auto& w=ledger.w;out.coordinates=c.definition.input().coordinates;
    require(*out.coordinates==Coordinates::XYZ,"actual transverse original owner must prove XYZ coordinates");
    if(feature.finite.dimension!=1){out.capability=CurveViewCapability::Unavailable;return;}
    require(!feature.arcs.empty()&&feature.backings.size()==feature.arcs.size(),"complete actual transverse curve chain and every original backing required");
    w.record(w.product(feature.arcs.size(),16));
    for(std::size_t index=0;index<feature.arcs.size();++index){
        const auto& original=feature.arcs[index];const auto& chart=c.charts[original.native.chart];CurveViewChartData view;
        view.address_kind=CurveViewChartAddressKind::TransverseNative;view.axis=chart.partition.request().axes[original.trim.vertical?1:0];view.direction=original.parameter_direction;view.original=index;view.endpoints=original.endpoints;
        AlgebraicJointWorkspace kernel(work,chart.partition.request());
        for(unsigned end=0;end<2;++end){
            auto address=accept(kernel.coordinate_address(original.trim.endpoints[end],original.trim.vertical?1:0));
            if(address.lower==address.upper)view.rational[end]=w.text(w.derived(address.lower));
            else if(address.polynomial.size()==2){auto a=w.derived(address.polynomial[0]),b=w.derived(address.polynomial[1]);if(b!=0)view.rational[end]=w.text(w.div(-a,b));}
        }
        require(!feature.backings[index].empty(),"every finite child chart has at least one actual covering native occurrence");
        for(std::size_t backing=0;backing<feature.backings[index].size();++backing){w.record();view.backing.push_back(backing);}
        out.charts.push_back(std::move(view));
    }
    out.topology=feature.closed?CurveTopology::Closed:CurveTopology::Open;
    if(!feature.closed){require(feature.finite.endpoints.size()==2,"open transverse curve retains both complete end occurrences");out.ends=std::array<CurveViewEndOccurrence,2>{{{0,out.charts.front().direction>0?ChartEnd::Lower:ChartEnd::Upper},{out.charts.size()-1,out.charts.back().direction>0?ChartEnd::Upper:ChartEnd::Lower}}};}
    out.capability=CurveViewCapability::Complete;
}
 } // namespace
void build_transverse(CurveViewData& out,const TransverseFeatureAddress& ref,AnalysisWork& work){build_actual(out,*ref.owner,ref.owner->features.at(ref.feature),work);}
void build_transverse_union(CurveViewData& out,const TransverseUnionFeatureAddress& ref,AnalysisWork& work){build_actual(out,*ref.owner->atomic,ref.owner->features.at(ref.feature).geometry,work);}
void transverse_query(CurveChartLocation& out,const CurveViewData& data,std::size_t index,const std::string* text,ChartEnd end,const std::string& width,AnalysisWork& work){
    const auto& address=std::get<OrderedFeatureRef>(*data.backend);const auto* union_address=address.material_union();const auto& c=union_address?*union_address->owner->atomic:*address.transverse()->owner;const auto& feature=union_address?union_address->owner->features.at(union_address->feature).geometry:c.features.at(address.transverse()->feature);const auto& primary=feature.arcs.at(index);const auto& chart=c.charts[primary.native.chart];
    Ledger ledger(work);auto& w=ledger.w;AlgebraicJointWorkspace kernel(work,chart.partition.request());std::optional<unsigned> endpoint;std::optional<AlgebraicPointSupport> point;
    if(text){
        auto value=parameter(*text,w);auto root=transverse_rational_root(value,w);auto axis=primary.trim.vertical?1:0;
        auto lo=accept(kernel.compare_coordinate_to_root(primary.trim.endpoints[0],axis,root)),hi=accept(kernel.compare_coordinate_to_root(primary.trim.endpoints[1],axis,root));
        if(lo>0||hi<0){out.membership=ChartMembership::Outside;return;}
        if(!lo)endpoint=0;else if(!hi)endpoint=1;
        out.membership=endpoint?(*endpoint==0?ChartMembership::LowerLimit:ChartMembership::UpperLimit):ChartMembership::Interior;
        if(!endpoint)point=accept(kernel.point_on_arc_at_parameter(primary.trim,w.text(value)));
    }else endpoint=end==ChartEnd::Lower?0:1;
    // Every backing here is the verified exact same finite atomic trim. The
    // complete chain visits that trim once; donor/source multiplicity is kept.
    out.backing_piece=0;
    if(endpoint){w.record(transverse_copy_cost(primary.trim.endpoints[*endpoint],w));point=primary.trim.endpoints[*endpoint];}
    out.position=transverse_locate_point(c,primary.native.chart,*point,width,work,w,out.diagnostics);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
