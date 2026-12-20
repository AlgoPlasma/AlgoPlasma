// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/exact_adapter.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
using namespace algoplasma::geometry;
using Json=nlohmann::json;
namespace {
int checks=0;
void check(bool yes,const std::string& msg) {++checks;if(!yes)throw std::runtime_error(msg);}
template<class T> T take(Result<T> r) {
    if(!r){std::string s;for(auto& d:r.diagnostics)s+=d.code+"@"+d.location+": "+d.message+"; ";throw std::runtime_error(s);}return std::move(*r.value);
}
template<class T> void rejects(const Result<T>& r,const std::string& code) {
    check(!r,"expected rejection "+code);check(!r.value,"failure has no success object");
    check(!r.diagnostics.empty(),"diagnostic is present");check(r.diagnostics.front().code==code,"diagnostic code expected "+code+", got "+r.diagnostics.front().code);
    check(!r.diagnostics.front().location.empty(),"diagnostic includes declaration location/ID");
}
void close(double x,double y) {check(std::isfinite(x),"finite numeric output");check(std::abs(x-y)<=2e-13+2e-13*std::abs(y),"numeric tolerance: "+std::to_string(x)+" vs "+std::to_string(y));}

DefinitionInput base() {
    DefinitionInput d;d.coordinates.kind=Coordinates::Cartesian2;d.coordinates.length_unit="m";
    d.materials={MaterialId{"fluid"},MaterialId{"solid"}};
    d.regions={{{"A"},{"fluid"}},{{"B"},{"solid"}}};
    d.sources={{{"wall"},Operation::Affine,{"1","0"},"-1/3",{}}};
    d.root={"cut"};
    d.partition={{{"cut"},std::nullopt,SourceId{"wall"},SplitUseId{"a"},SplitUseId{"b"}},{{"a"},RegionTag{"A"},std::nullopt,std::nullopt,std::nullopt},{{"b"},RegionTag{"B"},std::nullopt,std::nullopt,std::nullopt}};
    d.surfaces={{{"wall_surface"},{"cut"},std::nullopt,std::nullopt,std::nullopt,std::nullopt}};
    return d;
}
DefinitionInput rz(bool full=true) {
    auto d=base();d.coordinates.kind=Coordinates::CylindricalRZ;d.coordinates.angle_unit="rad";
    d.coordinates.full_circle=full;d.coordinates.theta_start="0";if(!full)d.coordinates.theta_width="3/2";return d;
}
DefinitionInput read(const std::string& dir,const std::string& name){return take(read_json_file(dir+"/"+name+".json"));}

void input_test(const std::string& dir) {
    auto d=base();auto file=take(load_geometry_file(dir+"/normal.json"));auto prog=take(prepare_geometry(d));
    for(auto x:{"0","1/3","1"})check(take(file.evaluate({"wall"},{x,"0"})).sign==take(prog.evaluate({"wall"},{x,"0"})).sign,"file/programmatic semantics");
    std::ifstream f(dir+"/normal.json");Json j;f>>j;
    auto parse_bad=[&](Json x,const std::string& code){rejects(parse_json(x.dump()),code);};
    auto x=j;x["mystery"]=0;parse_bad(x,"UNKNOWN_FIELD");x=j;x["sources"][0]["mystery"]=0;parse_bad(x,"UNKNOWN_FIELD");
    x=j;x["schema_version"]=2;parse_bad(x,"SCHEMA_VERSION");x=j;x["schema_version"]=1.0;parse_bad(x,"SCHEMA_VERSION");
    x=j;x["sources"][0]["op"]="sphere";parse_bad(x,"SOURCE_CAPABILITY");
    x=j;x["sources"][0]["a"][0]=1.0;parse_bad(x,"TYPE");
    x=j;x["coordinates"]["kind"]="RZ_guess";parse_bad(x,"COORDINATE_CAPABILITY");
    rejects(parse_json("{\"schema_version\":1,\"schema_version\":1}"),"DUPLICATE_KEY");
    rejects(parse_json("{\"a\":[{\"x\":1,\"x\":2}]}"),"DUPLICATE_KEY");
    rejects(parse_json("{"),"JSON_SYNTAX");
    d=base();d.sources.push_back(d.sources[0]);rejects(prepare_geometry(d),"DUPLICATE_ID");
    d=base();d.sources[0].offset="NaN";rejects(prepare_geometry(d),"EXACT_NUMBER");
    d=base();d.coordinates.length_unit="furlong";rejects(prepare_geometry(d),"LENGTH_UNIT");
    d=base();d.coordinates.kind=Coordinates::Unspecified;rejects(prepare_geometry(d),"COORDINATE_CAPABILITY");
    d=base();d.sources[0].coefficients={"1"};rejects(prepare_geometry(d),"DIMENSION");
    d=base();d.sources[0].coefficients={"0","0"};d.sources[0].offset="0";rejects(prepare_geometry(d),"ZERO_SOURCE");
    d=base();d.sources[0].coefficients={"0","0"};d.sources[0].offset="2";check(take(take(prepare_geometry(d)).evaluate({"wall"},{"0","0"})).sign==Sign::Positive,"nonzero constant source is valid classification");
    d=base();d.partition[0].positive.reset();rejects(prepare_geometry(d),"MISSING_BRANCH");
    d=base();d.partition[0].source=SourceId{"missing"};rejects(prepare_geometry(d),"UNKNOWN_SOURCE");
    d=base();d.partition[0].negative=SplitUseId{"missing"};rejects(prepare_geometry(d),"UNKNOWN_USE");
    d=base();d.partition[0].negative=SplitUseId{"cut"};rejects(prepare_geometry(d),"PARTITION_CYCLE");
    d=base();d.regions[0].material={"unknown"};rejects(prepare_geometry(d),"UNKNOWN_MATERIAL");
    d=base();d.sources.push_back({{"loop"},Operation::Negate,{},"",{{"loop"}}});rejects(prepare_geometry(d),"SOURCE_CYCLE");
    d=base();d.sources.push_back({{"ref"},Operation::Negate,{},"",{{"absent"}}});rejects(prepare_geometry(d),"UNKNOWN_SOURCE");
    d=rz();d.coordinates.full_circle.reset();rejects(prepare_geometry(d),"MISSING_ANGULAR_DOMAIN");
    d=rz(false);d.coordinates.theta_width="0";rejects(prepare_geometry(d),"ANGULAR_DOMAIN");
    d=rz(false);d.coordinates.theta_width="1e-400";rejects(prepare_geometry(d),"ANGULAR_DOMAIN");
    d=rz();d.coordinates.angle_unit="turn";rejects(prepare_geometry(d),"ANGLE_UNIT");
    d=base();d.coordinates.full_circle=false;rejects(prepare_geometry(d),"COORDINATE_FIELDS");
    d=base();d.surfaces[0].negative_material=MaterialId{"solid"};rejects(prepare_geometry(d),"SELECTOR_SCOPE");
    rejects(load_geometry_file(dir+"/invalid_missing_branch.json"),"MISSING_BRANCH");
    rejects(read_json_file(dir+"/absent.json"),"FILE_IO");
    d=base();d.sources[0].offset="1e4095";auto huge_checked=take(normalize_validate(d));
    check(bool(prepare(huge_checked)),"normalized scientific expansion can safely prepare");
    d=base();d.sources[0].offset="1e4096";rejects(normalize_validate(d),"EXACT_NUMBER");
    d=base();d.coordinates.length_unit="mm";d.sources[0].offset="1e-4095";
    rejects(normalize_validate(d),"EXACT_NUMBER"); // conversion adds denominator digits: explicit budget failure
    d=base();d.sources.clear();d.partition={{{"uniform"},RegionTag{"A"},{},{},{}}};d.root={"uniform"};d.surfaces.clear();
    auto uniform=take(prepare_geometry(d));check(take(uniform.classify({"123","456"})).material->value=="fluid","source-free uniform material");
    d=base();SourceId previous{"wall"};
    for(int i=0;i<257;++i){SourceId id{"deep"+std::to_string(i)};d.sources.push_back({id,Operation::Negate,{},"",{previous}});previous=id;}
    rejects(prepare_geometry(d),"INPUT_BUDGET");
    std::reverse(d.sources.begin(),d.sources.end());rejects(prepare_geometry(d),"INPUT_BUDGET");
}

void metric_test() {
    auto c=take(prepare_geometry(base()));auto p=take(c.physical_point({1,2}));close(p[0],1);close(p[1],2);close(p[2],0);
    auto grad=take(c.physical_gradient({1,2},{3,4}));close(grad[0],3);close(grad[1],4);close(take(c.metric(0)).volume_jacobian,1);
    auto g=take(prepare_geometry(rz(false)));double pi=std::acos(-1.);
    auto x=take(g.physical_point({2,3},pi/2));close(x[0],0);close(x[1],2);close(x[2],3);
    auto v=take(g.physical_gradient({2,3},{4,6,5},pi/2));close(v[0],-3);close(v[1],4);close(v[2],5);
    auto m=take(g.metric(2));close(m.volume_jacobian,2);close(m.radial_face,2);close(m.theta_face,1);close(m.axial_face,2);
    close(take(g.metric(0)).radial_face,0);close(g.theta_width_radians(),1.5);
    // Independently integrate Jacobian on a cylindrical shell: midpoint is exact for linear r.
    double volume=0;int n=8;for(int i=0;i<n;++i)volume+=take(g.metric(1+(i+.5)*2/n)).volume_jacobian*(2./n)*4*g.theta_width_radians();
    close(volume,1.5*(9-1)/2*4);
    auto nx=take(c.grid_face_normal(FaceAxis::X,0));close(nx.cartesian_normals[0][0],1);
    auto nr=take(g.grid_face_normal(FaceAxis::R,2,pi/2));close(nr.cartesian_normals[0][0],0);close(nr.cartesian_normals[0][1],1);
    auto nt=take(g.grid_face_normal(FaceAxis::Theta,2,pi/2));close(nt.cartesian_normals[0][0],-1);close(nt.cartesian_normals[0][1],0);
    check(take(g.grid_face_normal(FaceAxis::R,0)).state==NormalState::AxisRadialIndeterminate,"zero-area axis face does not invent direction");
    rejects(g.grid_face_normal(FaceAxis::R,1),"THETA_REQUIRED");rejects(c.grid_face_normal(FaceAxis::R,0),"FACE_AXIS");
    auto full=take(prepare_geometry(rz()));close(full.theta_width_radians(),2*pi);check(full.capabilities().full_revolution_rz_topology_support,"full revolution support");
    check(!g.capabilities().full_revolution_rz_topology_support,"sector metric does not claim complete topology support");
    auto degrees=rz(false);degrees.coordinates.angle_unit="deg";degrees.coordinates.theta_start="90";degrees.coordinates.theta_width="180";
    auto dg=take(prepare_geometry(degrees));close(dg.theta_start_radians(),pi/2);close(dg.theta_width_radians(),pi);
    rejects(g.physical_point({1,2}),"THETA_REQUIRED");rejects(g.physical_gradient({1,2},{1,0,0}),"THETA_REQUIRED");
    rejects(g.physical_gradient({0,2},{1,0,0},0),"AXIS_LIMIT_REQUIRED");
    close(take(g.physical_point({0,2}))[2],2);close(take(g.physical_gradient({0,2},{0,0,3}))[2],3);
    rejects(g.metric(-1),"NEGATIVE_RADIUS");rejects(g.metric(std::numeric_limits<double>::infinity()),"NONFINITE");
    rejects(g.physical_point({1,2},std::numeric_limits<double>::quiet_NaN()),"NONFINITE");
    rejects(g.physical_gradient({0,2},{0,0,3},std::numeric_limits<double>::quiet_NaN()),"NONFINITE");
    rejects(g.physical_gradient({1,2},{0,0}),"DIMENSION");
}
void normals_test(const std::string& dir) {
    auto d=base();d.sources[0].coefficients={"3","4"};d.sources[0].offset="0";auto g=take(prepare_geometry(d));
    auto n=take(g.normal({"wall"},{"0","0"}));check(n.state==NormalState::Smooth,"smooth affine normal");close(n.cartesian_normals[0][0],.6);close(n.cartesian_normals[0][1],.8);
    d.sources[0].coefficients={"3e-400","4e-400"};g=take(prepare_geometry(d));n=take(g.normal({"wall"},{"0","0"}));close(n.cartesian_normals[0][0],.6);close(n.cartesian_normals[0][1],.8);
    auto cd=read(dir,"corner");cd.sources.push_back({{"neg"},Operation::Negate,{},"",{{"corner"}}});auto cg=take(prepare_geometry(cd));
    auto corner=take(cg.normal({"corner"},{"0","0"}));check(corner.state==NormalState::MultipleActiveBranches&&corner.cartesian_normals.size()==2,"multiple normals at corner");
    auto neg=take(cg.normal({"neg"},{"0","0"}));close(neg.cartesian_normals[0][0],-1);close(neg.cartesian_normals[1][1],-1);
    auto rg=take(prepare_geometry(rz()));rejects(rg.normal({"wall"},{"1/3","0"}),"THETA_REQUIRED");
    auto rn=take(rg.normal({"wall"},{"1/3","0"},std::acos(-1.)/2));close(rn.cartesian_normals[0][0],0);close(rn.cartesian_normals[0][1],1);
    auto axis=rz();axis.sources[0].offset="0";auto ag=take(prepare_geometry(axis));auto an=take(ag.normal({"wall"},{"0","0"}));check(an.state==NormalState::AxisRadialIndeterminate&&an.cartesian_normals.empty(),"axis does not invent radial Cartesian direction");
    axis.sources[0].coefficients={"0","1"};ag=take(prepare_geometry(axis));close(take(ag.normal({"wall"},{"0","0"})).cartesian_normals[0][2],1);
    axis.sources[0].coefficients={"1e-400","1"};ag=take(prepare_geometry(axis));
    rejects(ag.normal({"wall"},{"1","-1e-400"}),"THETA_REQUIRED");
    rejects(g.normal({"wall"},{"1","0"}),"NOT_ON_ZERO_SET");
}

}
int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("expected a fixture directory");
    const std::string dir = argv[1];
    input_test(dir);
    metric_test();
    normals_test(dir);
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 15:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
