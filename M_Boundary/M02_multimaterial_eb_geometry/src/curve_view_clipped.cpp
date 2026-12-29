// SPDX-License-Identifier: GPL-3.0-only
#include "curve_view_detail.hpp"
#include "ordered_clip_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail::curve_view_internal {
    namespace {
        AlgebraicRootAddress root(const Q& value,Work& w){
            w.record(4);
            auto text=w.text(value);
            return {
                {
                    w.text(-Q(value.numerator())),w.text(Q(value.denominator()))
                },text,text
            };
        }
        JointArcSupport arc(const OrderedPlane& plane,std::size_t id,Work& w){
            const auto& a=*plane.partition.supports()[id].arc;
            const auto& first=*plane.partition.supports()[a.endpoints[0]].point;
            const auto& second=*plane.partition.supports()[a.endpoints[1]].point;
            w.record(w.sum(16,w.sum(a.carrier.terms.size(),w.sum(first.carrier.terms.size(),second.carrier.terms.size()))));
            return {
                a.carrier,{
                    first,second
                },a.vertical,a.interior_branch,a.endpoint_branches
            };
        }
        BoundaryPosition physical(const OrderedPlane& plane,AlgebraicPosition local,Work& w){
            BoundaryPosition out;
            out.target_reached=local.target_reached;
            out.diagnostics=std::move(local.diagnostics);
            w.record(4);
            auto fixed=geometry_internal::decimal_number(plane.chart.fixed,w);
            out.exact[plane.chart.normal_axis]=w.text(fixed);
            Rational q;
            mpq_set(q.get_mp(),fixed.mpq());
            out.enclosure[plane.chart.normal_axis]=outward(q,q);
            std::size_t size=3;
            for(unsigned a=0;a<2;++a)size=w.sum(size,w.sum(local.lower[a].size(),local.upper[a].size()));
            size=w.sum(size,w.product(2,out.exact[plane.chart.normal_axis]->size()));
            w.record(size);
            std::array<RationalInterval,3> bounds;
            bounds[plane.chart.normal_axis]={
                *out.exact[plane.chart.normal_axis],*out.exact[plane.chart.normal_axis]
            };
            for(unsigned a=0;a<2;++a){
                auto lo=w.derived(local.lower[a]),hi=w.derived(local.upper[a]);
                if(lo==hi)out.exact[plane.chart.axes[a]]=w.text(lo);
                Rational l,h;
                mpq_set(l.get_mp(),lo.mpq());
                mpq_set(h.get_mp(),hi.mpq());
                out.enclosure[plane.chart.axes[a]]=outward(l,h);
                bounds[plane.chart.axes[a]]={
                    std::move(local.lower[a]),std::move(local.upper[a])
                };
            }
            out.exact_bounds=std::move(bounds);
            return out;
        }
    }
    void build_clipped(CurveViewData& out,const ClipFeatureAddress& ref,AnalysisWork& work){
        Ledger ledger(work);
        auto& w=ledger.w;
        const auto& c=*ref.owner;
        const auto& feature=c.features[ref.feature];
        out.coordinates=c.definition.input().coordinates;
        require(*out.coordinates==Coordinates::XYZ,"actual clipped owner must prove XYZ coordinates");
        if(feature.finite.dimension!=1){
            out.capability=CurveViewCapability::Unavailable;
            return;
        }
        require(!feature.ordered_charts.empty(),"complete actual clipped chart chain required");
        w.record(w.product(feature.ordered_charts.size(),16));
        for(std::size_t i=0;i<feature.ordered_charts.size();++i){
            const auto& original=feature.ordered_charts[i];
            const auto& plane=c.planes[original.plane];
            const auto& raw=*plane.partition.supports()[original.stratum].arc;
            CurveViewChartData chart;
            chart.address_kind=CurveViewChartAddressKind::ClippedNative;
            chart.axis=plane.chart.axes[raw.vertical?1:0];
            chart.direction=original.parameter_direction;
            chart.original=i;
            chart.endpoints=original.endpoints;
            AlgebraicJointWorkspace kernel(work,plane.partition.request());
            for(unsigned end=0;end<2;++end){
                auto address=accept(kernel.coordinate_address(*plane.partition.supports()[raw.endpoints[end]].point,raw.vertical?1:0));
                if(address.lower==address.upper)chart.rational[end]=w.text(w.derived(address.lower));
                else if(address.polynomial.size()==2){
                    auto a=w.derived(address.polynomial[0]),b=w.derived(address.polynomial[1]);
                    if(b!=0)chart.rational[end]=w.text(w.div(-a,b));
                }
            }
            for(std::size_t backing=0;backing<feature.finite.arcs.size();++backing){
                const auto& candidate=feature.finite.arcs[backing];
                if(std::minmax(candidate.endpoints[0],candidate.endpoints[1])!=std::minmax(original.endpoints[0],original.endpoints[1]))continue;
                const auto& donor=c.planes[candidate.plane];
                bool same=plane.chart.normal_axis==donor.chart.normal_axis&&compare_parameters(plane.chart.fixed,donor.chart.fixed)==0;
                if(same){
                    auto overlaps=accept(kernel.intersect(arc(plane,original.stratum,w),arc(donor,candidate.stratum,w)));
                    same=std::any_of(overlaps.begin(),overlaps.end(),[](const auto& value){
                        return std::holds_alternative<JointArcSupport>(value);
                    });
                }
                else same=!plane.partition.supports()[original.stratum].request_edges.empty()&&!donor.partition.supports()[candidate.stratum].request_edges.empty();
                if(same){
                    w.record();
                    chart.backing.push_back(backing);
                }
            }
            require(!chart.backing.empty(),"each actual clipped chart requires complete original backing");
            out.charts.push_back(std::move(chart));
        }
        out.topology=feature.closed?CurveTopology::Closed:CurveTopology::Open;
        if(!feature.closed){
            require(feature.finite.endpoints.size()==2,"open clipped feature requires both actual formal end occurrences");
            out.ends=std::array<CurveViewEndOccurrence,2>{
                {
                    {
                        0,out.charts.front().direction>0?ChartEnd::Lower:ChartEnd::Upper
                    },{
                        out.charts.size()-1,out.charts.back().direction>0?ChartEnd::Upper:ChartEnd::Lower
                    }
                }
            };
        }
        out.capability=CurveViewCapability::Complete;
    }
    void clipped_query(CurveChartLocation& out,const CurveViewData& data,std::size_t index,const std::string* parameter_text,ChartEnd end,const std::string& width,AnalysisWork& work){
        Ledger ledger(work);
        auto& w=ledger.w;
        const auto& ref=*std::get<OrderedFeatureRef>(*data.backend).clipped();
        const auto& c=*ref.owner;
        const auto& feature=c.features[ref.feature];
        const auto& chart=data.charts[index];
        require(chart.address_kind==CurveViewChartAddressKind::ClippedNative,"actual clipped native chart address required");
        const auto& origin=feature.ordered_charts[chart.original];
        const auto& plane=c.planes[origin.plane];
        const auto& raw=*plane.partition.supports()[origin.stratum].arc;
        const auto& first=*plane.partition.supports()[raw.endpoints[0]].point;
        const auto& second=*plane.partition.supports()[raw.endpoints[1]].point;
        AlgebraicJointWorkspace kernel(work,plane.partition.request());
        std::optional<unsigned> endpoint;
        Q value;
        if(parameter_text){
            value=parameter(*parameter_text,w);
            auto address=root(value,w);
            auto a=accept(kernel.compare_coordinate_to_root(first,raw.vertical?1:0,address)),z=accept(kernel.compare_coordinate_to_root(second,raw.vertical?1:0,address));
            if(a>0||z<0){
                out.membership=ChartMembership::Outside;
                return;
            }
            if(!a)endpoint=0;
            else if(!z)endpoint=1;
            out.membership=endpoint?(*endpoint==0?ChartMembership::LowerLimit:ChartMembership::UpperLimit):ChartMembership::Interior;
        }
        else endpoint=end==ChartEnd::Lower?0:1;
        out.backing_piece=0;
        std::optional<AlgebraicPointSupport> point;
        if(endpoint){
            w.record(16+first.carrier.terms.size()+second.carrier.terms.size());
            point=*endpoint==0?first:second;
        }
        else point=accept(kernel.point_on_arc_at_parameter(arc(plane,origin.stratum,w),w.text(value)));
        auto location=accept(kernel.locate_point(*point,width));
        out.diagnostics=location.diagnostics;
        if(!location.lower[0].empty())out.position=physical(plane,std::move(location),w);
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
