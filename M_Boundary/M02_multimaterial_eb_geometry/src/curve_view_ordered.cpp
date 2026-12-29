// SPDX-License-Identifier: GPL-3.0-only
#include "curve_view_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail::curve_view_internal {
namespace {
int local_axis(const FaceChart& chart,int axis){return chart.axes[0]==axis?0:chart.axes[1]==axis?1:-1;}
struct Point {const OrderedPlane& plane;const AlgebraicPointSupport& support;};
Point point(const FullOrderedFeatureAddress& ref,std::size_t id){const auto& origin=ref.owner->features.at(id).points.at(0);const auto& plane=ref.owner->planes.at(origin.plane);return {plane,*plane.partition.supports().at(origin.stratum).point};}
AlgebraicRootAddress root(const Q& value,Work& w){w.record(4);auto text=w.text(value);return {{w.text(-Q(value.numerator())),w.text(Q(value.denominator()))},text,text};}
int compare(const FullOrderedFeatureAddress& ref,std::size_t a,std::size_t b,int axis,AnalysisWork& work,Work& w){
    w.comparison();if(a==b)return 0;
    auto x=point(ref,a),y=point(ref,b);int xa=local_axis(x.plane.chart,axis),ya=local_axis(y.plane.chart,axis);
    AlgebraicJointWorkspace kernel(work,x.plane.partition.request());
    if(xa<0&&ya<0){auto p=geometry_internal::decimal_number(x.plane.chart.fixed,w),q=geometry_internal::decimal_number(y.plane.chart.fixed,w);return p<q?-1:p>q?1:0;}
    if(xa<0)return -accept(kernel.compare_coordinate_to_root(y.support,ya,root(geometry_internal::decimal_number(x.plane.chart.fixed,w),w)));
    if(ya<0)return accept(kernel.compare_coordinate_to_root(x.support,xa,root(geometry_internal::decimal_number(y.plane.chart.fixed,w),w)));
    return accept(kernel.compare_coordinates(x.support,xa,y.support,ya));
}
int compare(const FullOrderedFeatureAddress& ref,std::size_t id,int axis,const Q& value,AnalysisWork& work,Work& w){
    w.comparison();auto p=point(ref,id);auto local=local_axis(p.plane.chart,axis);
    if(local<0){auto fixed=geometry_internal::decimal_number(p.plane.chart.fixed,w);return fixed<value?-1:fixed>value?1:0;}
    AlgebraicJointWorkspace kernel(work,p.plane.partition.request());return accept(kernel.compare_coordinate_to_root(p.support,local,root(value,w)));
}
std::optional<std::string> rational(const FullOrderedFeatureAddress& ref,std::size_t id,int axis,AnalysisWork& work,Work& w){
    auto p=point(ref,id);auto local=local_axis(p.plane.chart,axis);
    if(local<0)return w.text(geometry_internal::decimal_number(p.plane.chart.fixed,w));
    AlgebraicJointWorkspace kernel(work,p.plane.partition.request());auto address=accept(kernel.coordinate_address(p.support,local));
    if(address.lower==address.upper)return w.text(w.derived(address.lower));
    if(address.polynomial.size()==2){auto a=w.derived(address.polynomial[0]),b=w.derived(address.polynomial[1]);if(b!=0)return w.text(w.div(-a,b));}
    return {};
}
std::optional<SourceId> source(const OrderedPlane& plane,std::size_t stratum,Work& w){
    std::optional<SourceId> out;
    for(const auto& fact:plane.partition.strata()[stratum].signs)if(fact.sign==Sign::Zero)for(const auto& original:plane.partition.planes()){
        w.comparison();if(original.spec.key==fact.trace){if(out)require(*out==original.spec.source,"one strictly ordered arc cannot belong to different source graphs");else{w.record(original.spec.source.value.size()+1);out=original.spec.source;}}
    }
    return out;
}
BoundaryPosition physical(const OrderedPlane& plane,AlgebraicPosition local,Work& w){
    BoundaryPosition out;out.target_reached=local.target_reached;out.diagnostics=std::move(local.diagnostics);w.record(4);
    auto fixed=geometry_internal::decimal_number(plane.chart.fixed,w);out.exact[plane.chart.normal_axis]=w.text(fixed);Rational q;mpq_set(q.get_mp(),fixed.mpq());out.enclosure[plane.chart.normal_axis]=outward(q,q);
    std::size_t size=3;for(unsigned a=0;a<2;++a)size=w.sum(size,w.sum(local.lower[a].size(),local.upper[a].size()));size=w.sum(size,w.product(2,out.exact[plane.chart.normal_axis]->size()));w.record(size);
    std::array<RationalInterval,3> bounds;bounds[plane.chart.normal_axis]={*out.exact[plane.chart.normal_axis],*out.exact[plane.chart.normal_axis]};
    for(unsigned a=0;a<2;++a){auto lo=w.derived(local.lower[a]),hi=w.derived(local.upper[a]);if(lo==hi)out.exact[plane.chart.axes[a]]=w.text(lo);Rational l,h;mpq_set(l.get_mp(),lo.mpq());mpq_set(h.get_mp(),hi.mpq());out.enclosure[plane.chart.axes[a]]=outward(l,h);bounds[plane.chart.axes[a]]={std::move(local.lower[a]),std::move(local.upper[a])};}
    out.exact_bounds=std::move(bounds);
    return out;
}
}
void build_ordered(CurveViewData& out,const OrderedFeatureRef& address,AnalysisWork& work){
    if(auto mother=address.mother()){build_mother(out,*mother,work);return;}
    if(auto united=address.material_union()){build_transverse_union(out,*united,work);return;}
    if(auto transverse=address.transverse()){build_transverse(out,*transverse,work);return;}
    if(auto clipped=address.clipped()){build_clipped(out,*clipped,work);return;}
    const auto& ref=address.full();
    Ledger ledger(work);auto& w=ledger.w;const auto& c=*ref.owner;const auto& feature=c.features.at(ref.index);
    out.coordinates=c.definition.input().coordinates;
    if(feature.dimension!=1){out.capability=CurveViewCapability::Unavailable;out.diagnostics.push_back({"CURVE_VIEW_UNAVAILABLE","zero-dimensional support has no curve charts","curve view"});return;}
    require(*out.coordinates==Coordinates::XYZ,"ordered source must prove XYZ coordinates");
    require(feature.parameter_axis>=0&&feature.parameter_axis<3&&!feature.arcs.empty()&&feature.endpoints.size()==2,"actual complete ordered graph with two formal ends required");
    // The existing owning feature already proves common physical identity.
    // Recheck its complete carrier class: a unique original source graph on
    // the same physical plane, or actual straight request-edge supports.
    std::optional<SourceId> carrier;std::optional<GridFaceKey> face;bool initialized=false;
    w.record(w.product(feature.arcs.size(),10));std::vector<std::size_t> cuts;cuts.reserve(w.product(feature.arcs.size(),2));
    for(const auto& arc:feature.arcs){const auto& plane=c.planes.at(arc.plane);auto actual=source(plane,arc.stratum,w);
        if(!initialized){carrier=std::move(actual);if(carrier){w.record(1024);face=plane.grid_face;}initialized=true;}
        else{require(bool(actual)==bool(carrier),"all original arcs must retain one actual complete carrier class");if(actual)require(*actual==*carrier&&plane.grid_face==*face,"curved duplicate arcs need the same original source and physical plane");}
        if(!carrier)require(!plane.partition.supports().at(arc.stratum).request_edges.empty(),"source-free curve requires actual straight request-edge containment");
        for(auto id:arc.endpoints){bool found=false;for(auto old:cuts){w.comparison();found|=old==id;}if(!found){w.record();cuts.push_back(id);}}
    }
    std::sort(cuts.begin(),cuts.end(),[&](auto a,auto b){return compare(ref,a,b,feature.parameter_axis,work,w)<0;});
    require(cuts.size()>=2&&cuts.front()==feature.endpoints[0]&&cuts.back()==feature.endpoints[1],"original chart coverage must reach both actual complete-curve ends");
    for(std::size_t i=1;i<cuts.size();++i)require(compare(ref,cuts[i-1],cuts[i],feature.parameter_axis,work,w)<0,"distinct cut identities require strictly ordered physical parameters");
    w.record(w.product(feature.arcs.size(),2));std::vector<std::array<std::size_t,2>> ranges;ranges.reserve(feature.arcs.size());
    for(const auto& arc:feature.arcs){std::array<std::size_t,2> range{};
        for(unsigned end=0;end<2;++end){auto id=arc.endpoints[arc.parameter_direction>0?end:1-end];auto found=std::find(cuts.begin(),cuts.end(),id);w.record();require(found!=cuts.end(),"every actual arc limit must resolve a complete owning point identity");range[end]=std::size_t(found-cuts.begin());}
        require(range[0]<range[1],"actual native-to-physical parameter direction must be strict");ranges.push_back(range);
    }
    w.record(w.product(cuts.size(),2));std::vector<std::optional<std::string>> values;values.reserve(cuts.size());
    for(auto id:cuts)values.push_back(rational(ref,id,feature.parameter_axis,work,w));
    w.record(w.product(cuts.size()-1,8));out.charts.reserve(cuts.size()-1);
    for(std::size_t i=0;i+1<cuts.size();++i){CurveViewChartData chart;chart.axis=feature.parameter_axis;chart.direction=1;chart.endpoints={cuts[i],cuts[i+1]};
        for(unsigned end=0;end<2;++end)if(values[i+end]){w.record(values[i+end]->size()+1);chart.rational[end]=values[i+end];}
        std::size_t backings=0;for(const auto& range:ranges){w.comparison();if(range[0]<=i&&range[1]>=i+1)++backings;}
        require(backings>0,"every finite chart interval needs actual original coverage without gaps");w.record(backings);chart.backing.reserve(backings);
        for(std::size_t a=0;a<ranges.size();++a)if(ranges[a][0]<=i&&ranges[a][1]>=i+1)chart.backing.push_back(a);
        chart.original=chart.backing.front();out.charts.push_back(std::move(chart));
    }
    // Every original arc covers exactly the consecutive children in its true
    // range. Overlapping donors are backing multiplicity, never extra visits.
    out.topology=CurveTopology::Open;out.ends=std::array<CurveViewEndOccurrence,2>{{{0,ChartEnd::Lower},{out.charts.size()-1,ChartEnd::Upper}}};out.capability=CurveViewCapability::Complete;
}
void ordered_query(CurveChartLocation& out,const CurveViewData& data,std::size_t index,const std::string* parameter_text,ChartEnd end,const std::string& width,AnalysisWork& work){
    const auto& address=std::get<OrderedFeatureRef>(*data.backend);if(address.mother()){mother_query(out,data,index,parameter_text,end,width,work);return;}if(address.transverse()||address.material_union()){transverse_query(out,data,index,parameter_text,end,width,work);return;}if(address.clipped()){clipped_query(out,data,index,parameter_text,end,width,work);return;}
    Ledger ledger(work);auto& w=ledger.w;const auto& ref=address.full();const auto& c=*ref.owner;const auto& feature=c.features.at(ref.index);const auto& chart=data.charts[index];
    std::optional<unsigned> endpoint;
    Q value;
    if(parameter_text){value=parameter(*parameter_text,w);int lo=compare(ref,chart.endpoints[0],chart.axis,value,work,w),hi=compare(ref,chart.endpoints[1],chart.axis,value,work,w);
        if(lo>0||hi<0){out.membership=ChartMembership::Outside;return;}
        if(!lo)endpoint=0;else if(!hi)endpoint=1;
        out.membership=endpoint?(*endpoint==0?ChartMembership::LowerLimit:ChartMembership::UpperLimit):ChartMembership::Interior;
    }else endpoint=end==ChartEnd::Lower?0:1;
    out.backing_piece=0;
    if(endpoint){auto actual=point(ref,chart.endpoints[*endpoint]);AlgebraicJointWorkspace kernel(work,actual.plane.partition.request());auto located=accept(kernel.locate_point(actual.support,width));out.diagnostics=located.diagnostics;
        if(!located.lower[0].empty())out.position=physical(actual.plane,std::move(located),w);
        return;
    }
    const auto& origin=feature.arcs[chart.original];const auto& plane=c.planes[origin.plane];const auto& raw=*plane.partition.supports()[origin.stratum].arc;
    const auto& first=*plane.partition.supports()[raw.endpoints[0]].point;const auto& second=*plane.partition.supports()[raw.endpoints[1]].point;
    w.record(w.sum(16,w.sum(raw.carrier.terms.size(),w.sum(first.carrier.terms.size(),second.carrier.terms.size()))));
    JointArcSupport arc{raw.carrier,{first,second},raw.vertical,raw.interior_branch,raw.endpoint_branches};
    AlgebraicJointWorkspace kernel(work,plane.partition.request());auto text=w.text(value);std::optional<AlgebraicPointSupport> at;
    auto local=local_axis(plane.chart,chart.axis);require(local>=0,"physical chart parameter must be an actual plane tangent coordinate");
    if((raw.vertical?1:0)==local)at=accept(kernel.point_on_arc_at_parameter(arc,text));
    else{auto transport=accept(kernel.swap_arc(arc));auto simple=std::get_if<JointArcTransport>(&transport);require(simple!=nullptr,"existing native chart transport needs additional subdivision");auto swapped=accept(kernel.point_on_arc_at_parameter(simple->swapped,text));at=accept(kernel.swap_point(swapped)).swapped;}
    auto location=accept(kernel.locate_point(*at,width));out.diagnostics=location.diagnostics;
    if(!location.lower[0].empty())out.position=physical(plane,std::move(location),w);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
