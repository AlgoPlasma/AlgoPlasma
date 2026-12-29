// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"

namespace {
using namespace moment_cases;

void crossing(const std::string& z, bool reversed) {
    auto request=cube();
    request.grid.edges[0]=request.grid.edges[1]={"-1","-.5","0",".5","1"};
    request.grid.edges[2]={"0",".25",".5",".75","1"};
    const std::string ball="(x-.0232)^2+(y-.0574)^2+(z-"+z+")^2-.3284^2";
    const auto graph=take(build_material_topology(
        definition(reversed?"-("+ball+")":ball),request,ConnectivityOnly{}));
    const auto moments=take(prepare_moments(graph));
    double volume=0,area=0,flux=0,z_moment=0,xx=0;
    for(int i=0;i<4;++i)for(int j=0;j<4;++j)for(int k=0;k<4;++k){
        const auto list=graph.fragments_at({i,j,k});
        for(std::size_t n=0;n<list.size();++n){
            if(list[n].material.value!=(reversed?"high":"low"))continue;
            const auto body=take(moments.volume(list[n].address));
            volume+=take(body.at({}));
            z_moment+=first(body,2);
            xx+=second(body,0);
        }
    }
    graph.for_each_face([&](const auto& f){
        if(f.key.axis!=3)return;
        const auto face=take(moments.face(f.key));
        area+=take(face.area({}));
        flux+=normal_xx(face);
    });
    const double radius=.3284;
    const double exact=4*pi*radius*radius*radius/3;
    near(volume,exact,exact,5e-10);
    near(z_moment,exact*std::stod(z),exact,5e-10);
    near(xx,exact*(.0232*.0232+radius*radius/5),exact,5e-10);
    near(area,4*pi*radius*radius,4*pi*radius*radius,5e-10);
    near(flux,reversed?-exact:exact,exact,5e-10);

    MomentRequest zeroth;
    zeroth.xyz=MomentDegrees{0,0,0};
    const auto constant=take(prepare_moments(graph,zeroth));
    expect(constant.report().mapping_points>0,"no work charged for curved faces");
    zeroth.maximum_points=0;
    const auto stopped=prepare_moments(graph,zeroth);
    expect(!stopped&&stopped.diagnostics.at(0).code=="MOMENT_BUDGET","zero point limit ignored");
}

void thin_cap(){
    // The z wall leaves a cap of height h on the unit sphere. Check this
    // component directly so a whole-sphere sum cannot hide its loss.
    auto request=cube();
    request.grid.edges[0]=request.grid.edges[1]={"-1","1"};
    request.grid.edges[2]={".999999","1.25"};
    const auto graph=take(build_material_topology(
        definition("x*x+y*y+z*z-1"),request,ConnectivityOnly{}));
    const auto moments=take(prepare_moments(graph));
    double volume=0,area=0;
    const auto list=graph.fragments_at({});
    for(std::size_t i=0;i<list.size();++i)if(list[i].material.value=="low")
        volume+=take(take(moments.volume(list[i].address)).at({}));
    graph.for_each_face([&](const auto& f){
        if(f.key.axis==3)area+=take(take(moments.face(f.key)).area({}));
    });
    const double h=1e-6;
    near(volume,pi*h*h*(1-h/3),pi*h*h*(1-h/3),5e-10);
    near(area,2*pi*h,2*pi*h,5e-10);
}
}

int main()try{
    crossing(".4973",false);
    crossing(".4999",false);
    crossing(".5001",true);
    thin_cap();
    std::cout<<"projection conditioning passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

// 2026-12-26 16:54 +0800 | Kunpeng Zhong | create (Codex-assisted)
