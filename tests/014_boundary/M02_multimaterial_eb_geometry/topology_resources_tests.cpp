// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/topology_resources.hpp>
#include "moment_cases.hpp"
#include <limits>

namespace {
using namespace moment_cases;
constexpr auto max_count=std::numeric_limits<std::size_t>::max();
constexpr auto max_index=std::numeric_limits<std::int64_t>::max();

template<class T>
void reject(const g::Result<T>& result,const std::string& code){
    expect(!result&&!result.diagnostics.empty()&&result.diagnostics.front().code==code,
           "expected "+code);
}

void plane(){
    auto grid=cube().grid;
    grid.first_cell={-20,-3,-1};
    const auto field=definition("z-.48-.17*x-.07*y");
    MaterialTopologyRequest raw;
    raw.grid=grid;
    raw.geometry_version="g";raw.version="v";
    reject(build_material_topology(field,raw,ConnectivityOnly{}),"ANALYSIS_RECORD_BUDGET");
    auto request=take(make_topology_request(grid,"g","v"));
    const auto compact=take(make_topology_request(grid,"g","v",field,TopologyRoute::Connectivity));
    expect(request.version=="v"&&request.geometry_version=="g"&&request.grid.first_cell==grid.first_cell,
           "version or index changed");
    expect(compact.budget.maximum_records<request.budget.maximum_records,"compact allowance");
    const auto graph=take(build_material_topology(field,compact,ConnectivityOnly{}));
    const auto full=snapshot(build_material_topology(field,request));
    std::cout<<"plane records compact="<<graph.statistics().work.records
             <<" snapshot="<<full.consumption().records<<'\n';
    expect(graph.statistics().fragments==2&&full.fragments().size()==2&&
           full.faces().size()==graph.statistics().faces,"plane representations disagree");
    request.budget.maximum_records=AnalysisBudget{}.maximum_records;
    reject(build_material_topology(field,request,ConnectivityOnly{}),"ANALYSIS_RECORD_BUDGET");
    request.budget=compact.budget;
    request.limits.maximum_faces=5;
    reject(build_material_topology(field,request,ConnectivityOnly{}),"TOPOLOGY_FACE_BUDGET");

    const auto longer=definition("z-.48-.17*x-.07*y-.011*y-.013*x-.017*y-.019*x");
    const auto expanded=take(make_topology_request(grid,"g","v",longer));
    expect(expanded.budget.maximum_records>take(make_topology_request(grid,"g","v")).budget.maximum_records,
           "checked syntax size must affect the estimate");
}

void shared_plane(){
    auto grid=cube().grid;
    grid.edges[0]={"0",".17",".35","1"};
    grid.edges[1]={"0",".13",".7","1"};
    const auto field=definition("z-.48-.17*x-.07*y");
    auto request=take(make_topology_request(grid,"g","v"));
    const auto full=snapshot(build_material_topology(field,request));
    expect(full.cells().size()==9&&full.fragments().size()==18,"plane through shared grid face");
    const auto compact=take(make_topology_request(grid,"g","v",TopologyRoute::Connectivity));
    const auto graph=take(build_material_topology(field,compact,ConnectivityOnly{}));
    expect(graph.statistics().fragments==18,"plane through compact neighbors");
    std::cout<<"shared plane records="<<full.consumption().records
             <<" compact="<<graph.statistics().work.records<<'\n';
    request.budget.maximum_records=full.consumption().records-1;
    const auto limited=take(build_material_topology(field,request));
    expect(!limited.snapshot&&!limited.failures.empty()&&limited.consumption.records<=request.budget.maximum_records,
           "snapshot crossed explicit ledger limit");
}

void regular(){
    auto grid=cube().grid;
    for(auto& edges:grid.edges){
        edges.clear();
        for(int i=0;i<=17;++i)edges.push_back(std::to_string(i));
    }
    auto request=take(make_topology_request(grid,"g","v",TopologyRoute::Connectivity));
    const auto field=definition("x+1");
    const auto graph=take(build_material_topology(field,request,ConnectivityOnly{}));
    const auto& stats=graph.statistics();
    std::cout<<"regular records="<<stats.work.records<<'\n';
    expect(stats.cells==4913&&stats.fragments==4913&&stats.faces==3*18*17*17&&stats.incidences==6*4913,
           "regular physical table");
    expect(request.limits.maximum_identity_characters==MaterialTopologyLimits{}.maximum_identity_characters&&
           request.limits.maximum_cells>=4913&&
           request.limits.maximum_signature_characters<max_count,"finite scaled quotas");
    request.limits.maximum_cells=4096;
    reject(build_material_topology(field,request,ConnectivityOnly{}),"TOPOLOGY_CELL_BUDGET");
}

void sectors(){
    const std::vector<std::string> axis{"0.00","2"},annulus{"0.01","2"},z{"-1","1"};
    const auto field=definition("z-.35");
    const CylindricalGridView view{"ring","1",{0,0},axis,z,FullTurnUniformSectors{1},{-7,-3,-22}};
    const CylindricalGridView hole{"ring","1",{0,0},annulus,z,FullTurnUniformSectors{1},{-7,-3,-22}};
    auto options=take(make_topology_options(view,"g","v"));
    const auto ordinary=take(make_topology_options(hole,"g","v",field));
    expect(options.budget.maximum_records<ordinary.budget.maximum_records,"missing collapsed axis");
    const auto a=snapshot(build_material_topology(field,view,options));
    const auto b=snapshot(build_material_topology(field,hole,ordinary));
    std::cout<<"one-sector axis records="<<a.consumption().records
             <<" annular records="<<b.consumption().records<<'\n';
    expect(a.cells().size()==1&&a.fragments().size()==2&&a.faces().size()+2==b.faces().size(),
           "single sector axis or seam");
    options.budget.maximum_records=1;
    const auto denied=take(build_material_topology(field,view,options));
    expect(!denied.snapshot&&!denied.failures.empty()&&denied.consumption.records<=1,
           "cylindrical record quota");
    auto large=view;
    large.angular=FullTurnUniformSectors{5000};
    expect(take(make_topology_options(large,"g","v")).limits.maximum_cells>=5000,
           "sectors count as physical cells");
}

void bad_inputs(){
    auto grid=cube().grid;
    reject(make_topology_request(grid,"","v"),"TOPOLOGY_INPUT_VERSION");
    reject(make_topology_request(grid,"g",std::string(257,'v')),"TOPOLOGY_INPUT_VERSION");
    reject(make_topology_request(grid,"g","v",TopologyRoute::Connectivity,0),"TOPOLOGY_INPUT_SIZE");
    reject(make_topology_request(grid,"g","v",TopologyRoute::Connectivity,max_count),"FACE_GRID_SIZE");
    reject(make_topology_request(grid,"g","v",static_cast<TopologyRoute>(19)),"TOPOLOGY_INPUT_ROUTE");
    grid.halo=true;
    reject(make_topology_request(grid,"g","v"),"MATERIAL_TOPOLOGY_SCOPE_UNSUPPORTED");
    grid.halo=false;
    grid.first_cell[2]=max_index;
    reject(make_topology_request(grid,"g","v"),"FACE_GRID_INDEX");
    grid.first_cell[2]=-1;
    grid.edges[1]={"1","1.00"};
    reject(make_topology_request(grid,"g","v"),"FACE_GRID_ORDER");
    grid.edges[1]={"invalid","1"};
    reject(make_topology_request(grid,"g","v"),"LINE_NUMBER");
    grid.edges[1].clear();
    reject(make_topology_request(grid,"g","v"),"FACE_GRID_EDGES");

    const std::vector<std::string> radial{"0","1","2"},z{"-1","1"},negative{"-1","1"};
    CylindricalGridView view{"ring","1",{0,0},radial,z,FullTurnUniformSectors{0}};
    reject(make_topology_options(view,"g","v"),"CYLINDRICAL_SECTORS");
    view.angular=FullTurnUniformSectors{max_count};
    reject(make_topology_options(view,"g","v"),"FACE_GRID_INDEX");
    view.angular=FullTurnUniformSectors{max_count/8};
    reject(make_topology_options(view,"g","v"),"FACE_GRID_SIZE");
    view.angular=FullTurnUniformSectors{max_count/2048};
    reject(make_topology_options(view,"g","v"),"FACE_GRID_SIZE");
    const CylindricalGridView explicit_view{"ring","1",{0,0},radial,z,CylindricalAngularEdges{z,true}};
    reject(make_topology_options(explicit_view,"g","v"),"CYLINDRICAL_ANGULAR_LAYOUT_UNSUPPORTED");
    const CylindricalGridView invalid{"ring","1",{0,0},negative,z,FullTurnUniformSectors{1}};
    reject(make_topology_options(invalid,"g","v"),"CYLINDRICAL_RADIUS");
}
}
int main()try{
    plane();shared_plane();regular();sectors();bad_inputs();
    std::cout<<"topology resources passed\n";
}catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
