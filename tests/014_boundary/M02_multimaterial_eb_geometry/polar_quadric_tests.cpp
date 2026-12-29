// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>

using namespace moment_cases;
namespace {
// Unequal radial widths, a reversed embedding, sectors crossing native
// angular walls, and both sides of the projected equatorial saddle.
void verify(bool touches_axis,bool inverted){
    const CylindricalGridView grid{"polar","1",{2,0},{"0",".21",".48",".73","1"},
        {"0",".28",".5",".81","1"},FullTurnUniformSectors{8},{-4,2,5}};
    const double a=touches_axis?-.1564:.481,b=touches_axis?-.0536:.074,c=.452,R=.2947;
    const auto squared=touches_axis?"(x+.1564)^2+(y+.0536)^2":"(x-.481)^2+(y-.074)^2";
    const auto f=std::string(squared)+"+(z-.452)^2-.2947^2";
    const auto graph=snapshot(build_material_topology(definition(inverted?"-("+f+")":f),grid,options()));
    MomentRequest limited;
    limited.maximum_points=3;
    const auto exhausted=prepare_moments(graph,limited);
    expect(!exhausted&&exhausted.diagnostics.at(0).code=="MOMENT_BUDGET",
        "mapping point exhaustion must reject the entire bank");
    const auto prepared=take(prepare_moments(graph,MomentRequest{}));
    const auto inner=inverted?"high":"low";
    double volume=0,other=0,area=0,xx=0;
    std::array<double,3> barycentre{},flux{};
    for(const auto& fragment:graph.fragments()){
        const auto m=take(prepared.volume(fragment.id));
        const auto v=take(m.at({}));
        expect(v>0&&std::isfinite(v),"each finite polar chamber has positive volume");
        if(fragment.material.value!=inner){other+=v;continue;}
        volume+=v;
        for(int axis=0;axis<3;++axis)barycentre[axis]+=first(m,axis);
    }
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto eb=take(prepared.face(face.id));
        const auto n=take(eb.normal({}));
        area+=take(eb.area({}));
        for(int axis=0;axis<3;++axis)flux[axis]+=n[axis];
        xx+=normal_xx(eb);
    }
    const double V=4*pi*R*R*R/3,S=4*pi*R*R;
    near(volume,V,V);near(other,pi-V,pi);
    near(barycentre[0],V*a,V);near(barycentre[1],V*b,V);near(barycentre[2],V*c,V);
    near(area,S,S);near(xx,inverted?-V:V,V);
    for(double n:flux)near(n,0,S);
}
void seam(unsigned weight){
    const CylindricalGridView grid{"closed","1",{0,0},{"0","1"},{"0","1"},FullTurnUniformSectors{1}};
    const auto f="(x-.5)^2+y^2+"+std::to_string(weight)+"*(z-.5)^2-.2^2";
    const auto graph=snapshot(build_material_topology(definition(f),grid,options()));
    expect(graph.fragments().size()==2,"a full-turn seam split a solid");
    const auto bank=take(prepare_moments(graph));
    const auto v=4*pi*.008/(3*std::sqrt(weight));
    const ExactPhysicalPoint centre{Coordinates::XYZ,{"1/2","0","1/2"}};
    for(const auto& body:graph.fragments())if(body.material.value=="low"){
        expect(take(body.volume.query(centre)).state==FragmentPointState::Interior,"seam is inside its solid");
        near(take(take(bank.volume(body.id)).at({})),v,v);
    }
    unsigned hits=0;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        const auto row=take(bank.face(face.id));
        near(normal_xx(row),v,v);
        for(auto n:take(row.normal({})))near(n,0,1);
        ++hits;
    }
    expect(hits==1,"a full-turn seam split one closed embedded surface");
}
void narrow_band(){
    const CylindricalGridView grid{"thin","1",{0,0},{"0","1"},{".5","1.0000000000000000000000001"},
        FullTurnUniformSectors{4}};
    const auto graph=snapshot(build_material_topology(definition("(x-.25)^2+y^2+(z-.5)^2-.3125"),grid,options()));
    const auto bank=prepare_moments(graph);
    expect(!bank&&!bank.diagnostics.empty(),"distinct sub-precision radial events were coalesced");
}
}
int main()try{
    seam(1);seam(4);
    narrow_band();
    verify(true,false);
    verify(false,true);
    return 0;
}catch(const std::exception& error){
    std::cerr<<error.what()<<'\n';
    return 1;
}

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | create (Codex-assisted)
