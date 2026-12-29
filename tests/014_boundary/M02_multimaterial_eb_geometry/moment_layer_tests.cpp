// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algoplasma/geometry/active_material_interface_index.hpp>
#include <algorithm>
#include <map>

using namespace moment_cases;
namespace {
void hall(){
    Input input;
    input.coordinates=Coordinates::RPhiZ;
    input.functions={{{"channel"},"(max(abs(z/.025),abs(r/.035))-1)*(1-max(abs(z/.025),abs((r-.075)/.025)))"}};
    input.materials={{"plasma"},{"wall"}};
    input.rules={{{"gas"},{"plasma"},"channel<0"},{{"solid"},{"wall"},"channel>0"}};
    const auto def=take(check(input));
    const std::vector<std::string> r{"0",".035",".050",".070"},z0{"0",".025",".070"},
        z1{"0",".0125",".025",".0475",".070"},
        z2{"0",".00625",".0125",".01875",".025",".03625",".0475",".05875",".070"};
    const std::vector<CylindricalGridView> grids{
        {"stack","0",{0,0},r,z0,FullTurnUniformSectors{4}},
        {"stack","1",{1,0},r,z1,FullTurnUniformSectors{8}},
        {"stack","2",{2,0},r,z2,FullTurnUniformSectors{16}}};
    std::vector<FineCellPresence> f1,f2;
    for(int i=0;i<3;++i)for(int j=0;j<16;++j)for(int k=0;k<2;++k){
        if(j<8)f1.push_back({{i,j,k},true});
        f2.push_back({{i,j,k+2},true});
    }
    const std::vector<CylindricalMLCoverageView> coverage{{{1,2,2},f1},{{1,2,2},f2}};
    const auto graph=take(build_ml_material_topology(def,grids,coverage,options()));
    expect(graph.levels().size()==3&&graph.interface_pieces().size()==96,"layer inventory");
    MomentRequest p;p.rz=MomentDegrees{};
    auto geo=take(prepare_moments(graph,p));
    double opening=0,wall=0;
    unsigned count=0;
    const double a=.05,b=.035,R=.07,c=.025,H=.07;
    for(std::size_t i=0;i<graph.interface_pieces().size();++i){
        const auto& piece=graph.interface_pieces()[i];
        if(piece.sides[0].active.layer.ml!=0)continue;
        ++count;
        const auto face=take(geo.interface_piece(i));
        const auto A=take(face.area({}));
        if(piece.role==g::FaceRole::OrdinaryChannel)
            expect(!geo.active_face(i)&&!geo.rz_active_face(i),"ordinary channel exposed as material");
        near(take(take(geo.rz_interface_piece(i)).area({})),A,A);
        near(piece.sides[0].original.sigma*take(face.normal({}))[2],-A,A);
        expect(piece.sides[1].active.layer.ml==2&&take(graph.intermediate_sources(i)).size()==1,
               "missing skipped layer");
        (piece.role==g::FaceRole::OrdinaryChannel?opening:wall)+=A;
    }
    expect(count==48&&!geo.interface_piece(96)&&!geo.level(3),"interface address");
    near(opening,pi*(a*a-b*b),opening);
    near(wall,pi*(R*R-a*a+b*b),wall);
    const auto index=take(build_active_material_interface_index(graph,options().budget));
    const auto& rows=index.select({"plasma"},{"wall"});
    expect(rows==index.select({"wall"},{"plasma"})&&!rows.empty(),"unordered material selection");
    double surface=0;
    for(const auto i:rows){
        const auto& origin=index.faces().at(i).origin;
        const auto A=take(take(geo.active_face(origin)).area({}));
        near(take(take(geo.rz_active_face(origin)).area({})),A,A);
        surface+=A;
    }
    near(surface,wall+2*pi*(a+b)*c,surface);
    expect(!geo.active_face(ImplicitFaceId{}),"unbound origin");
    auto ml=take(geo.level(0));
    const std::vector<std::string> edges{"0",".070"};
    CylindricalGridView target{"target","new",{0,1},edges,edges,FullTurnUniformSectors{1}};
    auto o=options();
    MGCoarseningOptions step{{3,4,2},"all",o.budget,o.limits};
    step.budget.maximum_evaluations=0;
    auto parent=take(coarsen_material_topology(ml.topology(),target,step));
    auto mg=take(prepare_moments(ml,parent));
    expect(!prepare_moments(take(geo.level(1)),parent),"unrelated source accepted");
    expect(mg.report().integrated_faces==0&&mg.report().mapping_points==0,"MG reintegration");
    expect(mg.report().inherited_volumes==3&&parent.fragments().size()==3,"disconnected walls");
    std::vector<double> walls;
    std::size_t roots=0;
    for(const auto& body:parent.fragments()){
        roots+=body.roots.size();
        auto m=take(mg.volume(body.id));
        const auto V=take(m.at({}));
        near(V,take(take(mg.rz_volume(body.id)).at({})),V);
        if(body.material.value=="plasma"){
            near(V,pi*(R*R*(H-c)+(a*a-b*b)*c),V);
            near(first(m,2),pi*(R*R*(H*H-c*c)+(a*a-b*b)*c*c)/2,V*H);
            near(second(m,0),pi*(std::pow(R,4)*(H-c)+(std::pow(a,4)-std::pow(b,4))*c)/4,V*R*R);
        }else walls.push_back(V);
    }
    expect(roots==132&&walls.size()==2,"original roots");
    std::sort(walls.begin(),walls.end());
    near(walls[0],pi*b*b*c,walls[0]);near(walls[1],pi*(R*R-a*a)*c,walls[1]);
}
void ml_plane(bool distant){
    CartesianGrid3 a{"coarse","coarse-v1",{},{{{"0","1","2"},{"0","1"},{"0","1"}}},{9,-5,4}};
    CartesianGrid3 b{"fine","fine-v2",{1,0},
        {{{"-.5","0",".5","1","1.5"},{"0",".5","1"},{"0",".5","1"}}},{-4,8,13},false,true};
    const double offset=distant?1.e12:0,width=distant?1.1:1.;
    if(distant){
        a.edges[1]={"1000000000000","1000000000001.1"};
        b.edges[1]={"1000000000000","1000000000000.55","1000000000001.1"};
    }
    std::vector<ConnectivityIndex> covered{{9,-5,4}};
    std::vector<GridCellRange> direct{{{10,-5,4},{11,-4,5}}};
    StaticMLLayoutView view{a,b,{{-3,8,13},{-1,10,15}},{2,2,2},covered,direct};
    auto opt=options();
    opt.budget.maximum_records=536870912;opt.budget.maximum_nodes=268435456;
    opt.budget.maximum_comparisons=134217728;opt.budget.maximum_evaluations=33554432;
    auto graph=take(build_ml_material_topology(definition(
        distant?"10*(y-1000000000000)+11*z-8.25":"y+z-.75"),view,opt));
    auto geo=take(prepare_moments(graph));
    auto coarse=take(geo.level(0));
    double total=0,low=0;
    for(const auto& bdy:graph.coarse().fragments()){
        const auto v=take(take(coarse.volume(bdy.id)).at({}));
        total+=v;
        if(bdy.material.value=="low")low+=v;
    }
    near(total,2*width);near(low,.75*.75*width);
    double area=0,my=0,low_area=0,low_my=0;
    std::array<double,2> halves{};
    for(std::size_t i=0;i<graph.interface_pieces().size();++i){
        auto s=take(geo.interface_piece(i));
        auto a0=take(s.area({}));
        auto first_y=take(s.area({0,1,0}))+(s.center()[1]-offset)*a0;
        const auto& fine=graph.fine();
        const auto& side=graph.interface_pieces()[i].sides[1];
        const auto& body=*take(fine.fragment(side.active.fragment));
        auto j=fine.cells().at(body.cell).key.index[1];
        halves.at(j-8)+=first_y;
        if(body.material.value=="low"){
            low_area+=a0;
            low_my+=first_y;
        }
        near(side.sigma*take(s.normal({}))[0],a0);
        area+=a0;my+=first_y;
    }
    near(area,width);near(my,.5*width*width);
    near(halves[0],.125*width*width);near(halves[1],.375*width*width);
    // The negative phase is a triangle in ((y-offset)/width,z).
    near(low_area,9*width/32);
    near(low_my,9*width*width/128);
}
void mg_chain(){
    const std::vector<std::string> edges{"0","1"};
    CylindricalGridView grid{"base","0",{0,0},edges,edges,FullTurnUniformSectors{4}};
    auto graph=snapshot(build_material_topology(definition("z-2",Coordinates::RPhiZ),grid,options()));
    MomentRequest request;request.rz=MomentDegrees{};
    const auto source=take(prepare_moments(graph,request));
    auto o=options();o.budget.maximum_evaluations=0;
    auto layer=take(prepare_moments(source,take(make_mg_base(graph,o.budget))));
    expect(!layer.report().mapping_points,"base was reintegrated");
    for(unsigned i=1;i<=2;++i){
        const auto sectors=4u>>i;
        CylindricalGridView target{"parent",std::to_string(i),{0,i},edges,edges,FullTurnUniformSectors{sectors}};
        MGCoarseningOptions step{{1,2,1},std::to_string(i),o.budget,o.limits};
        auto next=take(coarsen_material_topology(layer.topology(),target,step));
        expect(!prepare_moments(source,next),"non-base accepted");
        layer=take(prepare_moments(layer,next));
        expect(!layer.report().mapping_points&&layer.report().inherited_volumes==sectors,"MG aggregation");
        double xx=0;
        for(const auto& body:next.fragments()){
            auto v=take(layer.volume(body.id));
            near(take(v.at({})),pi/sectors);
            near(take(take(layer.rz_volume(body.id)).at({})),pi/sectors);
            xx+=second(v,0);
        }
        near(xx,pi/4);
    }
}
}
int main(int argc,char** argv)try{
    const std::string name=argc>1?argv[1]:"";
    if(name=="hall"){hall();mg_chain();}
    else if(name=="plane"){ml_plane(false);ml_plane(true);}
    else throw std::runtime_error("unknown layer case");
    std::cout<<name<<" passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

// 2026-12-27 15:03 +0800 | Kunpeng Zhong | create (Codex-assisted)
