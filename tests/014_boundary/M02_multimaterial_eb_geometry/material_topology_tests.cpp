// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/implicit_topology.hpp>
#include <iostream>
#include <stdexcept>
#include "material_topology_detail.hpp"
#include <atomic>
#include <cmath>
#include <cfenv>
#include <gmpxx.h>
namespace {
std::atomic<bool> numeric_fault{false};
std::atomic<std::size_t> numeric_saves{0};
}
extern "C" int __real_fegetenv(fenv_t*);
extern "C" int __wrap_fegetenv(fenv_t* env){++numeric_saves;if(numeric_fault.load())return -1;return __real_fegetenv(env);}
using namespace algoplasma::geometry::implicit;
namespace {
void require(bool b,const char* message){if(!b)throw std::runtime_error(message);}
AnalysisBudget budget(){AnalysisBudget b;b.maximum_nodes=200000000;b.maximum_evaluations=200000000;b.maximum_records=200000000;b.maximum_comparisons=20000000;b.maximum_location_calls=1000000;return b;}
CheckedDefinition definition(const std::string& expression,bool pure=false){Input in;in.functions={{{"f"},expression}};in.materials={{"A"}};in.rules={{{"a"},{"A"},"f<0"}};if(!pure){in.materials.push_back({"B"});in.rules.push_back({{"b"},{"B"},"f>0"});}auto d=check(std::move(in));require(static_cast<bool>(d),"checked original definition");return *d.value;}
MaterialTopologyRequest request(){MaterialTopologyRequest r;r.grid.id="public-material";r.grid.version="g1";r.geometry_version="geometry1";r.version="graph1";r.grid.edges={{{"-1","1"},{"-1","1"},{"-1","1"}}};r.budget=budget();return r;}
ImplicitTopologySnapshot graph(Input in,MaterialTopologyRequest r=request()){
    auto d=check(std::move(in));if(!d)for(const auto& e:d.diagnostics)std::cerr<<e.code<<": "<<e.message<<" @"<<e.location<<"\n";require(static_cast<bool>(d),"valid original input");auto result=build_material_topology(*d.value,r);
    if(!result){for(const auto& e:result.diagnostics)std::cerr<<e.code<<": "<<e.message<<'\n';}
    else if(!result.value->snapshot)for(const auto& f:result.value->failures)for(const auto& e:f.diagnostics)std::cerr<<f.stage<<": "<<e.code<<": "<<e.message<<'\n';
    require(result&&result.value->snapshot,"complete original material graph");return *result.value->snapshot;
}
Input pair_input(std::string expression){Input in;in.functions={{{"f"},std::move(expression)}};in.materials={{"A"},{"B"}};in.rules={{{"a"},{"A"},"f<0"},{{"b"},{"B"},"f>0"}};return in;}
std::vector<const ImplicitFaceRecord*> interfaces(const ImplicitTopologySnapshot& g){std::vector<const ImplicitFaceRecord*> out;for(const auto& f:g.faces())if(f.role==algoplasma::geometry::FaceRole::MaterialInterface)out.push_back(&f);return out;}
const ImplicitFaceRecord& interface(const ImplicitTopologySnapshot& g){auto fs=interfaces(g);require(fs.size()==1,"one complete logical interface");return *fs[0];}
ExactPhysicalPoint point(std::string x,std::string y,std::string z){return {Coordinates::XYZ,{std::move(x),std::move(y),std::move(z)}};}
NormalQueryRequest normal_request(){NormalQueryRequest r;r.budget=budget();return r;}
detail::SupportQ exact(const std::string& s){return detail::SupportQ(s.c_str());}
void certified_half(const CertifiedNormal& n){
    require(n.state==CertifiedNormalState::Certified&&n.target_reached&&n.unit_components,"certified complete unit vector");
    auto half=detail::SupportQ(1,2),width=detail::SupportQ("1/1000000000000");
    for(unsigned axis:{0u,2u}){auto lower=exact(n.unit_components->at(axis).lower),upper=exact(n.unit_components->at(axis).upper);require(upper-lower<=width,"actual returned width");if(upper<=0){auto a=-upper,b=-lower;lower=a;upper=b;}require(lower>=0&&lower*lower<=half&&upper*upper>=half,"outward enclosure of analytic 1/sqrt(2)");}
}
void fold(bool equivalent){
    auto r=request();r.grid.edges={{{"-1","1"},{"0","1"},{"-2","1"}}};auto g=graph(pair_input(equivalent?"max(z+x,z-x)":"z+abs(x)"),r);require(g.fragments().size()==2,"two real fold components");const auto& f=interface(g);auto s=f.geometry.piecewise_support();require(s&&s->pieces().size()==2,"one folded face with two smooth pieces");
    auto ridge=point("0","1/3","0");auto hit=s->query(ridge,budget());require(hit&&hit.value->location==FacePointState::Interior&&hit.value->crease&&!hit.value->boundary&&hit.value->pieces.size()==2,"ridge is logical interior with both incident pieces");
    auto edge=s->query(point("0","0","0"),budget());require(edge&&edge.value->location==FacePointState::Boundary,"actual outer boundary differs from crease");auto n=g.reference_normals(f.id,ridge,normal_request());require(n&&n.value->state==GeometryQueryState::Complete&&n.value->normals.size()==2,"two ridge directions without averaging");for(const auto& x:n.value->normals)certified_half(x.normal);
    for(const auto& incidence:g.incidences())if(incidence.face==f.id){auto out=g.outward_normals(incidence.id,ridge,normal_request());require(out&&out.value->normals.size()==2,"both fragment outward directions");const auto& material=g.fragments()[incidence.fragment.ordinal()].material;for(const auto& x:out.value->normals){certified_half(x.normal);auto z=exact(x.normal.exact_ray[2]);require(material.value=="A"?z>0:z<0,"analytic material outward orientation");}}
}
Input l_input(bool reverse){Input in;if(reverse)in.functions={{{"q"},"-z"},{{"p"},"x"}};else in.functions={{{"p"},"x"},{{"q"},"-z"}};in.materials={{"A"},{"B"}};in.rules={{{"corner"},{"A"},"p<0&&q>0"},{{"rest"},{"B"},"p>0||q<0"}};return in;}
void mixed(bool reverse){auto g=graph(l_input(reverse));const auto& f=interface(g);require(f.geometry.piecewise_support()->pieces().size()==2,"L smooth pieces");require(f.direction.kind==ImplicitDirectionKind::Piecewise&&!f.direction.source,"mixed source face has explicit piecewise direction");for(const auto& b:f.direction.piecewise->bindings()){int expected=b.original_source.value=="p"?1:-1;if(reverse)expected=-expected;require(b.source_to_face_sign==expected,"tau from actual original side identities");}
    for(const auto& p:{point("0","1/3","-1/2"),point("-1/2","1/3","0")})for(const auto& incidence:g.incidences())if(incidence.face==f.id){auto q=g.outward_normals(incidence.id,p,normal_request());require(q&&q.value->state==GeometryQueryState::Complete&&q.value->normals.size()==1,"one actual smooth patch at selected L point");const auto& ray=q.value->normals[0].normal.exact_ray;auto sum=exact(ray[0])+exact(ray[2]);require(g.fragments()[incidence.fragment.ordinal()].material.value=="A"?sum>0:sum<0,"outward L geometry invariant under source declaration order");}
}
void coincident(bool high=false) {
    Input in;
    if (high) in.functions = {{{"p"}, "x+2*z"}, {{"q"}, "-x-2*z"}};
    else in.functions = {{{"p"}, "z"}, {{"q"}, "-z"}};
    in.materials = {{"A"}, {"B"}};
    in.rules = {{{"a"}, {"A"}, "p<0||q>0"}, {{"b"}, {"B"}, "p>0||q<0"}};

    auto g = graph(std::move(in));
    const auto& f = interface(g);
    require(f.geometry.piecewise_support()->pieces().size() == 1
            && f.direction.kind == ImplicitDirectionKind::Piecewise,
            "coincident sources share one physical area");

    auto request = normal_request();
    if (high) request.maximum_component_width = "1e-5000";
    const auto probe = high ? point("0", "1/3", "0") : point("1/3", "1/5", "0");
    auto n = g.reference_normals(f.id, probe, request);
    const auto expected = high ? GeometryQueryState::Unresolved : GeometryQueryState::Complete;
    require(n && n.value->state == expected && n.value->normals.size() == 1
            && n.value->normals[0].bindings.size() == 2,
            "one reference ray preserves both original bindings");
    bool plus = false, minus = false;
    for (const auto& b : n.value->normals[0].bindings) {
        plus |= b.source_to_face_sign == 1;
        minus |= b.source_to_face_sign == -1;
    }
    require(plus && minus, "reverse source coincidence retains opposite tau");
}

void limits(){auto d=definition("x");auto r=request();r.budget.maximum_nodes=100;r.budget.maximum_records=1000000;auto stopped=build_material_topology(d,r);require(stopped&&!stopped.value->snapshot&&!stopped.value->failures.empty()&&stopped.value->consumption.nodes>0,"nonzero construction stop publishes no partial graph");auto g=graph(pair_input("x"));const auto& face=*interface(g).geometry.piecewise_support();auto b=budget();b.maximum_nodes=1;auto q=face.query(point("0","0","0"),b);require(q&&q.value->state==GeometryQueryState::Stopped&&!q.value->owner&&!q.value->location&&q.value->pieces.empty()&&q.value->features.empty(),"query stop clears owner/hits/location");
    detail::AnalysisWork work{budget(),{}};work.budget.maximum_nodes=0;try{detail::AnalysisScope scope(work);detail::charge_node();}catch(const detail::Failure&){}require(work.failure.has_value(),"actual local node stop");auto before=work.used;auto first=work.failure->code;auto again=detail::geometry_internal::face_query_with_work(face,detail::SupportPoint3{},work);require(again&&again.value->state==GeometryQueryState::Stopped&&again.value->diagnostics[0].code==first&&detail::equal_consumption(before,work.used),"stopped same ledger reentry has zero growth and original cause");auto request_again=request();auto graph_again=detail::material_topology_with_work(d,request_again,work);require(graph_again&&!graph_again.value->snapshot&&detail::equal_consumption(before,work.used),"construction also respects shared stopped ledger");
    auto saves=numeric_saves.load();numeric_fault=true;auto bypass=detail::geometry_internal::face_query_with_work(face,detail::SupportPoint3{},work);numeric_fault=false;require(bypass&&bypass.value->diagnostics[0].code==first&&numeric_saves.load()==saves&&detail::equal_consumption(before,work.used),"real local stop bypasses numeric setup and keeps first cause");
    detail::AnalysisWork parent{budget(),{}};parent.budget.maximum_nodes=0;auto gate=std::make_shared<detail::SharedAnalysisBudget>(parent);detail::AnalysisWork stopped_worker{parent.budget,{},std::nullopt,gate};try{detail::AnalysisScope scope(stopped_worker);detail::charge_node();}catch(const detail::Failure&){}require(gate->stopped(),"actual shared budget stop");detail::AnalysisWork sibling{budget(),{},std::nullopt,gate};saves=numeric_saves.load();numeric_fault=true;auto shared=detail::geometry_internal::face_query_with_work(face,detail::SupportPoint3{},sibling);numeric_fault=false;require(shared&&shared.value->state==GeometryQueryState::Stopped&&numeric_saves.load()==saves&&sibling.used.nodes==0&&sibling.used.records==0,"shared stop bypasses environment with zero local growth");
    auto relation_request=request();relation_request.limits.maximum_relations=1;detail::AnalysisWork relation_work{budget(),{}};auto relation=detail::material_topology_with_work(d,relation_request,relation_work);require(relation&&!relation.value->snapshot&&relation_work.failure&&relation_work.failure->code=="TOPOLOGY_RELATION_BUDGET","actual nonzero relation quota enforced globally");auto paid=relation_work.used;auto retry=detail::material_topology_with_work(d,relation_request,relation_work);require(retry&&!retry.value->snapshot&&detail::equal_consumption(paid,relation_work.used),"private scale stop is latched across reentry");
    Input in;in.functions={{{"p"},"x"},{{"q"},"z"}};in.materials={{"A"},{"B"},{"C"}};in.rules={{{"a"},{"A"},"p<0"},{{"b"},{"B"},"p>0&&q<0"},{{"c"},{"C"},"p>0&&q>0"}};auto three=check(std::move(in));require(bool(three),"valid three-material quota input");auto source_request=request();source_request.limits.maximum_source_bindings=2;auto binding_stop=build_material_topology(*three.value,source_request);require(binding_stop&&!binding_stop.value->snapshot&&!binding_stop.value->failures.empty(),"source binding quota accumulates across three separate faces");bool source_cause=false;for(const auto& failure:binding_stop.value->failures)for(const auto& diagnostic:failure.diagnostics)source_cause|=diagnostic.code=="TOPOLOGY_SOURCE_BINDING_BUDGET";require(source_cause,"actual total source binding first cause");
}

}
int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("expected one test name");
    const std::string name = argv[1];
    if (name == "fold") {
        fold(false);
    } else if (name == "directions") {
        mixed(true);
        coincident();
    } else if (name == "limits") {
        limits();
    } else throw std::runtime_error("unknown test: " + name);
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:13 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
