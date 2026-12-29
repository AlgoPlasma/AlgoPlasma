// SPDX-License-Identifier: GPL-3.0-only
#include "mother_topology_detail.hpp"
#include "boundary_planned_detail.hpp"
#include <algorithm>
#include <map>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Port=std::size_t;
std::size_t source_face(const MotherGeometryContext& c,const GeometricFaceRef& face){
    for(std::size_t i=0;i<c.source_faces.size();++i){charge_node();if(&BoundaryAccess::get(c.source_faces[i])==&BoundaryAccess::get(face))return i;}
    fail("MOTHER_SOURCE_FACE","actual original face is absent from geometric inventory","mother skeleton");
}
std::vector<std::size_t> star(MotherBuilder& b,std::size_t curve){
    b.queue(b.geometry->curve_faces[curve].size());auto out=b.geometry->curve_faces[curve];
    std::sort(out.begin(),out.end(),[](auto a,auto z){charge_node();return a<z;});return out;
}
void root_planes(MotherBuilder& b,const std::vector<std::size_t>& faces,std::vector<int>& axes,std::vector<std::string>& values,bool& zero){
    auto& c=*b.geometry;zero=false;
    for(auto fi:faces){charge_node();const auto& face=c.faces[fi];zero|=face.source_zero;
        if(face.root_plane){const auto plane=*face.root_plane;int axis=int(plane/2);if(std::find(axes.begin(),axes.end(),axis)==axes.end()){
            b.queue(2);axes.push_back(axis);const auto& value=plane%2?c.root.upper[axis]:c.root.lower[axis];mother_string(b.work,value);values.push_back(value);
        }}
    }
}
int source_direction(const MotherGeometryContext& c,std::size_t use){
    // Native-to-canonical support mappings alone are not face orientation.
    // The real logical use and Product fan retain the source-oriented walk.
    const auto& data=ComplexAccess::get(*c.source);
    if(data.planned_relations){
        for(const auto& logical:data.planned_relations->uses){charge_node();if(logical.public_use==use)return logical.walk_direction;}
        for(const auto& fan:data.planned_relations->handoff_fans)if(fan->product_root)
            for(const auto& end:fan->product_root->ends){charge_node();if(end.branch.use.value==use)return end.complete_curve_direction;}
    }
    return 0;
}
std::optional<bool> original_closed_inner(const MotherGeometryContext& c,const MotherBoundaryOccurrence& occurrence){
    const auto& feature=c.features.at(occurrence.feature);
    if(!feature.closed||feature.spans.size()!=1||occurrence.source_uses.size()!=1)return {};
    const auto& data=ComplexAccess::get(*c.source);if(!data.planned_relations)return {};
    const auto use=occurrence.source_uses[0].value;std::optional<bool> result;
    for(const auto& span:data.planned_relations->walks){
        charge_node();if(span.isolated||span.auxiliary||std::find(span.logical_uses.begin(),span.logical_uses.end(),use)==span.logical_uses.end())continue;
        const auto& original=c.source->preparation().original_boundaries().at(span.original);const auto& ancestor=original.ancestors().at(span.ancestor);
        mother_require(span.walk<ancestor.walks.size(),"MOTHER_CYCLE_ORIGINAL_OWNER","closed boundary keeps its actual planar ancestor walk");
        // The actual planar exporter records outer_ccbs before inner_ccbs.
        // A selected bounded planar arrangement face has one outer CCB. This
        // is an original face-walk fact, not a heuristic based on circle size.
        const bool inner=span.walk!=0;
        if(result)mother_require(*result==inner,"MOTHER_CYCLE_ORIENTATION_UNRESOLVED","all genuine original sectors of this Closed boundary must agree on its hole role");
        result=inner;
    }
    return result;
}
void append_unique(std::vector<std::size_t>& out,std::size_t value,MotherBuilder& b){
    for(auto old:out){charge_node();if(old==value)return;}b.queue(1);out.push_back(value);
}
void append_curve_owners(MotherBuilder& b,std::size_t curve,std::vector<std::size_t>& children){
    const auto& c=*b.geometry;
    for(auto use:c.curve_uses.at(curve)){
        charge_node();
        append_unique(children,source_face(c,c.source->face_uses().at(use.value).face),b);
    }
}
const CurveEndOccurrence& actual_end(const BoundaryCurveRef& curve,std::size_t point){
    mother_require(curve.end_occurrences().has_value(),"MOTHER_CONTINUATION_END","a separate half-branch needs a genuine original endpoint");
    const auto& ends=*curve.end_occurrences();
    for(const auto& end:ends)if(end.vertex.id().value==point)return end;
    fail("MOTHER_CONTINUATION_END","actual source branch has no formal end at this point","mother skeleton");
}
int chart_half_side(const CurveChartRef& chart,const CurveEndOccurrence& end,int axis,
                    const BoundaryCoordinate& split,RootEquivalence& roots,AnalysisWork& work){
    if(chart.parameter_axis()==axis){
        const auto i=end.end==ChartEnd::Lower?0u:1u;
        if(roots.compare(chart.domain()[i],split)!=RootOrder::Equal)return 0;
        const auto other=roots.compare(chart.domain()[1-i],split);
        return other==RootOrder::Less?-1:other==RootOrder::Greater?1:0;
    }
    const auto& raw=ComplexAccess::get(chart).query;
    if(raw.kind==CurveQueryKind::GridEdge||raw.chart.normal_axis==axis)return 0;
    const auto local=raw.chart.axes[0]==axis?0:1;
    const auto& lo=raw.chart.lower[local];const auto& hi=raw.chart.upper[local];
    mother_record(work,mother_sum(64,mother_sum(lo.size()*4,hi.size()*4)));
    const auto lower=BoundaryAccess::rational(text(original_rational(lo,4096)));
    const auto upper=BoundaryAccess::rational(text(original_rational(hi,4096)));
    if(roots.compare(lower,split)==RootOrder::Equal&&roots.compare(upper,split)==RootOrder::Greater)return 1;
    if(roots.compare(upper,split)==RootOrder::Equal&&roots.compare(lower,split)==RootOrder::Less)return -1;
    return 0;
}
}
void mother_continuation_halves(MotherBuilder& b,MotherContinuationCertificate& certificate,
                               const std::vector<std::size_t>& faces,RootEquivalence& roots){
    const auto& c=*b.geometry;
    const auto& curve0=c.source->curves().at(certificate.curves[0]);
    const auto& curve1=c.source->curves().at(certificate.curves[1]);
    const auto& end0=actual_end(curve0,certificate.point);
    const auto& end1=actual_end(curve1,certificate.point);
    const auto& chart0=curve0.charts().at(end0.chart);
    const auto& chart1=curve1.charts().at(end1.chart);
    for(const auto* chart:{&chart0,&chart1}){
        const auto order=roots.compare(chart->domain()[0],chart->domain()[1]);
        mother_require(order==RootOrder::Less,"MOTHER_CONTINUATION_HALF_UNRESOLVED","both actual end charts need independently positive width");
    }
    std::vector<int> axes;std::vector<std::string> values;bool zero;
    root_planes(b,faces,axes,values,zero);
    mother_require(axes.size()==(zero?1u:2u),"MOTHER_CONTINUATION_UNRESOLVED","a regular one-dimensional carrier needs its actual independent physical constraints");
    std::vector<std::size_t> children;
    if(zero)for(auto curve:certificate.curves)append_curve_owners(b,curve,children);
    for(int axis=0;axis<3;++axis){
        if(std::find(axes.begin(),axes.end(),axis)!=axes.end())continue;
        const auto& point=c.source->vertices().at(certificate.point).coordinates()[axis];
        const auto& original=c.grid.original.edges[axis];
        for(std::size_t split=1;split+1<original.size();++split){
            charge_node();const auto& exact=c.grid.exact_edges[axis][split];
            mother_string(b.work,exact);
            const auto coordinate=BoundaryAccess::rational(exact);
            if(roots.compare(point,coordinate)!=RootOrder::Equal)continue;
            const int side0=chart_half_side(chart0,end0,axis,coordinate,roots,b.work);
            const int side1=chart_half_side(chart1,end1,axis,coordinate,roots,b.work);
            if(side0==0||side1!=-side0)continue;
            if(zero){
                // The split cuts the real one-dimensional zero set transversely.
                // In particular, a chart carried by the opposite leaf rectangle
                // proves its own half even when its native parameter axis differs.
                b.queue(2);mother_string(b.work,original[split]);
                axes.push_back(axis);values.push_back(original[split]);
                try{certificate.rank=mother_rank(b,axes,values,children);}
                catch(const Failure& failure){
                    if(failure.diagnostic.code!="MOTHER_RANK_UNRESOLVED")throw;
                    axes.pop_back();values.pop_back();continue;
                }
            }else{
                certificate.rank.method=MotherRankMethod::IndependentPlanes;
                certificate.rank.fixed_axes=std::move(axes);certificate.rank.fixed_values=std::move(values);
            }
            certificate.parameter_axis=axis;certificate.half_sides={side0,side1};
            return;
        }
    }
    fail("MOTHER_CONTINUATION_HALF_UNRESOLVED","actual charts do not certify both opposite halves in one regular physical parameter","mother skeleton");
}
void mother_skeleton(MotherBuilder& b){
    mother_check(b.work);auto& c=*b.geometry;const auto& curves=c.source->curves();const auto& points=c.source->vertices();const auto& uses=c.source->face_uses();
    const auto np=points.size(),nc=curves.size(),nu=uses.size();
    for(const auto& use:c.source->point_uses())if(use.isolated&&c.face_parent.at(source_face(c,use.face)))
        fail("MOTHER_ISOLATED_POINT_UNRESOLVED","a genuine retained isolated occurrence needs an explicit local rank/coverage certificate; it cannot disappear with an empty curve star","mother original point fan");
    b.queue(mother_sum(np,nc));std::vector<std::vector<std::pair<std::size_t,int>>> incident(np);
    for(std::size_t i=0;i<nc;++i)if(!c.curve_faces[i].empty()&&curves[i].end_occurrences()){
        for(int e=0;e<2;++e){const auto point=(*curves[i].end_occurrences())[e].vertex.id().value;b.queue(1);incident[point].push_back({i,e});}
    }
    // Certify every actual physical source/plane carrier before publishing
    // its boundary, including genuine stopping points (not just seams).
    auto certify_rank=[&](const std::vector<std::size_t>& children,const std::vector<int>& axes,const std::vector<std::string>& values){
        auto proof=mother_rank(b,axes,values,children);mother_record(b.work,1);c.ranks.push_back(std::move(proof));
    };
    for(std::size_t curve=0;curve<nc;++curve)if(!c.curve_faces[curve].empty()){
        auto faces=star(b,curve);std::vector<int> axes;std::vector<std::string> values;bool zero;root_planes(b,faces,axes,values,zero);
        if(zero){
            mother_require(!axes.empty(),"MOTHER_CARRIER_UNRESOLVED","a surviving regular source boundary needs its actual physical clipping carrier");
            std::vector<std::size_t> children;
            append_curve_owners(b,curve,children);
            certify_rank(children,axes,values);
        }
    }
    RootEquivalence point_roots(ComplexAccess::get(*c.source).input->comparisons,b.work,b.request.limits.proofs,&b.proof_count);
    for(std::size_t point=0;point<np;++point)if(!incident[point].empty()){
        bool zero=false;
        for(const auto& branch:incident[point])for(auto face:c.curve_faces[branch.first]){
            charge_node();zero|=c.faces[face].source_zero;
        }
        if(!zero)continue;
        std::vector<int> axes;std::vector<std::string> values;
        for(int axis=0;axis<3;++axis)for(int end=0;end<2;++end){
            const auto& original=end?c.root.upper[axis]:c.root.lower[axis];mother_record(b.work,mother_sum(32,original.size()*4));const auto bound=BoundaryAccess::rational(text(original_rational(original,4096)));
            const auto compared=point_roots.compare(points[point].coordinates()[axis],bound);
            mother_require(compared!=RootOrder::Unresolved,"MOTHER_PHYSICAL_POINT_UNRESOLVED","physical clipping planes need an exact original point association");
            if(compared==RootOrder::Equal){b.queue(2);axes.push_back(axis);mother_string(b.work,original);values.push_back(original);}
        }
        if(!axes.empty()){
            std::vector<std::size_t> children;
            for(const auto& branch:incident[point])append_curve_owners(b,branch.first,children);
            certify_rank(children,axes,values);
        }
    }
    b.queue(np);std::vector<bool> retained(np,false);
    for(std::size_t p=0;p<np;++p){
        charge_node();if(incident[p].empty())continue;
        bool continuation=false;
        if(incident[p].size()==2&&incident[p][0].first!=incident[p][1].first){
            const auto first=incident[p][0].first,second=incident[p][1].first;auto a=star(b,first),z=star(b,second);
            if(a==z){
                std::vector<int> axes;std::vector<std::string> values;bool zero;root_planes(b,a,axes,values,zero);
                MotherContinuationCertificate certificate;certificate.point=p;certificate.curves={first,second};
                for(auto face:a){mother_record(b.work,1);certificate.labelled_face_star.push_back({face,1});}
                if(zero||axes.size()==2){
                    mother_continuation_halves(b,certificate,a,point_roots);
                    continuation=true;
                }
                if(continuation){
                    for(const auto& sector:c.source->point_uses())if(sector.vertex.id().value==p&&c.face_parent[source_face(c,sector.face)]){mother_record(b.work,1+sector.branches.size()+sector.origins.size()+sector.interior_cut_origins.size());mother_string(b.work,sector.occurrence);certificate.source_sectors.push_back(sector);}
                    mother_require(!certificate.source_sectors.empty(),"MOTHER_CONTINUATION_SECTOR","continuation must retain the complete actual source fan");
                    mother_record(b.work,1);c.continuations.push_back(std::move(certificate));
                }
            }
        }
        retained[p]=!continuation;
        if(retained[p]){auto feature=c.source_point_feature[p];c.features[feature].published=true;c.point_parent[p]=feature;}
    }
    // Maximal curves are chains of proved actual source spans. Their traversal
    // may cross several native parameter axes and never fabricates a chart.
    b.queue(nc);std::vector<bool> used_curve(nc,false);
    for(std::size_t seed=0;seed<nc;++seed){
        if(used_curve[seed]||c.curve_faces[seed].empty())continue;
        const auto& source=curves[seed];
        if(source.topology()==CurveTopology::Closed){
            const auto fi=c.source_curve_feature[seed];c.features[fi].published=true;c.curve_parent[seed]=fi;used_curve[seed]=true;continue;
        }
        auto initial=seed;int entry=0;
        // Find an actual stopping end before choosing canonical chain order.
        std::size_t cursor=seed;int cursor_entry=0;bool found=false;
        for(std::size_t step=0;step<=nc;++step){
            charge_node();const auto& ends=*curves[cursor].end_occurrences();const auto p=ends[cursor_entry].vertex.id().value;
            if(retained[p]){initial=cursor;entry=cursor_entry;found=true;break;}
            mother_require(incident[p].size()==2,"MOTHER_CURVE_FAN","non-stopping point must have exactly its two certified physical branches");
            auto next=incident[p][0].first==cursor?incident[p][1]:incident[p][0];cursor=next.first;cursor_entry=1-next.second;
            if(cursor==seed&&cursor_entry==0)break;
        }
        MotherFeatureGeometry complete;complete.finite.dimension=1;mother_record(b.work,40);complete.finite.key="mother-curve:"+std::to_string(c.features.size());complete.published=true;
        if(found){const auto p=(*curves[initial].end_occurrences())[entry].vertex.id().value;mother_record(b.work,1);complete.source_ends.push_back(p);}
        cursor=initial;cursor_entry=entry;
        for(std::size_t step=0;step<=nc;++step){
            charge_node();mother_require(!used_curve[cursor],"MOTHER_CURVE_COVERAGE","an original physical span is consumed once");used_curve[cursor]=true;
            mother_record(b.work,1);complete.spans.push_back({cursor,cursor_entry==0?1:-1});
            const auto p=(*curves[cursor].end_occurrences())[1-cursor_entry].vertex.id().value;
            if(retained[p]){mother_record(b.work,1);complete.source_ends.push_back(p);break;}
            const auto next=incident[p][0].first==cursor?incident[p][1]:incident[p][0];cursor=next.first;cursor_entry=next.second;
            if(cursor==initial&&cursor_entry==entry){complete.closed=true;break;}
            mother_require(step<nc,"MOTHER_CURVE_COVERAGE","proved finite physical chain must terminate or close");
        }
        mother_require(complete.closed?complete.source_ends.empty():complete.source_ends.size()==2,"MOTHER_CURVE_ENDS","Open retains two ordered end occurrences; Closed retains none");
        for(auto p:complete.source_ends){mother_record(b.work,1);complete.finite.endpoints.push_back(c.source_point_feature[p]);}
        const auto parent=c.features.size();for(const auto& span:complete.spans){c.curve_parent[span.source_curve]=parent;const auto& raw=curves[span.source_curve];if(raw.end_occurrences())for(const auto& end:*raw.end_occurrences())if(!retained[end.vertex.id().value])c.point_parent[end.vertex.id().value]=parent;}
        b.limit(mother_sum(c.features.size(),1),b.request.limits.features,"MOTHER_FEATURE_BUDGET");mother_record(b.work,1);c.features.push_back(std::move(complete));
    }
    // At every source vertex use the certified sector pairing. Removing a
    // two-sided seam splices those two actual sectors; point degree alone is
    // never used to choose a boundary successor.
    const auto port_count=mother_sum(nu,nu);
    b.queue(port_count);std::vector<std::vector<Port>> links(port_count);
    std::map<std::pair<Port,Port>,std::size_t> sector_links;
    auto link=[&](Port a,Port z){mother_require(a!=z&&a<port_count&&z<port_count,"MOTHER_SECTOR_PORT","two genuine original end occurrences are required");b.queue(2);links[a].push_back(z);links[z].push_back(a);};
    for(const auto& sector:c.source->point_uses()){
        const auto fi=source_face(c,sector.face);if(!c.face_parent[fi])continue;
        if(sector.branches.empty()){mother_require(sector.isolated,"MOTHER_POINT_SECTOR","empty original branch set must be explicitly isolated");continue;}
        mother_require(sector.branches.size()==2,"MOTHER_POINT_SECTOR_UNRESOLVED","complete original fan must provide both actual branch occurrences");
        const auto& a=sector.branches[0];const auto& z=sector.branches[1];const auto ap=a.use.value*2+a.end_occurrence,zp=z.use.value*2+z.end_occurrence;link(ap,zp);
        b.queue(2);mother_require(sector_links.emplace(std::make_pair(ap,zp),sector.id.value).second&&sector_links.emplace(std::make_pair(zp,ap),sector.id.value).second,"MOTHER_SECTOR_DUPLICATE","one genuine sector link cannot be emitted twice");
    }
    for(const auto& seam:c.seams){
        mother_require(seam.occurrences[0].size()==seam.occurrences[1].size(),"MOTHER_SEAM_FIBER_UNRESOLVED","both complementary source sectors need equal genuine multiplicity");
        mother_require(seam.occurrences[0].size()==1,"MOTHER_SEAM_FIBER_UNRESOLVED","multiple original seam sectors require an explicit pairing certificate");
        const auto a=seam.occurrences[0][0].value,z=seam.occurrences[1][0].value;
        if(!curves[seam.curve].end_occurrences())continue;
        for(int end=0;end<2;++end)link(a*2+end,z*2+end);
    }
    b.queue(port_count);std::vector<std::optional<Port>> mate(port_count);
    for(std::size_t use=0;use<nu;++use)if(c.source_use_visible[use]&&uses[use].curve.end_occurrences())for(int end=0;end<2;++end){
        const auto start=use*2+end;Port previous=start,current=start;std::optional<Port> next;
        for(std::size_t step=0;step<=nu*2;++step){
            charge_node();next.reset();for(auto target:links[current])if(target!=previous||current==start){mother_require(!next,"MOTHER_SECTOR_AMBIGUOUS","actual fan transport must have a unique continuation");next=target;}
            mother_require(next.has_value(),"MOTHER_SECTOR_GAP","actual source boundary fan has a missing sector");previous=current;current=next.value();
            if(c.source_use_visible[current/2]){mother_require(c.source_use_face[current/2]==c.source_use_face[use],"MOTHER_SECTOR_OWNER","sector transport must stay within this complete mother face");mate[start]=current;break;}
            mother_require(step<nu*2,"MOTHER_SECTOR_CYCLE","a retained source germ cannot disappear in an internal cycle");
        }
    }
    for(const auto& certificate:c.continuations){
        const auto& first=curves[certificate.curves[0]];
        const auto& second=curves[certificate.curves[1]];
        const auto a=&actual_end(first,certificate.point)-first.end_occurrences()->data();
        const auto z=&actual_end(second,certificate.point)-second.end_occurrences()->data();
        for(auto use:c.curve_uses[certificate.curves[0]]){
            charge_node();const auto start=use.value*2+a;
            const auto target=mate[start];
            mother_require(target&&*target%2==std::size_t(z)&&uses[*target/2].curve.id().value==certificate.curves[1]&&mate[*target]==start,
                "MOTHER_CONTINUATION_SECTOR_UNRESOLVED","each genuine face sector must transport to its opposite half and back");
        }
    }
    mother_record(b.work,nu);c.source_use_occurrence.resize(nu);b.queue(nu);std::vector<bool> consumed(nu,false);
    for(std::size_t seed=0;seed<nu;++seed){
        if(!c.source_use_visible[seed]||consumed[seed])continue;
        const auto face=*c.source_use_face[seed],raw=uses[seed].curve.id().value;mother_require(c.curve_parent[raw].has_value(),"MOTHER_BOUNDARY_FEATURE","every retained boundary use must have a complete physical curve");
        const auto feature=*c.curve_parent[raw];const auto& full=c.features[feature];MotherBoundaryOccurrence occurrence;occurrence.face=face;occurrence.feature=feature;
        auto span_direction=[&](std::size_t curve){for(const auto& span:full.spans)if(span.source_curve==curve)return span.direction;fail("MOTHER_CURVE_SPAN","actual source curve omitted from complete feature","mother skeleton");};
        const auto oriented=source_direction(c,seed);int entry=oriented<0?1:0;
        std::size_t current=seed;
        if(uses[seed].curve.end_occurrences()&&!full.closed){
            for(std::size_t step=0;step<=nu;++step){
                const auto point=(*uses[current].curve.end_occurrences())[entry].vertex.id().value;
                if(retained[point])break;
                mother_require(mate[current*2+entry].has_value(),"MOTHER_SECTOR_GAP","Open source use needs its actual predecessor sector");
                const auto previous=*mate[current*2+entry];current=previous/2;entry=1-int(previous%2);
                mother_require(step<nu,"MOTHER_BOUNDARY_COVERAGE","complete Open use must reach its formal endpoint");
            }
        }
        int e=entry;
        occurrence.parameter_direction=(e==0?1:-1)*span_direction(uses[current].curve.id().value);
        const auto oi=c.occurrences.size();
        for(std::size_t step=0;step<=nu;++step){
            charge_node();mother_require(!consumed[current]&&c.source_use_face[current]==face,"MOTHER_BOUNDARY_COVERAGE","actual source use must be consumed once in its own face");consumed[current]=true;c.source_use_occurrence[current]=oi;
            mother_require((e==0?1:-1)*span_direction(uses[current].curve.id().value)==occurrence.parameter_direction,"MOTHER_BOUNDARY_DIRECTION","source chart and genuine sector transport must preserve the complete canonical traversal");
            mother_record(b.work,1+uses[current].pieces.size());occurrence.source_uses.push_back({current});for(const auto& piece:uses[current].pieces)occurrence.restrictions.push_back(piece);
            if(!uses[current].curve.end_occurrences())break;
            const auto p=(*uses[current].curve.end_occurrences())[1-e].vertex.id().value;if(retained[p])break;
            mother_require(mate[current*2+1-e].has_value(),"MOTHER_SECTOR_GAP","complete boundary use has no actual successor");const auto port=*mate[current*2+1-e];current=port/2;e=int(port%2);
            if(current==occurrence.source_uses.front().value)break;
            mother_require(step<nu,"MOTHER_BOUNDARY_COVERAGE","finite complete boundary traversal must close or end");
        }
        if(!full.closed){occurrence.endpoints={full.finite.endpoints[occurrence.parameter_direction>0?0:1],full.finite.endpoints[occurrence.parameter_direction>0?1:0]};}
        mother_record(b.work,1);c.occurrences.push_back(std::move(occurrence));
    }
    // The source sector matching also orders the complete mother occurrences.
    for(std::size_t face=0;face<c.faces.size();++face){
        std::set<std::size_t> remaining;for(std::size_t i=0;i<c.occurrences.size();++i)if(c.occurrences[i].face==face){b.queue(1);remaining.insert(i);}
        while(!remaining.empty()){
            std::vector<std::size_t> cycle;auto current=*remaining.begin(),start=current;
            for(std::size_t step=0;step<=c.occurrences.size();++step){
                mother_require(remaining.erase(current)==1,"MOTHER_FACE_CYCLE_COVERAGE","each complete occurrence belongs to exactly one actual cycle");mother_record(b.work,1);cycle.push_back(current);
                const auto& use=c.occurrences[current];if(c.features[use.feature].closed)break;
                const auto last=use.source_uses.back().value;const auto dir=use.parameter_direction;const auto rawcurve=uses[last].curve.id().value;
                int span=0;for(const auto& s:c.features[use.feature].spans)if(s.source_curve==rawcurve)span=s.direction;
                const auto end=(dir*span>0)?1:0;mother_require(mate[last*2+end].has_value(),"MOTHER_FACE_CYCLE_GAP","original complete face fan must connect every formal end");
                const auto next=*c.source_use_occurrence[*mate[last*2+end]/2];if(next==start)break;
                auto& following=c.occurrences[next];
                if(following.endpoints[0]!=use.endpoints[1]){
                    mother_require(following.endpoints[1]==use.endpoints[1],"MOTHER_FACE_CYCLE_ENDPOINT","actual fan continuation must meet one of this occurrence's real ends");
                    std::reverse(following.source_uses.begin(),following.source_uses.end());std::swap(following.endpoints[0],following.endpoints[1]);following.parameter_direction=-following.parameter_direction;
                }
                current=next;mother_require(step<c.occurrences.size(),"MOTHER_FACE_CYCLE_OPEN","actual finite boundary must close");
            }
            mother_record(b.work,2);c.faces[face].finite.cycles.push_back(std::move(cycle));c.faces[face].finite.inner.push_back(false);
        }
    }
    for(std::size_t face=0;face<c.faces.size();++face){
        auto& record=c.faces[face].finite;if(record.cycles.size()<=1)continue;
        std::size_t unresolved=0;std::optional<std::size_t> unknown;std::size_t outer=0;
        for(std::size_t cycle=0;cycle<record.cycles.size();++cycle){std::optional<bool> inner;
            if(record.cycles[cycle].size()==1)inner=original_closed_inner(c,c.occurrences[record.cycles[cycle][0]]);
            if(inner){record.inner[cycle]=*inner;outer+=!*inner;}else{++unresolved;unknown=cycle;}
        }
        mother_require(unresolved<=1&&outer+(unresolved?1:0)==1,"MOTHER_CYCLE_HOLE_UNRESOLVED","complete bounded connected face needs one proved outer cycle and all genuine inner cycles");
        if(unknown)record.inner[*unknown]=false;
    }
    mother_record(b.work,c.source->point_uses().size());c.source_point_occurrence.resize(c.source->point_uses().size());
    for(std::size_t face=0;face<c.faces.size();++face)for(const auto& cycle:c.faces[face].finite.cycles){
        for(std::size_t i=0;i<cycle.size();++i){auto outgoing=cycle[i],incoming=cycle[(i+cycle.size()-1)%cycle.size()];const auto& edge=c.occurrences[outgoing];if(c.features[edge.feature].closed)continue;
            const auto point=edge.endpoints[0];mother_require(c.occurrences[incoming].endpoints[1]==point,"MOTHER_POINT_SECTOR_DIRECTION","actual oriented mother sector must preserve the incoming and outgoing end occurrences");
            MotherBoundaryOccurrence occurrence;occurrence.face=face;occurrence.feature=point;occurrence.parameter_direction=0;occurrence.endpoints={point,point};mother_record(b.work,2);const auto oi=c.occurrences.size();c.occurrences.push_back(std::move(occurrence));c.faces[face].finite.point_uses.push_back({oi,incoming,outgoing});
            const auto& edge_now=c.occurrences[outgoing];const auto source_use=edge_now.source_uses.front().value,raw_curve=uses[source_use].curve.id().value;int span_direction=0;
            for(const auto& span:c.features[edge_now.feature].spans)if(span.source_curve==raw_curve)span_direction=span.direction;
            Port start=source_use*2+(edge_now.parameter_direction*span_direction>0?0:1),current=start,previous=start;
            for(std::size_t step=0;step<=nu*2;++step){
                std::optional<Port> next;for(auto target:links[current])if(target!=previous||current==start){mother_require(!next,"MOTHER_POINT_TRANSPORT","actual point sector transport must remain unique");next=target;}
                mother_require(next.has_value(),"MOTHER_POINT_TRANSPORT","retained point needs complete original sector coverage");
                auto found=sector_links.find({current,*next});if(found!=sector_links.end()){
                    auto& original=c.source_point_occurrence[found->second];mother_require(!original||*original==oi,"MOTHER_POINT_TRANSPORT","one actual original point occurrence cannot map to two mother sectors");original=oi;
                }
                previous=current;current=next.value();if(c.source_use_visible[current/2])break;
                mother_require(step<nu*2,"MOTHER_POINT_TRANSPORT","actual point fan chain must reach its second retained boundary germ");
            }
        }
    }
    for(const auto& feature:b.source.source().features()){
        auto raw=b.source_feature_geometry[feature.id.ordinal()];if(c.features[raw].finite.dimension==1)b.mapping->feature_to_parent[feature.id.ordinal()]=c.curve_parent[c.features[raw].spans[0].source_curve];
        else b.mapping->feature_to_parent[feature.id.ordinal()]=c.point_parent[c.features[raw].point->id().value];
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
