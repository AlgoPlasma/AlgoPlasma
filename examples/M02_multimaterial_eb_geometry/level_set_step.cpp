// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/level_set_projection.hpp>
#include <algoplasma/geometry/level_set_change.hpp>
#include <algoplasma/geometry/topology_resources.hpp>
#include <algoplasma/geometry/moments.hpp>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace algoplasma::geometry::implicit;
template<class T> T checked(algoplasma::geometry::Result<T> r){
    if(!r){
        const auto& d=r.diagnostics.front();
        throw std::runtime_error(d.code+" "+d.location+" "+d.message);
    }
    return std::move(*r.value);
}

using Table=PreparedMoments<MaterialConnectivity>;
double low_volume(const Table& table){
    const auto list=table.topology().fragments_at({0,0,0});
    double total=0;
    for(std::size_t i=0;i<list.size();++i)if(list[i].material.value=="low")
        total+=checked(checked(table.volume(list[i].address)).at({}));
    return total;
}

int main()try{
    CartesianGrid3 grid;
    grid.id="box";grid.version="1";
    for(auto& axis:grid.edges)axis={"0","1"};
    Input input;
    input.functions={{{"F"},"z-.375"}};
    input.materials={{"low"},{"high"}};
    input.rules={{{"below"},{"low"},"F<0"},{{"above"},{"high"},"F>0"}};
    const auto source=checked(check(std::move(input)));
    auto request=checked(make_topology_request(grid,"original","0",source,TopologyRoute::Connectivity));
    auto active=checked(prepare_moments(checked(build_material_topology(source,request,ConnectivityOnly{}))));

    // Initialization is a zero-motion trial. Keep the analytic table active.
    request.geometry_version="projected";
    auto initial=checked(project_level_set(source,request,{0,false}));
    const auto start=checked(build_material_topology(initial.field,request,ConnectivityOnly{}));
    if(std::abs(low_volume(checked(prepare_moments(start)))-low_volume(active))>1e-13)
        throw std::runtime_error("initialization moved the wall");

    // External driver. One exact constant-normal-speed update of this
    // signed-distance plane, in metres and seconds.
    auto field=initial.field;
    constexpr double speed=.25,dt=.125;
    for(auto& phi:field.values)phi-=speed*dt;
    request.version="1";
    request.geometry_version=field.geometry_version="physical-1";
    auto graph=checked(build_material_topology(field,request,ConnectivityOnly{}));
    const auto change=checked(compare_level_sets(start,graph,request.budget));
    auto candidate=checked(prepare_moments(graph));
    if(!change.displacement_bound||std::abs(low_volume(candidate)-.375-speed*dt)>1e-13)
        throw std::runtime_error("unexpected motion in this plane example");

    // The caller publishes only after all geometry and physical checks.
    // There is no coupled state in this example. A real driver transfers it here.
    active=std::move(candidate);
    std::cout<<"volume "<<low_volume(active)<<" m^3, displacement bound "
             <<*change.displacement_bound<<" m\n";
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
