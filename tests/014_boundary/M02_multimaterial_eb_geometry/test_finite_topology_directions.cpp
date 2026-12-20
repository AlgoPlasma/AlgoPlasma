// SPDX-License-Identifier: GPL-3.0-only
#include "finite_geometry_detail.hpp"
#include "material_topology_detail.hpp"
#include <iostream>
#include <stdexcept>
#include <set>
#include <gmpxx.h>
namespace g=algoplasma::geometry;namespace v=g::implicit;namespace d=v::detail;
namespace { std::size_t checks=0; }
namespace {
void check(bool b,const char* m){++checks;if(!b)throw std::runtime_error(m);}
template<class T>T take(g::Result<T> r){if(!r){std::string m;for(const auto& e:r.diagnostics)m+=e.code+":"+e.message+";";throw std::runtime_error(m);}return std::move(*r.value);}
v::AnalysisBudget budget(){v::AnalysisBudget b;b.maximum_traces=4096;b.maximum_nodes=200000000;b.maximum_records=200000000;b.maximum_comparisons=200000000;b.maximum_evaluations=200000000;b.maximum_location_calls=2000000;return b;}
v::NormalQueryRequest normal_request(){v::NormalQueryRequest r;r.budget=budget();return r;}
v::ExactPhysicalPoint point(std::string x="0",std::string y="0",std::string z="0"){return {v::Coordinates::XYZ,{std::move(x),std::move(y),std::move(z)}};}
v::Input input(const std::string& f){v::Input in;in.functions={{{"f"},f}};in.materials={{"A"},{"B"}};in.rules={{{"a"},{"A"},"f<0"},{{"b"},{"B"},"f>0"}};return in;}
v::ImplicitTopologySnapshot material(v::Input in,bool split){auto def=take(v::check(std::move(in)));v::MaterialTopologyRequest r;r.version="finite-dir-1";r.geometry_version="geom1";r.grid.id="finite-dir";r.grid.version="g1";r.grid.edges={{{"-1","1"},{"-1","1"},{"-1","1"}}};if(split)r.grid.edges[0]={"-1","0","1"};r.budget=budget();auto out=take(v::build_material_topology(def,r));if(!out.snapshot){std::string m;for(const auto& f:out.failures)for(const auto& e:f.diagnostics)m+=e.code+":"+e.message+";";throw std::runtime_error(m);}return std::move(*out.snapshot);}
v::ImplicitTopologySnapshot legacy(){auto def=take(v::check(input("z-x*x")));v::ImplicitTopologyRequest r;r.version="finite-legacy-1";auto& a=r.boundary.preparation.faces;a.source={"f"};a.geometry_version="geom1";a.grid.id="finite-legacy";a.grid.version="g1";a.grid.edges={{{"-0.5","0.5"},{"-1","1"},{"-0.5","0.5"}}};a.budget=budget();auto out=take(v::build_implicit_topology(def,r));check(out.snapshot.has_value(),"actual legacy public graph");return std::move(*out.snapshot);}
const v::ImplicitFaceRecord& interface(const v::ImplicitTopologySnapshot& s,bool shared=false){for(const auto& f:s.faces())if(f.role==g::FaceRole::MaterialInterface&&(!shared||f.geometry.shared_support()))return f;throw std::runtime_error("actual interface absent");}
mpq_class rational(const std::string& s){mpq_class q(s);q.canonicalize();return q;}
void ray(const v::FiniteNormalValue& n,unsigned axis,int sign){check(n.state==v::CertifiedNormalState::Certified&&n.target_reached&&n.unit_components,"certified actual unit ray");for(unsigned i=0;i<3;++i){auto value=mpq_class(i==axis?sign:0);const auto& b=n.unit_components->at(i);check(rational(b.lower)<=value&&value<=rational(b.upper),"independent analytic axis normal enclosure");}}

void grid(){auto s=legacy();bool checked=false;for(const auto& f:s.faces())if(f.direction.kind==v::ImplicitDirectionKind::GridAxis&&f.geometry.grid_patch()&&f.geometry.grid_face()->axis==1&&f.geometry.grid_patch()->chart().fixed=="1"){
    auto p=point("0","1","-1/4");auto q=take(f.geometry.query(p,budget()));if(q.location==v::FacePointState::Outside)continue;auto view=take(s.finite_direction(f.id));auto b=take(view.bindings(budget()));check(b.sources.empty(),"grid-axis source/tau inapplicable");auto n=take(view.reference_normals(p,normal_request()));check(n.finite_normals.size()==1&&!n.finite_normals[0].source&&!n.finite_normals[0].source_to_face_sign,"ordinary grid normal has no fake boundary-source binding");ray(n.finite_normals[0].normal,1,1);checked=true;break;
}check(checked,"actual finite ordinary grid face checked");}
void crease(){auto s=material(input("max(x,y)"),false);const auto& f=interface(s);auto n=take(s.reference_normals(f.id,point(),normal_request()));check(n.state==v::GeometryQueryState::Complete&&n.normals.size()==2&&n.finite_normals.size()==2&&n.owner&&n.finite_owner,"old PWA and new generic normal projections agree");std::set<unsigned> axes;for(const auto& use:n.finite_normals){check(use.source&&use.source_to_face_sign&&use.normal.exact_ray,"actual source occurrence and tau");const auto& a=*use.normal.exact_ray;if(rational(a[0])>0){ray(use.normal,0,1);axes.insert(0);}if(rational(a[1])>0){ray(use.normal,1,1);axes.insert(1);}}check(axes.size()==2,"no averaged crease normal");}

void tau(){v::Input in;in.functions={{{"p"},"x"},{{"q"},"-2*x"}};in.materials={{"A"},{"B"}};in.rules={{{"a"},{"A"},"p<0&&q>0"},{{"b"},{"B"},"p>0||q<0"}};auto s=material(in,true);const auto& f=interface(s,true);auto view=take(s.finite_direction(f.id));auto b=take(view.bindings(budget()));std::set<int> signs;std::set<std::string> names;for(const auto& use:b.sources){signs.insert(use.source_to_face_sign);names.insert(use.source.source().value);}check(signs==std::set<int>{-1,1}&&names==std::set<std::string>{"p","q"},"opposite actual source gradients retain both +/-tau bindings");auto n=take(view.reference_normals(point(),normal_request()));check(n.normals.size()==1&&n.finite_normals.size()==2,"one geometric normal preserves both source occurrences");for(const auto& use:n.finite_normals)ray(use.normal,0,1);for(const auto& i:s.incidences())if(i.face==f.id){auto out=take(s.outward_normals(i.id,point(),normal_request()));for(const auto& use:out.finite_normals)ray(use.normal,0,i.sigma);}}

}
int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("expected one test name");
    const std::string name = argv[1];
    if (name == "crease") {
        crease();
    } else if (name == "directions") {
        grid();
        tau();
    } else throw std::runtime_error("unknown test: " + name);
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:33 +0800 | Kunpeng Zhong | edit (Codex-assisted)
