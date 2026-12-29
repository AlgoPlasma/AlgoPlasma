// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algoplasma/geometry/level_set.hpp>
#include <future>

using namespace moment_cases;
namespace {
g::Result<ImplicitTopologyOutcome> disk(std::size_t sectors,MaterialTopologyOptions request=options()){
    const std::vector<std::string> r{"1","2"},z{"0","1"};
    const CylindricalGridView mesh{"rz","1",{2,0},r,z,FullTurnUniformSectors{sectors},{-3,2,-1}};
    NodalLevelSet f;
    f.grid_id="rz";f.grid_version="1";f.geometry_version="geometry";f.layer={2,0};
    f.negative={"low"};f.positive={"high"};f.tags={{"wall"}};
    f.values={-1,1,-1,1};
    return build_material_topology(f,mesh,request);
}

void branches(std::size_t sectors){
    const auto graph=snapshot(disk(sectors));
    std::size_t ends=0;
    for(const auto& point:graph.point_uses()){
        const auto& feature=*take(graph.feature(point.feature));
        expect(point.finite_occurrence&&point.finite_occurrence->dimension()==0&&
               point.finite_occurrence->feature()->key()==feature.key,"finite vertex occurrence");
        for(const auto& branch:point.branches){
            const auto& edge=*take(graph.edge_use(branch.use));
            const auto& curve=*take(graph.feature(edge.feature));
            expect(edge.face==point.face&&curve.boundary_features.at(branch.end_occurrence)==point.feature,
                   "branch resolves the actual directed occurrence at its physical endpoint");
            ++ends;
        }
    }
    std::size_t endpoints=0;
    for(const auto& edge:graph.edge_uses())
        endpoints+=take(graph.feature(edge.feature))->boundary_features.size();
    expect(ends>0&&ends==endpoints,"each physical end is published exactly once per occurrence");
    const auto records=graph.consumption().records;
    auto bounded=options();
    bounded.budget.maximum_records=records;
    expect(snapshot(disk(sectors,bounded)).signature()==graph.signature(),"exact record quota");
    --bounded.budget.maximum_records;
    const auto stopped=take(disk(sectors,bounded));
    expect(!stopped.snapshot&&stopped.failures.at(0).kind==ImplicitTopologyFailureKind::BudgetExhausted,
           "record exhaustion cannot expose a partial owner");
    auto tight=options();
    // Cover fragment and incidence links exactly. The first feature
    // relation must still fail without exposing a partially moved graph.
    tight.limits.maximum_relations=graph.fragments().size()+2*graph.incidences().size();
    const auto short_links=take(disk(sectors,tight));
    expect(!short_links.snapshot&&short_links.failures.at(0).diagnostics.at(0).code=="TOPOLOGY_RELATION_BUDGET",
           "feature relation exhaustion must be reported");
}

// Keep both closed rims and both directed occurrences of the periodic
// seam beyond the last snapshot, level set and grid reference.
std::vector<FiniteBoundaryOccurrenceRef> keep_occurrences(){
    const auto graph=snapshot(disk(1));
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        std::vector<FiniteBoundaryOccurrenceRef> uses;
        for(auto id:face.edge_uses)uses.push_back(*take(graph.edge_use(id))->finite_occurrence);
        for(auto id:face.point_uses)uses.push_back(*take(graph.point_use(id))->finite_occurrence);
        return uses;
    }
    throw std::runtime_error("missing annular interface");
}
void detached(){
    const auto uses=keep_occurrences(),other=keep_occurrences();
    const ExactPhysicalPoint rim{Coordinates::RPhiZ,{"1","0","1/2"}};
    std::size_t circles=0,vertices=0;
    std::vector<FiniteBoundaryOccurrenceRef> seam;
    for(std::size_t i=0;i<uses.size();++i){
        const auto& use=uses[i];
        const auto feature=*use.feature();
        expect(!use.same_object(other.at(i))&&feature.key()==other[i].feature()->key()&&
               !feature.same_owner(*other[i].feature()),"stable keys and independent builds");
        if(!take(feature.query(rim)).hit)continue;
        if(use.dimension()==0)++vertices;
        else if(feature.closed())++circles;
        else seam.push_back(use);
    }
    expect(circles==1&&vertices==1&&seam.size()==2,"one physical rim, one vertex and both seam uses");
    expect(!seam[0].same_object(seam[1])&&seam[0].feature()->same_owner(*seam[1].feature())&&
           seam[0].feature()->key()==seam[1].feature()->key(),"two uses share one physical curve");
}
// Hold the actual finite vertex after the builder's temporaries have
// gone out of scope. Compare directed bounds as well as exact coordinates.
struct Vertex {
    FeatureGeometryRef feature;
    BoundaryPosition serial;
    void check()const{
        const auto found=take(feature.locate_vertex("1e-25",options().budget));
        expect(found.target_reached&&found.exact==serial.exact&&found.exact_bounds.has_value()==
               serial.exact_bounds.has_value(),"shared vertex changed");
        if(found.exact_bounds)for(unsigned a=0;a<3;++a){
            const auto& x=(*found.exact_bounds)[a];
            const auto& y=(*serial.exact_bounds)[a];
            expect(x.lower==y.lower&&x.upper==y.upper,"shared vertex enclosure changed");
        }
    }
};
template<class Select>
Vertex locate(const ImplicitTopologySnapshot& graph,Select select){
    for(const auto& f:graph.features())if(f.dimension==0){
        const auto v=take(f.geometry.locate_vertex("1e-25",options().budget));
        if(!v.target_reached||!select(v))continue;
        return {f.geometry,v};
    }
    throw std::runtime_error("missing shared vertex");
}

// Simultaneous readers use the same stored coefficients for value,
// normal, containment and directed vertex positioning.
void readers(unsigned iterations){
    const auto plane=snapshot(disk(1));
    const std::vector<std::string> knots{"0","1"};
    const CylindricalGridView grid{"circle","1",{2,0},knots,knots,FullTurnUniformSectors{1}};
    const auto ring=snapshot(build_material_topology(
        definition("(r-.5)^2+(z-.5)^2-.25^2",Coordinates::RPhiZ),grid,options()));
    const std::vector<std::string> r{"0",".25",".57",".86","1"},z{"0",".35",".43",".54","1"};
    const CylindricalGridView sectors{"profile","1",{2,0},r,z,FullTurnUniformSectors{12}};
    const auto profile=locate(snapshot(build_material_topology(
        definition("z-.43-.163*sin(pi*2*x)"),sectors,options())),
        [](const auto& v){return v.exact[2]=="7/20"&&!v.exact[0];});
    const auto knot=locate(plane,[](const auto&){return true;});
    const std::vector<std::string> radii{"0",".2",".75","1"},heights{"0",".25",".5",".75","1"};
    const CylindricalGridView radial{"wave","1",{2,0},radii,heights,FullTurnUniformSectors{4}};
    const auto wave=locate(snapshot(build_material_topology(
        definition("z-.5-.25*cos(3*pi*r)",Coordinates::RPhiZ),radial,options())),
        [](const auto& v){return !v.exact[2];});
    const auto interface=[](const auto& graph){
        for(const auto& f:graph.faces())if(f.role==g::FaceRole::MaterialInterface)return f.id;
        throw std::runtime_error("missing shared face");
    };
    const auto wall=interface(plane),arc=interface(ring);
    const ExactPhysicalPoint on{Coordinates::XYZ,{"9/10","6/5","1/2"}};
    const ExactPhysicalPoint off{Coordinates::XYZ,{"9/10","6/5","3/8"}};
    const ExactPhysicalPoint circle{Coordinates::XYZ,{"9/20","3/5","1/2"}};
    const auto source=take(take(plane.face(wall))->geometry.finite_support().query(on))
        .pieces.at(0).sources.at(0);
    std::vector<std::future<void>> tasks;
    std::promise<void> signal;
    const auto launch=signal.get_future().share();
    for(int i=0;i<4;++i)tasks.emplace_back(std::async(std::launch::async,[&,launch]{
        launch.wait();
        for(unsigned j=0;j<iterations;++j){
            knot.check();
            profile.check();
            wave.check();
            const auto trace=take(source.query(on));
            expect(trace.exact_value=="0"&&trace.exact_gradient==ExactVector3{{"0","0","2"}},
                   "shared P1 gradient changed");
            expect(take(source.query(off)).exact_value=="-1/4","shared P1 value changed");
            const auto n=take(plane.reference_normals(wall,on));
            expect(n.state==GeometryQueryState::Complete&&n.finite_normals.at(0).normal.exact_ray==
                   ExactVector3{{"0","0","1"}},"shared P1 direction");
            expect(take(ring.reference_normals(arc,circle)).state==GeometryQueryState::Complete,
                   "shared arc direction");
            for(const auto& b:ring.fragments())
                expect(take(b.volume.query(circle)).state==FragmentPointState::Boundary,"shared arc boundary");
        }
    }));
    signal.set_value();
    for(auto& task:tasks)task.get();
    std::cout<<"4 readers each completed "<<iterations<<" shared meridian query rounds\n";
}
}
int main(int argc,char** argv)try{
    if(argc==2){readers(std::stoul(argv[1]));return 0;}
    branches(1);branches(4);detached();
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
}

// 2026-12-27 14:24 +0800 | Kunpeng Zhong | create (Codex-assisted)
