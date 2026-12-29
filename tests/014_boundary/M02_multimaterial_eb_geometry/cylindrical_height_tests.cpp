// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
std::size_t checks=0;
void expect(bool yes,const char* message){++checks;if(!yes)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result){
    if(!result){const auto& d=result.diagnostics.front();throw std::runtime_error(d.code+" "+d.location+" "+d.message);}
    return std::move(*result.value);
}
v::AnalysisBudget budget(){
    v::AnalysisBudget out;
    out.maximum_nodes=1<<19;out.maximum_records=1<<22;out.maximum_comparisons=1<<18;
    return out;
}
v::MaterialTopologyOptions options(){
    v::MaterialTopologyOptions out;
    out.geometry_version="original surface";out.version="native height topology";out.budget=budget();
    return out;
}
v::Input input(v::Coordinates coordinates,std::string expression,bool reverse=false){
    v::Input out;
    out.coordinates=coordinates;
    out.functions={{{"F"},reverse?"-2*("+expression+")":std::move(expression)}};
    out.materials={{"plasma"},{"wall"}};
    out.rules={{{"negative"},{"plasma"},"F<0"},{{"positive"},{"wall"},"F>0"}};
    out.surfaces={{{"original boundary"},{"F"},g::MaterialId{"plasma"},g::MaterialId{"wall"}}};
    return out;
}
v::ImplicitTopologyOutcome outcome(v::Input data,std::size_t sectors=4,std::vector<std::string> axes={"0","1"},
    std::vector<std::string> r={"0",".5","1"}){
    const v::CylindricalGridView grid{"external","real",{2,0},r,axes,v::FullTurnUniformSectors{sectors},{-6,7,-8}};
    return take(v::build_material_topology(take(v::check(std::move(data))),grid,options()));
}
v::ImplicitTopologySnapshot published(v::ImplicitTopologyOutcome graph){
    if(!graph.snapshot){
        const auto& e=graph.failures.back().diagnostics.back();
        throw std::runtime_error(e.code+" "+e.location+" "+e.message);
    }
    return std::move(*graph.snapshot);
}
v::ExactPhysicalPoint xyz(const char* x,const char* y,const char* z){return {v::Coordinates::XYZ,{x,y,z}};}
bool includes(v::Bounds b,double x){return b.lower-2e-14<=x&&x<=b.upper+2e-14;}
std::vector<const v::ImplicitFaceRecord*> hits(const v::ImplicitTopologySnapshot& graph,g::FaceRole role,const v::ExactPhysicalPoint& p){
    std::vector<const v::ImplicitFaceRecord*> out;
    for(const auto& face:graph.faces())if(face.role==role){
        auto hit=take(face.geometry.query(p));
        expect(hit.state==v::GeometryQueryState::Complete&&hit.location.has_value(),"actual support returns a definite scoped point relation");
        if(hit.location!=v::FacePointState::Outside)out.push_back(&face);
    }
    return out;
}
void shared_readers(unsigned count,unsigned iterations){
    const auto graph=published(outcome(input(v::Coordinates::XYZ,"z-.5-.25*(x+y)"),4,
        {"0",".71875","1"},{"0",".625","1"}));
    const auto radial_point=xyz("1/2","3/8","1/2");
    const auto cap_point=xyz("21/32","1/32","23/32");
    const auto source_point=xyz("1/2","1/4","11/16");
    const auto contact=xyz("1/2","3/8","23/32");
    const auto one_face=[&](g::FaceRole role,const v::ExactPhysicalPoint& point){
        const auto found=hits(graph,role,point);
        expect(found.size()==1,"shared query uses one actual face");
        return found.front();
    };
    const auto* radial=one_face(g::FaceRole::OrdinaryChannel,radial_point);
    const auto* cap=one_face(g::FaceRole::OrdinaryChannel,cap_point);
    const auto* wall=one_face(g::FaceRole::MaterialInterface,source_point);
    const auto* body=take(graph.fragment(*radial->sides[0].fragment));
    const auto side=std::find_if(body->incidences.begin(),body->incidences.end(),[&](const auto& id){
        return take(graph.incidence(id))->face==radial->id;
    });
    expect(side!=body->incidences.end(),"shared query uses the actual radial neighbour incidence");
    const auto radial_finite=radial->geometry.finite_support();
    const auto cap_finite=cap->geometry.finite_support();
    const auto source=take(wall->geometry.finite_support().query(source_point)).pieces.front().sources.front();

    const v::ExactVector3 vertex_exact{{"1/2","3/8","23/32"}};
    const auto wide=budget();
    const auto vertex=std::find_if(graph.features().begin(),graph.features().end(),[&](const auto& feature){
        if(feature.dimension!=0||!take(feature.geometry.query(contact)).hit)return false;
        const auto located=take(feature.geometry.locate_vertex("1e-24",wide));
        return located.target_reached&&std::equal(vertex_exact.begin(),vertex_exact.end(),located.exact.begin());
    });
    expect(vertex!=graph.features().end(),"shared query fixture has the true radial chord vertex");

    const std::vector<std::string> r{"0","1"},z{"0","1"};
    const v::CylindricalGridView target{"shared readers","parent",{2,1},r,z,v::FullTurnUniformSectors{1}};
    auto inheritance=wide;
    inheritance.maximum_evaluations=0;
    const auto mg=take(v::coarsen_material_topology(take(v::make_mg_base(graph,inheritance)),target,
        {{2,4,2},"retained shared geometry",inheritance,{}}));
    const auto inherited=std::find_if(mg.faces().begin(),mg.faces().end(),[&](const auto& face){
        return face.original_face==wall->id;
    });
    expect(inherited!=mg.faces().end()&&mg.consumption().evaluations==0,"parent retains the same actual root face without reevaluation");
    const auto direction=inherited->finite_direction();

    const auto vertical=published(outcome(input(v::Coordinates::XYZ,"x-.25"),4,{"0","1"},{"0","1"}));
    const auto axis=xyz("0","0","1/2");
    const auto off_axis=xyz("1/8","1/8","1/2");
    const auto vertical_body=std::find_if(vertical.fragments().begin(),vertical.fragments().end(),[&](const auto& fragment){
        return fragment.material.value=="plasma"&&take(fragment.volume.query(off_axis)).state==v::FragmentPointState::Interior;
    });
    expect(vertical_body!=vertical.fragments().end(),"vertical cut has a real body adjacent to the physical axis");
    const auto vertical_surface=xyz("1/4","1/8","1/2");
    const auto vertical_faces=hits(vertical,g::FaceRole::MaterialInterface,vertical_surface);
    expect(vertical_faces.size()==1,"vertical cut has its actual finite surface");
    const auto vertical_source=take(vertical_faces.front()->geometry.finite_support().query(vertical_surface)).pieces.front().sources.front();

    const auto serial_cost=take(radial_finite.query(radial_point)).consumption.records;
    v::AnalysisBudget short_budget;
    short_budget.maximum_records=1;

    std::vector<std::future<void>> readers;
    std::promise<void> start;
    const auto released=start.get_future().share();
    for(unsigned i=0;i<count;++i)readers.push_back(std::async(std::launch::async,[&,released]{
        released.wait();
        for(unsigned pass=0;pass<iterations;++pass){
            const auto radial_hit=take(radial_finite.query(radial_point));
            if(radial_hit.location!=v::FacePointState::Interior||radial_hit.consumption.records!=serial_cost)
                throw std::runtime_error("shared radial geometry or independent accounting changed");
            if(take(cap_finite.query(cap_point)).location!=v::FacePointState::Interior)
                throw std::runtime_error("shared clipped cap lost its true finite interior");
            const auto* incidence=take(graph.incidence(*side));
            if(incidence->face!=radial->id||take(body->volume.query(radial_point)).state!=v::FragmentPointState::Boundary)
                throw std::runtime_error("shared topology lost the actual radial incidence or bounded body");
            const auto radial_normal=take(graph.outward_normals(*side,radial_point));
            if(radial_normal.state!=v::GeometryQueryState::Complete||radial_normal.finite_normals.size()!=1||
                !radial_normal.finite_normals.front().normal.binary64_enclosure||
                !includes((*radial_normal.finite_normals.front().normal.binary64_enclosure)[0],.8*radial->sides[0].sigma))
                throw std::runtime_error("shared radial normal does not enclose its physical value");
            const auto original=take(source.query(source_point));
            if(original.exact_value!="0"||original.exact_gradient!=v::ExactVector3{{"-1/4","-1/4","1"}})
                throw std::runtime_error("shared original function lost its exact value or gradient");
            const auto retained=take(direction.reference_normals(source_point));
            if(retained.state!=v::GeometryQueryState::Complete||retained.finite_normals.size()!=1||
                !retained.finite_normals.front().source)
                throw std::runtime_error("retained parent-facing source direction failed");
            const auto point=take(vertex->geometry.locate_vertex("1e-24",wide));
            if(!point.target_reached||!std::equal(vertex_exact.begin(),vertex_exact.end(),point.exact.begin()))
                throw std::runtime_error("same true vertex did not keep its exact coordinates");
            if(take(vertical_body->volume.query(axis)).state!=v::FragmentPointState::Boundary||
                take(vertical_body->volume.query(off_axis)).state!=v::FragmentPointState::Interior)
                throw std::runtime_error("shared vertical cut lost the correct axis or interior relation");
            const auto on_axis=take(vertical_source.query(axis));
            if(on_axis.exact_value!="-1/4"||on_axis.exact_gradient!=v::ExactVector3{{"1","0","0"}})
                throw std::runtime_error("shared vertical source lost its true value on the physical axis");
            if(take(cap_finite.query(cap_point,short_budget)).state==v::GeometryQueryState::Complete)
                throw std::runtime_error("one reader's short budget unexpectedly completed");
        }
    }));
    start.set_value();
    for(auto& reader:readers)reader.get();
    std::cout<<count<<" readers each completed "<<iterations<<" shared cylindrical query rounds\n";
}
}

int main() try {
    shared_readers(4, 2048);
    return 0;
}catch(const std::exception& error){
    std::cerr<<"height topology check "<<checks<<": "<<error.what()<<'\n';
    return 1;
}

// 2026-12-27 15:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
