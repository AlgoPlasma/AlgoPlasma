// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/level_set_projection.hpp>
#include "moment_cases.hpp"
#include <algorithm>
#include <limits>
#include <mpfr.h>

namespace {
using namespace moment_cases;
using Proof=ProjectionProof;

void reject(g::Result<LevelSetProjection> result,const std::string& code){
    if(result)throw std::runtime_error("accepted instead of "+code);
    const auto& failure=result.diagnostics.front();
    expect(failure.code==code,"expected "+code+", got "+failure.code+" "+failure.message);
}

void numeric_state(){
    const auto def=definition("z-.5");
    const auto request=cube();
    struct Restore {
        mpfr_exp_t old=mpfr_get_emax();
        bool inexact=mpfr_inexflag_p();
        ~Restore(){mpfr_set_emax(old);if(inexact)mpfr_set_inexflag();else mpfr_clear_inexflag();}
    } restore;
    expect(mpfr_set_emax(-10)==0,"MPFR setup");
    mpfr_clear_inexflag();
    const auto result=take(project_level_set(def,request));
    expect(mpfr_get_emax()==-10&&!mpfr_inexflag_p()&&result.maximum_error==0,
           "projection must isolate and restore the caller's MPFR state");
}

void plane(){
    auto request=cube();
    request.grid.first_cell={-3,-7,-4};
    request.grid.edges[2]={"0",".3","1"};
    auto input=definition("z-.3").input();
    std::reverse(input.rules.begin(),input.rules.end());
    input.surfaces={{{"interface"},{"F"},g::MaterialId{"low"},g::MaterialId{"high"}},
                    {{"reverse"},{"F"},g::MaterialId{"high"},g::MaterialId{"low"}},
                    {{"any"},{"F"},{},{}}};
    const auto field=take(check(input));
    const auto out=take(project_level_set(field,request));
    const auto& f=out.field;
    expect(f.grid_id==request.grid.id&&f.grid_version==request.grid.version&&
           f.geometry_version==request.geometry_version,"version binding");
    expect(f.source.value=="F"&&f.negative.value=="low"&&f.positive.value=="high"&&
           f.negative_region.value=="inside"&&f.positive_region.value=="outside","sign orientation");
    expect(f.tags.size()==2&&f.tags[0].value=="interface"&&f.tags[1].value=="any","surface selectors");
    expect(f.values.size()==12&&out.cells.size()==2,"node and cell shape");
    for(std::size_t i=0;i<12;i+=3){
        near(f.values[i],-.3);near(f.values[i+2],.7);
        expect(f.values[i+1]==0,"lost exact decimal zero");
    }
    expect(out.maximum_error<1e-15&&out.cells[0].proof==Proof::RegularTrace&&
           out.cells[1].proof==Proof::RegularTrace,"coincident zero trace");
    const auto offset=take(project_level_set(definition("z-.30000000000000000000001"),request,
                                             {1.e-14,true}));
    expect(offset.field.values[1]<0,"an uncertain decimal interval was snapped to zero");
    const auto reverse=take(project_level_set(definition(".3-z"),request));
    expect(reverse.field.values.front()>0&&reverse.field.values.back()<0&&reverse.field.values[1]==0,
           "reversed zero surface");

    request.grid.edges[2]={"0","1"};
    const auto flat=take(project_level_set(definition("z-.5"),request,{0,false}));
    expect(flat.maximum_error==0&&flat.cells[0].proof==Proof::Bracketed,"exact dyadic plane");
    auto other=request;
    other.grid.edges[0].back()="1.0";
    take(build_material_topology(flat.field,other,ConnectivityOnly{}));
    other.grid.edges[0].back()="1.01";
    const auto stale=build_material_topology(flat.field,other,ConnectivityOnly{});
    expect(!stale&&stale.diagnostics.at(0).code=="LEVEL_SET_GRID","same node count on a different lattice");
    request.grid.edges[0]={"0",".3","1"};
    request.grid.edges[1]={"0",".45","1"};
    request.grid.edges[2]={"0",".4",".55","1"};
    const auto tilted=take(project_level_set(definition("z-.43-.12*x-.05*y"),request));
    expect(tilted.maximum_error<1.e-14&&std::any_of(tilted.cells.begin(),tilted.cells.end(),
        [](const auto& c){return c.proof==Proof::RegularTrace;}),"transverse plane across multiple layers");
}

void smooth(){
    auto request=cube();
    request.grid.edges[0]={"0",".125",".35","1"};
    request.grid.edges[1]={"0",".3","1"};
    const auto field=definition("z-.43-.12*x-.05*y-1e-8*sin(2*pi*x)");
    const auto out=take(project_level_set(field,request,{3.e-8,false}));
    expect(out.maximum_error>0&&out.maximum_error<3.e-8,"outward smooth field error");
    for(const auto& cell:out.cells)expect(cell.proof==Proof::Bracketed,"strict vertical bracket");
    near(out.field.values[6],-.43-.12*.125-1.e-8*std::sin(pi/4));
    reject(project_level_set(field,request,{out.maximum_error/2,false}),"PROJECTION_TOLERANCE");
    std::cout<<"smooth graph bound="<<out.maximum_error<<'\n';
}

void hidden(){
    auto request=cube();
    const ProjectionQuality report{10,true};
    const auto sphere=definition("(x-.5)^2+(y-.5)^2+(z-.5)^2-.013");
    reject(project_level_set(sphere,request),"PROJECTION_UNRESOLVED_CELL");
    auto coarse=take(project_level_set(sphere,request,report));
    expect(coarse.cells[0].proof==Proof::Unresolved&&coarse.maximum_error>=.75,"uncertified interior sphere");
    for(const auto v:coarse.field.values)expect(v>0,"all sphere vertices should be outside");
    double previous=coarse.maximum_error;
    for(int n:{2,4,8}){
        for(auto& edges:request.grid.edges){
            edges.clear();
            for(int i=0;i<=n;++i)edges.push_back(std::to_string(double(i)/n));
        }
        const auto finer=take(project_level_set(sphere,request,report));
        const double h=1./n;
        // On every simplex the manufactured interpolation error is
        // sum_j h^2 t_j(1-t_j). Its maximum is at the cube centre.
        expect(finer.maximum_error<previous*.51&&finer.maximum_error<=1.51*h*h,
               "sphere bound failed to decrease quadratically");
        for(const auto& c:finer.cells)expect(c.error_bound>=.75*h*h,"underestimated sphere error");
        std::cout<<"sphere n="<<n<<" bound="<<finer.maximum_error<<'\n';
        previous=finer.maximum_error;
    }
    // A monotone bulk derivative alone can hide a boundary incursion.
    reject(project_level_set(definition("z+(x-.5)^2+(y-.5)^2-.013"),cube()),"PROJECTION_UNRESOLVED_CELL");
    reject(project_level_set(definition("x+z+(y-.5)^2-.013"),cube()),"PROJECTION_UNRESOLVED_CELL");
    reject(project_level_set(definition("1/(x-.33)"),cube(),report),"PROJECTION_DOMAIN");
    reject(project_level_set(definition("sqrt(x-.01)"),cube(),report),"PROJECTION_DOMAIN");
}

void quotas(){
    const auto source=definition("z-.5");
    auto request=cube();
    const auto used=take(project_level_set(source,request)).consumption;
    request.worker_count=4;
    request.budget.maximum_evaluations=used.evaluations;
    request.budget.maximum_records=used.records;
    take(project_level_set(source,request));
    --request.budget.maximum_evaluations;
    reject(project_level_set(source,request),"ANALYSIS_EVALUATION_BUDGET");
    request.budget.maximum_evaluations=used.evaluations;
    --request.budget.maximum_records;
    reject(project_level_set(source,request),"ANALYSIS_RECORD_BUDGET");
    request=cube();request.worker_count=0;
    reject(project_level_set(source,request),"PROJECTION_SCOPE");
    request=cube();request.limits.maximum_cells=0;
    reject(project_level_set(source,request),"TOPOLOGY_CELL_BUDGET");
    request=cube();request.grid.edges[2]={"1","0"};
    reject(project_level_set(source,request),"FACE_GRID_ORDER");
    reject(project_level_set(source,cube(),{std::numeric_limits<double>::quiet_NaN(),true}),"PROJECTION_QUALITY");
    auto input=source.input();
    input.rules[0].expression="F>0";
    reject(project_level_set(take(check(input)),cube()),"PROJECTION_RULES");
    input.functions.push_back({{"other"},"x"});
    input.rules[0].expression="other<0";
    reject(project_level_set(take(check(input)),cube()),"PROJECTION_RULES");
}

void meridian(){
    const std::vector<std::string> r{"0",".25","1"},z{"-.5",".75"};
    const CylindricalGridView grid{"rz","1",{0,0},r,z,FullTurnUniformSectors{5},{-1,-2,-3}};
    const auto field=definition("z-.1-.22*r",Coordinates::RPhiZ);
    const auto result=take(project_level_set(field,grid,options()));
    expect(result.cells.size()==2&&result.field.values.size()==6&&result.maximum_error<1.e-14,
           "single meridian for all sectors");
    for(const auto& cell:result.cells)expect(cell.proof==Proof::Bracketed,"cone graph");
    near(result.field.values[4],-.82);
    reject(project_level_set(definition("z-.5"),grid,options()),"PROJECTION_COORDINATES");
    reject(project_level_set(definition("z-.5+.05*r*cos(phi)",Coordinates::RPhiZ),grid,options()),"PROJECTION_ANGLE");
    auto extra=field.input();
    extra.functions.insert(extra.functions.begin(),{{"G"},"cos(phi)"});
    const auto ignored=take(project_level_set(take(check(extra)),grid,options()));
    expect(ignored.field.values==result.field.values,"unrelated source altered projection");
    extra.functions.back().expression="z-.5+.05*r*G";
    reject(project_level_set(take(check(extra)),grid,options()),"PROJECTION_ANGLE");
    auto small=options();small.limits.maximum_cells=9;
    reject(project_level_set(field,grid,small),"TOPOLOGY_CELL_BUDGET");
}
}
int main()try{
    plane();smooth();hidden();quotas();meridian();numeric_state();
    auto limited=cube();
    const auto tangent=take(project_level_set(definition("x^2+y-z"),limited));
    expect(tangent.cells.front().proof==Proof::RegularTrace,"strict fibre with a zero endpoint derivative");
    limited.budget.line.maximum_evaluations=0;
    reject(project_level_set(definition("x+sqrt(2)-1.414213562373095"),limited),"LINE_EVALUATION_BUDGET");
    std::cout<<"level set projection passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
