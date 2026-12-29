// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algoplasma/geometry/level_set.hpp>
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include <algorithm>
#include <utility>

using namespace moment_cases;
namespace {
NodalLevelSet samples(std::vector<double> values){
    NodalLevelSet f;
    f.grid_id="rz";f.grid_version="1";f.geometry_version="geometry";f.layer={2,0};
    f.negative={"low"};f.positive={"high"};f.tags={{"wall"}};
    f.values=std::move(values);
    return f;
}

void seam(){
    const std::vector<std::string> r{"1","2"},z{"0","1"};
    const CylindricalGridView grid{"rz","1",{2,0},r,z,FullTurnUniformSectors{1}};
    const auto graph=snapshot(build_material_topology(samples({-1,1,-1,1}),grid,options()));
    const ExactPhysicalPoint witness{Coordinates::XYZ,{"3/2","0","1/2"}};
    unsigned cuts=0;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        ++cuts;
        const auto ref=face.geometry.finite_support();
        const auto hit=take(ref.query(witness));
        const auto n=ref.internal_feature_count();
        expect(face.internal_features.size()==1&&n==1&&hit.internal_features.size()==1,
            "one interior seam in the graph, support and point query");
        const auto& stored=*take(graph.feature(face.internal_features.front()));
        expect(ref.internal_feature(0).key()==hit.internal_features.front().key()&&stored.dimension==1&&
            std::count(stored.faces.begin(),stored.faces.end(),face.id)==1,
            "unique formal face in the seam closure");
        unsigned uses=0;
        for(const auto& id:face.edge_uses)if(graph.edge_uses().at(id.ordinal()).feature==stored.id)++uses;
        expect(uses==2,"the two seam bank occurrences persist");
    }
    expect(cuts==1,"the common plane has a single rotated chart");
}

// Successive parents only sum and recenter finite volume and face
// supports. The aligned cut z=1/2 is oriented towards the upper phase.
void inherit_wall(){
    const std::vector<std::string> r{"1","2"},z{"0","1"};
    const CylindricalGridView mesh{"rz","1",{2,0},r,z,FullTurnUniformSectors{4}};
    const auto graph=snapshot(build_material_topology(samples({-1,1,-1,1}),mesh,options()));
    MomentRequest request;request.rz=MomentDegrees{3,3,2};
    const auto source=take(prepare_moments(graph,request));
    auto o=options();o.budget.maximum_evaluations=0;
    auto bank=take(prepare_moments(source,take(make_mg_base(graph,o.budget))));
    for(unsigned i=1;i<=2;++i){
        const CylindricalGridView target{"parent",std::to_string(i),{2,i},r,z,FullTurnUniformSectors{4u>>i}};
        const MGCoarseningOptions step{{1,2,1},std::to_string(i),o.budget,o.limits};
        const auto next=take(coarsen_material_topology(bank.topology(),target,step));
        bank=take(prepare_moments(bank,next));
        const auto& report=bank.report();
        expect(!report.mapping_points&&!report.integrated_faces&&report.inherited_faces==next.faces().size(),
            "every finite rotated face inherits its prepared rows");
        double xyz=0,area=0,nz=0,radius=0;
        unsigned cuts=0;
        for(std::size_t j=0;j<next.faces().size();++j){
            if(next.faces()[j].role!=g::FaceRole::MaterialInterface)continue;
            ++cuts;
            xyz+=take(take(bank.face(j)).area({}));
            const auto row=take(bank.rz_face(j));
            const auto a=take(row.area({}));
            area+=a;nz+=take(row.normal({}))[2];
            radius+=take(row.area({1,0}))+a*row.center()[0];
        }
        expect(cuts==4,"four real fine support donors retained");
        near(xyz,3*pi,pi);near(area,3*pi,pi);near(nz,area,pi);near(radius,14*pi/3,pi);
    }
}

void chain(std::vector<double> values,const std::vector<std::string>& z){
    const std::vector<std::string> r{"0","1"};
    const CylindricalGridView mesh{"rz","1",{2,0},r,z,FullTurnUniformSectors{4},{-2,4,6}};
    const auto graph=snapshot(build_material_topology(samples(std::move(values)),mesh,options()));
    auto o=options();o.budget.maximum_evaluations=0;
    MomentRequest request;request.rz=MomentDegrees{3,3,2};
    const auto source=take(prepare_moments(graph,request));
    auto bank=take(prepare_moments(source,take(make_mg_base(graph,o.budget))));
    for(unsigned i=1;i<=2;++i){
        const auto sectors=4u>>i;
        const std::vector<std::string> extent{"0","1"};
        const CylindricalGridView target{"parent",std::to_string(i),{2,i},r,extent,FullTurnUniformSectors{sectors}};
        const std::size_t axial=i==1?z.size()-1:1;
        const MGCoarseningOptions step{{1,2,axial},std::to_string(i),o.budget,o.limits};
        const auto next=take(coarsen_material_topology(bank.topology(),target,step));
        expect(next.consumption().evaluations==0,"inherit finite pieces");
        bank=take(prepare_moments(bank,next));
        expect(!bank.report().mapping_points&&bank.report().inherited_volumes==sectors,"no reintegration");
        expect(next.fragments().size()==sectors,"one physical material per host cell");
        double xx=0;
        for(const auto& body:next.fragments()){
            const auto xyz=take(bank.volume(body.id));
            const auto rz=take(bank.rz_volume(body.id));
            near(take(xyz.at({})),pi/sectors,pi);
            near(take(rz.at({})),pi/sectors,pi);
            near(first(xyz,2),pi/(2*sectors),pi);
            near(take(rz.at({1,0}))+rz.center()[0]*take(rz.at({})),2*pi/(3*sectors),pi);
            xx+=second(xyz,0);
        }
        near(xx,pi/4,pi);
        if(sectors!=1)continue;
        for(auto system:{Coordinates::XYZ,Coordinates::RPhiZ}){
            const auto contains=[&](const char* radius,const char* height,FragmentPointState expected){
                ExactPhysicalPoint point{system,{radius,system==Coordinates::XYZ?"0":"2",height}};
                const auto hit=take(next.query(next.fragments().front().id,point,options().budget));
                expect(hit.state==expected,std::string("coarsened contact at radius ")+radius+" and height "+height+
                    " system "+std::to_string(static_cast<int>(system))+" state "+std::to_string(static_cast<int>(hit.state))+
                    (hit.diagnostics.empty()?std::string{}:" "+hit.diagnostics.front().code));
            };
            contains("0","1/2",FragmentPointState::Boundary);
            contains("1/4","1/2",FragmentPointState::Interior);
            if(z.size()>2){
                const auto end=z.size()==4?FragmentPointState::Boundary:FragmentPointState::Interior;
                contains("0","1/4",end);
                contains("0","3/4",end);
                contains("0","1/8",FragmentPointState::Interior);
                contains("0","7/8",FragmentPointState::Interior);
            }
        }
    }
}
}
int main()try{
    chain({0,0,1,1},{"0","1"});
    chain({1,0,0,1,1,1,1,1},{"0",".25",".75","1"});
    chain({1,0,1,1,1,1},{"0",".5","1"});
    seam();inherit_wall();
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
