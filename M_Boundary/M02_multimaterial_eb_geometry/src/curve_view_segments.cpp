// SPDX-License-Identifier: GPL-3.0-only
#include "curve_view_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail::curve_view_internal {
namespace {
struct Node {P3 point;std::vector<std::size_t> edges;};
int compare(const P3& a,const P3& b,Work& w){for(unsigned i=0;i<3;++i){w.comparison();if(a[i]!=b[i])return a[i]<b[i]?-1:1;}return 0;}
std::size_t node(std::vector<Node>& nodes,const ExactPhysicalPoint& p,Work& w){
    auto point=geometry_internal::derived_point(p,w);
    for(std::size_t i=0;i<nodes.size();++i)if(!compare(point,nodes[i].point,w))return i;
    w.record(5);nodes.push_back({std::move(point),{}});return nodes.size()-1;
}
// This is the polygonal specialization of exact-anchor/ordered-germ choice:
// right before left; among right germs prefer the higher transverse slope.
bool preferred(const P3& anchor,const P3& a,const P3& b,Work& w){
    P3 x,y;for(unsigned i=0;i<3;++i){x[i]=w.add(a[i],-anchor[i]);y[i]=w.add(b[i],-anchor[i]);}
    unsigned axis=0;while(axis<3&&x[axis]==0&&y[axis]==0)++axis;
    require(axis<3,"nonzero actual polygonal germs required");
    if((x[axis]>0)!=(y[axis]>0))return x[axis]>0;
    if(x[axis]==0||y[axis]==0)return x[axis]>y[axis];
    for(unsigned i=axis+1;i<3;++i){auto left=w.mul(x[i],y[axis]),right=w.mul(y[i],x[axis]);w.comparison();if(left!=right)return left>right;}
    unresolved("distinct polygonal continuation germs have no strict order");
}
void add_backing(CurveViewChartData& chart,std::vector<std::array<Q,2>>& intervals,std::size_t original,
    const P3& p,const P3& q,const P3& a,const P3& b,Work& w){
    const auto axis=chart.axis;auto span=w.add(b[axis],-a[axis]);
    for(const auto* point:{&p,&q})for(unsigned i=0;i<3;++i){
        w.comparison();require(w.mul(w.add((*point)[i],-a[i]),span)==w.mul(w.add((*point)[axis],-a[axis]),w.add(b[i],-a[i])),"actual backing must lie on this complete segment carrier");
    }
    auto lower=std::max(std::min(p[axis],q[axis]),std::min(a[axis],b[axis]));
    auto upper=std::min(std::max(p[axis],q[axis]),std::max(a[axis],b[axis]));w.comparison();
    if(lower>=upper)return;
    chart.backing.push_back(original);chart.backing_domains.push_back({w.text(lower),w.text(upper)});intervals.push_back({std::move(lower),std::move(upper)});
}
void backing_domains(CurveViewChartData& chart,const PiecewiseFeatureRef& ref,const P3& a,const P3& b,Work& w){
    const auto& ids=ref.record().segments[chart.original].backing_edges;
    require(!ids.empty(),"PWA segment must retain its actual original C4 edge domains");
    w.record(w.product(ids.size(),6));chart.backing.reserve(ids.size());chart.backing_domains.reserve(ids.size());
    std::vector<std::array<Q,2>> intervals;intervals.reserve(ids.size());
    const auto& edges=PiecewiseGeometryAccess::get(ref).support.edges();
    for(auto id:ids){const auto& edge=edges.at(id);add_backing(chart,intervals,id,edge.source,edge.target,a,b,w);}
    std::sort(intervals.begin(),intervals.end(),[&](const auto& x,const auto& y){w.comparison();return x[0]<y[0];});
    require(!intervals.empty()&&intervals.front()[0]==std::min(a[chart.axis],b[chart.axis]),"actual backing union must start at the true chart lower limit");
    auto covered=intervals.front()[1];for(std::size_t i=1;i<intervals.size();++i){w.comparison();require(intervals[i][0]<=covered,"original finite backing domains may not leave a coverage gap");covered=std::max(covered,intervals[i][1]);}
    require(covered==std::max(a[chart.axis],b[chart.axis]),"actual backing union must reach the chart upper limit");
}
void backing_domains(CurveViewChartData& chart,const AssembledFeatureSupportRef& ref,const P3& a,const P3& b,Work& w){
    const auto& originals=ref.record().backing;require(!originals.empty(),"assembled segment needs its actual owning original/shared backings");
    w.record(w.product(originals.size(),6));chart.backing.reserve(originals.size());chart.backing_domains.reserve(originals.size());std::vector<std::array<Q,2>> intervals;intervals.reserve(originals.size());
    for(std::size_t i=0;i<originals.size();++i){const auto& original=originals[i];
        require(bool(original.original)!=bool(original.shared),"one actual raw owning occurrence must define a backing parameter base");
        const auto& first=original.original?original.original->record().source:original.shared->record().source;
        const auto& last=original.original?original.original->record().target:original.shared->record().target;
        auto p=geometry_internal::derived_point(first,w),q=geometry_internal::derived_point(last,w);auto t0=w.derived(original.t0),t1=w.derived(original.t1);P3 lower,upper;
        for(unsigned axis=0;axis<3;++axis){auto span=w.add(q[axis],-p[axis]);lower[axis]=w.add(p[axis],w.mul(t0,span));upper[axis]=w.add(p[axis],w.mul(t1,span));}
        add_backing(chart,intervals,i,lower,upper,a,b,w);
    }
    std::sort(intervals.begin(),intervals.end(),[&](const auto& x,const auto& y){w.comparison();return x[0]<y[0];});
    require(!intervals.empty()&&intervals.front()[0]==std::min(a[chart.axis],b[chart.axis]),"actual assembled backing union must reach the chart lower limit");
    auto covered=intervals.front()[1];for(std::size_t i=1;i<intervals.size();++i){w.comparison();require(intervals[i][0]<=covered,"actual assembled backing domains may not leave a gap");covered=std::max(covered,intervals[i][1]);}
    require(covered==std::max(a[chart.axis],b[chart.axis]),"actual assembled backing union must reach the chart upper limit");
}
template<class Ref>void build(CurveViewData& out,const Ref& support,AnalysisWork& work){
    const auto& record=support.record();
    Ledger ledger(work);auto& w=ledger.w;
    if(record.dimension!=1){out.capability=CurveViewCapability::Unavailable;out.diagnostics.push_back({"CURVE_VIEW_UNAVAILABLE","zero-dimensional support has no curve charts","curve view"});return;}
    require(!record.segments.empty(),"a complete polygonal feature needs actual nonzero segments");
    out.coordinates=record.segments.front().source.coordinates;
    require(*out.coordinates==Coordinates::XYZ,"polygonal support has no XYZ physical-coordinate proof");
    const auto count=record.segments.size();w.record(w.product(count,12));
    std::vector<Node> nodes;nodes.reserve(w.product(count,2));std::vector<std::array<std::size_t,2>> ends;ends.reserve(count);
    for(const auto& segment:record.segments){
        require(segment.source.coordinates==*out.coordinates&&segment.target.coordinates==*out.coordinates,"all original segment coordinates must agree");
        auto a=node(nodes,segment.source,w),b=node(nodes,segment.target,w);require(a!=b,"zero-length source segment is not a curve chart");
        w.record(3);ends.push_back({a,b});nodes[a].edges.push_back(ends.size()-1);nodes[b].edges.push_back(ends.size()-1);
    }
    std::optional<std::size_t> first,last;
    for(std::size_t i=0;i<nodes.size();++i){w.node();if(nodes[i].edges.size()==1){if(!first)first=i;else{require(!last,"one formal feature cannot contain disconnected or branching open chains");last=i;}}else require(nodes[i].edges.size()==2,"complete curve must have two incident polygonal germs at each internal node");}
    bool open_same_point=false;
    if(!record.closed&&!first&&record.points.size()==2){
        auto a=geometry_internal::derived_point(record.points[0],w),b=geometry_internal::derived_point(record.points[1],w);
        if(!compare(a,b,w))for(std::size_t i=0;i<nodes.size();++i)if(!compare(a,nodes[i].point,w)){first=i;last=i;open_same_point=true;break;}
    }
    require(record.closed?!first:(first&&last),"actual closed flag and open endpoint inventory must agree");
    if(record.closed){first=0;for(std::size_t i=1;i<nodes.size();++i)if(compare(nodes[i].point,nodes[*first].point,w)<0)first=i;}
    else{
        // Preserve the original canonical occurrence order. In particular,
        // equal geometric coordinates still represent two Open occurrences.
        require(record.points.size()==2,"Open support must retain its two actual endpoint occurrences");
        std::array<std::size_t,2> actual{};
        for(unsigned side=0;side<2;++side){
            require(record.points[side].coordinates==*out.coordinates,"endpoint coordinate metadata must agree");
            auto q=geometry_internal::derived_point(record.points[side],w);std::optional<std::size_t> found;
            for(std::size_t i=0;i<nodes.size();++i)if(!compare(q,nodes[i].point,w)){found=i;break;}
            require(found.has_value()&&(*found==*first||*found==*last),"formal endpoint must be a true end of this complete chain");actual[side]=*found;
        }
        require(open_same_point?actual[0]==actual[1]:actual[0]!=actual[1],"geometric end equality must agree with the actual occurrence topology");
        first=actual[0];last=actual[1];
    }
    // Validate the true endpoint inventory; artificial segment seams are not
    // promoted to formal curve ends merely because they are segment limits.
    if(!record.closed){
        bool a=false,b=false;
        for(const auto& p:record.points){require(p.coordinates==*out.coordinates,"point and segment coordinate metadata must agree");auto q=geometry_internal::derived_point(p,w);bool x=!compare(q,nodes[*first].point,w),y=!compare(q,nodes[*last].point,w);a|=x;b|=y;if(!x&&!y)unresolved("open feature contains an endpoint occurrence outside its two chain ends");}
        require(a&&b,"complete polygonal chain must retain both actual endpoint occurrences");
    }
    w.record(w.product(count,12));out.charts.reserve(count);std::vector<bool> used(count,false);
    auto current=*first;std::optional<std::size_t> previous;
    for(std::size_t step=0;step<count;++step){
        std::optional<std::size_t> next;
        for(auto edge:nodes[current].edges)if(!used[edge]){
            if(!next)next=edge;
            else{
                require((record.closed||open_same_point)&&step==0,"only a loop anchor may choose between two unvisited outgoing germs");
                auto target=[&](std::size_t e){return ends[e][0]==current?ends[e][1]:ends[e][0];};
                if(preferred(nodes[current].point,nodes[target(edge)].point,nodes[target(*next)].point,w))next=edge;
            }
        }
        require(next.has_value(),"every original segment must occur in one connected traversal");
        auto index=*next,target=ends[index][0]==current?ends[index][1]:ends[index][0];used[index]=true;
        const auto& segment=record.segments[index];auto a=geometry_internal::derived_point(segment.source,w),b=geometry_internal::derived_point(segment.target,w);
        int axis=0;while(axis<3&&a[axis]==b[axis])++axis;require(axis<3,"nonconstant physical segment axis required");
        CurveViewChartData chart;chart.axis=axis;chart.original=index;chart.endpoints=a[axis]<b[axis]?std::array<std::size_t,2>{0,1}:std::array<std::size_t,2>{1,0};
        chart.rational[0]=w.text(std::min(a[axis],b[axis]));chart.rational[1]=w.text(std::max(a[axis],b[axis]));
        chart.direction=nodes[current].point[axis]<nodes[target].point[axis]?1:-1;
        backing_domains(chart,support,a,b,w);
        out.charts.push_back(std::move(chart));previous=index;current=target;
    }
    (void)previous;
    require(current==(record.closed?*first:*last),"whole traversal must terminate at its actual final occurrence");
    out.topology=record.closed?CurveTopology::Closed:CurveTopology::Open;
    if(!record.closed)out.ends=std::array<CurveViewEndOccurrence,2>{{{0,out.charts.front().direction>0?ChartEnd::Lower:ChartEnd::Upper},{count-1,out.charts.back().direction>0?ChartEnd::Upper:ChartEnd::Lower}}};
    out.capability=CurveViewCapability::Complete;
}
const std::vector<PiecewiseSegment>& segments(const CurveViewData& data){
    if(auto p=std::get_if<PiecewiseFeatureRef>(&*data.backend))return p->record().segments;
    return std::get<AssembledFeatureSupportRef>(*data.backend).record().segments;
}
BoundaryPosition position(const P3& point,Work& w){
    w.record(4);BoundaryPosition out;out.target_reached=true;
    for(unsigned i=0;i<3;++i){out.exact[i]=w.text(point[i]);Rational q;mpq_set(q.get_mp(),point[i].mpq());out.enclosure[i]=outward(q,q);}
    return out;
}
}
void build_segments(CurveViewData& out,const PiecewiseFeatureRef& ref,AnalysisWork& work){build(out,ref,work);}
void build_segments(CurveViewData& out,const AssembledFeatureSupportRef& ref,AnalysisWork& work){build(out,ref,work);}
void segment_query(CurveChartLocation& out,const CurveViewData& data,std::size_t index,const std::string* p,ChartEnd e,const std::string&,AnalysisWork& work){
    Ledger ledger(work);auto& w=ledger.w;const auto& chart=data.charts[index];const auto& original=segments(data)[chart.original];
    auto a=geometry_internal::derived_point(original.source,w),b=geometry_internal::derived_point(original.target,w);
    const auto axis=chart.axis;Q t,value;
    if(p){value=parameter(*p,w);auto lo=w.derived(*chart.rational[0]),hi=w.derived(*chart.rational[1]);w.comparison();
        if(value<lo||value>hi){out.membership=ChartMembership::Outside;return;}
        out.membership=value==lo?ChartMembership::LowerLimit:value==hi?ChartMembership::UpperLimit:ChartMembership::Interior;
        t=w.div(w.add(value,-a[axis]),w.add(b[axis],-a[axis]));
    }else{auto side=e==ChartEnd::Lower?0:1;t=Q(static_cast<int>(chart.endpoints[side]));value=chart.endpoints[side]?b[axis]:a[axis];}
    for(std::size_t i=0;i<chart.backing_domains.size();++i){auto lo=w.derived(chart.backing_domains[i][0]),hi=w.derived(chart.backing_domains[i][1]);w.comparison();if(value>=lo&&value<=hi){out.backing_piece=i;break;}}
    require(out.backing_piece.has_value(),"selected physical point requires actual finite coverage by its returned backing slot");
    P3 point;for(unsigned i=0;i<3;++i)point[i]=w.add(a[i],w.mul(t,w.add(b[i],-a[i])));
    out.position=position(point,w);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
