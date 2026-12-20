// SPDX-License-Identifier: GPL-3.0-only
#include "hall_channel/hall_geometry.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
std::size_t checks=0;
void verify(bool pass,const char* message){
    ++checks;
    if(!pass)throw std::runtime_error(message);
}
template<class T>T take(g::Result<T> result){
    if(!result){
        const auto& d=result.diagnostics.front();
        throw std::runtime_error(d.code+": "+d.message+" @ "+d.location);
    }
    return std::move(*result.value);
}
v::AnalysisBudget budget(){
    v::AnalysisBudget b;
    b.maximum_nodes=1<<19;
    b.maximum_records=1<<21;
    b.maximum_comparisons=1<<18;
    return b;
}
v::MaterialTopologyOptions options(){
    v::MaterialTopologyOptions out;
    out.geometry_version="as checked";
    out.version="caller version";
    out.budget=budget();
    return out;
}
v::Input hall(v::Coordinates coordinates,bool reverse=false){
    v::Input out;
    out.coordinates=coordinates;
    out.parameters=hall_channel::parameters();
    out.materials={{"plasma"},{"wall"}};
    std::string f=hall_channel::expression(coordinates);
    if(reverse)f="-("+f+")";
    out.functions={{{"F"},std::move(f)}};
    out.rules={{{"gas"},{"plasma"},reverse?"F>0":"F<0"},
               {{"solid"},{"wall"},reverse?"F<0":"F>0"}};
    out.surfaces={{{"native wall"},{"F"},g::MaterialId{reverse?"wall":"plasma"},g::MaterialId{reverse?"plasma":"wall"}}};
    return out;
}
v::ImplicitTopologyOutcome outcome(v::Input in,bool fitted,const v::MaterialTopologyOptions& knobs=options()){
    const auto checked=take(v::check(std::move(in)));
    const auto radii=fitted?std::vector<std::string>{"0",".035",".050",".070"}:std::vector<std::string>{"0",".070"};
    const auto heights=fitted?std::vector<std::string>{"0",".025",".070"}:std::vector<std::string>{"0",".070"};
    const v::CylindricalGridView grid{"physical-caller","unchanged",{1,0},radii,heights,v::FullTurnUniformSectors{4},{-3,5,-9}};
    return take(v::build_material_topology(checked,grid,knobs));
}
v::ImplicitTopologySnapshot take_snapshot(v::ImplicitTopologyOutcome result){
    if(!result.snapshot){
        const auto& d=result.failures.back().diagnostics.back();
        throw std::runtime_error(d.code+": "+d.message+" @ "+d.location);
    }
    return std::move(*result.snapshot);
}
std::string fraction(std::string value){
    if(value.empty()||value.front()!='.')return value;
    return std::to_string(std::stol(value.substr(1)))+"/1"+std::string(value.size()-1,'0');
}
v::ExactPhysicalPoint xyz(const char* x,const char* y,const char* z){return {v::Coordinates::XYZ,{fraction(x),fraction(y),fraction(z)}};}
v::ExactPhysicalPoint polar(const char* r,const char* phi,const char* z){return {v::Coordinates::RPhiZ,{fraction(r),fraction(phi),fraction(z)}};}
auto hits(const v::ImplicitTopologySnapshot& graph,g::FaceRole role,const v::ExactPhysicalPoint& at){
    std::vector<const v::ImplicitFaceRecord*> found;
    for(const auto& f:graph.faces()){
        if(f.role!=role)continue;
        const auto location=take(f.geometry.query(at,budget()));
        verify(location.location.has_value(),"finite face location was unresolved");
        if(location.location!=v::FacePointState::Outside)found.push_back(&f);
    }
    return found;
}
const v::ImplicitFragmentRecord* body(const v::ImplicitTopologySnapshot& graph,const v::ImplicitFragmentId& id){return take(graph.fragment(id));}
bool contains(v::Bounds b,double x){return b.lower<=x+1e-13&&b.upper>=x-1e-13;}
void normal(const v::FiniteNormalValue& actual,const std::array<double,3>& expected){
    verify(actual.target_reached&&actual.binary64_enclosure.has_value(),"normal is not certified");
    for(std::size_t i=0;i<3;++i)
        verify(contains((*actual.binary64_enclosure)[i],expected[i]),"normal differs from original direction");
}
void check_hall(v::Coordinates coordinates,bool fitted,bool reverse){
    const auto begin=std::chrono::steady_clock::now();
    auto result=outcome(hall(coordinates,reverse),fitted);
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
    const auto cost=result.consumption;
    auto graph=take_snapshot(std::move(result));
    std::array<std::size_t,3> roles{};
    for(const auto& f:graph.faces()){
        if(f.role==g::FaceRole::MaterialInterface){
            ++roles[0];
            const auto geometry=f.geometry.finite_support();
            verify(geometry.piece_count()==(fitted?1u:2u)&&f.direction.source==g::SourceId{"F"}&&
                f.surface_tags==std::vector<g::SurfaceTag>{{"native wall"}},"actual original EB pieces, direction and tag");
            verify(body(graph,*f.sides[0].fragment)->material.value==(reverse?"wall":"plasma")&&
                body(graph,*f.sides[1].fragment)->material.value==(reverse?"plasma":"wall"),"signed material sides changed");
            auto direction=take(graph.finite_direction(f.id));
            auto bindings=take(direction.bindings());
            verify(bindings.sources.size()==geometry.piece_count(),"finite original direction lost a piece");
            for(const auto& binding:bindings.sources)
                verify(binding.source.effective()&&binding.source_to_face_sign==1&&binding.source_sides==std::array<unsigned,2>{0,1},
                    "source/face binding does not use the actual original source");
        }else if(f.role==g::FaceRole::OrdinaryChannel)++roles[1];
        else if(f.role==g::FaceRole::PhysicalExterior)++roles[2];
        if(const auto* face=f.geometry.grid_face())
            verify(face->grid=="physical-caller"&&face->version=="unchanged"&&!(face->axis==0&&face->fixed_index==-3),
                "private knot or zero-area axis leaked into the caller grid");
    }
    verify(roles==(fitted?std::array<std::size_t,3>{16,36,32}:std::array<std::size_t,3>{8,12,24}),"incorrect Hall face inventory");
    verify(graph.cells().size()==(fitted?24u:4u)&&graph.fragments().size()==(fitted?24u:12u)&&
        graph.incidences().size()==(fitted?136u:64u),"incorrect original Hall cells, volume components or incidences");
    for(const auto& cell:graph.cells())
        verify(cell.cell.grid=="physical-caller"&&cell.cell.version=="unchanged"&&
            cell.cell.index[0]>=-3&&cell.cell.index[1]>=5&&cell.cell.index[2]>=-9,"publication leaked private host indexing");
    for(const std::string material:{"plasma","wall"}){
        auto components=take(graph.material_components({{material},std::nullopt,budget()}));
        verify(components.result&&components.result->components.size()==(material=="plasma"?1u:2u),"wrong global Hall material component count");
    }
    const auto wall=xyz(".021",".028",".012");
    const auto cap=xyz(".012",".016",".025");
    const auto rim=xyz(".021",".028",".025");
    const double flip=reverse?-1:1;
    const auto wall_face=hits(graph,g::FaceRole::MaterialInterface,wall);
    const auto cap_face=hits(graph,g::FaceRole::MaterialInterface,cap);
    const auto rim_faces=hits(graph,g::FaceRole::MaterialInterface,rim);
    verify(wall_face.size()==1&&cap_face.size()==1&&rim_faces.size()==(fitted?2u:1u),"wall, cap and actual circular crease membership");
    verify((wall_face.front()->id==cap_face.front()->id)==!fitted,"shared circular rim must join only the same original body pair");
    const auto radial=take(graph.reference_normals(wall_face.front()->id,wall));
    const auto vertical=take(graph.reference_normals(cap_face.front()->id,cap));
    verify(radial.finite_normals.size()==1&&vertical.finite_normals.size()==1,"regular finite face needs one normal");
    normal(radial.finite_normals.front().normal,{-0.6*flip,-0.8*flip,0});
    normal(vertical.finite_normals.front().normal,{0,0,-flip});
    const auto cap_hit=take(cap_face.front()->geometry.query(cap,budget()));
    const auto source=cap_hit.pieces.front().sources.front();
    const auto original=take(source.query(cap));
    verify(original.exact_value=="0"&&original.exact_gradient&&(*original.exact_gradient)[2]==(reverse?"48":"-48"),
        "true cap magnitude from the original product");
    const auto on_axis=take(source.query(xyz("0","0",".025")));
    verify(on_axis.exact_gradient&&(*on_axis.exact_gradient)[0]=="0"&&
        (*on_axis.exact_gradient)[2]==(reverse?"80":"-80"),"cap reaches the true axis with its exact physical derivative");
    if(!fitted){
        const auto& face=*rim_faces.front();
        const auto crease=take(face.geometry.query(rim,budget()));
        verify(crease.location==v::FacePointState::Interior&&crease.crease&&!crease.artificial_seam&&crease.pieces.size()==2&&
            crease.internal_features.size()==1&&crease.internal_features.front().dimension()==1,"rim is a real internal circular curve");
        const auto& circular_rim=crease.internal_features.front();
        verify(take(circular_rim.query(rim)).hit&&!take(circular_rim.query(xyz(".020",".028",".025"))).hit,
            "true circular support cannot include an in-plane off-radius point");
        const auto limits=take(face.geometry.finite_support().effective_normals(rim));
        verify(limits.state==v::GeometryQueryState::Complete&&limits.uses.size()==2,"both actual original source branches at the crease");
        for(const auto& limit:limits.uses){
            const auto expected=limit.piece.same_object(radial.finite_normals.front().piece)?
                std::array<double,3>{-0.6*flip,-0.8*flip,0}:std::array<double,3>{0,0,-flip};
            normal(limit.normal,expected);
        }
        verify(take(body(graph,*face.sides[reverse?1:0].fragment)->volume.query(xyz(".021",".028",".040"))).state==
            v::FragmentPointState::Interior,"hidden tensor threshold above the outlet is internal to the plasma volume");
        const auto* positive=body(graph,*face.sides[1].fragment);
        const auto incidence=std::find_if(positive->incidences.begin(),positive->incidences.end(),[&](const auto& id){
            return take(graph.incidence(id))->face==face.id;
        });
        verify(incidence!=positive->incidences.end(),"positive material incidence is absent");
        const auto outward=take(graph.outward_normals(*incidence,cap));
        verify(outward.sigma==-1&&outward.finite_normals.size()==1,"material outward incidence did not preserve its explicit side");
        normal(outward.finite_normals.front().normal,{0,0,flip});
        std::vector<v::ImplicitFaceId> openings;
        for(const char* r:{".015",".042",".060"}){
            const auto ray=hits(graph,g::FaceRole::OrdinaryChannel,polar(r,"0",".012"));
            verify(ray.size()==1&&ray.front()->geometry.grid_face()->axis==1,"one actual ordinary piece on the expected periodic angle");
            const auto* a=body(graph,*ray.front()->sides[0].fragment);
            const auto* b=body(graph,*ray.front()->sides[1].fragment);
            verify(a->material==b->material&&a->cell!=b->cell,"angular opening must retain its two periodic neighbour fragments");
            openings.push_back(ray.front()->id);
        }
        verify(openings[0]!=openings[1]&&openings[1]!=openings[2]&&openings[0]!=openings[2],
            "one physical periodic plane requires three distinct connected finite openings below the cap");
    }else{
        const auto opening=hits(graph,g::FaceRole::OrdinaryChannel,polar(".042",".3",".025"));
        verify(opening.size()==1&&opening.front()->geometry.grid_face()->axis==2,"centre annulus is an actual open host face");
        verify(body(graph,*opening.front()->sides[0].fragment)->material.value=="plasma"&&
            body(graph,*opening.front()->sides[1].fragment)->material.value=="plasma","ordinary opening lost its actual material pair");
    }
    const auto detached=[&]{
        auto copy=take_snapshot(outcome(hall(coordinates,reverse),fitted));
        return hits(copy,g::FaceRole::MaterialInterface,cap).front()->geometry.finite_support();
    }();
    verify(take(detached.query(cap)).location==v::FacePointState::Interior,"finite cylindrical cap lost ownership after releasing the snapshot");
    std::cout<<(coordinates==v::Coordinates::XYZ?"XYZ":"r_phi_z")<<' '<<(fitted?"fitted":"whole")<<' '
        <<(reverse?"reversed":"original")<<": "<<elapsed<<" ms, "<<cost.nodes<<" nodes, "<<cost.records<<" records\n";
}
void named(bool tagged){
    // Test tag grouping with individually named sources and opposing directions.
    v::Input in;
    in.coordinates=v::Coordinates::RPhiZ;
    in.parameters=hall_channel::parameters();
    in.materials={{"plasma"},{"wall"}};
    in.functions={{{"inner"},"b-r"},{{"outer"},"1-abs((r-R)/(R-a))"},{{"cap"},"z-c"}};
    in.rules={{{"gas"},{"plasma"},"cap>0 || (inner<0 && outer<0)"},
              {{"solid"},{"wall"},"cap<0 && (inner>0 || outer>0)"}};
    if(tagged)in.surfaces={{{"inner wall"},{"inner"},g::MaterialId{"plasma"},g::MaterialId{"wall"}},
        {{"outer wall"},{"outer"},g::MaterialId{"plasma"},g::MaterialId{"wall"}},
        {{"outlet wall"},{"cap"},g::MaterialId{"wall"},g::MaterialId{"plasma"}}};
    auto graph=take_snapshot(outcome(std::move(in),false));
    const auto rim=xyz(".021",".028",".025");
    const auto faces=hits(graph,g::FaceRole::MaterialInterface,rim);
    verify(faces.size()==(tagged?2u:1u),"surface tags did not control grouping of adjacent actual pieces");
    for(const auto* face:faces){
        if(tagged)verify(face->surface_tags.size()==1&&face->geometry.finite_support().piece_count()==1,"distinct effective tag was combined");
        else{
            verify(face->direction.kind==v::ImplicitDirectionKind::Piecewise,"different real sources share a piecewise reference");
            const auto binding=take(take(graph.finite_direction(face->id)).bindings());
            verify(binding.sources.size()==2&&binding.sources[0].source.source()!=binding.sources[1].source.source()&&
                binding.sources[0].source_to_face_sign==-binding.sources[1].source_to_face_sign,"different original signs and origins are retained");
        }
    }
}
void controls(){
    auto candidate=hall(v::Coordinates::RPhiZ);
    candidate.functions.front().expression="max(r-.035,-2*abs(r-.035))";
    auto graph=take_snapshot(outcome(candidate,false));
    const auto point=xyz(".021",".028",".013");
    const auto face=hits(graph,g::FaceRole::MaterialInterface,point);
    verify(face.size()==1,"competing raw min/max/abs candidates lost a valid finite wall");
    const auto reference=take(graph.reference_normals(face.front()->id,point));
    verify(reference.finite_normals.size()==1,"formal wall inherited an inactive tied original candidate");
    normal(reference.finite_normals.front().normal,{0.6,0.8,0});
    const auto source=take(face.front()->geometry.finite_support().piece(0).source(0).query(point));
    verify(source.exact_gradient&&(*source.exact_gradient)[0]=="3/5"&&(*source.exact_gradient)[1]=="4/5",
        "same-side original derivative does not select the actual branch");
    candidate.functions.front().expression="(r-.035)*(r-.035)*(r-.035)";
    const auto degenerate=outcome(candidate,false);
    verify(!degenerate.snapshot&&degenerate.failures.back().diagnostics.back().code=="CYLINDRICAL_RZ_REGULAR_FACET",
        "zero original gradient was fabricated as a regular cylindrical normal");
    candidate.functions.front().expression="r-.035";
    candidate.rules[1].material={"plasma"};
    graph=take_snapshot(outcome(candidate,false));
    verify(graph.fragments().size()==4,"two strict same-material labels did not become a connected actual host volume");
    for(const auto& body:graph.fragments())verify(body.material.value=="plasma"&&body.region_tags.size()==2,
        "merging same-material volume removed original strict region tags");
    candidate.surfaces={{{"assigned thin wall"},{"F"},std::nullopt,std::nullopt}};
    const auto selected=outcome(candidate,false);
    verify(!selected.snapshot&&selected.failures.back().diagnostics.back().code=="CYLINDRICAL_RZ_OPENING",
        "an explicitly selected same-material zero barrier was suppressed");
    candidate.functions.front().expression="r-.030+0*(1/(z-.025))";
    const auto invalid=outcome(candidate,false);
    verify(!invalid.snapshot,"a hidden original domain hole was turned into a physical graph");
    auto stopped=options();stopped.budget.maximum_nodes=8;
    const auto exhausted=outcome(hall(v::Coordinates::RPhiZ),false,stopped);
    verify(!exhausted.snapshot&&exhausted.failures.back().kind==v::ImplicitTopologyFailureKind::BudgetExhausted,
        "construction budget exhaustion lost its diagnostic");
}
}

int main()try{
    for(const auto coordinates:{v::Coordinates::RPhiZ,v::Coordinates::XYZ})
        for(const bool fitted:{false,true})
            for(const bool reverse:{false,true})check_hall(coordinates,fitted,reverse);
    named(false);named(true);controls();
    std::cout<<checks<<" public cylindrical channel checks\n";
    return 0;
}catch(const std::exception& e){
    std::cerr<<"channel check "<<checks<<": "<<e.what()<<'\n';
    return 1;
}

// 2026-12-02 23:55 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 00:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:23 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
