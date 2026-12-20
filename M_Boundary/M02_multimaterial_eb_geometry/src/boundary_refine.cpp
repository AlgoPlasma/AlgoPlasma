// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_complex_detail.hpp"
#include <algorithm>
#include <numeric>
namespace algoplasma::geometry::implicit::detail {
namespace {
void add_node(ArcClass& arc,std::size_t node) {
    if(std::find(arc.nodes.begin(),arc.nodes.end(),node)==arc.nodes.end()) {
        charge_record();
        arc.nodes.push_back(node);
    }
}
bool belongs(ComplexBuilder& b,const PointClass& point,const ArcClass& arc) {
    if(carrier_key(point.carrier)!=carrier_key(arc.carrier)) return false;
    const auto& parameter=point.coordinates[arc.axis];
    if(b.order(parameter,arc.full_domain[0])<0 || b.order(parameter,arc.full_domain[1])>0) return false;
    if(arc.query.kind==CurveQueryKind::Product)
        return b.order(point.coordinates[arc.query.constant_axis],*arc.query.constant_coordinate)==0;
    // Interior GridFace points have joint original zero-stratum/lift evidence.
    // A strict canonical root graph (or one affine line) has only one zero at
    // this parameter. GridEdge points share the exact physical edge carrier.
    return true;
}
BoundaryPointRef joint_point(const PointClass& p,const BoundaryAtomRef& atom) {
    for(const auto& point:p.origins) if(point.face().id()==atom.face().id()) return point;
    // A new cut was imported from a different actual occurrence. Its joint
    // point and the full-atom support correspondence are retained together.
    return p.origins.front();
}
void collect_micro(ComplexBuilder& b) {
    for(std::size_t index=0;index<b.arcs.size();++index) {
        auto& arc=b.arcs[index];
        b.location.carrier=arc.carrier;
        for(const auto& match:arc.atoms) for(auto node:match.nodes) add_node(arc,node);
        for(std::size_t node=0;node<b.points.size();++node) {
            b.candidate();
            if(belongs(b,b.points[node],arc)) add_node(arc,node);
        }
        std::sort(arc.nodes.begin(),arc.nodes.end(),[&](auto a,auto c) {
            int order=b.order(b.points[a].coordinates[arc.axis],b.points[c].coordinates[arc.axis]);
            if(!order && a!=c) fail("COMPLEX_POINT_CLASS_INVARIANT","equal canonical chart coordinates were not one joint point class","refinement");
            return order<0;
        });
        for(std::size_t i=1;i<arc.nodes.size();++i) {
            auto lower=arc.nodes[i-1],upper=arc.nodes[i];
            MicroSegment segment{index,lower,upper,{},{}};
            const auto& lo=b.points[lower].coordinates[arc.axis];
            const auto& hi=b.points[upper].coordinates[arc.axis];
            for(std::size_t m=0;m<arc.atoms.size();++m) {
                b.candidate();
                const auto& atom=arc.atoms[m];
                if(b.order(atom.domain[0],lo)<=0 && b.order(hi,atom.domain[1])<=0) {
                    charge_record(2);
                    segment.matches.push_back(m);
                    segment.faces.insert(atom.atom.face().id().value);
                }
            }
            if(!segment.matches.empty()) {charge_record();b.micro.push_back(std::move(segment));}
        }
    }
}
void mark_events(ComplexBuilder& b) {
    charge_record(b.points.size());
    std::vector<std::set<std::size_t>> incident(b.points.size());
    for(const auto& segment:b.micro) for(auto node:{segment.lower,segment.upper}) {
        if(!incident[node].count(segment.arc)) {charge_record();incident[node].insert(segment.arc);}
    }
    for(std::size_t node=0;node<b.points.size();++node) {
        if(b.out.input->planned&&incident[node].empty()){
            bool legacy=false;for(const auto& origin:b.points[node].origins){charge_node();legacy|=legacy_point(b,origin.id().value);}
            if(!legacy){b.points[node].mandatory=false;continue;}
        }
        if(incident[node].size()!=1) b.points[node].mandatory=true;
    }
    for(std::size_t a=0;a<b.arcs.size();++a) {
        const MicroSegment* previous=nullptr;
        for(const auto& segment:b.micro) if(segment.arc==a) {
            if(!previous || previous->upper!=segment.lower) b.points[segment.lower].mandatory=true;
            else if(previous->faces!=segment.faces) b.points[segment.lower].mandatory=true;
            if(previous && previous->upper!=segment.lower) b.points[previous->upper].mandatory=true;
            previous=&segment;
        }
        if(previous) b.points[previous->upper].mandatory=true;
    }
}
void publish_vertices(ComplexBuilder& b) {
    std::vector<std::size_t> sorted;
    for(std::size_t i=0;i<b.points.size();++i) if(b.points[i].mandatory) {
        charge_record();sorted.push_back(i);
    }
    std::sort(sorted.begin(),sorted.end(),[&](auto a,auto c){return b.points[a].key<b.points[c].key;});
    for(auto node:sorted) {
        auto& point=b.points[node];
        if(b.out.vertices.size()>=b.request().maximum_vertices)
            fail("COMPLEX_VERTEX_BUDGET","canonical vertex quota exhausted before publication","refinement");
        charge_record(2+point.origins.size());
        for(const auto& proof:point.equalities) charge_equality_copy(proof);
        auto data=std::make_shared<ComplexVertexData>(ComplexVertexData{b.out.input,
            {b.out.vertices.size()},point.key,point.carrier,point.coordinates,point.origins,point.equalities});
        auto ref=ComplexAccess::vertex(std::move(data));
        point.vertex=ref;
        b.out.vertices.push_back(std::move(ref));
    }
}
void publish_curve(ComplexBuilder& b,std::size_t a,std::size_t lower,std::size_t upper) {
    auto& arc=b.arcs[a];
    if(b.out.curves.size()>=b.request().maximum_curves)
        fail("COMPLEX_CURVE_BUDGET","canonical curve quota exhausted before publication","refinement");
    const auto& lo=b.points[lower].coordinates[arc.axis];
    const auto& hi=b.points[upper].coordinates[arc.axis];
    std::vector<CurveBackingPiece> backing;
    for(const auto& match:arc.atoms) {
        if(b.order(match.domain[1],lo)<=0 || b.order(match.domain[0],hi)>=0) continue;
        auto left=b.order(match.domain[0],lo)>0?match.nodes[0]:lower;
        auto right=b.order(match.domain[1],hi)<0?match.nodes[1]:upper;
        int native=*match.atom.parameter_axis();
        auto first=joint_point(b.points[left],match.atom);
        auto second=joint_point(b.points[right],match.atom);
        std::array<BoundaryCoordinate,2> original{
            b.points[match.direction>0?left:right].coordinates[native],
            b.points[match.direction>0?right:left].coordinates[native]};
        if(b.order(original[0],original[1])>=0)
            fail("COMPLEX_NATIVE_DOMAIN","original open restriction must have an ascending positive native image","refinement");
        charge_record();
        if(match.certificate) charge_match_copy(*match.certificate);
        backing.push_back({match.atom,{b.points[left].coordinates[arc.axis],b.points[right].coordinates[arc.axis]},
            original,match.direction,match.certificate,{CurvePointGeometry{first},CurvePointGeometry{second}}});
    }
    if(backing.empty()) fail("COMPLEX_BACKING_INVARIANT","canonical feature has no complete original support","refinement");
    std::sort(backing.begin(),backing.end(),[&](const auto& x,const auto& y) {
        auto kx=atom_origin_key(x.atom),ky=atom_origin_key(y.atom);
        if(kx!=ky) return kx<ky;
        return b.order(x.chart_domain[0],y.chart_domain[0])<0;
    });
    auto key=checked_key({arc.key,b.points[lower].key,b.points[upper].key});
    charge_record(3);
    if(b.charts>=b.request().maximum_charts)
        fail("COMPLEX_CHART_BUDGET","cumulative chart quota exhausted before allocation","refinement");
    charge_record(5);++b.charts; // chart object, reference, domain/end geometry metadata
    auto chart=ComplexAccess::chart(std::make_shared<const ComplexChartData>(ComplexChartData{
        b.out.input,arc.axis,{lo,hi},
        {CurvePointGeometry{b.points[lower].origins.front()},CurvePointGeometry{b.points[upper].origins.front()}},
        1,std::move(backing),arc.query}));
    charge_record(3); // chart vector slot and two formal end occurrences
    auto data=std::make_shared<ComplexCurveData>(ComplexCurveData{b.out.input,{b.out.curves.size()},
        std::move(key),arc.key,arc.carrier,CurveTopology::Open,{std::move(chart)},
        std::array<CurveEndOccurrence,2>{{{*b.points[lower].vertex,0,ChartEnd::Lower},
                                       {*b.points[upper].vertex,0,ChartEnd::Upper}}}});
    auto curve=ComplexAccess::curve(std::move(data));
    b.out.curves.push_back(curve);
    b.published.push_back({a,lower,upper,std::move(curve)});
}
}
void refine_boundaries(ComplexBuilder& b) {
    collect_micro(b);
    mark_events(b);
    publish_vertices(b);
    for(std::size_t a=0;a<b.arcs.size();++a) {
        std::optional<std::size_t> start,previous;
        for(const auto& segment:b.micro) if(segment.arc==a) {
            if(previous && *previous!=segment.lower)
                fail("COMPLEX_ARC_GAP","accepted canonical arc has an uncovered internal parameter gap","refinement");
            if(!start) start=segment.lower;
            previous=segment.upper;
            if(b.points[segment.upper].mandatory) {
                publish_curve(b,a,*start,segment.upper);
                start.reset();previous.reset();
            }
        }
        if(start) fail("COMPLEX_ARC_ENDPOINT","open canonical branch lacks a required terminal event","refinement");
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
