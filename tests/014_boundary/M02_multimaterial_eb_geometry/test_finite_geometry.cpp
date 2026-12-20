// SPDX-License-Identifier: GPL-3.0-only
#include "finite_geometry_detail.hpp"
#include <algoplasma/geometry/implicit_topology.hpp>
#include <iostream>
#include <stdexcept>
#include <gmpxx.h>
namespace g=algoplasma::geometry;namespace v=g::implicit;namespace d=v::detail;
namespace { std::size_t checks=0; }
namespace {
void check(bool b,const char* m){++checks;if(!b)throw std::runtime_error(m);}
template<class T>T take(g::Result<T> r){if(!r){std::string m;for(const auto& e:r.diagnostics)m+=e.code+":"+e.message+";";throw std::runtime_error(m);}return std::move(*r.value);}
v::AnalysisBudget budget(){v::AnalysisBudget b;b.maximum_traces=4096;b.maximum_nodes=200000000;b.maximum_records=200000000;b.maximum_comparisons=200000000;b.maximum_evaluations=200000000;b.maximum_location_calls=2000000;return b;}
v::ExactPhysicalPoint point(std::string x="0",std::string y="0",std::string z="0"){return {v::Coordinates::XYZ,{std::move(x),std::move(y),std::move(z)}};}
v::Input input(const std::string& f){v::Input in;in.functions={{{"f"},f}};in.materials={{"A"},{"B"}};in.rules={{{"a"},{"A"},"f<0"},{{"b"},{"B"},"f>0"}};in.surfaces={{{"wall"},{"f"},{},{}}};return in;}
v::ImplicitTopologySnapshot legacy(const std::string& f,bool split=false){auto def=take(v::check(input(f)));v::ImplicitTopologyRequest r;r.version="finite-legacy-1";auto& a=r.boundary.preparation.faces;a.grid.id="finite";a.grid.version="g1";a.geometry_version="geom1";a.source={"f"};a.budget=budget();a.grid.edges={{{"-0.5","0.5"},{"-1","1"},{"-0.5","0.5"}}};if(split){a.grid.edges[0]={"-1","0","1"};a.grid.edges[2]={"-1","1"};}auto out=take(v::build_implicit_topology(def,r));if(!out.snapshot){std::string m;for(const auto& f:out.failures)for(const auto& e:f.diagnostics)m+=e.code+":"+e.message+";";throw std::runtime_error(m);}return std::move(*out.snapshot);}

const v::ImplicitFaceRecord& interface(const v::ImplicitTopologySnapshot& graph){for(const auto& f:graph.faces())if(f.role==g::FaceRole::MaterialInterface)return f;throw std::runtime_error("actual interface absent");}
mpq_class rational(const std::string& s){mpq_class q(s);q.canonicalize();return q;}
void normal13(const v::FiniteNormalValue& n){check(n.state==v::CertifiedNormalState::Certified&&n.unit_components&&n.target_reached,"reliable curved unit normal");const auto& b=*n.unit_components;mpq_class l=-rational(b[0].upper),u=-rational(b[0].lower),zl=rational(b[2].lower),zu=rational(b[2].upper);check(l>=0&&l*l*13<=4&&u*u*13>=4,"analytic -2/sqrt13 component enclosure");check(zl>=0&&zl*zl*13<=9&&zu*zu*13>=9,"analytic 3/sqrt13 component enclosure");for(const auto& x:b)check(rational(x.upper)-rational(x.lower)<=mpq_class("1/1000000000000"),"requested normal width");}
void turn_points(){
    using d::finite_internal::P3;
    using d::finite_internal::Q;
    const auto sample=[](const std::string& f,const Q& x){
        const auto definition=take(v::check(input(f)));
        d::AnalysisWork work{budget(),{}};
        return take(d::finite_internal::original_point_with_work(definition,{"f"},P3{x,Q(9,32),Q(11,16)},work));
    };
    const std::string wave="z-1/2-3/16*sin(2*pi*(x+1/16))";
    const auto crest=sample(wave,Q(3,16));
    check(crest.state==v::GeometryQueryState::Complete&&crest.exact_value=="0"&&crest.exact_gradient&&
        *crest.exact_gradient==v::ExactVector3{"0","0","1"}&&crest.consumption.evaluations==0,
        "a stationary sine crest retains the exact original normal");
    const auto trough=sample("sin(-pi*x/2)",Q(1));
    check(trough.exact_value=="-1"&&trough.exact_gradient&&(*trough.exact_gradient)[0]=="0",
        "negative half turns use signed reduction");
    const auto cosine=sample("cos(pi*(x+2))",Q(1));
    check(cosine.exact_value=="-1"&&cosine.exact_gradient&&(*cosine.exact_gradient)[0]=="0",
        "stationary cosine has zero derivative");
    const auto crossing=sample("sin(pi*x)",Q(1));
    check(crossing.exact_value=="0"&&!crossing.exact_gradient&&crossing.gradient&&
        (*crossing.gradient)[0].upper< -3&&(*crossing.gradient)[0].lower> -4,
        "a zero of sine keeps its irrational derivative");
    const auto slope=sample("cos(pi*x)",Q(1,2));
    check(slope.exact_value=="0"&&!slope.exact_gradient&&slope.gradient&&(*slope.gradient)[0].upper< -3,
        "a zero of cosine keeps its irrational derivative");
    const auto cusp=sample("cos(pi*abs(x))",Q(0));
    check(cusp.exact_value=="1"&&!cusp.exact_gradient,"a nonsmooth operand does not certify a gradient");
    const auto pole=sample("sin(pi/(x-1))",Q(1));
    check(!pole.exact_value&&pole.domain!=v::Domain::Valid,"a singular phase keeps its domain failure");
    check(!sample("pi*x",Q(1)).exact_value&&!sample("sin(pi*pi*x)",Q(1,2)).exact_value,
        "neither the coefficient nor a nonlinear phase is a rational value certificate");
    v::MaterialTopologyRequest request;
    request.grid.id="sine-crest";request.grid.version="1";request.geometry_version="1";request.version="1";
    request.grid.edges={{{".125",".25"},{".25",".375"},{".625",".75"}}};
    request.budget=budget();
    const auto built=take(v::build_material_topology(take(v::check(input(wave))),request));
    check(built.snapshot&&built.snapshot->fragments().size()==2,"the crest cell has two real bodies");
    const auto& graph=*built.snapshot;
    const auto face=interface(graph).geometry.finite_support();
    check(take(face.query(point("3/16","9/32","11/16"),budget())).location==v::FacePointState::Interior,
        "the exact crest belongs to the finite wall");
    Q dx=1;
    for(int i=0;i<40;++i)dx/=2;
    for(int sign:{-1,1}){
        const auto near=sample(wave,Q(3,16)+sign*dx);
        check(!near.exact_value&&near.value&&near.value->lower>0,
            "nearby phases are proved strictly positive without snapping");
        const auto x=sign>0?"206158430209/1099511627776":"206158430207/1099511627776";
        const auto probe=point(x,"9/32","11/16");
        const auto query=take(face.query(probe,budget()));
        check(query.state==v::GeometryQueryState::Complete&&query.location==v::FacePointState::Outside,
            "a strict near-crest point is outside the finite EB");
        // The original volume entry accepts decimal SI coordinates. Both
        // terminating decimals below equal the same dyadic probes exactly.
        const auto decimal=sign>0?"0.1875000000009094947017729282379150390625":"0.1874999999990905052982270717620849609375";
        const v::PhysicalPoint body{v::Coordinates::XYZ,{decimal,".28125",".6875"}};
        for(const auto& fragment:graph.fragments()){
            const auto expected=fragment.material.value=="B"?v::FragmentPointState::Interior:v::FragmentPointState::Outside;
            check(take(fragment.volume.query(body,budget())).state==expected,
                "only the positive material contains the near-crest point");
        }
        const auto opposite=sample("cos(pi*x)-1",sign*dx);
        check(opposite.value&&opposite.value->upper<0,"both sides of the cosine maximum are strictly negative");
    }
}
void exact(){turn_points();auto graph=legacy("z-x*x");
    mpz_class denominator=1;
    mpz_mul_2exp(denominator.get_mpz_t(),denominator.get_mpz_t(),700);
    const std::string tiny="1/"+denominator.get_str();
    mpz_class root_denominator=1;
    mpz_mul_2exp(root_denominator.get_mpz_t(),root_denominator.get_mpz_t(),350);
    const std::string tiny_root="1/"+root_denominator.get_str();
    bool finite_tile=false;
    for(const auto& f:graph.faces())if(auto patch=f.geometry.grid_patch())if(patch->chart().normal_axis==0&&patch->chart().fixed=="0.5"&&patch->sign()==v::Sign::Negative){
        auto q=take(f.geometry.query(point("1/2","0","1/3"),budget()));
        std::cout<<"ordinary_nondyadic_state="<<int(q.state)<<" location="<<(q.location?int(*q.location):-1)<<" backend="<<int(patch->area().backend())<<"\n";
        check(q.state==v::GeometryQueryState::Complete&&q.location==v::FacePointState::Outside,"same rectangle but opposite material at exact z=1/3 is Outside");
        auto tiny_hit=take(f.geometry.query(point("1/2","0",tiny),budget()));
        check(tiny_hit.state==v::GeometryQueryState::Complete&&tiny_hit.location==v::FacePointState::Interior,"legal701-bit dyadic remains Interior although its decimal expansion exceeds the old token limit");
        finite_tile=true;
    }
    check(finite_tile,"actual negative finite ordinary tile checked");const auto& face=interface(graph);check(face.geometry.kind()==v::GeometricFaceKind::CellRoot,"actual legacy root");auto f=face.geometry.finite_support();auto q=take(f.query(point("1/3","0","1/9"),budget()));check(q.state==v::GeometryQueryState::Complete&&q.location==v::FacePointState::Interior&&q.pieces.size()==1,"non-dyadic rational root is exactly Interior");auto tiny_hit=take(f.query(point(tiny_root,"0",tiny),budget()));
    check(tiny_hit.state==v::GeometryQueryState::Complete&&tiny_hit.location==v::FacePointState::Interior,"long terminating dyadic root uses actual full-selection trim proof");
    auto source=f.piece(0).source(0);auto value=take(source.query(point("1/3","0","1/9"),budget()));check(value.exact_value&&rational(*value.exact_value)==0&&value.exact_gradient&&rational((*value.exact_gradient)[0])==mpq_class(-2,3),"original exact value and gradient");check(value.consumption.evaluations==0,"exact DAG point arithmetic makes no interval engine call");auto no_engine=budget();no_engine.maximum_evaluations=0;check(take(source.query(point("1/3","0","1/9"),no_engine)).exact_gradient.has_value(),"proved rational source works with zero interval engine allowance");v::NormalQueryRequest r;r.budget=budget();auto n=take(f.effective_normals(point("1/3","0","1/9"),r));check(n.uses.size()==1,"one actual curved source");normal13(n.uses[0].normal);auto miss=take(f.effective_normals(point("1/3","0","1/8"),r));check(miss.state==v::GeometryQueryState::Complete&&miss.uses.empty(),"off-surface gradient is not an applicable face normal");auto outside=take(f.query(point("1/3","2","1/9"),budget()));check(outside.location==v::FacePointState::Outside&&outside.pieces.empty(),"true finite root trim bounds");}

}
int main() try {
    exact();
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:31 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:43 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:31 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
