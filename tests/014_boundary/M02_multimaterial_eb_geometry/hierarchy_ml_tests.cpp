// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include "hierarchy_ml_detail.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <set>
#include <stdexcept>
#include <string_view>
#include <tuple>

namespace geometry=algoplasma::geometry;
namespace api=algoplasma::geometry::implicit;
namespace detail=api::detail;
namespace {
using Index=std::array<std::int64_t,3>;
using Q=detail::geometry_internal::Q;
unsigned checks=0;
void expect(bool condition,const char* message) {
    ++checks;
    if(!condition)throw std::runtime_error(message);
}
template<class T>T take(geometry::Result<T> result) {
    if(!result){
        const auto& diag=result.diagnostics.front();
        throw std::runtime_error(diag.code+" "+diag.location+" "+diag.message);
    }
    return std::move(*result.value);
}
api::MaterialTopologyOptions options() {
    api::MaterialTopologyOptions o;
    o.version="static-ml";
    o.geometry_version="same-physical-source";
    o.budget.maximum_nodes=268'435'456;
    o.budget.maximum_records=536'870'912;
    o.budget.maximum_comparisons=134'217'728;
    o.budget.maximum_evaluations=33'554'432;
    o.budget.maximum_traces=262144;
    o.budget.maximum_location_calls=16'777'216;
    o.budget.line.maximum_refinement_steps=256;
    return o;
}
api::CheckedDefinition definition(bool oblique) {
    api::Input in;
    in.functions={{{"contrast"},oblique?"y+z-0.75":"y-0.375"}};
    in.materials={{"lower"},{"upper"}};
    in.rules={{{"negative"},{"lower"},"contrast<0"},{{"positive"},{"upper"},"contrast>0"}};
    return take(api::check(std::move(in)));
}
struct Fixture {
    api::CartesianGrid3 coarse{"coarse","coarse-v1",{},
        {{{"0","1","2"},{"0","1"},{"0","1"}}},{9,-5,4},false,false};
    api::CartesianGrid3 fine{"fine","fine-v2",{1,0},
        {{{"-.5","0",".5","1","1.5"},{"0",".5","1"},{"0",".5","1"}}},{-4,8,13},false,true};
    std::vector<Index> covered{{9,-5,4}};
    std::vector<api::GridCellRange> direct{{{10,-5,4},{11,-4,5}}};
    api::StaticMLLayoutView view()const{return {coarse,fine,{{-3,8,13},{-1,10,15}},{2,2,2},covered,direct};}
};
void layout_failure_controls() {
    Fixture f;
    auto grid=f.view();
    std::vector<api::FineCellPresence> valid;
    for(auto x=-3;x<-1;++x)for(auto y=8;y<10;++y)for(auto z=13;z<15;++z)
        valid.push_back({{x,y,z},true});
    valid.push_back({{-4,8,13},false});
    grid.fine_inventory=&valid;
    const auto d=definition(false);
    valid.front().effective=false;
    const auto ghost=api::build_ml_material_topology(d,grid,options());
    expect(!ghost&&ghost.diagnostics.front().code=="ML_CHILD_MISSING"&&
        ghost.diagnostics.front().location.find("/-3/8/13")!=std::string::npos,"ghost cannot provide a missing covered fine cell");
    valid.erase(valid.begin());
    const auto missing=api::build_ml_material_topology(d,grid,options());
    expect(!missing&&missing.diagnostics.front().code=="ML_CHILD_MISSING","exterior allocation does not imply effective child");
    auto cropped=f.view();
    cropped.fine_valid.upper[2]=14;
    const auto crop=api::build_ml_material_topology(d,cropped,options());
    expect(!crop&&crop.diagnostics.front().code=="ML_CHILD_MISSING","fine valid trim cannot leave half a parent");
}
const api::HierarchyFragmentRecord& fragment(const api::MLMaterialTopology& graph,const api::HierarchyFragmentAddress& address) {
    return *take((address.layer.ml?graph.fine():graph.coarse()).fragment(address.fragment));
}
void wrong_join_controls(const api::MLMaterialTopology& graph) {
    detail::MLInterfaceJoin valid{0,Q(1),{{{{Q(0),Q(0)}},{{Q(1),Q(1)}}}},"mutated actual interface",{},{}};
    std::array<std::set<std::pair<std::size_t,std::size_t>>,2> seen;
    for(const auto& row:graph.interface_pieces())for(std::size_t s=0;s<2;++s){
        const auto& side=row.sides[s];
        if(!seen[s].insert({side.original_face.ordinal(),side.donor.index()}).second)continue;
        (s?valid.fine:valid.coarse).push_back({side,fragment(graph,side.active).material});
    }
    const auto failure=[&](auto mutate,const char* expected){
        auto changed=valid;
        mutate(changed);
        detail::AnalysisWork work{options().budget,{}};
        detail::AnalysisScope scope(work);
        detail::geometry_internal::Ledger ledger(work);
        try { (void)detail::join_ml_interface(changed,ledger.w); }
        catch(const detail::Failure& ex){expect(ex.diagnostic.code==expected,expected);return;}
        throw std::runtime_error(std::string("accepted actual malformed splice "+std::string(expected)));
    };
    failure([](auto& j){j.fine.pop_back();},"ML_INTERFACE_COVERAGE");
    failure([](auto& j){j.fine.push_back(j.fine[0]);},"ML_INTERFACE_OVERLAP");
    failure([](auto& j){j.fine[0].material={"other"};},"ML_INTERFACE_MATERIAL");
    failure([](auto& j){j.fine[0].side.sigma*=-1;},"ML_INTERFACE_DIRECTION");
    failure([](auto& j){
        const auto material=j.coarse[0].material;
        j.coarse.erase(j.coarse.begin());
        j.fine.erase(std::remove_if(j.fine.begin(),j.fine.end(),[&](const auto& f){return f.material==material;}),j.fine.end());
    },"ML_INTERFACE_COVERAGE");
    // The four positive-material fine apertures contain two with identical
    // area on opposite sides of z=1/2. Duplicate one exact donor to erase the
    // other without changing total area, count, material or side.
    std::vector<std::size_t> candidates;
    for(std::size_t i=0;i<valid.fine.size();++i){
        const auto& side=valid.fine[i].side;
        const auto& owner=fragment(graph,side.active);
        if(owner.material.value=="upper"&&graph.fine().cells()[owner.cell].key.index[1]==9)candidates.push_back(i);
    }
    expect(candidates.size()==2,"two actual equal-area donor pieces exist");
    failure([&](auto& j){j.fine[candidates[0]].side.donor=j.fine[candidates[1]].side.donor;},"ML_INTERFACE_OVERLAP");
}

void check_immediate_cartesian(const api::MLMaterialTopology& graph){
    const auto& coarse=graph.coarse();
    const auto& fine=graph.fine();
    using Sequence=std::vector<api::ExactPhysicalPoint>;
    std::size_t contributions=0;
    for(std::size_t row=0;row<coarse.faces().size();++row){
        const auto links=take(coarse.immediate_face_sources(row));
        if(coarse.faces()[row].ml_interface)contributions+=links.size();
        for(const auto& source:links){
            expect(source.face_row<fine.faces().size()&&source.source_to_face_sign==1,
                "Cartesian original references keep the shared original direction and valid immediate row");
            expect(!coarse.faces()[row].ml_interface||!take(fine.immediate_face_sources(source.face_row)).size(),
                "an active finest formal face has no finer source of its own");
        }
    }
    expect(contributions==graph.interface_pieces().size()&&!coarse.immediate_face_sources(coarse.faces().size()),
        "every Cartesian common contribution occurs once and unknown formal rows fail diagnostically");
    const auto bad_row=graph.intermediate_sources(graph.interface_pieces().size());
    expect(!bad_row&&bad_row.diagnostics.front().code=="HIERARCHY_INTERFACE_ADDRESS"&&!bad_row.diagnostics.front().location.empty(),
        "an intermediate-source query cannot address a row outside the owning hierarchy");
    for(std::size_t row=0;row<graph.interface_pieces().size();++row)
        expect(take(graph.intermediate_sources(row)).empty(),"two actual adjacent Cartesian hosts have no intermediate source");
    for(const auto& tile:graph.interface_pieces()){
        const auto links=take(coarse.immediate_face_sources(*tile.formal_faces[0]));
        const auto matches=[&](const auto& link){
            if(link.face_row!=*tile.formal_faces[1])return false;
            if(const auto* native=tile.geometry.native_support()){
                const auto* support=std::get_if<api::GeometricFaceRef>(&link.geometry);
                return support&&support->finite_support().same_owner(native->finite_support());
            }
            const auto* poly=std::get_if<Sequence>(&link.geometry);
            const auto* exact=tile.geometry.exact_polygon();
            return poly&&exact&&poly->size()==exact->size()&&std::equal(poly->begin(),poly->end(),exact->begin(),
                [](const auto& a,const auto& b){return a.coordinates==b.coordinates&&a.values==b.values;});
        };
        expect(std::any_of(links.begin(),links.end(),matches),"each true fine contribution retains its own bounded support at the right row");
    }
}

void actual_adjacent_layers(){
    Fixture f;
    f.coarse.layer={20,0};
    f.fine.layer={21,0};
    api::Input input;
    input.functions={{{"constant"},"1"}};
    input.materials={{"one"}};
    input.rules={{{"all"},{"one"},"constant>0"}};
    const auto def=take(api::check(std::move(input)));
    const auto graph=take(api::build_ml_material_topology(def,f.view(),options()));
    expect(graph.coarse().layer().ml==20&&graph.fine().layer().ml==21&&graph.interface_pieces().size()==4,
        "real nonzero adjacent hosts publish their own formal layers and all physical openings");
    check_immediate_cartesian(graph);
    for(std::size_t row=0;row<graph.interface_pieces().size();++row){
        const auto& piece=graph.interface_pieces()[row];
        expect(piece.sides[0].active.layer.ml==20&&piece.sides[1].active.layer.ml==21&&
            take(graph.opposite(row,piece.sides[0].active)).fragment==piece.sides[1].active.fragment,
            "each actual address and both directions retain their stated nonzero host layer");
        const auto& support=piece.geometry;
        const auto* polygon=support.exact_polygon();
        expect(polygon&&polygon->size()==4&&support.exact_polygon_area()&&*support.exact_polygon_area()=="1/4"&&
            !support.native_support(),"legacy ordinary piece exposes its certified rectangle without needing a native common face");
        std::array<Q,3> mean{},mid{};
        for(std::size_t a=0;a<mean.size();++a){
            for(const auto& vertex:*polygon)mean[a]+=Q(vertex.values[a]);
            mean[a]/=4;
            mid[a]=(Q(polygon->at(0).values[a])+Q(polygon->at(1).values[a]))/2;
        }
        const auto point=[](const std::array<Q,3>& p){
            api::ExactPhysicalPoint out{api::Coordinates::XYZ,{}};
            for(std::size_t i=0;i<p.size();++i){
                std::ostringstream text;
                text<<p[i];
                out.values[i]=text.str();
            }
            return out;
        };
        const auto inside=take(support.query(point(mean)));
        const auto side=take(support.query(point(mid)));
        const auto vertex=take(support.query(polygon->front()));
        expect(inside.location==api::FacePointState::Interior&&inside.lowest_atom_dimension==2&&
            side.location==api::FacePointState::Boundary&&side.lowest_atom_dimension==1&&
            vertex.location==api::FacePointState::Boundary&&vertex.lowest_atom_dimension==0,
            "exact polygon query distinguishes physical interior, edge, and vertex");
        auto outside=mean;
        outside[0]+=Q(1,1000000000);
        expect(take(support.query(point(outside))).outside_scope,"a nonzero normal displacement leaves the finite polygon");
        outside=mean;
        outside[1]+=2;
        expect(take(support.query(point(outside))).outside_scope,"coplanar points can leave the finite polygon");
        auto wrong_coordinates=point(mean);
        wrong_coordinates.coordinates=api::Coordinates::RPhiZ;
        expect(!support.query(wrong_coordinates),"Cartesian polygon rejects another coordinate system");
        api::AnalysisBudget small;
        small.maximum_records=1;
        const auto stopped=take(support.query(point(mean),small));
        expect(stopped.state==api::GeometryQueryState::Stopped&&!stopped.location&&
            stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","exact polygon query reports real exhausted work without returning an outside point");
    }
    f.fine.layer={22,0};
    const auto gap=api::build_ml_material_topology(def,f.view(),options());
    expect(!gap&&gap.diagnostics.front().code=="ML_GRID_LAYER"&&gap.diagnostics.front().location==f.fine.id,
        "the adjacent Cartesian entry rejects a real layer-number gap at its source");
}

void geometry_checks(bool oblique) {
    const auto graph=take(api::build_ml_material_topology(definition(oblique),Fixture{}.view(),options()));
    check_immediate_cartesian(graph);
    expect(graph.coarse().cells().size()==2&&graph.fine().cells().size()==8&&graph.coarse().fragments().size()==4,
        "full coarse layer and effective fine block publish actual fragment tables");
    expect(graph.coarse().cells()[0].covered&&!graph.coarse().cells()[1].covered&&graph.coarse().source()!=nullptr,
        "covered coarse cell inherits, uncovered coarse cell is directly parsed");
    std::size_t opened=0;
    for(const auto& face:graph.coarse().faces())if(face.ml_interface){
        ++opened;
        expect(face.role==geometry::FaceRole::OrdinaryChannel&&face.sides[0].fragment&&face.sides[1].fragment,
            "coarse inherited and direct body share the actual coarse opening");
        const auto& left=*take(graph.coarse().fragment(*face.sides[0].fragment));
        const auto& right=*take(graph.coarse().fragment(*face.sides[1].fragment));
        expect(graph.coarse().cells()[left.cell].covered&&!graph.coarse().cells()[right.cell].covered
            &&left.material==right.material&&face.sides[0].sigma==-face.sides[1].sigma,
            "coarse-layer interface connects material peers with proper signed incidence");
    }
    expect(opened==2&&graph.interface_pieces().size()==(oblique?7u:6u),"both original patterns restore their true fine and coarse aperture counts");
    std::array<std::array<Q,2>,4> areas;
    for(std::size_t i=0;i<graph.interface_pieces().size();++i){
        const auto& face=graph.interface_pieces()[i];
        const auto& coarse=fragment(graph,face.sides[0].active);
        const auto& fine=fragment(graph,face.sides[1].active);
        expect(coarse.material==fine.material&&face.sides[0].sigma==-1&&face.sides[1].sigma==1&&
            face.role==geometry::FaceRole::OrdinaryChannel,"each fine piece joins two live body sides");
        const auto& cell=graph.fine().cells()[fine.cell].key.index;
        const auto tile=static_cast<std::size_t>(2*(cell[2]-13)+cell[1]-8);
        const auto material=fine.material.value=="lower"?0u:1u;
        areas.at(tile)[material]+=Q(*face.geometry.exact_polygon_area());
        for(const auto& v:*face.geometry.exact_polygon())expect(v.values[0]=="1","common polygon lies on actual physical shared plane");
        for(std::size_t side=0;side<2;++side){
            const auto here=face.sides[side].active;
            const auto incidences=take(graph.interface_pieces(here));
            expect(std::find(incidences.begin(),incidences.end(),i)!=incidences.end(),"active reverse lookup is reciprocal");
            const auto other=take(graph.opposite(i,here));
            expect(other.fragment==face.sides[1-side].active.fragment&&other.layer.ml==1-here.layer.ml,
                "either active fragment visits the opposite real fragment");
        }
    }
    const std::array<std::array<Q,2>,4> horizontal={{{Q("3/16"),Q("1/16")},{Q(0),Q("1/4")},
        {Q("3/16"),Q("1/16")},{Q(0),Q("1/4")}}};
    const std::array<std::array<Q,2>,4> inclined={{{Q("7/32"),Q("1/32")},{Q("1/32"),Q("7/32")},
        {Q("1/32"),Q("7/32")},{Q(0),Q("1/4")}}};
    expect(areas==(oblique?inclined:horizontal),"each inherited background face matches its analytical material areas");
    for(const auto& id:graph.coarse().cells()[0].fragments)
        expect(!graph.interface_pieces({graph.coarse().layer(),id}),"covered fragment remains a provenance target");
    if(!oblique)wrong_join_controls(graph);
}

const api::ExactPhysicalPoint middle={api::Coordinates::XYZ,{{"1","1/2","1/2"}}};

void stack_checks(){
    api::Input input;
    input.functions={{{"f"},"1"}};
    input.materials={{"whole"}};
    input.rules={{{"present"},{"whole"},"f>0"}};
    const auto def=take(api::check(std::move(input)));
    auto opt=options();
    using Edges=std::vector<std::string>;
    const Edges unit{"0","1"};
    const Edges quarters{"0",".25",".5",".75","1"};
    const Edges eighths{"0",".125",".25",".375",".5",".625",".75",".875","1"};
    const std::vector<api::CartesianGrid3> grids{
        {"same host name","same version",{6,0},{{{"0",".5","1"},unit,unit}},{-5,7,2},false,false},
        {"same host name","same version",{7,0},{{{".5","1"},{"0",".5","1"},unit}},{8,-4,3},false,false},
        {"same host name","same version",{8,0},{{{".5","1"},quarters,unit}},{-1,9,4},false,false},
        {"same host name","same version",{9,0},{{{".5","1"},eighths,unit}},{4,15,-7},false,false},
    };
    std::array<std::vector<api::FineCellPresence>,3> points;
    std::vector<api::CartesianMLCoverageView> inventories;
    for(std::size_t k=0;k<points.size();++k){
        const auto& host=grids[k+1];
        for(std::size_t y=0;y+1<host.edges[1].size();++y){
            auto cell=host.first_cell;
            cell[1]+=static_cast<std::int64_t>(y);
            points[k].push_back({cell,true});
        }
        inventories.push_back({{1,2,1},points[k]});
    }
    auto proof=[&](){
        const auto h=take(api::build_ml_material_topology(def,grids,inventories,opt));
        expect(h.interface_pieces().size()==8,"four real hosts have eight active ordinary common pieces");
        expect(!h.level(5)&&!h.active_sources(10)&&!h.interface_sources(8)&&!h.intermediate_sources(8),
            "unknown actual layer and nonexistent common rows give errors");
        const auto* top=take(h.level(6));
        const auto* leaf=take(h.level(9));
        for(unsigned ml=6;ml<=9;++ml){
            const auto* level=take(h.level(ml));
            expect(level->layer().ml==ml&&level->cells().size()==(ml==6?2u:1u<<(ml-6)),"formal layer has the actual widened inventory");
            expect(take(h.active_sources(ml)).size()==(ml==6||ml==9?1u:0u),"proof slabs are never published as active original windows");
            const auto count=std::count_if(level->faces().begin(),level->faces().end(),[](const auto& face){return face.ml_interface;});
            expect(count==1<<(ml-6),"each original contact stays one connected logical opening at that layer");
            if(ml<9){
                expect(level->source()->identity_key()==take(h.level(ml+1))->identity_key(),"each formal layer owns its immediate actual finer layer");
                for(std::size_t row=0;row<level->faces().size();++row){
                    const auto& face=level->faces()[row];
                    const auto sources=take(level->immediate_face_sources(row));
                    std::set<std::size_t> child_rows;
                    for(const auto& source:sources){
                        expect(source.source_to_face_sign==1&&level->source()->faces().at(source.face_row).role==face.role,
                            "stored immediate rows are in range and keep the actual physical role and direction");
                        child_rows.insert(source.face_row);
                        if(!face.ml_interface)continue;
                        const auto& geometry=std::get<api::GeometricFaceRef>(source.geometry);
                        const auto* carrier=geometry.grid_face();
                        expect(carrier&&carrier->axis==0,"each immediate child contribution has a physical x face carrier");
                        const auto tile=carrier->tangent_index[0]-level->source()->cartesian_grid()->first_cell[1];
                        const auto cells=1<<(ml-5);
                        const api::ExactPhysicalPoint center{api::Coordinates::XYZ,
                            {"1/2",std::to_string(2*tile+1)+"/"+std::to_string(2*cells),"1/2"}};
                        const api::ExactPhysicalPoint between{api::Coordinates::XYZ,
                            {"1/2",std::to_string(tile+(tile%2==0))+"/"+std::to_string(cells),"1/2"}};
                        expect(take(geometry.query(center,opt.budget)).location==api::FacePointState::Interior,
                            "immediate support contains the center of its whole child even at a grandchild divider");
                        expect(take(geometry.query(between,opt.budget)).location==api::FacePointState::Boundary&&
                            take(face.geometry.query(between,opt.budget)).location==api::FacePointState::Interior,
                            "true child edge is inside its parent logical opening");
                    }
                    if(face.ml_interface)expect(sources.size()==2&&child_rows.size()==2,
                        "each complete formal aperture lists its two real immediate finer openings exactly once");
                }
            }
        }
        std::optional<std::size_t> first;
        for(std::size_t j=0;j<h.interface_pieces().size();++j){
            const auto& p=h.interface_pieces()[j];
            const auto sides=take(h.interface_sources(j));
            expect(p.role==geometry::FaceRole::OrdinaryChannel&&p.formal_faces[0]&&p.formal_faces[1]&&
                take(h.opposite(j,p.sides[0].active)).fragment==p.sides[1].active.fragment,"the actual face has two usable active endpoints");
            expect(sides[0].cell.layer.ml==6&&sides[1].cell.layer.ml==9&&
                take(sides[0].snapshot.incidence(sides[0].occurrence))->sigma==1&&
                take(sides[1].snapshot.incidence(sides[1].occurrence))->sigma==-1,"original active uses retain actual host and native outward signs");
            if(sides[1].cell.index[1]==15)first=j;
        }
        expect(first.has_value(),"true first leaf tile is addressable");
        const auto& piece=h.interface_pieces()[*first];
        const auto row=*piece.formal_faces[0];
        const auto immediate=take(top->immediate_face_sources(row));
        const auto trace=take(h.intermediate_sources(*first));
        expect(immediate.size()==2&&trace.size()==2&&!top->faces()[row].source_face,
            "one coarse ordinary face keeps two immediate contributions across four physical hosts");
        expect(take(leaf->immediate_face_sources(*piece.formal_faces[1])).empty(),"active leaf face has no fabricated child");
        for(std::size_t i=0;i<trace.size();++i){
            const auto& step=trace[i];
            const auto* level=take(h.level(static_cast<unsigned>(7+i)));
            const auto* body=take(level->fragment(step.inherited.fragment));
            expect(step.inherited.layer.ml==7+i&&body->children.size()==2&&body->roots.size()==(4u>>i)&&
                step.sides[0].cell.layer.ml==6&&step.sides[1].cell.layer.ml==7+i&&step.scope&&
                step.scope->exact_polygon()==piece.geometry.exact_polygon()&&step.scope->native_support()==piece.geometry.native_support(),
                "each intermediate records the actual inherited body and two independently owned sides");
            expect(!step.sides[0].snapshot.incidence(step.sides[1].occurrence)&&
                !step.sides[1].snapshot.incidence(step.sides[0].occurrence),"different original windows reject foreign occurrence identity");
        }
        auto budget=opt.budget;
        budget.maximum_evaluations=0;
        const api::CartesianGrid3 target{"same box MG","whole",{6,1},{{unit,unit,unit}},{0,0,0},false,false};
        const auto mg=take(api::coarsen_material_topology(*top,target,{{2,1,1},"whole",budget,{}}));
        expect(mg.fragments().size()==1&&mg.fragments().front().roots.size()==9&&mg.consumption().evaluations==0,
            "pure ordinary seam dissolves in the whole-domain MG with all nine native roots");
        const auto seam=api::ExactPhysicalPoint{api::Coordinates::XYZ,{"1/2","1/16","1/2"}};
        expect(take(mg.query(mg.fragments().front().id,seam,budget)).state==api::FragmentPointState::Interior,
            "internalized coarse/fine line is a bulk point in MG");
        return trace;
    }();
    const auto own=api::ExactPhysicalPoint{api::Coordinates::XYZ,{"1/2","1/16","1/2"}};
    const auto sibling=api::ExactPhysicalPoint{api::Coordinates::XYZ,{"1/2","3/16","1/2"}};
    for(const auto& step:proof){
        expect(take(step.geometry.query(own,opt.budget)).location==api::FacePointState::Interior&&
            take(step.geometry.query(sibling,opt.budget)).location==api::FacePointState::Interior,
            "detached intermediate proof covers both fine siblings");
        expect(take(step.scope->query(own,opt.budget)).location==api::FacePointState::Interior&&
            take(step.scope->query(sibling,opt.budget)).location==api::FacePointState::Outside,
            "detached final finite scope supports its own point and rejects the intermediate sibling");
        Q lower(1),upper(0);
        for(const auto& corner:*step.scope->exact_polygon()){
            const Q y(corner.values[1]);
            lower=std::min(lower,y);upper=std::max(upper,y);
        }
        expect(lower==Q(0)&&upper==Q(1,8)&&Q(own.values[1])>lower&&Q(own.values[1])<upper&&Q(sibling.values[1])>upper,
            "detached exact final scope excludes its adjacent same-material sibling");
        expect(take(step.sides[1].snapshot.incidence(step.sides[1].occurrence))->sigma==-1,
            "detached original proof still owns the actual native incidence");
    }
    points.back()[1].effective=false;
    const auto missing=api::build_ml_material_topology(def,grids,inventories,opt);
    expect(!missing&&missing.diagnostics.front().code=="ML_CHILD_MISSING", "a ghost cannot replace a real child of the active parent");
}

void ordered_opening_checks(bool tilted){
    // Two ordered graph surfaces make three connected strips on x=1/2.
    api::Input in;
    // When tilted, both x and z are strictly monotone, but only z has
    // interior roots on every fiber. The physical seam shifts by 1/32.
    const std::string drift=tilted?"-x/16":"";
    in.functions={{{"lower"},"z-1/4-y*y/8"+drift},{{"upper"},"z-5/8-y*y/8"+drift}};
    in.materials={{"A"},{"B"},{"C"}};
    in.rules={{{"low"},{"A"},"lower<0"},{{"middle"},{"B"},"lower>0&&upper<0"},{{"high"},{"C"},"upper>0"}};
    const auto def=take(api::check(std::move(in)));
    const std::vector<std::string> unit{"0","1"};
    const api::CartesianGrid3 coarse{"host","v",{4,0},{{{"0",".5","1"},unit,unit}},{3,-6,0},false,false};
    const api::CartesianGrid3 fine{"child","v",{5,0},{{{"0",".5"},{"0",".5","1"},unit}},{-5,9,0},false,false};
    const std::vector<Index> covered{coarse.first_cell};
    const std::vector<api::GridCellRange> direct{{{4,-6,0},{5,-5,1}}};
    const api::StaticMLLayoutView layout{coarse,fine,{fine.first_cell,{-4,11,1}},{1,2,1},covered,direct};
    const auto opt=options();
    const auto graph=take(api::build_ml_material_topology(def,layout,opt));
    check_immediate_cartesian(graph);
    expect(graph.interface_pieces().size()==6,"two full sets of three native strips");
    std::set<std::size_t> parents;
    for(const auto& piece:graph.interface_pieces()){
        const auto& child=*take(graph.fine().fragment(piece.sides[1].active.fragment));
        const auto& parent=*take(graph.coarse().fragment(piece.sides[0].active.fragment));
        const auto first=graph.fine().cells().at(child.cell).key.index[1]==9;
        const auto row=piece.formal_faces[0].value();
        parents.insert(row);
        expect(take(graph.coarse().immediate_face_sources(row)).size()==2&&
            piece.sides[0].sigma==-1&&piece.sides[1].sigma==1&&parent.material==child.material&&
            piece.role==geometry::FaceRole::OrdinaryChannel&&piece.geometry.native_support()&&
            !piece.geometry.exact_polygon()&&!piece.geometry.exact_polygon_area(),"signed strips retain exact finite support");
        // At each tile midpoint the true lower root lies 1/128 below its chord.
        for(int root=0;root<2;++root){
            const auto between=std::to_string((first?67:83)+96*root+(tilted?8:0))+"/256";
            const api::ExactPhysicalPoint point{api::Coordinates::XYZ,{"1/2",first?"1/4":"3/4",between}};
            const auto hit=child.material.value==(root?"C":"B");
            expect(take(piece.geometry.query(point,opt.budget)).location==
                (hit?api::FacePointState::Interior:api::FacePointState::Outside),"real opening between curve and chord");
        }
    }
    expect(parents.size()==3,"one logical opening per ordered strip");
    auto budget=opt.budget;budget.maximum_evaluations=0;
    const api::CartesianGrid3 target{"whole","v",{4,1},{{unit,unit,unit}},{0,0,0},false,false};
    const auto mg=take(api::coarsen_material_topology(graph.coarse(),target,{{2,1,1},"merge",budget,{}}));
    expect(mg.fragments().size()==3&&mg.internalized_source_faces().size()==3&&
        !mg.consumption().evaluations,"MG cancels only the three ordinary joins without source evaluation");
    for(const auto& f:mg.fragments())expect(f.roots.size()==3,"two fine roots and one direct root per connected strip");
}

void regular_same_body_openings(bool algebraic){
    api::Input input;
    input.functions={{{"channel"},algebraic?"z-1.25+4*(y-.5)^2+(x-.5)":"z-1.125+2*(y-.5)^2+(x-.5)^2"}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"lower"},{"below"},"channel<0"},{{"higher"},{"above"},"channel>0"}};
    const auto definition=take(api::check(std::move(input)));
    const api::CartesianGrid3 coarse{"same body coarse","chamber",{7,0},
        {{{"0",".5","1"},{"0","1"},{"0","1"}}},{12,-20,30},false,false};
    const api::CartesianGrid3 fine{"same body fine","tile",{8,0},
        {{{".5","1"},{"0","1"},{"0",".5","1"}}},{-5,9,-40},false,false};
    const std::vector<Index> covered{{13,-20,30}};
    const std::vector<api::GridCellRange> direct{{{12,-20,30},{13,-19,31}}};
    const std::vector<api::FineCellPresence> inventory{{{-5,9,-40},true},{{-5,9,-39},true}};
    const auto opt=options();
    const auto legacy=take(api::build_ml_material_topology(definition,{coarse,fine,{{-5,9,-40},{-4,10,-38}},
        {1,1,2},covered,direct},opt));
    const auto stack=take(api::build_ml_material_topology(definition,{coarse,fine},{{{1,1,2},inventory}},opt));
    const auto verify=[&](const auto& graph,const api::HierarchyLevel& base,const api::HierarchyLevel& finer){
        expect(graph.interface_pieces().size()==(algebraic?6u:4u),"both distinct curved wings and the two middle finite pieces are published");
        std::array<std::set<std::size_t>,2> bodies,faces;
        for(const auto& piece:graph.interface_pieces()){
            const auto left=take(base.fragment(piece.sides[0].active.fragment));
            const auto right=take(finer.fragment(piece.sides[1].active.fragment));
            if(left->material.value!="above")continue;
            const bool upper=finer.cells()[right->cell].key.index[2]>fine.first_cell[2];
            const auto z=upper?"7/8":"3/8";
            const std::array<api::ExactPhysicalPoint,2> wing{{
                {api::Coordinates::XYZ,{"1/2","1/64",z}},{api::Coordinates::XYZ,{"1/2","63/64",z}}}};
            const auto a=take(piece.geometry.query(wing[0],opt.budget)).location;
            const auto b=take(piece.geometry.query(wing[1],opt.budget)).location;
            expect((a==api::FacePointState::Interior&&b==api::FacePointState::Outside)||
                (b==api::FacePointState::Interior&&a==api::FacePointState::Outside),
                "each original finite wing excludes the other wing of the same material");
            const auto& formal=base.faces().at(*piece.formal_faces[0]);
            expect(take(formal.geometry.query(wing[0],opt.budget)).location==a&&take(formal.geometry.query(wing[1],opt.budget)).location==b,
                "the actual original coarse component matches the selected strict fine wing");
            for(std::size_t side=0;side<2;++side){
                const auto* area=piece.sides[side].donor.planar_area();
                expect(area&&area->backend()==(algebraic?api::AreaBackend::Algebraic:api::AreaBackend::Ordinary),
                    "the true wing retains its original native certificate backend");
                if(upper){
                    bodies[side].insert(piece.sides[side].active.fragment.ordinal());
                    faces[side].insert(piece.sides[side].original_face.ordinal());
                }
            }
        }
        expect(bodies[0].size()==(algebraic?2u:1u)&&bodies[1].size()==1&&faces[0].size()==2&&faces[1].size()==2,
            "two original fine apertures coexist on the same physical inward body");
        auto target=coarse;
        target.layer.mg=1;target.edges[0]={"0","1"};
        auto budget=opt.budget;budget.maximum_evaluations=0;
        const auto mg=take(api::coarsen_material_topology(base,target,{{2,1,1},"same body MG",budget,{}}));
        expect(mg.fragments().size()==2&&mg.consumption().evaluations==0,"MG inherits both actual bodies with zero original evaluations");
        for(const auto& fragment:mg.fragments())expect(fragment.roots.size()==(fragment.material.value=="above"?(algebraic?5u:4u):3u),
            "coarsening retains each same-body root once even when the body contributes two curved apertures");
    };
    verify(legacy,legacy.coarse(),legacy.fine());
    verify(stack,*take(stack.level(7)),*take(stack.level(8)));
}

void distinct_stack_checks(){
    api::Input input;
    input.functions={{{"positive"},"1"}};
    input.materials={{"gas"}};
    input.rules={{{"full"},{"gas"},"positive>0"}};
    const auto def=take(api::check(std::move(input)));
    const auto opt=options();
    const std::vector<std::string> unit{"0","1"};
    const std::vector<api::CartesianGrid3> grids{
        {"one mesh","same version",{20,0},{{{"0",".5","1"},unit,unit}},{-3,17,1},false,false},
        {"one mesh","same version",{21,0},{{{".5",".75","1"},{"0",".5","1"},unit}},{8,-11,-4},false,false},
        {"one mesh","same version",{22,0},{{{".75",".875","1"},{"0",".25",".5",".75","1"},unit}},{-21,31,7},false,false},
    };
    std::array<std::vector<api::FineCellPresence>,2> inventory;
    std::vector<api::CartesianMLCoverageView> coverage;
    for(std::size_t i=0;i<inventory.size();++i){
        const auto& host=grids[i+1];
        for(std::int64_t x=0;x<2;++x)for(std::size_t y=0;y+1<host.edges[1].size();++y){
            auto cell=host.first_cell;cell[0]+=x;cell[1]+=static_cast<std::int64_t>(y);
            inventory[i].push_back({cell,true});
        }
        coverage.push_back({{2,2,1},inventory[i]});
    }
    const auto h=take(api::build_ml_material_topology(def,grids,coverage,opt));
    std::array<const api::HierarchyLevel*,3> levels;
    std::array<std::string,3> native;
    for(unsigned rank=0;rank<3;++rank){
        levels[rank]=take(h.level(20+rank));
        const auto sources=take(h.active_sources(20+rank));
        expect(sources.size()==1&&sources.front().cells().size()==(rank==2?8u:1u<<rank)&&levels[rank]->cells().size()==(2u<<rank),
            "each host retains exactly its directly resolved window and its complete effective formal layer");
        native[rank]=sources.front().identity_key();
    }
    const auto& outer=levels[0]->fragments();
    const auto inherited=std::find_if(outer.begin(),outer.end(),[&](const auto& body){return levels[0]->cells()[body.cell].covered;});
    expect(inherited!=outer.end()&&inherited->children.size()==4&&inherited->roots.size()==10&&
        levels[0]->source()&&levels[0]->source()->identity_key()==levels[1]->identity_key(),
        "outer covered body comes from four real middle children and ten original roots");
    std::array<unsigned,2> counts{};
    std::array<Q,2> area{};
    std::array<std::vector<api::HierarchyFragmentId>,2> shared_bodies;
    for(std::size_t row=0;row<h.interface_pieces().size();++row){
        const auto& piece=h.interface_pieces()[row];
        const auto rank=piece.sides[0].active.layer.ml-20;
        expect(rank<2&&piece.sides[1].active.layer.ml==21+rank&&piece.role==geometry::FaceRole::OrdinaryChannel&&
            take(h.intermediate_sources(row)).empty()&&take(h.opposite(row,piece.sides[0].active)).fragment==piece.sides[1].active.fragment,
            "both distinct contacts join only their actual adjacent active hosts");
        const auto originals=take(h.interface_sources(row));
        for(unsigned side=0;side<2;++side){
            const auto& raw=originals[side];
            const auto occurrence=take(raw.snapshot.incidence(raw.occurrence));
            expect(raw.snapshot.identity_key()==native[rank+side]&&raw.cell.layer.ml==20+rank+side&&
                occurrence->sigma==(side?-1:1)&&raw.sigma==piece.sides[side].sigma,
                "forward and reverse middle uses share the true native snapshot and preserve each outward sign");
        }
        const auto id=piece.sides[1-rank].active.fragment;
        auto& bodies=shared_bodies[rank];
        if(std::find(bodies.begin(),bodies.end(),id)==bodies.end())bodies.push_back(id);
        expect(piece.formal_faces[0]&&piece.formal_faces[1],"each actual contact has a formal face at both adjacent levels");
        const auto& coarse=levels[rank]->faces().at(*piece.formal_faces[0]);
        const auto& fine=levels[rank+1]->faces().at(*piece.formal_faces[1]);
        expect(coarse.ml_interface&&fine.ml_interface,"artificial window ends turn into actual formal interfaces");
        const auto adjacent=take(levels[rank]->immediate_face_sources(*piece.formal_faces[0]));
        expect(adjacent.size()==2&&std::count_if(adjacent.begin(),adjacent.end(),[&](const auto& s){return s.face_row==*piece.formal_faces[1]&&s.source_to_face_sign==1;})==1,
            "each logical contact supplies the two complete immediately finer openings exactly once");
        ++counts[rank];area[rank]+=Q(*piece.geometry.exact_polygon_area());
    }
    expect(counts==std::array<unsigned,2>{2,4}&&area[0]==1&&area[1]==1&&shared_bodies[0].size()==2&&
        std::is_permutation(shared_bodies[0].begin(),shared_bodies[0].end(),shared_bodies[1].begin(),shared_bodies[1].end()),
        "two disjoint physical planes share the same two actual middle bodies with exact unit covers");
    auto budget=opt.budget;budget.maximum_evaluations=0;
    api::CartesianGrid3 target{"whole MG","same box",{20,1},{{unit,unit,unit}},{-9,4,11},false,false};
    const auto mg=take(api::coarsen_material_topology(*levels[0],target,{{2,1,1},"whole graph",budget,{}}));
    expect(mg.fragments().size()==1&&mg.fragments().front().roots.size()==11&&mg.consumption().evaluations==0,
        "whole-domain MG internalizes the true ordinary joins with all eleven roots and zero original evaluations");
    for(const auto* x:{"1/2","3/4"})
        expect(take(mg.query(mg.fragments().front().id,{api::Coordinates::XYZ,{x,"1/4","1/2"}},budget)).state==api::FragmentPointState::Interior,
            "former two-plane contacts are interior points in the complete MG component");
    target.layer={21,1};target.edges[0]={".5","1"};
    const auto open=api::coarsen_material_topology(*levels[1],target,{{2,2,1},"external coarse side",budget,{}});
    expect(!open&&open.diagnostics.front().code=="MG_SOURCE_OPEN_LAYER","middle layer alone keeps its real external owner");
    auto opposite_end=grids;
    opposite_end[2].edges[0]={".5",".625",".75"};
    const auto reflected=take(api::build_ml_material_topology(def,opposite_end,coverage,opt));
    std::array<unsigned,2> connections{};
    for(std::size_t row=0;row<reflected.interface_pieces().size();++row){
        const auto& piece=reflected.interface_pieces()[row];
        const auto rank=piece.sides[0].active.layer.ml-20;
        const auto source=take(reflected.intermediate_sources(row));
        expect(rank<2&&piece.sides[1].active.layer.ml==22&&piece.role==geometry::FaceRole::OrdinaryChannel&&
            source.size()==1-rank&&piece.sides[0].sigma==(rank?-1:1)&&piece.sides[1].sigma==-piece.sides[0].sigma,
            "opposite-end real openings reach the fine child across the actual active or inherited host");
        expect(take(take(reflected.level(20+rank))->fragment(piece.sides[0].active.fragment))->material.value=="gas"&&
            take(take(reflected.level(22))->fragment(piece.sides[1].active.fragment))->material.value=="gas",
            "reflected joins preserve both actual gas bodies");
        const auto* polygon=piece.geometry.exact_polygon();
        expect(polygon,"opposite-end joins have a finite exact polygon");
        for(const auto& vertex:*polygon)expect(Q(vertex.values[0])==(rank?Q(3,4):Q(1,2)),
            "opposite-end pieces stay on the expected physical plane");
        ++connections[rank];
    }
    expect(connections==std::array<unsigned,2>{4,4},"reflected middle block has four openings at each true plane");
    target.layer={20,1};target.edges[0]=unit;
    const auto combined=take(api::coarsen_material_topology(*take(reflected.level(20)),target,{{2,1,1},"whole opposite graph",budget,{}}));
    expect(combined.fragments().size()==1&&combined.fragments().front().roots.size()==11&&combined.consumption().evaluations==0,
        "reflected whole-domain inheritance retains eleven real active roots");
    inventory[1].front().effective=false;
    const auto incomplete=api::build_ml_material_topology(def,opposite_end,coverage,opt);
    expect(!incomplete&&incomplete.diagnostics.front().code=="ML_CHILD_MISSING"&&
        incomplete.diagnostics.front().location.find("/-21/31/7")!=std::string::npos,"opposite-end coverage requires its actual missing child");
}
void grouped_stack_checks(bool distinct_first){
    api::Input input;
    input.functions={{{"positive"},"1"}};
    input.materials={{"gas"}};
    input.rules={{{"full"},{"gas"},"positive>0"}};
    const auto def=take(api::check(std::move(input)));
    const auto opt=options();
    using Edges=std::vector<std::string>;
    const Edges unit{"0","1"};
    const auto middle=distinct_first?1u:2u;
    const std::vector<api::CartesianGrid3> grids{
        {"same host", "physical v1", {40,0}, {{{"0",".5","1"},unit,unit}}, {-4,23,9},false,false},
        {"same host", "physical v1", {41,0}, {{{".5",".75","1"},{"0",".5","1"},unit}}, {8,-11,-4},false,false},
        {"same host", "physical v1", {42,0}, {{distinct_first?Edges{".75","1"}:Edges{".5",".75","1"},{"0",".25",".5",".75","1"},unit}}, {-3,-17,13},false,false},
        {"same host", "physical v1", {43,0}, {{{".75","1"},{"0",".125",".25",".375",".5",".625",".75",".875","1"},unit}}, {17,31,-7},false,false},
    };
    std::array<std::vector<api::FineCellPresence>,3> inventory;
    std::vector<api::CartesianMLCoverageView> coverage;
    for(std::size_t i=0;i<inventory.size();++i){
        const auto& g=grids[i+1];
        for(std::size_t x=0;x+1<g.edges[0].size();++x)for(std::size_t y=0;y+1<g.edges[1].size();++y){
            auto cell=g.first_cell;cell[0]+=static_cast<std::int64_t>(x);cell[1]+=static_cast<std::int64_t>(y);
            inventory[i].push_back({cell,true});
        }
        coverage.push_back({{i?1u:2u,2,1},inventory[i]});
    }
    const auto h=take(api::build_ml_material_topology(def,grids,coverage,opt));
    std::array<const api::HierarchyLevel*,4> levels;
    std::array<std::string,4> native;
    for(unsigned rank=0;rank<4;++rank){
        const auto* level=take(h.level(40+rank));
        levels[rank]=level;
        const auto active=take(h.active_sources(40+rank));
        const auto active_here=rank==0||rank==middle||rank==3;
        expect(active.size()==(active_here?1u:0u),"only truly direct windows have native activity");
        if(active_here)native[rank]=active.front().identity_key();
        if(rank==3)continue;
        for(std::size_t row=0;row<level->faces().size();++row){
            const auto& face=level->faces()[row];
            const auto immediate=take(level->immediate_face_sources(row));
            for(const auto& source:immediate){
                const auto& child=level->source()->faces().at(source.face_row);
                expect(source.source_to_face_sign==1&&child.role==face.role&&
                    (face.ml_interface||child.original_face==face.original_face),
                    "row compaction preserves the true retained immediate source on and off the interfaces");
            }
        }
        for(const auto row:level->internalized_source_faces())expect(level->source()->faces().at(row).role==geometry::FaceRole::OrdinaryChannel,
            "the internalized-source row still refers to the original ordinary opening after compaction");
    }
    std::array<unsigned,2> counts{};
    std::array<Q,2> area{};
    std::array<std::vector<api::HierarchyFragmentId>,2> middle_bodies;
    for(std::size_t row=0;row<h.interface_pieces().size();++row){
        const auto& p=h.interface_pieces()[row];
        const auto rank=p.sides[0].active.layer.ml-40;
        const auto target=p.sides[1].active.layer.ml-40;
        const auto cut=rank!=0;
        expect((rank==0||rank==middle)&&target==(cut?3:middle)&&p.role==geometry::FaceRole::OrdinaryChannel&&p.formal_faces[0]&&p.formal_faces[1],
            "the physical pieces publish the true active ends for each group exactly once");
        const auto originals=take(h.interface_sources(row));
        expect(originals[0].snapshot.identity_key()==native[rank]&&originals[1].snapshot.identity_key()==native[target]&&
            take(h.opposite(row,p.sides[1].active)).fragment==p.sides[0].active.fragment,
            "both groups use the same directly resolved middle window and return their actual opposites");
        const auto id=p.sides[cut?0:1].active.fragment;
        auto& bodies=middle_bodies[cut];
        if(std::find(bodies.begin(),bodies.end(),id)==bodies.end())bodies.push_back(id);
        const auto trace=take(h.intermediate_sources(row));
        expect(trace.size()==target-rank-1,"only physically crossed same-plane ranks supply intermediate evidence");
        if(!trace.empty()){
            const auto& step=trace.front();
            expect(step.inherited.layer.ml==41+rank&&step.sides[0].snapshot.identity_key()==native[rank]&&
                step.sides[1].cell.layer.ml==41+rank&&step.scope&&step.scope->exact_polygon()&&step.scope->exact_polygon()->size()==p.geometry.exact_polygon()->size()&&
                take(levels[rank+1]->fragment(step.inherited.fragment))->children.size()>0,
                "the skipped host gives its own finite raw proof and actual inherited body");
        }
        const auto& coarse=levels[rank]->faces().at(*p.formal_faces[0]);
        const auto& fine=levels[target]->faces().at(*p.formal_faces[1]);
        expect(coarse.ml_interface&&fine.ml_interface&&take(levels[rank]->immediate_face_sources(*p.formal_faces[0])).size()==2,
            "the true grouped contact keeps one logical parent with both complete immediate child openings");
        for(const auto& corner:*p.geometry.exact_polygon())expect(Q(corner.values[0])==(cut?Q(3,4):Q(1,2)),"each bounded occurrence has its physical plane");
        ++counts[cut];area[cut]+=Q(*p.geometry.exact_polygon_area());
    }
    expect(counts==std::array<unsigned,2>{1u<<middle,8}&&area[0]==1&&area[1]==1&&
        middle_bodies[0].size()==(1u<<middle)&&std::is_permutation(middle_bodies[0].begin(),middle_bodies[0].end(),middle_bodies[1].begin(),middle_bodies[1].end()),
        "each true plane is covered once and both planes reach the same active middle fragments");
    auto budget=opt.budget;budget.maximum_evaluations=0;
    const api::CartesianGrid3 target{"whole MG","physical v1",{40,1},{{unit,unit,unit}},{-1,2,-3},false,false};
    const auto mg=take(api::coarsen_material_topology(*levels[0],target,{{2,1,1},"all active roots",budget,{}}));
    expect(mg.fragments().size()==1&&mg.fragments().front().roots.size()==9+(1u<<middle)&&mg.consumption().evaluations==0,
        "whole-domain MG preserves every directly resolved root across both groups without reevaluation");
    for(const auto* x:{"1/2","3/4"})expect(take(mg.query(mg.fragments().front().id,{api::Coordinates::XYZ,{x,"1/16","1/2"}},budget)).state==api::FragmentPointState::Interior,
        "both removed ordinary contacts are actual interiors after total-domain MG");
    if(distinct_first){
        auto illegal=grids;
        illegal[2].edges[0]={".5",".75"};
        const auto wrong=api::build_ml_material_topology(def,illegal,coverage,opt);
        expect(!wrong&&wrong.diagnostics.front().code=="ML_CHILD_ALIGNMENT"&&
            wrong.diagnostics.front().location=="same host/axis/0/edge/18",
            "the finest endpoint outside the actual covered middle host is rejected at its physical grid edge");
    }
}
api::CheckedDefinition block_definition(bool layered){
    api::Input input;
    input.functions={{{"height"},layered?"z-.375":"1"}};
    input.materials={{"top"}};
    input.rules={{{"positive"},{"top"},"height>0"}};
    if(layered){
        input.materials.push_back({"bottom"});
        input.rules.push_back({{"negative"},{"bottom"},"height<0"});
    }
    return take(api::check(std::move(input)));
}

std::vector<api::FineCellPresence> block_cells(const api::CartesianGrid3& grid){
    std::vector<api::FineCellPresence> cells;
    for(std::size_t x=0;x+1<grid.edges[0].size();++x)
        for(std::size_t y=0;y+1<grid.edges[1].size();++y)
            for(std::size_t z=0;z+1<grid.edges[2].size();++z)
                cells.push_back({{grid.first_cell[0]+static_cast<std::int64_t>(x),
                    grid.first_cell[1]+static_cast<std::int64_t>(y),grid.first_cell[2]+static_cast<std::int64_t>(z)},true});
    return cells;
}

void interior_host_checks(bool layered,bool cube){
    const std::vector<std::string> unit{"0","1"},wide{"0","1","2","3"},middle{"1","1.5","2"};
    const std::vector<std::string> unequal{"1","1.25","2"};
    const api::CartesianGrid3 coarse{"blocks","physical",{11,0},{{wide,wide,cube?wide:unit}},{-8,13,5},false,false};
    const api::CartesianGrid3 fine{"blocks","physical",{12,0},{{middle,cube?unequal:middle,cube?middle:unit}},{24,-9,-4},false,false};
    const std::array<std::size_t,3> ratio{2,2,cube?2u:1u};
    const std::vector<Q> halves{Q(1),Q(3,2),Q(2)};
    const std::array<std::vector<Q>,3> knots{halves,cube?std::vector<Q>{Q(1),Q(5,4),Q(2)}:halves,
        cube?halves:std::vector<Q>{Q(0),Q(1)}};
    const Index parent{-7,14,cube?6:5};
    const auto opt=options();
    api::NormalQueryRequest normal_request;
    normal_request.budget=opt.budget;
    const auto model=block_definition(layered);
    const auto h=[&]{
        const auto rows=block_cells(fine);
        return take(api::build_ml_material_topology(model,{coarse,fine},{{ratio,rows}},opt));
    }();
    const std::array<const api::HierarchyLevel*,2> levels{take(h.level(11)),take(h.level(12))};
    const std::array<std::vector<api::ImplicitTopologySnapshot>,2> windows{take(h.active_sources(11)),take(h.active_sources(12))};
    const auto active=cube?34:12;
    const auto materials=layered?2:1;
    expect(windows[0].size()==1&&windows[1].size()==1&&
        windows[0][0].fragments().size()+windows[1][0].fragments().size()==static_cast<std::size_t>(active*materials),
        "interior complement and fine window own precisely the active original volumes");
    expect(std::count_if(levels[0]->cells().begin(),levels[0]->cells().end(),[](const auto& cell){return cell.covered;})==1&&
        levels[0]->source()->identity_key()==levels[1]->identity_key(),"exactly the real central parent inherits the formal fine layer");
    using FaceKey=std::tuple<Index,int,int,std::string>;
    std::set<FaceKey> remaining;
    for(const auto& row:block_cells(fine))for(int axis=0;axis<(cube?3:2);++axis){
        const auto sigma=row.index[axis]==fine.first_cell[axis]?-1:1;
        remaining.emplace(row.index,axis,sigma,"top");
        if(layered)remaining.emplace(row.index,axis,sigma,"bottom");
    }
    const auto token=[](const Q& q){std::ostringstream out;out<<q;return out.str();};
    std::array<Q,2> area{Q(0),Q(0)};
    for(std::size_t i=0;i<h.interface_pieces().size();++i){
        const auto& p=h.interface_pieces()[i];
        const auto origins=take(h.interface_sources(i));
        const auto* support=p.geometry.native_support();
        const auto* use=take(origins[1].snapshot.incidence(origins[1].occurrence));
        const auto* carrier=take(origins[1].snapshot.face(use->face))->geometry.grid_face();
        expect(carrier&&carrier->axis>=0&&carrier->axis<3&&p.role==geometry::FaceRole::OrdinaryChannel,
            "each common ordinary tile belongs to an actual native grid plane");
        const auto axis=carrier->axis;
        const auto sigma=p.sides[1].sigma;
        const auto fine_cell=origins[1].cell.index;
        const auto coarse_body=take(levels[0]->fragment(p.sides[0].active.fragment));
        const auto& material=coarse_body->material.value;
        const bool bottom=material=="bottom";
        expect(remaining.erase({fine_cell,axis,sigma,material})==1&&p.sides[0].sigma==-sigma&&
            take(h.intermediate_sources(i)).empty(),"every actual tile and phase occurs once with opposite grid signs");
        auto direct=parent;
        direct[axis]+=sigma;
        expect(origins[0].cell.index==direct,"the active coarse endpoint is the actual outside neighbor");
        std::array<Q,3> lo,hi;
        for(int a=0;a<3;++a){
            const auto k=static_cast<std::size_t>(fine_cell[a]-fine.first_cell[a]);
            lo[a]=knots[a].at(k);hi[a]=knots[a].at(k+1);
        }
        lo[axis]=hi[axis]=sigma>0?hi[axis]:lo[axis];
        if(layered)(bottom?hi[2]:lo[2])=Q(3,8);
        const auto u=(axis+1)%3,v=(axis+2)%3;
        std::set<std::array<Q,3>> expected;
        for(const auto& a:{lo[u],hi[u]})for(const auto& b:{lo[v],hi[v]}){
            auto point=lo;
            point[u]=a;point[v]=b;
            expected.insert(point);
        }
        const auto* polygon=p.geometry.exact_polygon();
        expect(polygon&&polygon->size()==4&&p.geometry.exact_polygon_area(),"true planar opening has four exact corners and area");
        std::set<std::array<Q,3>> actual;
        for(const auto& corner:*polygon)actual.insert({Q(corner.values[0]),Q(corner.values[1]),Q(corner.values[2])});
        const Q size=(hi[u]-lo[u])*(hi[v]-lo[v]);
        expect(actual==expected&&Q(*p.geometry.exact_polygon_area())==size,"finite support agrees corner by corner and tile by tile");
        area[bottom]+=size;
        api::ExactPhysicalPoint midpoint{api::Coordinates::XYZ,{}};
        for(int a=0;a<3;++a)midpoint.values[a]=token((lo[a]+hi[a])/2);
        auto outside=midpoint;
        outside.values[u]=token(hi[u]+1);
        expect(take(p.geometry.query(midpoint,opt.budget)).location==api::FacePointState::Interior&&
            take(p.geometry.query(outside,opt.budget)).location==api::FacePointState::Outside,"finite common support accepts its interior and rejects a point beyond the tile");
        for(unsigned s=0;s<2;++s){
            const auto& side=p.sides[s];
            const auto& origin=origins[s];
            const auto* use=take(origin.snapshot.incidence(origin.occurrence));
            const auto* root=take(origin.snapshot.fragment(use->fragment));
            const auto* native=take(origin.snapshot.face(use->face));
            const auto* body=take(levels[s]->fragment(side.active.fragment));
            const auto neighbor=take(h.opposite(i,side.active));
            const auto& physical=levels[s]->cells().at(body->cell).key;
            expect(origin.snapshot.identity_key()==windows[s][0].identity_key()&&origin.cell.grid==physical.grid&&
                origin.cell.version==physical.version&&origin.cell.layer.ml==levels[s]->layer().ml&&origin.cell.index==physical.index&&
                take(origin.snapshot.cell(root->cell))->cell.index==physical.index&&body->roots.size()==1&&body->roots.front().fragment==root->id&&
                use->face==side.original_face&&native->sides[use->side].fragment==root->id&&origin.sigma==side.sigma&&use->sigma==side.sigma&&
                neighbor.layer.ml==p.sides[1-s].active.layer.ml&&neighbor.fragment==p.sides[1-s].active.fragment&&root->material==coarse_body->material,
                "owned actual incidence, original fragment, physical host cell and reciprocal endpoint agree");
            const auto& formal=levels[s]->faces().at(*p.formal_faces[s]);
            const auto slot=formal.sides[0].fragment==side.active.fragment?0u:1u;
            const auto normal=take(formal.outward_normals(slot,midpoint,normal_request));
            const auto native_normal=take(origin.snapshot.outward_normals(use->id,midpoint,normal_request));
            api::ExactVector3 ray{"0","0","0"};
            ray[axis]=std::to_string(side.sigma);
            const auto has_ray=[&](const auto& selected){
                return selected.state==api::GeometryQueryState::Complete&&selected.sigma==side.sigma&&
                    !selected.finite_normals.empty()&&std::all_of(selected.finite_normals.begin(),selected.finite_normals.end(),
                        [&](const auto& value){return value.normal.exact_ray==ray;});
            };
            expect(formal.ml_interface&&formal.sides[slot].fragment==side.active.fragment&&formal.sides[1-slot].fragment&&
                has_ray(normal)&&has_ray(native_normal)&&formal.direction.axis==axis,
                "formal and original outward normals agree on the actual host axis");
        }
        const auto links=take(levels[0]->immediate_face_sources(*p.formal_faces[0]));
        expect(std::count_if(links.begin(),links.end(),[&](const auto& link){
            if(link.face_row!=*p.formal_faces[1]||link.source_to_face_sign!=1)return false;
            if(const auto* native=std::get_if<api::GeometricFaceRef>(&link.geometry))
                return support&&native->finite_support().same_owner(support->finite_support());
            const auto& vertices=std::get<std::vector<api::ExactPhysicalPoint>>(link.geometry);
            return std::equal(vertices.begin(),vertices.end(),polygon->begin(),polygon->end(),[](const auto& a,const auto& b){
                return a.values==b.values;
            });
        })==1,"the formal coarse face retains each immediately finer finite contribution once");
    }
    expect(remaining.empty()&&area==(layered?std::array<Q,2>{Q(5,2),Q(3,2)}:std::array<Q,2>{Q(cube?6:4),Q(0)}),
        "the full interior shell has exactly the expected material areas");
    auto target=coarse;
    target.layer.mg=1;
    target.edges={{{"0","3"},{"0","3"},cube?std::vector<std::string>{"0","3"}:unit}};
    auto zero=opt.budget;zero.maximum_evaluations=0;
    const auto mg=take(api::coarsen_material_topology(*levels[0],target,{{3,3,cube?3u:1u},"whole blocks",zero,opt.limits}));
    expect(mg.fragments().size()==static_cast<std::size_t>(materials)&&mg.consumption().evaluations==0,
        "whole-domain MG keeps each connected material without reevaluating the source");
    for(const auto& body:mg.fragments()){
        std::set<std::pair<std::string,std::size_t>> expected_roots,actual_roots;
        for(const auto& list:windows)for(const auto& window:list)for(const auto& root:window.fragments())
            if(root.material==body.material)expected_roots.emplace(window.identity_key(),root.id.ordinal());
        for(const auto& root:body.roots)actual_roots.emplace(*root.fragment.namespace_key(),root.fragment.ordinal());
        expect(body.roots.size()==static_cast<std::size_t>(active)&&actual_roots==expected_roots,
            "MG retains the exact identifiers of all and only the active original volumes");
    }
    if(layered||cube)return;
    const auto replay=[&](const auto& rows,const auto& grid,const auto& refinement,const auto& settings){
        return api::build_ml_material_topology(model,{coarse,grid},{{refinement,rows}},settings);
    };
    const auto valid=block_cells(fine);
    const auto failure=[&](auto result,const char* code,const std::string& where){
        expect(!result&&result.diagnostics.front().code==code&&result.diagnostics.front().location==where,code);
    };
    auto rows=valid;rows.front().effective=false;
    failure(replay(rows,fine,ratio,opt),"ML_CHILD_MISSING","blocks/physical/11/0/-7/14/5 from blocks/physical/12/0/24/-9/-4");
    rows={valid[0],valid[1]};
    failure(replay(rows,fine,ratio,opt),"ML_CHILD_MISSING","blocks/physical/11/0/-7/14/5 from blocks/physical/12/0/25/-9/-4");
    rows={valid[2],valid[3]};
    failure(replay(rows,fine,ratio,opt),"ML_CHILD_MISSING","blocks/physical/11/0/-7/14/5 from blocks/physical/12/0/24/-9/-4");
    rows=valid;rows.push_back(rows.front());
    failure(replay(rows,fine,ratio,opt),"ML_CHILD_DUPLICATE","blocks/physical/12/0/24/-9/-4");
    rows=valid;rows.push_back({{23,-9,-4},false});
    failure(replay(rows,fine,ratio,opt),"ML_CHILD_SCOPE","blocks/physical/12/0/23/-9/-4");
    auto misaligned=fine;misaligned.edges[0].front()="1.125";
    failure(replay(valid,misaligned,ratio,opt),"ML_CHILD_ALIGNMENT","blocks/physical/11/0/-7/14/5");
    auto halo=fine;halo.halo=true;
    failure(replay(valid,halo,ratio,opt),"ML_FINE_HALO_SCOPE","blocks");
    auto limited=opt;
    limited.budget.maximum_records=h.consumption().records;
    expect(take(replay(valid,fine,ratio,limited)).consumption().records==limited.budget.maximum_records,
        "the actual record bill covers validation, the pair and ownership binding within one budget");
    --limited.budget.maximum_records;
    failure(replay(valid,fine,ratio,limited),"ANALYSIS_RECORD_BUDGET","analysis");
}

void fully_covered_hosts(){
    const auto model=block_definition(false);
    const auto opt=options();
    const std::vector<std::string> unit{"0","1"};
    const std::vector<api::CartesianGrid3> grids{
        {"coarse","whole",{30,0},{{{"0","1","2"},unit,unit}},{-5,2,7},false,false},
        {"fine","whole",{31,0},{{{"0",".5","1","1.75","2"},unit,unit}},{23,-7,1},false,false}
    };
    auto inventory=block_cells(grids[1]);
    const std::vector<api::CartesianMLCoverageView> coverage{{{2,1,1},inventory}};
    const auto h=take(api::build_ml_material_topology(model,grids,coverage,opt));
    const auto* coarse=take(h.level(30));
    const auto* fine=take(h.level(31));
    const auto windows=take(h.active_sources(31));
    expect(take(h.active_sources(30)).empty()&&windows.size()==1&&windows.front().fragments().size()==4&&
        h.interface_pieces().empty()&&!h.interface_sources(0),"whole-domain refinement leaves all active originals on the fine host");
    expect(coarse->cells().size()==2&&coarse->fragments().size()==2&&coarse->source()->identity_key()==fine->identity_key(),
        "the formal coarse host retains both completely covered parents and the immediate finer layer");
    std::set<std::size_t> roots;
    for(const auto& body:coarse->fragments()){
        expect(coarse->cells().at(body.cell).covered&&body.children.size()==2&&body.roots.size()==2,
            "each fully covered parent inherits its two real fine bodies");
        for(const auto& root:body.roots)
            expect(take(windows.front().fragment(root.fragment))->id==root.fragment&&roots.insert(root.fragment.ordinal()).second,
                "the formal parent owns a unique resolvable fine root");
    }
    std::size_t exterior=0,interior=0;
    for(std::size_t row=0;row<coarse->faces().size();++row){
        const auto& face=coarse->faces()[row];
        const auto origins=take(coarse->immediate_face_sources(row));
        expect(!face.ml_interface&&origins.size()==1&&fine->faces().at(origins[0].face_row).original_face==face.original_face,
            "formal coarse faces keep immediate fine ancestry across the fully covered domain");
        if(face.role==geometry::FaceRole::OrdinaryChannel){++interior;continue;}
        const auto& native=*take(windows.front().face(face.original_face));
        const auto* carrier=native.geometry.grid_face();
        expect(carrier&&carrier->axis>=0&&carrier->axis<3,"each inherited exterior preserves a Cartesian carrier");
        const auto a=static_cast<std::size_t>(carrier->axis);
        ++exterior;
        expect(face.role==geometry::FaceRole::PhysicalExterior&&
            (carrier->fixed_index==grids[1].first_cell[a]||
             carrier->fixed_index==grids[1].first_cell[a]+static_cast<std::int64_t>(grids[1].edges[a].size()-1)),
            "each inherited exterior remains on a real outer carrier of the fine host");
    }
    expect(exterior==18&&interior==1&&roots.size()==4,"only the physical outer faces and the shared coarse parent face survive");
    for(auto& cell:inventory)cell.effective=false;
    const auto empty=api::build_ml_material_topology(model,grids,coverage,opt);
    expect(!empty&&empty.diagnostics.front().code=="ML_FINE_VALID_RANGE","a host with no effective fine cells retains its existing diagnostic");
}

// Coordinates below are canonical (x,y,z); the second fixture permutes each axis.
void nested_block_checks(bool high_corner,bool interior){
    const unsigned base=high_corner?71:0;
    const std::array<unsigned,3> axis=high_corner?std::array<unsigned,3>{2,0,1}:std::array<unsigned,3>{0,1,2};
    const std::vector<std::string> unit{"0","1"}, outer{"0",".25",".5","1"};
    const std::vector<std::string> middle=interior?std::vector<std::string>{".25",".3125",".375",".4375",".5"}:
        std::vector<std::string>{".25",".375",".5"};
    const std::vector<std::string> inner=interior?std::vector<std::string>{".3125",".34375",".375"}:
        high_corner?std::vector<std::string>{".375",".4375",".5"}:std::vector<std::string>{".25",".3125",".375"};
    const std::array<std::vector<std::string>,3> horizontal{outer,middle,inner};
    std::vector<api::CartesianGrid3> grids;
    for(unsigned rank=0;rank<3;++rank){
        api::CartesianGrid3 host{"nested host",std::to_string(rank),{base+rank,0},{},
            high_corner?Index{13-static_cast<std::int64_t>(rank),-18,40+static_cast<std::int64_t>(rank)}:Index{},false,false};
        host.edges[axis[0]]=host.edges[axis[1]]=horizontal[rank];
        host.edges[axis[2]]=unit;
        grids.push_back(std::move(host));
    }
    const std::array<Index,3> first{grids[0].first_cell,grids[1].first_cell,grids[2].first_cell};
    auto children1=block_cells(grids[1]),children2=block_cells(grids[2]);
    const auto add_ghost=[](auto& host,auto& children){
        auto& x=host.edges[0];
        x.insert(x.begin(),"-.5");
        --host.first_cell[0];
        host.halo=true;
        children.push_back({host.first_cell,false});
        std::reverse(children.begin(),children.end());
    };
    if(high_corner){add_ghost(grids[1],children1);add_ghost(grids[2],children2);}
    std::array<std::size_t,3> ratio1{1,1,1},ratio2{1,1,1};
    ratio1[axis[0]]=ratio1[axis[1]]=middle.size()-1;
    ratio2[axis[0]]=ratio2[axis[1]]=2;
    const std::vector<api::CartesianMLCoverageView> inventory{{ratio1,children1},{ratio2,children2}};
    api::Input input;
    input.functions={{{"profile"},interior?"z-3/8-y/16":high_corner?"y-1/4-x*x/2":"z-1/4-y*y/2"}};
    input.materials={{"lower"},{"upper"}};
    input.rules={{{"low"},{"lower"},"profile<0"},{{"high"},{"upper"},"profile>0"}};
    const auto model=take(api::check(std::move(input)));
    const auto opt=options();
    const auto h=take(api::build_ml_material_topology(model,grids,inventory,opt));
    using Key=std::tuple<unsigned,unsigned,Index,unsigned,int,std::string>;
    std::set<Key> expected;
    const auto add=[&](unsigned root,unsigned leaf,const Index& cell,unsigned normal,int outward){
        for(const auto* material:{"lower","upper"})expected.emplace(root,leaf,cell,axis[normal],outward,material);
    };
    const int touched=high_corner?1:-1;
    const auto inner_parent=interior?1:high_corner?1:0;
    for(unsigned normal=0;normal<2;++normal){
        const auto tangent=1-normal;
        for(int outward:{-1,1})for(unsigned t=0;t<middle.size()-1;++t){
            if(!interior&&outward==touched&&static_cast<int>(t)==inner_parent)continue;
            auto cell=first[1];
            cell[axis[normal]]+=outward<0?0:static_cast<std::int64_t>(middle.size()-2);
            cell[axis[tangent]]+=t;
            add(0,1,cell,normal,outward);
        }
        for(int outward:{-1,1})for(int t=0;t<2;++t){
            auto cell=first[2];
            cell[axis[normal]]+=outward>0;
            cell[axis[tangent]]+=t;
            add(interior||outward!=touched?1:0,2,cell,normal,outward);
        }
    }
    const std::array<const api::HierarchyLevel*,3> levels{take(h.level(base)),take(h.level(base+1)),take(h.level(base+2))};
    const std::array<std::size_t,3> direct{8,interior?15u:3u,4};
    std::array<std::vector<api::ImplicitTopologySnapshot>,3> windows;
    for(unsigned rank=0;rank<3;++rank){
        windows[rank]=take(h.active_sources(base+rank));
        expect(windows[rank].size()==1&&windows[rank].front().cells().size()==direct[rank],"nested layer publishes precisely its directly active original cells");
        expect(rank==2?!levels[rank]->source():levels[rank]->source()->identity_key()==levels[rank+1]->identity_key(),
            "formal nested source follows the actual immediate host");
    }
    const auto token=[](const Q& n){std::ostringstream out;out<<n;return out.str();};
    const auto exact=[](const api::ExactPhysicalPoint& p){
        return std::array<Q,3>{Q(p.values[0]),Q(p.values[1]),Q(p.values[2])};
    };
    const auto point=[&](const std::array<Q,3>& xyz){
        api::ExactPhysicalPoint p{api::Coordinates::XYZ,{}};
        for(unsigned a=0;a<3;++a)p.values[axis[a]]=token(xyz[a]);
        return p;
    };
    const std::map<std::string,Q> exact_knots{
        {".25",Q(1,4)},{".3125",Q(5,16)},{".34375",Q(11,32)},{".375",Q(3,8)},{".4375",Q(7,16)},{".5",Q(1,2)}};
    const auto height=[&](const Q& u)->Q{return interior?3*Q(1,8)+u/16:Q(1,4)+u*u/2;};
    std::map<std::pair<unsigned,std::size_t>,std::set<std::size_t>> leaf_by_parent;
    std::size_t skipped=0;
    const auto count=expected.size();
    for(std::size_t row=0;row<h.interface_pieces().size();++row){
        const auto& piece=h.interface_pieces()[row];
        const auto endpoints=take(h.interface_sources(row));
        const auto root=piece.sides[0].active.layer.ml-base,leaf=piece.sides[1].active.layer.ml-base;
        const auto& coarse=*levels.at(root);
        const auto& fine=*levels.at(leaf);
        const auto& left=*take(coarse.fragment(piece.sides[0].active.fragment));
        const auto& right=*take(fine.fragment(piece.sides[1].active.fragment));
        const auto& material=left.material.value;
        const bool lower=material=="lower";
        const auto sigma=piece.sides[1].sigma;
        const auto native_use=take(endpoints[1].snapshot.incidence(endpoints[1].occurrence));
        const auto* carrier=take(endpoints[1].snapshot.face(native_use->face))->geometry.grid_face();
        expect(carrier&&piece.role==geometry::FaceRole::OrdinaryChannel&&left.material==right.material&&piece.sides[0].sigma==-sigma&&
            expected.erase({root,leaf,endpoints[1].cell.index,static_cast<unsigned>(carrier->axis),sigma,material})==1,
            "each nested piece has the expected true active layer, tile, sign and material");
        for(unsigned side=0;side<2;++side){
            const auto rank=side?leaf:root;
            const auto& level=*levels[rank];
            const auto& source=endpoints[side];
            const auto& original=*take(source.snapshot.incidence(source.occurrence));
            const auto& active=*take(level.fragment(piece.sides[side].active.fragment));
            const auto& formal=level.faces().at(*piece.formal_faces[side]);
            expect(active.roots.size()==1&&active.roots.front().fragment==original.fragment&&source.cell==level.cells().at(active.cell).key&&
                source.snapshot.identity_key()==windows[rank].front().identity_key()&&original.face==piece.sides[side].original_face&&
                source.sigma==original.sigma&&source.sigma==piece.sides[side].sigma&&formal.ml_interface&&
                take(h.opposite(row,piece.sides[side].active)).fragment==piece.sides[1-side].active.fragment,
                "piece endpoints retain actual native incidence, source scope and reciprocal formal rows");
        }
        const unsigned normal=carrier->axis==static_cast<int>(axis[0])?0:1;
        const auto tangent=1-normal;
        std::array<Q,3> lo,hi,probe;
        for(unsigned a=0;a<2;++a){
            const auto k=endpoints[1].cell.index[axis[a]]-first[leaf][axis[a]];
            lo[a]=exact_knots.at(horizontal[leaf][k]);
            hi[a]=exact_knots.at(horizontal[leaf][k+1]);
        }
        lo[normal]=hi[normal]=sigma<0?lo[normal]:hi[normal];
        lo[2]=0;hi[2]=1;
        probe=lo;
        probe[tangent]=(lo[tangent]+hi[tangent])/2;
        const auto location=[&](const std::array<Q,3>& p){return take(piece.geometry.query(point(p),opt.budget)).location;};
        const auto wall=height(probe[1]);
        probe[2]=lower?wall/2:(wall+1)/2;
        expect(location(probe)==api::FacePointState::Interior,"nested support contains a strict point of its real material");
        auto outside=probe;
        outside[tangent]=hi[tangent]+1;
        expect(location(outside)==api::FacePointState::Outside,"nested support is limited to its actual fine tile");
        if(!interior&&normal==0){
            auto between=probe;
            const auto chord=(height(lo[1])+height(hi[1]))/2;
            between[2]=(chord+wall)/2;
            expect(chord>wall&&!piece.geometry.exact_polygon()&&location(between)==
                (lower?api::FacePointState::Outside:api::FacePointState::Interior),"nested curved aperture follows the true curve between it and the chord");
        }
        if(normal==1){
            if(lower)hi[2]=wall;else lo[2]=wall;
            const auto* polygon=piece.geometry.exact_polygon();
            const auto* area=piece.geometry.exact_polygon_area();
            expect(polygon&&polygon->size()==4&&area&&Q(*area)==(hi[tangent]-lo[tangent])*(hi[2]-lo[2]),
                "nested affine section has the independently integrated finite area");
            std::set<std::array<Q,3>> corners;
            for(const auto& vertex:*polygon)corners.insert(exact(vertex));
            for(const auto& transverse:{lo[tangent],hi[tangent]})for(const auto& z:{lo[2],hi[2]}){
                auto corner=lo;
                corner[tangent]=transverse;corner[2]=z;
                expect(corners.erase(exact(point(corner)))==1,"affine section has the actual four finite physical vertices");
            }
        }
        const auto trace=take(h.intermediate_sources(row));
        const auto links=take(coarse.immediate_face_sources(*piece.formal_faces[0]));
        expect(!links.empty(),"nested coarse formal aperture names its immediate child faces");
        const auto links_to=[&](const auto& contributions,std::size_t wanted){
            return std::count_if(contributions.begin(),contributions.end(),[&](const auto& link){
                return link.face_row==wanted&&link.source_to_face_sign==1;
            });
        };
        if(leaf==root+1){
            expect(trace.empty()&&links_to(links,*piece.formal_faces[1])==1,"direct nested neighbours have a single immediate link and no skipped source");
        }else{
            ++skipped;
            expect(trace.size()==1,"a direct ML0/ML2 opening retains exactly one intermediate source");
            const auto& mid=trace.front();
            const auto& middle_level=*levels[1];
            const auto& mid_source=mid.sides[1];
            const auto mid_use=take(mid_source.snapshot.incidence(mid_source.occurrence));
            const auto& inherited=*take(middle_level.fragment(mid.inherited.fragment));
            expect(mid.inherited.layer.ml==base+1&&mid_source.cell==middle_level.cells().at(inherited.cell).key&&
                middle_level.cells().at(inherited.cell).covered&&mid_source.snapshot.identity_key()!=windows[1].front().identity_key()&&
                mid.scope&&mid.scope->native_support()==piece.geometry.native_support()&&mid_use->sigma==sigma&&
                mid.sides[0].cell==endpoints[0].cell&&mid.sides[0].occurrence==endpoints[0].occurrence&&
                take(mid.geometry.query(point(probe),opt.budget)).location==api::FacePointState::Interior,
                "skipped source owns the actual intermediate native face, inherited fragment and bounded child scope");
            for(const auto& link:links){
                const auto& formal=middle_level.faces().at(link.face_row);
                if(formal.original_face!=mid_use->face)continue;
                const auto children=take(middle_level.immediate_face_sources(link.face_row));
                expect(link.source_to_face_sign==1&&links_to(children,*piece.formal_faces[1])==1,
                    "the actual intermediate face links once to the real fine face");
                leaf_by_parent[{root,*piece.formal_faces[0]}].insert(link.face_row);
                break;
            }
        }
    }
    expect(expected.empty()&&count==(interior?48u:28u)&&skipped==(interior?0u:8u),"nested openings exhaust the independently enumerated active leaf adjacency");
    for(const auto& [coarse,intermediate]:leaf_by_parent){
        const auto links=take(levels[coarse.first]->immediate_face_sources(coarse.second));
        expect(links.size()==2&&intermediate.size()==1,"one true coarse face combines one direct and one inherited intermediate contribution");
    }
    expect(leaf_by_parent.size()==(interior?0u:4u),"all four mixed coarse phase faces have both immediate contributions");
    auto budget=opt.budget;budget.maximum_evaluations=0;
    const api::CartesianGrid3 target{"whole nested MG","full",{base,1},{{unit,unit,unit}},{},false,false};
    std::array<std::size_t,3> all{1,1,1};all[axis[0]]=all[axis[1]]=3;
    const auto mg=take(api::coarsen_material_topology(*levels[0],target,{all,"all original bodies",budget,{}}));
    expect(mg.fragments().size()==2&&mg.consumption().evaluations==0,"whole-domain nested MG preserves two material components with zero original evaluations");
    for(const auto& body:mg.fragments()){
        expect(body.roots.size()==direct[0]+direct[1]+direct[2],"nested MG has exactly all and only true original bodies");
        std::set<std::pair<std::string_view,std::size_t>> roots;
        for(const auto& source:body.roots){
            expect(roots.emplace(*source.fragment.namespace_key(),source.fragment.ordinal()).second,"nested material roots are unique");
            const auto actual=std::any_of(windows.begin(),windows.end(),[&](const auto& rank){
                const auto found=rank.front().fragment(source.fragment);
                return found&&(*found.value)->material==body.material;
            });
            expect(actual,"MG roots belong to actual transferred snapshots and the original material");
        }
    }
    if(!interior&&!high_corner){
        auto limited=opt;limited.budget.maximum_records=h.consumption().records-1;
        const auto stop=api::build_ml_material_topology(model,grids,inventory,limited);
        expect(!stop&&stop.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET"&&!stop.diagnostics.front().location.empty(),
            "nested assembly works under the real shared budget and rejects one record less");
        children2.front().effective=false;
        const auto incomplete=api::build_ml_material_topology(model,grids,inventory,opt);
        expect(!incomplete&&incomplete.diagnostics.front().code=="ML_CHILD_MISSING"&&!incomplete.diagnostics.front().location.empty(),
            "an incomplete actual nested parent reports the missing real child");
    }
}

void deep_nested_block_checks(){
    constexpr unsigned base=7;
    const std::vector<std::string> unit{"0","1"};
    api::Input input;
    input.functions={{{"profile"},"z-1/4-y*y/2"}};
    input.materials={{"lower"},{"upper"}};
    input.rules={{{"low"},{"lower"},"profile<0"},{{"high"},{"upper"},"profile>0"}};
    const auto model=take(api::check(std::move(input)));
    const auto opt=options();
    using Pair=std::pair<unsigned,unsigned>;
    for(bool high:{false,true}){
        const std::array<std::vector<std::string>,4> horizontal{{
            {"0",".25",".5","1"},{".25",".375",".5"},{".25",".3125",".375"},
            high?std::vector<std::string>{".3125",".34375",".375"}:std::vector<std::string>{".25",".28125",".3125"},
        }};
        std::vector<api::CartesianGrid3> hosts;
        std::array<std::vector<api::FineCellPresence>,3> inventories;
        std::vector<api::CartesianMLCoverageView> coverage;
        for(unsigned rank=0;rank<horizontal.size();++rank){
            hosts.push_back({"four hosts","physical",{base+rank,0},{{horizontal[rank],horizontal[rank],unit}},
                {12+static_cast<std::int64_t>(rank),-15,26},false,false});
            if(!rank)continue;
            auto& rows=inventories[rank-1];
            rows=block_cells(hosts.back());
            std::reverse(rows.begin(),rows.end());
            coverage.push_back({{2,2,1},rows});
        }
        const auto graph=take(api::build_ml_material_topology(model,hosts,coverage,opt));
        std::array<const api::HierarchyLevel*,4> levels{};
        const std::array<std::size_t,4> active{8,3,3,4};
        for(unsigned rank=0;rank<levels.size();++rank){
            levels[rank]=take(graph.level(base+rank));
            const auto sources=take(graph.active_sources(base+rank));
            expect(sources.size()==1&&sources.front().cells().size()==active[rank],
                "four nested hosts resolve only the actual active cells at each rank");
        }
        std::map<Pair,unsigned> pairs;
        unsigned intermediates=0;
        for(std::size_t row=0;row<graph.interface_pieces().size();++row){
            const auto& piece=graph.interface_pieces()[row];
            const auto root=piece.sides[0].active.layer.ml-base,leaf=piece.sides[1].active.layer.ml-base;
            const auto trace=take(graph.intermediate_sources(row));
            expect(root<leaf&&leaf<levels.size()&&trace.size()==leaf-root-1&&piece.sides[0].sigma==-piece.sides[1].sigma,
                "deep opening has true signed endpoints and exactly its intervening sources");
            ++pairs[{root,leaf}];
            intermediates+=trace.size();
            for(unsigned i=0;i<trace.size();++i){
                const auto& step=trace[i];
                const auto& inherited=*take(levels[root+i+1]->fragment(step.inherited.fragment));
                expect(!inherited.children.empty()&&step.scope&&step.inherited.layer.ml==base+root+i+1&&
                    step.sides[1].cell==levels[root+i+1]->cells().at(inherited.cell).key,
                    "intermediate sources are ordered and refer to real inherited cells");
            }
            std::map<std::size_t,unsigned> paths{{*piece.formal_faces[0],1}};
            for(auto rank=root;rank<leaf;++rank){
                std::map<std::size_t,unsigned> next;
                for(const auto& [face,count]:paths)
                    for(const auto& link:take(levels[rank]->immediate_face_sources(face)))next[link.face_row]+=count;
                paths=std::move(next);
            }
            expect(paths[*piece.formal_faces[1]]==1,"each deep formal face has one actual chain of immediate contributions");
        }
        const std::map<Pair,unsigned> expected=high?
            std::map<Pair,unsigned>{{{0,1},12},{{0,2},8},{{1,2},4},{{1,3},8},{{2,3},8}}:
            std::map<Pair,unsigned>{{{0,1},12},{{0,2},4},{{0,3},8},{{1,2},8},{{2,3},8}};
        expect(pairs==expected&&intermediates==(high?16u:20u),"both four-layer corners have forty finite openings and their actual traces");
        auto budget=opt.budget;budget.maximum_evaluations=0;
        const api::CartesianGrid3 target{"whole four","physical",{base,1},{{unit,unit,unit}}};
        const auto mg=take(api::coarsen_material_topology(*levels[0],target,{{3,3,1},"active roots",budget,{}}));
        expect(mg.fragments().size()==2&&mg.fragments()[0].roots.size()==18&&mg.fragments()[1].roots.size()==18&&
            mg.consumption().evaluations==0,"four layers yield eighteen true roots per material with zero MG evaluation");
        if(!high){
            auto& missing=inventories[2].front();
            missing.effective=false;
            const auto invalid=api::build_ml_material_topology(model,hosts,coverage,opt);
            expect(!invalid&&invalid.diagnostics.front().code=="ML_CHILD_MISSING"&&
                invalid.diagnostics.front().location.find(detail::hierarchy_cell_location(hosts.back(),missing.index))!=std::string::npos,
                "four-layer rectangle still requires the exact named effective child");
        }
    }
}

}

int main(int argc,char** argv)try{
    const auto test=argc>1?std::string_view(argv[1]):std::string_view{};
    if(test=="stack"){
        nested_block_checks(false,false);
        nested_block_checks(true,false);
        stack_checks();
        distinct_stack_checks();
        grouped_stack_checks(true);
        grouped_stack_checks(false);
        interior_host_checks(false,false);
        fully_covered_hosts();
    }else if(test.empty()){
        layout_failure_controls();
        geometry_checks(false);
        ordered_opening_checks(false);
        ordered_opening_checks(true);
        actual_adjacent_layers();
        interior_host_checks(true,false);
        deep_nested_block_checks();
        // Keep separate ports to the same material across a shared grid face.
        regular_same_body_openings(false);
        regular_same_body_openings(true);
    }else throw std::runtime_error("expected an empty argument list or stack");
    std::cout<<checks<<" static ML checks passed\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<error.what()<<'\n';
    return 1;
}

// 2026-12-02 21:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:04 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 19:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 19:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 19:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 20:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 20:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 15:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:16 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:32 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
