// SPDX-License-Identifier: GPL-3.0-only
#include "material_topology_multicell_detail.hpp"
#include "material_shared_face_detail.hpp"
#include "grid_storage.hpp"
#include <limits>
#include <iostream>
#include <stdexcept>
#include <gmpxx.h>
#include <map>
#include <set>

namespace g=algoplasma::geometry;namespace v=g::implicit;namespace d=v::detail;
namespace {
std::size_t checks=0,strict_children_verified=0,reversed_backings_verified=0;
void check(bool yes,const std::string& message){++checks;if(!yes)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> r){if(!r){std::string message;for(const auto& x:r.diagnostics)message+=x.code+":"+x.message+";";throw std::runtime_error(message);}return std::move(*r.value);}
v::AnalysisBudget budget(){v::AnalysisBudget b;b.maximum_nodes=500000000;b.maximum_evaluations=500000000;b.maximum_records=200000000;b.maximum_comparisons=200000000;b.maximum_location_calls=2000000;return b;}
v::ExactPhysicalPoint point(std::string x="0",std::string y="1/3",std::string z="1/4"){return {v::Coordinates::XYZ,{std::move(x),std::move(y),std::move(z)}};}
v::Input pair(std::string expression,std::string negative="A",std::string positive="B"){v::Input in;in.functions={{{"f"},std::move(expression)}};in.materials={{negative}};in.rules={{{"negative"},{negative},"f<0"}};if(negative!=positive){in.materials.push_back({positive});in.rules.push_back({{"positive"},{positive},"f>0"});}return in;}
v::MaterialTopologyRequest request(){v::MaterialTopologyRequest r;r.grid.id="multicell";r.grid.version="g1";r.grid.edges={{{"-1","0","1"},{"-1","1"},{"-1","1"}}};r.geometry_version="geometry1";r.version="graph1";r.budget=budget();return r;}
v::ImplicitTopologySnapshot graph(v::Input in,v::MaterialTopologyRequest r=request()){
    auto definition=take(v::check(std::move(in)));auto result=take(v::build_material_topology(definition,r));if(!result.snapshot){std::string message;for(const auto& f:result.failures)for(const auto& e:f.diagnostics)message+=e.code+":"+e.message+";";throw std::runtime_error(message);}check(result.execution_report.has_value(),"actual independent task report");check(result.execution_report->cell_stage().succeeded_tasks==result.snapshot->cells().size(),"all actual cell slots completed");const auto& backend=std::get<d::MaterialTopologyBackend>(d::ImplicitTopologyAccess::get(*result.snapshot).input->backend);check(backend.multicell!=nullptr,"one genuine multicell backend, no concatenated snapshots");std::cout<<"multicell_workers="<<r.worker_count<<" cells="<<result.snapshot->cells().size()<<" total_nodes="<<result.consumption.nodes<<" total_records="<<result.consumption.records<<"\n";for(unsigned i=0;i<4;++i)std::cout<<"multi_phase="<<i<<" seconds="<<backend.profile.seconds[i]<<" nodes="<<backend.profile.consumption[i].nodes<<" records="<<backend.profile.consumption[i].records<<"\n";return std::move(*result.snapshot);
}
std::size_t roles(const v::ImplicitTopologySnapshot& graph,g::FaceRole role){std::size_t n=0;for(const auto& face:graph.faces())n+=face.role==role;return n;}
std::size_t components(const v::ImplicitTopologySnapshot& graph,const std::string& name){v::MaterialComponentsRequest r;r.material={name};r.budget=budget();auto q=take(graph.material_components(r));check(q.result.has_value(),"bounded on-demand material BFS completes");return q.result->components.size();}
const v::ImplicitFaceRecord& shared(const v::ImplicitTopologySnapshot& graph){for(const auto& f:graph.faces())if(f.geometry.shared_support())return f;throw std::runtime_error("no actual shared face");}

using Q=mpq_class;using P3=std::array<Q,3>;
Q rational(const std::string& s){auto slash=s.find('/');if(slash!=std::string::npos){Q q(s);q.canonicalize();return q;}auto dot=s.find('.');if(dot==std::string::npos)return Q(s,10);std::string digits=s;digits.erase(dot,1);mpz_class denominator=1;for(std::size_t i=dot+1;i<s.size();++i)denominator*=10;Q q(mpz_class(digits,10),denominator);q.canonicalize();return q;}
P3 coordinates(const v::ExactPhysicalPoint& p){return {rational(p.values[0]),rational(p.values[1]),rational(p.values[2])};}
v::ExactPhysicalPoint exact_point(const P3& p){v::ExactPhysicalPoint q;q.coordinates=v::Coordinates::XYZ;for(unsigned a=0;a<3;++a)q.values[a]=p[a].get_str();return q;}
P3 interpolate(const v::ExactPhysicalPoint& a,const v::ExactPhysicalPoint& z,const Q& t){auto x=coordinates(a),y=coordinates(z);for(unsigned k=0;k<3;++k)x[k]+=t*(y[k]-x[k]);return x;}
void backing_geometry(const v::AssembledBacking& b,const v::ExactPhysicalPoint& a,const v::ExactPhysicalPoint& z){
    check(bool(b.original)!=bool(b.shared),"one real original atomic OR shared occurrence parameter owner");auto t0=rational(b.t0),t1=rational(b.t1);if(t1<t0)++reversed_backings_verified;check(t0>=0&&t0<=1&&t1>=0&&t1<=1,"directed source parameters remain in original[0,1]");const auto& first=b.original?b.original->record().source:b.shared->record().source;const auto& last=b.original?b.original->record().target:b.shared->record().target;check(interpolate(first,last,t0)==coordinates(a)&&interpolate(first,last,t1)==coordinates(z),"independent exact original-to-child directed parameter composition");if(b.original)check(b.original->atomic_occurrence_count()==1,"original parameter base is the real atomic occurrence");if(b.original_point)check(coordinates(b.original_point->record().source)==coordinates(a)&&t0==t1,"genuine original point witness only");if(b.shared_point)check(coordinates(b.shared_point->record().source)==coordinates(a)&&t0==t1,"genuine overlay point witness only");
}
void validate_graph(const v::ImplicitTopologySnapshot& graph){
    const auto& backend=std::get<d::MaterialTopologyBackend>(d::ImplicitTopologyAccess::get(graph).input->backend);check(backend.multicell&&backend.multicell->assembly,"complete assembled backend is owned by one Snapshot");const auto& assembly=backend.multicell->assembly;
    for(const auto& face:graph.faces())if(auto original=face.geometry.piecewise_support())check(face.geometry.id().value==original->ordinal(),"original geometric id resolves the real owning C4 facade face ordinal, independently of sorted topology group position");else if(auto shared=face.geometry.shared_support())check(face.geometry.id().value==d::SharedGeometryAccess::get(*shared).group,"shared geometric id stays in its actual group domain");
    for(const auto& coverage:backend.multicell->coverage){d::SupportQ end=0;const auto& a=coverage.original.original?coverage.original.original->record().source:coverage.original.shared->record().source;const auto& z=coverage.original.original?coverage.original.original->record().target:coverage.original.shared->record().target;bool point_source=coordinates(a)==coordinates(z);for(const auto& child:coverage.children){check(child.t0==end&&(point_source?child.t1==0:child.t1>child.t0),"each original atomic occurrence individually has no parameter gap/overlap");end=child.t1;auto occurrence=d::AssembledGeometryAccess::occurrence(assembly,child.occurrence);for(const auto& backing:occurrence.record().backing)backing_geometry(backing,occurrence.record().source,occurrence.record().target);}check(end==(point_source?0:1),"complete directed source coverage ends at its actual original endpoint");}
    std::set<std::string> queried_germs;
    for(const auto& feature:graph.features()){
        auto support=feature.geometry.assembled_support();check(support&&!feature.geometry.piecewise_support()&&!feature.geometry.boundary_curve()&&!feature.geometry.boundary_vertex(),"multicell feature owns complete assembled geometry including same-owner children");const auto& record=support->record();check(!record.backing.empty(),"assembled geometry retains actual source occurrences");auto p=record.dimension==0?record.points.front():exact_point(interpolate(record.segments.front().source,record.segments.front().target,Q(1,2)));auto hit=take(feature.geometry.query(p,budget()));check(hit.state==v::GeometryQueryState::Complete&&hit.hit&&hit.assembled_owner&&hit.segments.empty()&&hit.point_occurrences.empty(),"high-level exact feature query uses separate assembled provenance");
        for(const auto& backing:record.backing)if(record.dimension==0)backing_geometry(backing,p,p);else{backing_geometry(backing,record.segments[0].source,record.segments[0].target);auto lo=std::min(rational(backing.t0),rational(backing.t1)),hi=std::max(rational(backing.t0),rational(backing.t1));if(lo>0||hi<1){const auto& outside=lo>0?(backing.original?backing.original->record().source:backing.shared->record().source):(backing.original?backing.original->record().target:backing.shared->record().target);check(!take(support->query(outside,budget())).hit,"actual same-owner strict child rejects an original-whole-curve point beyond its finite parameter interval");++strict_children_verified;}}
        std::set<v::CellKey> expected_cells,actual_cells(record.adjacent_cells.begin(),record.adjacent_cells.end());std::set<std::string> expected_components,actual_components;
        for(const auto& cell:graph.cells()){check(!cell.fragments.empty(),"every complete physical cell has actual fragments");const auto& scope=graph.fragments()[cell.fragments.front().ordinal()].volume.scope();bool inside=true;auto q=coordinates(p);for(unsigned a=0;a<3;++a)inside&=q[a]>=rational(scope.lower[a])&&q[a]<=rational(scope.upper[a]);if(inside)expected_cells.insert(cell.cell);}
        check(expected_cells==actual_cells,"entire physical adjacent-cell star includes diagonal cells");
        for(const auto& fragment:graph.fragments()){auto query=take(fragment.volume.query(p,budget()));if(query.state==v::FragmentPointState::Interior||query.state==v::FragmentPointState::Boundary)expected_components.insert(fragment.volume.piecewise_support()->key());}
        for(const auto& component:record.closure_components){actual_components.insert(component.key());auto q=take(component.query(p,budget()));check(q.state==v::PiecewiseVolumePointState::Interior||q.state==v::PiecewiseVolumePointState::Boundary,"every scoped closure component requeries its actual finite3D owner");}
        check(expected_components==actual_components,"independent all-fragment closure agrees with full star");
        for(const auto& sector:record.sectors){check(!sector.all_plane_signs.empty(),"local cone keeps original all-plane signs");for(auto sign:sector.all_plane_signs)check(sign==v::Sign::Negative||sign==v::Sign::Positive,"body cone avoids every original plane");if(sector.plane_owner)check(sector.plane_owner->cell()==sector.component.cell(),"plane-order owner anchor stays in the actual cell");for(const auto& fact:sector.original_facts){check(fact.cell()==sector.component.cell()&&sector.original_surface_cell&&fact.record().surface_cell==*sector.original_surface_cell,"incident original facts stay in their original surface-cell owner domain");}
            if(sector.shared_piece){const auto& proof=sector.shared_piece->proof_domain();check(sector.spatial_cell_side<2&&proof.components[sector.spatial_cell_side].cell()==sector.component.cell()&&sector.original_surface_cell==proof.original_surface_cells[sector.spatial_cell_side],"paired cone resolves actual spatial side and original donor domain");}
            std::string key=sector.component.key();for(const auto& x:sector.germ.values)key+=':'+x;if(queried_germs.insert(key).second){auto q=take(sector.component.query(sector.germ,budget()));check(q.state==v::PiecewiseVolumePointState::Interior,"every distinct retained near-germ is actually Interior of its owning C2a component");}
        }
        for(const auto& pair:record.sector_pairs){check(pair.first<record.sectors.size()&&pair.second<record.sectors.size()&&pair.first!=pair.second,"sector-pair indices resolve this complete star");const auto& a=record.sectors[pair.first];const auto& z=record.sectors[pair.second];if(pair.through_opening)check(a.shared_piece&&z.shared_piece&&a.shared_piece->key()==z.shared_piece->key()&&a.spatial_cell_side!=z.spatial_cell_side&&a.component.material()==z.component.material(),"cross-cell pairing follows one actual same-material opening atom");else check(a.component.key()==z.component.key(),"local cone pairing never joins distinct actual components");}
        for(auto face_id:feature.faces){const auto& face=graph.faces()[face_id.ordinal()];bool present=false;if(auto shared=face.geometry.shared_support())present=take(shared->query(p,budget())).location!=v::FacePointState::Outside;else present=take(face.geometry.piecewise_support()->query(p,budget())).location!=v::FacePointState::Outside;check(present,"feature face incidence holds at the actual relative interior, not only an endpoint");}
    }
    for(const auto& use:graph.edge_uses()){check(use.assembled_occurrence&&!use.piecewise_occurrence&&!use.original_use,"formal new edge use retains only its complete assembled backend");const auto& r=use.assembled_occurrence->record();check(r.dimension==1&&use.assembled_occurrence->endpoints().has_value(),"actual directed child edge and real endpoints");for(std::size_t i=0;i<use.assembled_occurrence->atomic_occurrence_count();++i){auto atom=use.assembled_occurrence->atomic_occurrence(i);for(const auto& b:atom.record().backing)backing_geometry(b,atom.record().source,atom.record().target);}}
    for(const auto& use:graph.point_uses()){check(use.assembled_occurrence&&!use.piecewise_occurrence&&!use.original_use,"formal new point use retains its owning assembled occurrence");check(use.assembled_occurrence->record().dimension==0,"point-use occurrence stays0D");for(const auto& b:use.assembled_occurrence->record().backing)backing_geometry(b,use.assembled_occurrence->record().source,use.assembled_occurrence->record().source);}
}
Q shared_area(const v::SharedFaceSupportRef& support){Q total=0;for(const auto& piece:support.pieces()){const auto& proof=piece.proof_domain();std::map<std::size_t,P3> vertices;for(const auto& v:proof.boundary_vertices)vertices.emplace(v.first,coordinates(v.second));for(const auto* cycles:{&proof.outer_cycles,&proof.inner_cycles})for(const auto& cycle:*cycles)for(std::size_t i=0;i<cycle.vertices.size();++i){const auto& a=vertices.at(cycle.vertices[i]);const auto& z=vertices.at(cycle.vertices[(i+1)%cycle.vertices.size()]);total+=a[proof.planar.kept_axes[0]]*z[proof.planar.kept_axes[1]]-a[proof.planar.kept_axes[1]]*z[proof.planar.kept_axes[0]];}}return total/2;}

void openings(){auto gph=graph(pair("max(abs(x)-0.25,abs(z)-0.25)","wall","plasma"));const auto& phase=std::get<d::MaterialTopologyBackend>(d::ImplicitTopologyAccess::get(gph).input->backend).profile;check(phase.consumption[3].records>2000000,"actual whole-grid publication exceeds the old private2M operation ceiling while honoring finite global budget");check(gph.fragments().size()==4&&roles(gph,g::FaceRole::OrdinaryChannel)==3,"actual wall/plasma fragments and three independent openings");check(components(gph,"plasma")==1&&components(gph,"wall")==1,"two independent plasma openings connect one fragment pair without duplicate body components");std::vector<const v::ImplicitFaceRecord*> plasma;std::vector<Q> areas;for(const auto& face:gph.faces())if(face.role==g::FaceRole::OrdinaryChannel){auto support=face.geometry.shared_support();check(support,"all openings use unique shared geometry");areas.push_back(shared_area(*support));if(gph.fragments()[face.sides[0].fragment->ordinal()].material.value=="plasma")plasma.push_back(&face);}std::sort(areas.begin(),areas.end());check(areas==std::vector<Q>{1,Q(3,2),Q(3,2)},"independent exact opening areas1,3/2,3/2");check(plasma.size()==2&&plasma[0]->id!=plasma[1]->id&&plasma[0]->sides[0].fragment==plasma[1]->sides[0].fragment&&plasma[0]->sides[1].fragment==plasma[1]->sides[1].fragment,"one actual fragment pair retains two different FaceIds");for(const auto& face:plasma){auto a=take(face->geometry.shared_support()->query(point("0","1/3","-1/2"),budget()));auto z=take(face->geometry.shared_support()->query(point("0","1/3","1/2"),budget()));check((a.location==v::FacePointState::Interior)!=(z.location==v::FacePointState::Interior),"complete selected group query never leaks the other opening");}validate_graph(gph);}

std::set<std::string> materials(const v::ImplicitTopologySnapshot& graph,const v::ImplicitFaceRecord& face){
    std::set<std::string> names;
    for(const auto& side:face.sides)if(side.fragment)names.insert(graph.fragments()[side.fragment->ordinal()].material.value);
    return names;
}
v::NormalQueryRequest normal_request(){v::NormalQueryRequest r;r.budget=budget();return r;}

void shared_directions(const v::ImplicitTopologySnapshot& graph,const v::ImplicitFaceRecord& face,const v::ExactPhysicalPoint& p){
    auto geometry=face.geometry.shared_support();check(geometry&&face.direction.shared&&!face.direction.piecewise,"actual shared direction backend");
    auto ref=take(graph.reference_normals(face.id,p,normal_request()));
    check(ref.state==v::GeometryQueryState::Complete&&ref.shared_owner&&!ref.owner&&ref.normals.size()==1,"one certified reference direction with separate shared provenance");
    for(const auto& n:ref.normals){check(n.pieces.empty()&&n.bindings.empty()&&!n.shared_pieces.empty(),"shared normal never populates old C4 indices");check(n.normal.unit_components.has_value(),"actual proved unit enclosure");}
    for(const auto& b:face.direction.shared->bindings()){
        const v::SharedFacePieceRef* piece=nullptr;
        for(const auto& candidate:geometry->pieces())if(candidate.ordinal()==b.piece)piece=&candidate;
        check(piece&&b.source<piece->source_facts().size(),"binding resolves context piece then piece-local paired source position");
        const auto& source=piece->source_facts()[b.source];const auto& fact=source.record();
        check(fact.effective&&fact.source.value==b.original_source.value&&fact.spatial_source_sides,"effective original source and actual spatial map");
        check(fact.rule_support&&fact.rule_support->supported&&fact.rule_support->witness&&fact.rule_support->witness->negative_truth!=fact.rule_support->witness->positive_truth,"actual C3 existential witness flips an adjacent rule; exhaustive enumeration is not required");
        check(b.source_sides[0]!=b.source_sides[1]&&b.source_to_face_sign==(b.source_sides[0]==0?1:-1),"tau is the actual source-side to fixed face-side bijection");
        for(unsigned sign=0;sign<2;++sign){const auto& fragment=graph.fragments()[face.sides[b.source_sides[sign]].fragment->ordinal()];check(fragment.volume.piecewise_support()->cell()==geometry->cell(fact.spatial_source_sides->at(sign)),"binding sign resolves the actual scoped fragment identity");}
        check(source.certificate_ordinal()==source.proof_domain().certificate&&source.certificate_source_ordinal()==fact.certificate_source,"paired certificate indices resolve their actual proof domain");
        for(unsigned spatial=0;spatial<2;++spatial){auto original=source.original_source(spatial);check(original.cell()==geometry->cell(spatial)&&original.record().source.value==fact.source.value&&original.record().surface_cell==source.proof_domain().original_surface_cells[spatial],"explicit original_source resolves real donor C4 domain");}
    }
    std::vector<std::array<Q,3>> outward;
    for(const auto& incidence:graph.incidences())if(incidence.face==face.id){auto out=take(graph.outward_normals(incidence.id,p,normal_request()));check(out.sigma==incidence.sigma&&out.shared_owner&&!out.owner&&out.normals.size()==1,"actual incidence sigma is applied once");std::array<Q,3> ray;for(unsigned a=0;a<3;++a){ray[a]=rational(out.normals[0].normal.exact_ray[a]);check(ray[a]==incidence.sigma*rational(ref.normals[0].normal.exact_ray[a]),"n_out = sigma times the complete fixed reference");}outward.push_back(ray);}
    check(outward.size()==2,"shared physical interface has both actual incidences");for(unsigned a=0;a<3;++a)check(outward[0][a]==-outward[1][a],"opposite fragment outward rays at the same physical point");
    auto outside=take(graph.reference_normals(face.id,point("0","2","0"),normal_request()));check(outside.normals.empty(),"no normal outside finite shared support");
}

v::Input triple_input(){v::Input in;in.functions={{{"p"},"x"},{{"q"},"z"}};in.materials={{"A"},{"B"},{"C"}};in.rules={{{"a"},{"A"},"p<0"},{{"b"},{"B"},"p>0&&q>0"},{{"c"},{"C"},"p>0&&q<0"}};return in;}
void triple(){
    auto graph1=graph(triple_input());check(graph1.fragments().size()==3&&roles(graph1,g::FaceRole::MaterialInterface)==3,"AB/AC shared and original positive-cell BC are retained once");
    std::set<std::size_t> interfaces;
    for(const auto& face:graph1.faces())if(face.role==g::FaceRole::MaterialInterface){interfaces.insert(face.id.ordinal());auto names=materials(graph1,face);if(auto support=face.geometry.shared_support()){
        check(shared_area(*support)==2,"AB and AC have exact half-square area2");auto p=names.count("B")?point("0","1/3","1/2"):point("0","1/3","-1/2");auto z=names.count("B")?point("0","1/3","-1/2"):point("0","1/3","1/2");check(take(support->query(p,budget())).location==v::FacePointState::Interior&&take(support->query(z,budget())).location==v::FacePointState::Outside,"full group filter separates AB from AC");shared_directions(graph1,face,p);
    }else check(names==std::set<std::string>{"B","C"},"the remaining actual original face is BC");}
    bool junction=false;for(const auto& feature:graph1.features())if(feature.dimension==1&&take(feature.geometry.query(point("0","1/3","0"),budget())).hit){std::set<std::size_t> hit;for(auto f:feature.faces)if(interfaces.count(f.ordinal()))hit.insert(f.ordinal());if(hit==interfaces){check(feature.fragments.size()==3,"ABC stratum binds all actual fragment identities");bool donor_bc=false;for(const auto& sector:feature.geometry.assembled_support()->record().sectors)for(const auto& fact:sector.original_facts)if(fact.record().source.value=="q")donor_bc=true;check(donor_bc,"actual positive-cell original BC provenance remains visible at junction");junction=true;}}
    check(junction,"complete ABC line links both shared and original faces");for(const auto& name:{"A","B","C"})check(components(graph1,name)==1,"each triple material has one body component");validate_graph(graph1);
}
void contacts(){
    for(bool point_contact:{false,true}){auto graph1=graph(pair(point_contact?"abs(x)-max(abs(y),abs(z))":"abs(x)-abs(z)","B","A"));check(components(graph1,"A")==2&&components(graph1,"B")==std::size_t(point_contact?1:2),"literal line/point closure contact does not enter body BFS");check(roles(graph1,g::FaceRole::OrdinaryChannel)==std::size_t(point_contact?1:2),"only true2D B openings form channels");
        bool actual=false;auto p=point("0",point_contact?"0":"1/3","0");for(const auto& feature:graph1.features())if(feature.dimension==(point_contact?0:1)&&take(feature.geometry.query(p,budget())).hit)for(const auto& pair:feature.contact_pairs){const auto& a=graph1.fragments()[pair.first.ordinal()];const auto& z=graph1.fragments()[pair.second.ordinal()];if(a.material.value=="A"&&z.material.value=="A"){check(a.id!=z.id,"contact retains two independent actual scoped fragments");actual=true;}}check(actual,"actual A-A line/point contact occurrence is retained");
        if(point_contact){const auto& support=*shared(graph1).geometry.shared_support();check(support.isolated_boundary_points().size()==1,"B2D opening retains genuine isolated boundary point");auto query=take(support.query(point("0","0","0"),budget()));check(query.location==v::FacePointState::Boundary&&query.lowest_atom_dimension==0&&!query.overlay_vertices.empty(),"A-A point cannot be swallowed by ordinary B opening");bool incident=false;for(const auto& use:graph1.point_uses())if(use.assembled_occurrence&&coordinates(use.assembled_occurrence->record().source)==P3{0,0,0})incident|=use.assembled_occurrence->incident_occurrence_count()>0;check(incident,"isolated formal junction keeps actual donor-sector incident inventory");}
        validate_graph(graph1);
    }
}

void skeleton_relation_budget(){
    v::Input input;
    input.functions={{{"psi"},"1"}};
    input.materials={{"gas"}};
    input.rules={{{"open"},{"gas"},"psi>0"}};
    const auto definition=take(v::check(input));
    auto r=request();
    r.grid.edges={{{".5",".75","1"},{"0",".5","1"},{"0",".5","1"}}};
    // This box needs exactly this many published relations. Its original
    // directed edges already include their endpoints as trace parameters.
    r.limits.maximum_relations=7676;
    const auto bounded=take(v::build_material_topology(definition,r));
    check(bounded.snapshot.has_value(),"repeated original endpoint contacts must leave enough quota for the complete box");
    const auto& h=*bounded.snapshot;
    check(h.cells().size()==8&&h.fragments().size()==8&&h.faces().size()==36&&h.features().size()==81&&
        h.edge_uses().size()==144&&h.point_uses().size()==144&&h.incidences().size()==48,
        "tight trace handling retains every actual face and directed low-dimensional use");
    std::size_t edge_hits=0;
    for(const auto& feature:h.features())if(feature.dimension==1){
        const auto* support=feature.geometry.assembled_support();
        check(support!=nullptr,"each formal edge has assembled finite support");
        const auto hit=take(support->query(point("3/4","1/2","1/4"),budget()));
        if(!hit.hit)continue;
        ++edge_hits;
        check(!hit.boundary&&feature.fragments.size()==4,"shared interior edge keeps its four incident true volumes");
        std::set<std::array<std::int64_t,3>> owners;
        for(const auto& id:feature.fragments){
            const auto* fragment=take(h.fragment(id));
            const auto& cell=take(h.cell(fragment->cell))->cell;
            check(cell.grid==r.grid.id&&cell.version==r.grid.version&&cell.layer.ml==r.grid.layer.ml&&cell.layer.mg==r.grid.layer.mg,
                "edge fragment resolves in the physical host and layer");
            owners.insert(cell.index);
        }
        const std::set<std::array<std::int64_t,3>> expected{{0,0,0},{0,1,0},{1,0,0},{1,1,0}};
        check(owners==expected,"the four typed fragments belong to the actual cells around the lower edge");
    }
    check(edge_hits==1,"the shared interior edge remains one physical feature");
    --r.limits.maximum_relations;
    const auto exhausted=take(v::build_material_topology(definition,r));
    check(!exhausted.snapshot&&!exhausted.failures.empty()&&
        exhausted.failures.front().diagnostics.front().code=="TOPOLOGY_RELATION_BUDGET",
        "one fewer real publication relation must still stop without a partial graph");
}
void carrier_capacity(){
    const auto capacity=std::vector<d::MulticellCell>{}.max_size();
    d::require_grid_storage<d::MulticellCell>(capacity,"test cells");
    bool rejected=false;
    try{d::require_grid_storage<d::MulticellCell>(capacity+1,"test cells");}
    catch(const d::Failure& e){rejected=e.diagnostic.code=="TOPOLOGY_STORAGE_BUDGET";}
    check(rejected,"reject unaddressable tables before resizing, even if the cell product fits");
    auto r=request();
    r.grid.first_cell={-12,7,4};
    auto& x=r.grid.edges[0];x.clear();
    for(int i=0;i<=4097;++i)x.push_back(std::to_string(i));
    auto def=take(v::check(pair("-1","M","M")));
    d::AnalysisWork layout{r.budget,{}};
    auto grid=take(d::shared_face_grid_with_work(r.grid,layout));
    check(grid.cell_count==4097&&grid.face_count==5*4097+1,"physical axis count is independent of construction limits");
    const auto stopped=take(v::build_material_topology(def,r));
    check(!stopped.snapshot&&stopped.failures.size()==1&&
        stopped.failures[0].kind==v::ImplicitTopologyFailureKind::BudgetExhausted&&
        stopped.failures[0].diagnostics.at(0).code=="TOPOLOGY_CELL_BUDGET",
        "the explicit cell budget applies before material dispatch");

    // Only two adjacent cells are active in this large host window.
    for(int a=0;a<3;++a){
        auto& knots=r.grid.edges[a];knots.clear();
        for(int i=0;i<=(a?16:17);++i)knots.push_back(std::to_string(i));
    }
    r.limits.maximum_cells=2;
    d::AnalysisWork sparse{r.budget,{}};
    auto partial=take(d::material_topology_active_cells_with_work(def,r,{{3,7,4},{4,7,4}},sparse));
    check(partial.snapshot&&partial.snapshot->cells().size()==2&&
        roles(*partial.snapshot,g::FaceRole::OrdinaryChannel)==1,"two active donors share one actual face");
    r.grid.first_cell[0]=std::numeric_limits<std::int64_t>::max()-16;
    d::AnalysisWork overflow{r.budget,{}};
    auto invalid=d::shared_face_grid_with_work(r.grid,overflow);
    check(!invalid&&invalid.diagnostics.at(0).code=="SHARED_GRID_INDEX","reject overflow of the upper face index");
}

}
int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("expected one test name");
    const std::string name = argv[1];
    if (name == "triple") {
        triple();
    } else if (name == "contacts") {
        contacts();
    } else if (name == "openings") {
        openings();
        skeleton_relation_budget();
        carrier_capacity();
    } else throw std::runtime_error("unknown test: " + name);
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 19:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 19:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:33 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
