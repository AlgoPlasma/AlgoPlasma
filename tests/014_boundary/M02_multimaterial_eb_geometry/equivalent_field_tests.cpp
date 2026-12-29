// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_equivalence.hpp"
#include "moment_cases.hpp"
#include <algoplasma/geometry/finite_geometry.hpp>

namespace {
using namespace moment_cases;
namespace proof=algoplasma::geometry::implicit::detail;
const std::string plane="(z-.37-.13*x-.08*y)";

CheckedDefinition field(const std::string& expression){
    auto input=definition(expression).input();
    input.surfaces={{{"cut"},{"F"},g::MaterialId{"low"},g::MaterialId{"high"}}};
    return take(check(std::move(input)));
}

// Independent unit-cube integrals for z=c+ax+by. The two material queries
// and the area vector use the orientation of the supplied expression.
void plane_moments(const std::string& expression,int orientation){
    const auto original=field(expression);
    const auto graph=take(build_material_topology(original,cube(),ConnectivityOnly{}));
    const auto table=take(prepare_moments(graph));
    constexpr double a=.13,b=.08,c=.37;
    const auto bodies=graph.fragments_at({});
    expect(bodies.size()==2,"plane must cut the cube into two fragments");
    const double volume=c+(a+b)/2;
    const double x=c/2+a/3+b/4;
    const double z=(c*c+c*(a+b)+(a*a+b*b)/3+a*b/2)/2;
    for(std::size_t i=0;i<bodies.size();++i){
        const auto row=take(table.volume(bodies[i].address));
        const bool below=(bodies[i].material.value=="low")==(orientation>0);
        near(take(row.at({})),below?volume:1-volume);
        near(first(row,0),below?x:.5-x);
        near(first(row,2),below?z:.5-z);
    }
    std::size_t interfaces=0;
    graph.for_each_face([&](const ConnectivityFace& face){
        if(face.role!=g::FaceRole::MaterialInterface)return;
        ++interfaces;
        expect(face.source&&face.source->value=="F","lost original source");
        expect(face.surface_tags.size()==1&&face.surface_tags.front().value=="cut","lost surface tag");
        for(unsigned s=0;s<2;++s){
            const auto side=face.sides.at(s).value();
            expect(graph.fragments_at(side.cell)[side.local].material.value==(s?"high":"low"),
                   "source sides exchanged");
        }
        const auto row=take(table.face(face.key));
        near(take(row.area({})),std::sqrt(1+a*a+b*b));
        const auto normal=take(row.normal({}));
        near(normal[0],-a*orientation);
        near(normal[1],-b*orientation);
        near(normal[2],orientation);
    });
    expect(interfaces==1,"expected one interface");
    expect(original.input().functions.front().expression==expression,"source text changed");
    const auto value=take(take(prepare(original)).make_workspace().evaluate({"F"},binary_point({1,0,1})));
    expect(value.value&&value.value->lower*orientation>0,"original source sign changed");
}

void full_source(){
    const auto input=field("(1+x*x)*"+plane);
    auto request=cube();
    for(auto& a:request.grid.edges)a={"0",".5","1"};
    const auto graph=snapshot(build_material_topology(input,request));
    const auto table=take(prepare_moments(graph));
    const ExactPhysicalPoint p{Coordinates::XYZ,{"1/4","1/4","169/400"}};
    unsigned hits=0;
    double area=0;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::MaterialInterface){
        area+=take(take(table.face(face.id)).area({}));
        const auto hit=take(face.geometry.finite_support().query(p,request.budget));
        expect(hit.state==GeometryQueryState::Complete,"original face membership did not finish");
        for(const auto& piece:hit.pieces)for(const auto& source:piece.sources){
            const auto original=take(source.query(p));
            expect(original.exact_value=="0"&&original.exact_gradient==ExactVector3{{"-221/1600","-17/200","17/16"}},
                   "original signed multiplier missing from the source derivative");
            const auto* root=source.root_surface();
            expect(root,"full graph lost the root surface");
            const auto range=take(root->gradient({".25",".25",".4225"},request.budget)).original_range;
            expect(range.derivative&&range.derivative->at(2).lower<=17./16&&range.derivative->at(2).upper>=17./16,
                "root support lost the original derivative");
            ++hits;
        }
    }
    expect(hits==1,"point must lie on just one true bounded piece");
    hits=0;
    for(const auto& face:graph.faces())if(face.role==g::FaceRole::PhysicalExterior){
        const auto wall=take(face.geometry.finite_support().query({Coordinates::XYZ,{"0","1/3","1/4"}},request.budget));
        expect(wall.state==GeometryQueryState::Complete,"rational wall membership must finish");
        if(!wall.pieces.empty())++hits;
    }
    expect(hits==1,"rational physical point must have one grid owner");
    near(area,std::sqrt(1+.13*.13+.08*.08));
}
void original_domain(){
    const Box box{{{-1,1},{-1,1},{0,1}}};
    // Inspect the certificate directly. A separate backend may support the
    // original expression and a generic topology failure proves no such guard.
    for(const auto& f:{"x/x","x*x","x+1","x-.25","log(x)","1+abs(x)","1+sqrt(x*x)",
                       "1+0*(1/x)","(-1)^(x-x)","exp(1000*x)","exp(-1000*x)"}){
        const auto original=field("("+std::string(f)+")*"+plane);
        proof::AnalysisWork work{options().budget,{}};
        const auto candidate=proof::equivalent_field(original,{"F"},box,work);
        expect(&candidate.input()==&original.input(),"removed uncertified factor "+std::string(f));
    }
    for(const auto& f:{plane+"^3",plane+"*"+plane,"abs("+plane+")",plane+"+1e-12*sin(73*x)"}){
        const auto original=field(f);
        proof::AnalysisWork work{options().budget,{}};
        const auto candidate=proof::equivalent_field(original,{"F"},box,work);
        expect(&candidate.input()==&original.input(),"changed a repeated, folded or perturbed carrier");
    }
    auto request=cube();
    request.grid.edges[0]={"-1","1"};
    for(const auto& f:{"x/x","x*x","1+abs(x)","1+0*(1/x)"}){
        const auto built=build_material_topology(field("("+std::string(f)+")*"+plane),request,ConnectivityOnly{});
        expect(!built,"invalid or singular factor published as a plane");
    }
}
}

int main()try{
    plane_moments(plane,1);
    plane_moments("(1+x*x)*"+plane,1);
    plane_moments(plane+"*exp(y)",1);
    plane_moments("(-1-y^2)*"+plane,-1);
    plane_moments("-("+plane+"/(-exp(z)))",1);
    original_domain();
    full_source();
    return 0;
}catch(const std::exception& e){
    std::cerr<<e.what()<<'\n';
    return 1;
}

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | create (Codex-assisted)
