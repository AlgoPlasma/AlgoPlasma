// SPDX-License-Identifier: GPL-3.0-only
#include "material_topology_detail.hpp"
#include <numeric>
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Work;using geometry_internal::P3;
struct Union {
    std::vector<std::size_t> p;
    explicit Union(std::size_t n,Work& w){w.record(n);p.resize(n);std::iota(p.begin(),p.end(),0);}
    std::size_t root(std::size_t a,Work& w){while(p[a]!=a){w.node();a=p[a];}return a;}
    void join(std::size_t a,std::size_t b,Work& w){a=root(a,w);b=root(b,w);if(a!=b)p[std::max(a,b)]=std::min(a,b);}
};
std::string address(const std::optional<ComponentAddress>& a){return a?std::to_string(a->owner_slot)+":"+std::to_string(a->component):"exterior";}
std::string cell_key(const PiecewiseSupportRef& s,std::size_t i,Work& w){
    const auto& c=s.cells().at(i);const auto& ch=s.charts().at(c.face.chart);const auto& f=ch.faces.at(c.face.ordinal);std::vector<std::string> cycles;
    auto add=[&](const std::vector<std::size_t>& src,const char* label){for(auto ci:src){w.node();std::vector<std::string> points;const auto& cy=ch.cycles.at(ci);w.record(cy.halfedges.size());for(auto h:cy.halfedges)points.push_back(geometry_internal::point_key(ch.vertices.at(ch.halfedges.at(h).source).point3,w));
            // A cyclic start is not geometric identity. Preserve directed order,
            // then choose the lexicographically least rotation.
            std::string best;for(std::size_t a=0;a<points.size();++a){w.node();std::string key;for(std::size_t b=0;b<points.size();++b){w.node();const auto& p=points[(a+b)%points.size()];w.record(p.size()+24);key+=std::to_string(p.size())+":"+p;}w.comparison();if(a==0||key<best)best=std::move(key);}w.record();cycles.push_back(checked_key({label,best},4194304));}};
    add(f.outer_cycles,"outer");add(f.inner_cycles,"inner");for(auto v:f.isolated_vertices){w.node();w.record();cycles.push_back(checked_key({"point",geometry_internal::point_key(ch.vertices.at(v).point3,w)},4194304));}
    w.record(cycles.size());std::sort(cycles.begin(),cycles.end(),[&](const auto& a,const auto& b){w.comparison();return a<b;});std::string key;for(const auto& x:cycles){w.record(x.size()+24);key+=std::to_string(x.size())+":"+x;}return key;
}
bool continuation(const SupportEdgeRecord& edge,std::size_t a,std::size_t b,Work& w){for(const auto& p:edge.continuations){w.node();if((p.first_cell==a&&p.second_cell==b)||(p.first_cell==b&&p.second_cell==a))return true;}return false;}
struct OccurrenceIndex {
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> edges,vertices;
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> halfedge_occurrence;
    std::vector<std::vector<std::size_t>> cell_edges,cell_points;
    std::vector<std::vector<std::size_t>> edge_occurrences;
    std::vector<std::optional<std::size_t>> cell_bindings;
    std::map<std::pair<std::size_t,std::vector<std::size_t>>,std::size_t> junction_points;
};
bool junction_for_binding(MaterialGraphBuilder& b,const OccurrenceIndex& index,
    const std::vector<std::size_t>& incident_cells,const std::vector<ComponentAddress>& closure,std::size_t seed){
    auto& w=b.w();const auto binding=index.cell_bindings.at(seed);
    support_internal::require(binding.has_value(),"TOPOLOGY_JUNCTION_OWNER","physical cell must retain its actual binding");const auto& selected=b.bindings.at(*binding);
    for(const auto& component:closure){w.node();bool in_pair=false;for(const auto& side:selected.sides){w.comparison();in_pair|=side&&support_internal::same_component(component,*side);}if(!in_pair)return true;}
    // Exterior/other surface sectors also block cancellation. In particular,
    // material names or a globally connected B volume do not identify its
    // local sector on both banks of a slit.
    for(auto ci:incident_cells){w.node();auto other=index.cell_bindings.at(ci);if(other){w.comparison();if(b.bindings.at(*other).compatibility!=selected.compatibility)return true;}}
    return false;
}
OccurrenceIndex import_occurrences(MaterialGraphBuilder& b){
    auto& c=*b.geometry;const auto& s=c.support;auto& w=b.w();OccurrenceIndex out;
    w.record(s.cells().size()*3+s.edges().size());out.cell_edges.resize(s.cells().size());out.cell_points.resize(s.cells().size());out.cell_bindings.resize(s.cells().size());out.edge_occurrences.resize(s.edges().size());
    for(std::size_t i=0;i<s.edges().size();++i)for(auto a:s.edges()[i].chart_halfedges){w.node();const auto& ch=s.charts().at(a.chart);w.record(2);out.edges.emplace(std::make_pair(a.chart,a.ordinal),i);out.edges.emplace(std::make_pair(a.chart,ch.halfedges.at(a.ordinal).twin),i);}
    for(std::size_t i=0;i<s.vertices().size();++i)for(auto a:s.vertices()[i].chart_vertices){w.node();w.record();out.vertices.emplace(std::make_pair(a.chart,a.ordinal),i);}
    for(std::size_t bi=0;bi<b.bindings.size();++bi){const auto& binding=b.bindings[bi];auto ci=binding.cell;out.cell_bindings[ci]=bi;const auto& cell=s.cells()[ci];auto chart=cell.face.chart;const auto& ch=s.charts()[chart];const auto& f=ch.faces[cell.face.ordinal];
        auto vertex_feature=[&](std::size_t vi){w.comparison();auto a=out.vertices.find({chart,vi});support_internal::require(a!=out.vertices.end(),"TOPOLOGY_VERTEX_OWNER","finite chart vertex must have actual global C4 owner");return *c.vertex_features.at(a->second);};
        auto point_use=[&](std::size_t vi,std::size_t cycle,std::size_t occurrence,bool isolated){PiecewiseBoundaryOccurrence p;p.surface_cell=ci;p.chart=chart;p.cycle=cycle;p.cycle_occurrence=occurrence;p.sector=vi;p.feature=vertex_feature(vi);p.isolated=isolated;p.source=p.target=geometry_internal::point(ch.vertices.at(vi).point3,w);w.record();auto id=c.occurrences.size();c.occurrences.push_back(std::move(p));return id;};
        auto cycles=[&](const std::vector<std::size_t>& list){for(auto cy:list){const auto& cycle=ch.cycles.at(cy);for(std::size_t oi=0;oi<cycle.halfedges.size();++oi){w.node();auto hi=cycle.halfedges[oi];const auto& h=ch.halfedges.at(hi);w.comparison();auto e=out.edges.find({chart,hi});support_internal::require(e!=out.edges.end(),"TOPOLOGY_EDGE_OWNER","finite chart halfedge must have actual global C4 owner");const auto& edge=s.edges().at(e->second);
                    PiecewiseBoundaryOccurrence p;p.surface_cell=ci;p.chart=chart;p.cycle=cy;p.cycle_occurrence=oi;p.halfedge=hi;p.reversed_in_chart=binding.reverse_walk;p.sector=h.source;p.feature=*c.edge_features[e->second];p.source=geometry_internal::point(ch.vertices[h.source].point3,w);p.target=geometry_internal::point(ch.vertices[h.target].point3,w);
                    w.comparison();p.direction=ch.vertices[h.source].point3==edge.source?1:-1;
                    support_internal::require((p.direction==1&&ch.vertices[h.target].point3==edge.target)||(p.direction==-1&&ch.vertices[h.source].point3==edge.target&&ch.vertices[h.target].point3==edge.source),"TOPOLOGY_EDGE_DIRECTION","actual chart occurrence and C4 edge endpoints disagree");
                    p.endpoint_occurrences={point_use(h.source,cy,oi,false),point_use(h.target,cy,oi,false)};if(p.reversed_in_chart){std::swap(p.source,p.target);std::swap(p.endpoint_occurrences[0],p.endpoint_occurrences[1]);p.direction=-p.direction;}w.record(4);auto id=c.occurrences.size();c.occurrences.push_back(std::move(p));out.cell_edges[ci].push_back(id);out.edge_occurrences[e->second].push_back(id);out.halfedge_occurrence.emplace(std::make_pair(chart,hi),id);
                }}};
        cycles(f.outer_cycles);cycles(f.inner_cycles);for(auto vi:f.isolated_vertices){w.node();w.record();out.cell_points[ci].push_back(point_use(vi,std::numeric_limits<std::size_t>::max(),0,true));}
    }
    return out;
}
struct BoundaryResult {std::vector<GeometryRawCycle> cycles;std::vector<std::size_t> isolated,internal;};
BoundaryResult boundary(MaterialGraphBuilder& b,OccurrenceIndex& index,const std::vector<std::size_t>& cells){
    auto& c=*b.geometry;const auto& s=c.support;auto& w=b.w();std::set<std::size_t> selected,uses,visited;std::map<std::size_t,std::size_t> canceled;
    for(auto ci:cells){w.node();w.record();selected.insert(ci);for(auto o:index.cell_edges.at(ci)){w.record();uses.insert(o);}}
    BoundaryResult out;
    for(std::size_t ei=0;ei<index.edge_occurrences.size();++ei){w.node();std::vector<std::size_t> here;for(auto oi:index.edge_occurrences[ei]){w.node();w.comparison();if(selected.count(c.occurrences[oi].surface_cell)){w.record();here.push_back(oi);}}
        if(here.size()<2)continue;
        const auto& actual=s.edges()[ei];
        if(junction_for_binding(b,index,actual.incident_surface_cells,actual.actual_closure_components,c.occurrences[here[0]].surface_cell))continue;
        // A continuation is only a candidate. Exactly two actual occurrences,
        // distinct 2D cells, and the actual C4 relation establish this pairing.
        support_internal::require(here.size()==2,"TOPOLOGY_SECTOR_UNSUPPORTED","more than two same-group occurrences require an explicit local fan pairing");auto a=here[0],d=here[1];const auto& x=c.occurrences[a];const auto& y=c.occurrences[d];
        if(x.surface_cell==y.surface_cell)continue; // Both banks of a slit remain.
        const auto& ca=s.cells()[x.surface_cell];const auto& cb=s.cells()[y.surface_cell];
        bool box=ca.kind==SurfaceCellKind::BoxBoundary&&cb.kind==SurfaceCellKind::BoxBoundary&&x.chart==y.chart;
        if(!box&&!continuation(s.edges()[ei],x.surface_cell,y.surface_cell,w))continue;
        support_internal::require(c.occurrences[x.endpoint_occurrences[0]].feature==c.occurrences[y.endpoint_occurrences[1]].feature&&c.occurrences[x.endpoint_occurrences[1]].feature==c.occurrences[y.endpoint_occurrences[0]].feature,"TOPOLOGY_SECTOR_ORIENTATION","paired actual boundary occurrences must have opposite endpoint sectors");
        w.record(3);canceled.emplace(a,d);canceled.emplace(d,a);out.internal.push_back(*c.edge_features[ei]);
    }
    for(auto start:uses){w.node();if(canceled.count(start)||visited.count(start))continue;GeometryRawCycle cycle;auto current=start;
        for(std::size_t step=0;;++step){w.node();support_internal::require(step<=uses.size(),"TOPOLOGY_BOUNDARY_CYCLE","finite boundary walk did not close within actual occurrence inventory");if(current==start&&step)break;
            support_internal::require(!visited.count(current)&&!canceled.count(current),"TOPOLOGY_BOUNDARY_SECTOR","boundary occurrence was reused across sectors");w.record();visited.insert(current);w.record();cycle.uses.push_back(current);
            const auto& p=c.occurrences[current];const auto& ch=s.charts()[p.chart];auto next=p.reversed_in_chart?ch.halfedges[p.halfedge].prev:ch.halfedges[p.halfedge].next;w.comparison();auto q=index.halfedge_occurrence.find({p.chart,next});support_internal::require(q!=index.halfedge_occurrence.end(),"TOPOLOGY_BOUNDARY_OWNER","next occurrence outside selected original face");current=q->second;
            for(std::size_t crossed=0;canceled.count(current);++crossed){w.node();support_internal::require(crossed<=canceled.size(),"TOPOLOGY_SEAM_CYCLE","continuation walk exceeded actual paired occurrences");const auto& mate=c.occurrences[canceled.at(current)];const auto& other=s.charts()[mate.chart];auto n=mate.reversed_in_chart?other.halfedges[mate.halfedge].prev:other.halfedges[mate.halfedge].next;auto at=index.halfedge_occurrence.find({mate.chart,n});support_internal::require(at!=index.halfedge_occurrence.end(),"TOPOLOGY_SEAM_OWNER","paired continuation has no actual next occurrence");current=at->second;}
        }
        // Retain actual original inner/outer provenance on an unsplit CCB. For
        // a joined nonplanar boundary the directed occurrence walk is primary.
        const auto& p=c.occurrences[start];const auto& face=s.charts()[p.chart].faces[s.cells()[p.surface_cell].face.ordinal];cycle.inner=std::find(face.inner_cycles.begin(),face.inner_cycles.end(),p.cycle)!=face.inner_cycles.end();
        bool planar=true;for(auto oi:cycle.uses){w.node();planar&=c.occurrences[oi].chart==p.chart;}
        if(planar){
            // Union can CREATE a hole from small faces having only outer CCBs.
            // Classify the COMPLETE directed polygon, never its first raw CCB.
            const auto& ch=s.charts()[p.chart];SupportQ twice_area=0;
            for(auto oi:cycle.uses){w.node();const auto& o=c.occurrences[oi];const auto& h=ch.halfedges[o.halfedge];const auto& a=ch.vertices[o.reversed_in_chart?h.target:h.source].point2;const auto& d=ch.vertices[o.reversed_in_chart?h.source:h.target].point2;twice_area=w.add(twice_area,w.add(w.mul(a[0],d[1]),-w.mul(d[0],a[1])));}
            if(twice_area!=0)cycle.inner=(twice_area<0)!=p.reversed_in_chart;
        }
        w.record();out.cycles.push_back(std::move(cycle));
    }
    for(auto ci:cells)for(auto p:index.cell_points.at(ci)){w.node();w.record();out.isolated.push_back(p);}
    // A real puncture may lie on several auxiliary DCEL edges and consequently
    // is not an original isolated vertex of any raw face. Recover its complete
    // finite incidence from the actual C4 vertex, after edge cancellation.
    std::set<std::size_t> represented;
    auto mark=[&](std::size_t point_occurrence){const auto& point=c.occurrences.at(point_occurrence);w.record();represented.insert(point.feature);};
    for(const auto& cycle:out.cycles)for(auto oi:cycle.uses){w.node();for(auto pi:c.occurrences[oi].endpoint_occurrences)mark(pi);}
    for(auto oi:out.isolated)mark(oi);
    for(std::size_t vi=0;vi<s.vertices().size();++vi){w.node();const auto& vertex=s.vertices()[vi];const auto feature=*c.vertex_features.at(vi);if(represented.count(feature))continue;
        std::vector<std::size_t> incident;for(auto ci:vertex.incident_surface_cells){w.node();if(selected.count(ci)){w.record();incident.push_back(ci);}}
        if(incident.empty())continue;
        std::vector<std::size_t> sectors;std::map<std::size_t,std::size_t> sector_index;
        for(auto oi:uses){w.node();if(c.occurrences[c.occurrences[oi].endpoint_occurrences[0]].feature==feature){w.record(2);sector_index.emplace(oi,sectors.size());sectors.push_back(oi);}}
        bool disconnected=false;
        if(!sectors.empty()){
            Union star(sectors.size(),w);
            for(std::size_t i=0;i<sectors.size();++i){w.node();auto paired=canceled.find(sectors[i]);if(paired==canceled.end())continue;const auto& mate=c.occurrences[paired->second];const auto& chart=s.charts()[mate.chart];const auto& h=chart.halfedges[mate.halfedge];auto next=index.halfedge_occurrence.find({mate.chart,mate.reversed_in_chart?h.prev:h.next});support_internal::require(next!=index.halfedge_occurrence.end(),"TOPOLOGY_JUNCTION_SECTOR","actual paired sector has no original successor");auto target=sector_index.find(next->second);support_internal::require(target!=sector_index.end(),"TOPOLOGY_JUNCTION_SECTOR","actual endpoint sector lies outside the selected vertex star");star.join(i,target->second,w);}
            std::set<std::size_t> components;for(std::size_t i=0;i<sectors.size();++i){w.record();components.insert(star.root(i,w));}disconnected=components.size()>1;
        }
        if(!disconnected&&!junction_for_binding(b,index,vertex.incident_surface_cells,vertex.actual_closure_components,incident[0]))continue;
        std::sort(incident.begin(),incident.end(),[&](auto a,auto d){w.comparison();return a<d;});w.record(incident.size()+1);auto key=std::make_pair(vi,incident);auto known=index.junction_points.find(key);
        if(known!=index.junction_points.end()){w.record();out.isolated.push_back(known->second);continue;}
        std::optional<std::pair<std::size_t,ChartAddress>> witness;
        for(auto ci:incident){const auto& face=s.cells()[ci].face;for(auto address:vertex.chart_vertices){w.node();if(address.chart!=face.chart)continue;const auto& chart=s.charts()[address.chart];const auto& raw=chart.faces[face.ordinal];bool admitted=std::find(raw.isolated_vertices.begin(),raw.isolated_vertices.end(),address.ordinal)!=raw.isolated_vertices.end();
                for(const auto* cycle_list:{&raw.outer_cycles,&raw.inner_cycles})for(auto cycle:*cycle_list)for(auto hi:chart.cycles[cycle].halfedges){w.node();const auto& h=chart.halfedges[hi];admitted|=h.source==address.ordinal||h.target==address.ordinal;}
                if(admitted){witness={{ci,address}};break;}}if(witness)break;}
        support_internal::require(witness.has_value(),"TOPOLOGY_JUNCTION_VERTEX","junction point must bind an actual incident chart vertex and finite cell");
        PiecewiseBoundaryOccurrence point;point.surface_cell=witness->first;point.chart=witness->second.chart;point.sector=witness->second.ordinal;point.cycle=std::numeric_limits<std::size_t>::max();point.feature=feature;point.isolated=true;point.junction_vertex=vi;w.record(incident.size());point.incident_surface_cells=incident;point.incident_occurrences=std::move(sectors);point.source=point.target=geometry_internal::point(vertex.point,w);w.record(3);auto ordinal=c.occurrences.size();c.occurrences.push_back(std::move(point));index.junction_points.emplace(std::move(key),ordinal);out.isolated.push_back(ordinal);
    }
    return out;
}
// Coalesce only geometrically straight segmentation with identical complete
// incidence. Original chart occurrences remain immutable constituents, so slit
// banks, local sectors and source proof domains cannot disappear in this step.
void coalesce_features(MaterialGraphBuilder& b){
    auto& c=*b.geometry;const auto& s=c.support;auto& w=b.w();const auto n=s.edges().size();
    w.record(n*3+s.vertices().size()*2);std::vector<std::vector<std::string>> labels(n);std::vector<bool> visible(n,false),point_event(s.vertices().size(),false);
    std::map<std::size_t,std::size_t> feature_edge;
    for(std::size_t ei=0;ei<n;++ei){w.record();feature_edge.emplace(*c.edge_features[ei],ei);}
    auto edge_label=[&](std::size_t fi,const std::string& label){auto it=feature_edge.find(fi);support_internal::require(it!=feature_edge.end(),"TOPOLOGY_FEATURE_OWNER","edge role must resolve to its actual C4 edge");w.record();labels[it->second].push_back(label);visible[it->second]=true;};
    auto cycles=[&](const auto& list,const std::string& label){for(const auto& cy:list)for(auto oi:cy.uses){w.node();edge_label(c.occurrences[oi].feature,label);}};
    auto points=[&](const auto& list){for(auto oi:list){w.node();auto fi=c.occurrences[oi].feature;for(auto vi:c.features[fi].backing_vertices){w.node();point_event.at(vi)=true;}}};
    for(std::size_t i=0;i<c.faces.size();++i){w.node();cycles(c.faces[i].cycles,"face-boundary:"+std::to_string(i));points(c.faces[i].isolated);for(auto fi:c.faces[i].internal_features)edge_label(fi,"face-internal:"+std::to_string(i));}
    for(std::size_t i=0;i<c.pieces.size();++i){w.node();cycles(c.pieces[i].cycles,"piece-boundary:"+std::to_string(i));points(c.pieces[i].isolated);}
    std::vector<std::string> signatures;w.record(n);signatures.resize(n);
    for(std::size_t ei=0;ei<n;++ei){w.node();const auto& edge=s.edges()[ei];if(!edge.independent_contact_pairs.empty())visible[ei]=true;auto& a=labels[ei];
        std::sort(a.begin(),a.end(),[&](const auto& x,const auto& y){w.comparison();return x<y;});a.erase(std::unique(a.begin(),a.end()),a.end());std::string sig;auto add=[&](const std::string& x){w.record(x.size()+24);sig+=std::to_string(x.size())+":"+x;};for(const auto& x:a)add(x);for(auto x:edge.actual_closure_components)add(std::to_string(x.owner_slot)+":"+std::to_string(x.component));for(auto pair:edge.independent_contact_pairs)add(std::to_string(pair.first.owner_slot)+":"+std::to_string(pair.first.component)+"/"+std::to_string(pair.second.owner_slot)+":"+std::to_string(pair.second.component));signatures[ei]=std::move(sig);
    }
    Union chains(n,w);std::vector<std::array<std::optional<std::size_t>,2>> ends;w.record(n*2);ends.resize(n);
    for(std::size_t vi=0;vi<s.vertices().size();++vi){w.node();const auto& vertex=s.vertices()[vi];std::vector<std::size_t> incident;
        for(auto ei:vertex.incident_edges){w.node();if(!visible[ei])continue;const auto& e=s.edges()[ei];if(vertex.point==e.source)ends[ei][0]=vi;if(vertex.point==e.target)ends[ei][1]=vi;w.record();incident.push_back(ei);}
        std::sort(incident.begin(),incident.end());incident.erase(std::unique(incident.begin(),incident.end()),incident.end());
        if(incident.size()!=2||point_event[vi]||!vertex.independent_contact_pairs.empty())continue;
        auto a=incident[0],d=incident[1];
        w.comparison();
        if(signatures[a]!=signatures[d])continue;
        const auto& first=s.edges()[a];const auto& second=s.edges()[d];auto av=first.source==vertex.point?first.target:first.source;auto dv=second.source==vertex.point?second.target:second.source;
        auto u=support_internal::subtract3(av,vertex.point,w),v=support_internal::subtract3(dv,vertex.point,w);bool collinear=true;
        for(unsigned x=0;x<3;++x){auto y=(x+1)%3,z=(x+2)%3;w.comparison();collinear&=w.mul(u[y],v[z])==w.mul(u[z],v[y]);}SupportQ dot=0;for(unsigned x=0;x<3;++x)dot=w.add(dot,w.mul(u[x],v[x]));
        if(!collinear||dot>=0)continue;
        chains.join(a,d,w);
        c.suppressed_vertices[vi]=true;
    }
    std::map<std::size_t,std::vector<std::size_t>> grouped;for(std::size_t ei=0;ei<n;++ei)if(visible[ei]){w.record();grouped[chains.root(ei,w)].push_back(ei);}
    std::map<std::size_t,std::size_t> replacements;
    for(auto& row:grouped){w.node();auto& edges=row.second;if(edges.size()==1)continue;std::map<std::size_t,std::vector<std::size_t>> star;
        for(auto ei:edges){support_internal::require(ends[ei][0]&&ends[ei][1],"TOPOLOGY_FEATURE_ENDPOINT","coalesced edge must retain both actual C4 endpoint vertices");for(auto vi:ends[ei]){w.record();star[*vi].push_back(ei);}}
        std::vector<std::size_t> boundary;for(const auto& at:star){w.node();if(at.second.size()==1){w.record();boundary.push_back(at.first);}else support_internal::require(at.second.size()==2,"TOPOLOGY_FEATURE_BRANCH","straight coalescence cannot swallow an actual branch");}
        support_internal::require(boundary.size()==2,"TOPOLOGY_FEATURE_CLOSED","straight finite chain must have two genuine ends");auto start=boundary[0],finish=boundary[1];if(geometry_internal::point_key(s.vertices()[finish].point,w)<geometry_internal::point_key(s.vertices()[start].point,w))std::swap(start,finish);
        const auto& original=c.features[*c.edge_features[edges[0]]];w.record(original.key.size()+original.segments.size()+original.points.size()+original.backing_vertices.size()+original.closure_components.size()+original.independent_contact_pairs.size()+2+edges.size());for(const auto& segment:original.segments){w.record(segment.backing_edges.size());for(const auto& text:segment.source.values)w.record(text.size());for(const auto& text:segment.target.values)w.record(text.size());}for(const auto& point:original.points)for(const auto& text:point.values)w.record(text.size());PiecewiseFeatureRecord merged=original;merged.segments.clear();merged.points={geometry_internal::point(s.vertices()[start].point,w),geometry_internal::point(s.vertices()[finish].point,w)};merged.backing_vertices={start,finish};PiecewiseSegment segment;segment.source=merged.points[0];segment.target=merged.points[1];
        std::set<std::size_t> visited;auto current=start;for(std::size_t step=0;current!=finish;++step){w.node();support_internal::require(step<edges.size(),"TOPOLOGY_FEATURE_CHAIN","actual edge chain did not terminate within inventory");std::optional<std::size_t> next;for(auto ei:star.at(current)){w.node();if(!visited.count(ei)){support_internal::require(!next,"TOPOLOGY_FEATURE_BRANCH","multiple actual successors in straight chain");next=ei;}}support_internal::require(next.has_value(),"TOPOLOGY_FEATURE_CHAIN","actual chain has no successor");w.record(2);visited.insert(*next);segment.backing_edges.push_back(*next);current=*ends[*next][0]==current?*ends[*next][1]:*ends[*next][0];}
        support_internal::require(visited.size()==edges.size(),"TOPOLOGY_FEATURE_CHAIN","coalescence omitted an actual edge");merged.key=checked_key({"edge",geometry_internal::edge_key(s.vertices()[start].point,s.vertices()[finish].point,w)},4194304);w.record(2);merged.segments.push_back(std::move(segment));auto feature=c.features.size();c.features.push_back(std::move(merged));for(auto ei:edges){w.record();replacements.emplace(*c.edge_features[ei],feature);c.edge_features[ei]=feature;}
    }
    if(replacements.empty())return;
    const auto original_count=c.occurrences.size();for(std::size_t oi=0;oi<original_count;++oi){w.node();auto& o=c.occurrences[oi];auto it=replacements.find(o.feature);if(it==replacements.end())continue;o.feature=it->second;const auto& segment=c.features[o.feature].segments[0];auto a=geometry_internal::derived_point(segment.source,w),d=geometry_internal::derived_point(segment.target,w);auto x=geometry_internal::derived_point(o.source,w),y=geometry_internal::derived_point(o.target,w);for(unsigned axis=0;axis<3;++axis)if(a[axis]!=d[axis]){o.direction=w.mul(w.add(y[axis],-x[axis]),w.add(d[axis],-a[axis]))>0?1:-1;break;}}
    std::map<std::vector<std::size_t>,std::size_t> composites;
    auto compress=[&](std::vector<GeometryRawCycle>& list){for(auto& cy:list){w.node();auto& uses=cy.uses;if(uses.size()<2)continue;std::size_t start=0;for(std::size_t i=0;i<uses.size();++i){const auto& a=c.occurrences[uses[i]];const auto& d=c.occurrences[uses[(i+uses.size()-1)%uses.size()]];w.comparison();if(a.feature!=d.feature||a.direction!=d.direction){start=i;break;}}
            std::vector<std::size_t> output;for(std::size_t used=0;used<uses.size();){w.node();std::vector<std::size_t> run;auto first=uses[(start+used)%uses.size()];auto feature=c.occurrences[first].feature;auto direction=c.occurrences[first].direction;
                do{w.record();run.push_back(uses[(start+used)%uses.size()]);++used;}while(used<uses.size()&&c.occurrences[uses[(start+used)%uses.size()]].feature==feature&&c.occurrences[uses[(start+used)%uses.size()]].direction==direction);
                auto id=first;if(run.size()>1){auto known=composites.find(run);if(known!=composites.end())id=known->second;else{w.record(run.size()+2);for(const auto& text:c.occurrences[first].source.values)w.record(text.size());for(const auto& text:c.occurrences[first].target.values)w.record(text.size());auto record=c.occurrences[first];const auto& last=c.occurrences[run.back()];record.target=last.target;record.endpoint_occurrences[1]=last.endpoint_occurrences[1];w.record(run.size()+2);record.backing_occurrences=run;id=c.occurrences.size();c.occurrences.push_back(std::move(record));composites.emplace(std::move(run),id);}}w.record();output.push_back(id);
            }uses=std::move(output);
        }};
    for(auto& face:c.faces){compress(face.cycles);for(auto& fi:face.internal_features){auto it=replacements.find(fi);if(it!=replacements.end())fi=it->second;}std::sort(face.internal_features.begin(),face.internal_features.end());face.internal_features.erase(std::unique(face.internal_features.begin(),face.internal_features.end()),face.internal_features.end());}
    for(auto& piece:c.pieces)compress(piece.cycles);
}
}
void material_groups(MaterialGraphBuilder& b){
    // C4 has finished its own finite proof under its local limits. This
    // ledger now publishes G.T entities, keys and incidence records, as in
    // MulticellBuilder. Charge the shared analysis ledger for every copy.
    b.ledger.limits.proof_records=b.work.budget.maximum_records;
    auto& w=b.w();auto& context=*b.geometry;const auto& s=context.support;const auto& request=b.request;
    for(std::size_t ci=0;ci<s.cells().size();++ci){w.node();const auto& cell=s.cells()[ci];if(!support_internal::physical(cell))continue;
        support_internal::require(cell.two_sided.has_value(),"TOPOLOGY_SIDE_CERTIFICATE","physical finite cell has no complete two-sided certificate");
        if(cell.kind==SurfaceCellKind::InternalInterface)support_internal::require(cell.readiness==InterfaceReadiness::ReadyForLaterBinding,"TOPOLOGY_SOURCE_UNREADY","internal interface lacks complete effective original direction");
        MaterialCellBinding a;a.cell=ci;
        for(unsigned side=0;side<2;++side)a.sides[side]=cell.two_sided->sides[side].component;
        auto left=address(a.sides[0]),right=address(a.sides[1]);if(right<left)std::swap(left,right);
        const auto& chart=s.charts()[cell.face.chart];const auto& plane=s.planes()[chart.plane];
        a.reverse_walk=(plane.drop_axis%2==1);
        if(cell.kind==SurfaceCellKind::InternalInterface && address(a.sides[0])!=left)a.reverse_walk=!a.reverse_walk;
        if(cell.kind==SurfaceCellKind::BoxBoundary){
            std::optional<std::pair<unsigned,unsigned>> box;
            for(unsigned axis=0;axis<3;++axis){w.node();if(plane.canonical[axis]==0)continue;bool only=true;for(unsigned other=0;other<3;++other)if(other!=axis&&plane.canonical[other]!=0)only=false;if(!only)continue;
                auto fixed=w.div(-plane.canonical[3],plane.canonical[axis]);auto low=w.derived(b.grid.exact_edges[axis][0]),high=w.derived(b.grid.exact_edges[axis][1]);if(fixed==low)box={{axis,0}};else if(fixed==high)box={{axis,1}};
            }
            support_internal::require(box.has_value(),"TOPOLOGY_BOX_PLANE","box boundary must match a real Cartesian box plane");GridFaceKey key;key.grid=b.cell.grid;key.version=b.cell.version;key.layer=b.cell.layer;key.axis=static_cast<int>(box->first);key.fixed_index=b.cell.index[box->first]+box->second;std::size_t j=0;for(unsigned x=0;x<3;++x)if(x!=box->first)key.tangent_index[j++]=b.cell.index[x];a.grid_face=key;
        }
        std::vector<std::string> effective;
        for(auto ei:cell.source_evidence){w.node();const auto& e=s.source_evidence().at(ei);if(!e.effective)continue;support_internal::require(e.original_sides.has_value(),"TOPOLOGY_SOURCE_SIDE","effective source requires actual negative/positive map");
            const auto& source=s.sources().at(e.c1_source_index);auto side=[&](LocalChartSide x){const auto& v=cell.two_sided->sides[static_cast<unsigned>(x)];SurfaceSideEvidence r;if(v.component){r.kind=SurfaceSideKind::KnownMaterial;r.material=s.component_owners().at(v.component->owner_slot).material_owner().material(s.component_owners().at(v.component->owner_slot).material_index()).id();}else r.kind=SurfaceSideKind::Exterior;return r;};
            auto tags=surfaces_with_work(b.definition,source.source,side(e.original_sides->negative),side(e.original_sides->positive),b.work);if(!tags||!tags.value->complete)fail("TOPOLOGY_SURFACE_INCOMPLETE","original surface declaration selection incomplete","material grouping");for(const auto& t:tags.value->tags){w.record();a.tags.push_back(t);}
            std::string k=source.source.value+":"+address(a.sides[static_cast<unsigned>(e.original_sides->negative)]);for(const auto& ray:e.positive_ray_keys){for(const auto& q:ray){w.record();k+=":"+w.text(q);}}w.record();effective.push_back(std::move(k));
        }
        std::sort(a.tags.begin(),a.tags.end(),[&](const auto& x,const auto& y){w.comparison();return x.value<y.value;});a.tags.erase(std::unique(a.tags.begin(),a.tags.end()),a.tags.end());
        std::string tags;for(const auto& t:a.tags){w.record(t.value.size()+24);tags+=std::to_string(t.value.size())+":"+t.value;}
        a.compatibility=checked_key({a.grid_face?"box":"interface",left,right,tags,a.grid_face?face_address(*a.grid_face):""},4194304);
        std::sort(effective.begin(),effective.end(),[&](const auto& x,const auto& y){w.comparison();return x<y;});std::string rays;for(const auto& x:effective){w.record(x.size()+24);rays+=std::to_string(x.size())+":"+x;}
        a.piece_compatibility=checked_key({a.compatibility,std::to_string(chart.plane),rays},4194304);a.key=cell_key(s,ci,w);w.record();b.bindings.push_back(std::move(a));
    }
    auto index=import_occurrences(b);Union face_union(s.cells().size(),w),piece_union(s.cells().size(),w);std::map<std::size_t,std::size_t> binding;
    for(std::size_t i=0;i<b.bindings.size();++i){w.record();binding.emplace(b.bindings[i].cell,i);}
    for(const auto& edge:s.edges()){w.node();std::map<std::string,std::vector<std::size_t>> by_compat;
        for(auto ci:edge.incident_surface_cells){w.node();auto i=binding.find(ci);if(i==binding.end())continue;w.record();by_compat[b.bindings[i->second].compatibility].push_back(ci);}
        for(auto& row:by_compat){w.node();auto& cells=row.second;std::sort(cells.begin(),cells.end());cells.erase(std::unique(cells.begin(),cells.end()),cells.end());if(cells.size()<2)continue;
            if(junction_for_binding(b,index,edge.incident_surface_cells,edge.actual_closure_components,cells[0]))continue;
            support_internal::require(cells.size()==2,"TOPOLOGY_SECTOR_UNSUPPORTED","same-pair multi-sector edge requires unique occurrence pairing");auto a=cells[0],d=cells[1];const auto& x=b.bindings[binding.at(a)];const auto& y=b.bindings[binding.at(d)];bool box=x.grid_face&&y.grid_face&&*x.grid_face==*y.grid_face;
            if(!box&&!continuation(edge,a,d,w))continue;
            face_union.join(a,d,w);
            if(x.piece_compatibility==y.piece_compatibility)piece_union.join(a,d,w);
        }
    }
    std::map<std::size_t,std::vector<std::size_t>> groups;
    for(const auto& a:b.bindings){w.record();groups[face_union.root(a.cell,w)].push_back(a.cell);}
    for(auto& group:groups){w.node();b.limit(b.groups.size(),request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");MaterialFaceGroup g;g.cells=group.second;const auto& seed=b.bindings[binding.at(g.cells[0])];g.sides=seed.sides;g.tags=seed.tags;g.grid_face=seed.grid_face;g.role=g.grid_face?FaceRole::PhysicalExterior:FaceRole::MaterialInterface;
        std::sort(g.cells.begin(),g.cells.end(),[&](auto x,auto y){w.comparison();return b.bindings[binding.at(x)].key<b.bindings[binding.at(y)].key;});
        GeometryFaceRecord fr;fr.cells=g.cells;std::string key=seed.compatibility;for(auto ci:g.cells){const auto& t=b.bindings[binding.at(ci)].key;w.record(t.size()+24);key+=std::to_string(t.size())+":"+t;}fr.key=checked_key({"finite-face",key},request.limits.maximum_identity_characters);
        auto boundaries=boundary(b,index,g.cells);fr.cycles=std::move(boundaries.cycles);fr.isolated=std::move(boundaries.isolated);
        std::map<std::size_t,std::vector<std::size_t>> pieces;for(auto ci:g.cells){w.record();pieces[piece_union.root(ci,w)].push_back(ci);}
        std::set<std::size_t> piece_internal;
        for(auto& p:pieces){b.limit(context.pieces.size(),request.limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET");if(b.reserve_piece)b.reserve_piece();GeometryPieceRecord r;r.cells=std::move(p.second);std::sort(r.cells.begin(),r.cells.end(),[&](auto x,auto y){w.comparison();return b.bindings[binding.at(x)].key<b.bindings[binding.at(y)].key;});auto boundary_piece=boundary(b,index,r.cells);r.cycles=std::move(boundary_piece.cycles);r.isolated=std::move(boundary_piece.isolated);for(auto fi:boundary_piece.internal){w.record();piece_internal.insert(fi);}
            const auto& pl=s.planes()[s.charts()[s.cells()[r.cells[0]].face.chart].plane];PiecewisePlanarView view;for(unsigned a=0;a<4;++a)view.canonical_plane[a]=w.text(pl.canonical[a]);view.drop_axis=pl.drop_axis;view.kept_axes=pl.kept_axes;r.plane=std::move(view);
            std::string piece_key;for(auto ci:r.cells){w.node();w.record();r.domains.push_back(geometry_internal::proof_domain(s,ci,w));for(auto ei:s.cells()[ci].source_evidence){w.record();r.facts.push_back(ei);}const auto& t=b.bindings[binding.at(ci)].key;w.record(t.size()+24);piece_key+=std::to_string(t.size())+":"+t;}
            r.key=checked_key({"smooth-piece",piece_key},request.limits.maximum_identity_characters);w.record(2);fr.pieces.push_back(context.pieces.size());context.pieces.push_back(std::move(r));
        }
        for(auto fi:boundaries.internal){w.node();if(!piece_internal.count(fi)){w.record();fr.internal_features.push_back(fi);}}
        w.record(2);g.geometry_face=context.faces.size();context.faces.push_back(std::move(fr));b.groups.push_back(std::move(g));
    }
    for(auto& g:b.groups)if(!g.grid_face){
        std::optional<std::tuple<std::size_t,std::string,std::size_t>> anchor;
        for(auto ci:g.cells)for(auto ei:s.cells()[ci].source_evidence){w.node();const auto& e=s.source_evidence()[ei];if(!e.effective)continue;auto candidate=std::make_tuple(s.sources()[e.c1_source_index].declaration_index,b.bindings[binding.at(ci)].key,ei);w.comparison();if(!anchor||candidate<*anchor)anchor=std::move(candidate);}
        support_internal::require(anchor.has_value(),"TOPOLOGY_SOURCE_UNREADY","internal logical face has no effective original source anchor");const auto& e=s.source_evidence()[std::get<2>(*anchor)];const auto& sides=s.cells()[e.surface_cell].two_sided->sides;g.sides={sides[static_cast<unsigned>(e.original_sides->negative)].component,sides[static_cast<unsigned>(e.original_sides->positive)].component};
    }
    std::sort(b.groups.begin(),b.groups.end(),[&](const auto& a,const auto& d){w.comparison();return context.faces[a.geometry_face].key<context.faces[d.geometry_face].key;});
    coalesce_features(b);
    for(auto& face:context.faces)face.key=material_entity_key(b,face.key,w);
    for(auto& piece:context.pieces)piece.key=material_entity_key(b,piece.key,w);
    for(auto& feature:context.features)feature.key=material_entity_key(b,feature.key,w);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 19:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)
