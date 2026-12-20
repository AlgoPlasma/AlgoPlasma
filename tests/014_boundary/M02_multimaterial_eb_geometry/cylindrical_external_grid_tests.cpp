// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algorithm>
#include <array>
#include <string_view>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace geometry=algoplasma::geometry;
namespace api=algoplasma::geometry::implicit;
namespace {
void expect(bool condition,const char* what) {
    if(!condition)throw std::runtime_error(what);
}
template<class T>T take(geometry::Result<T> result) {
    if(!result){
        const auto& d=result.diagnostics.front();
        throw std::runtime_error(d.code+" "+d.location+" "+d.message);
    }
    return std::move(*result.value);
}
api::AnalysisBudget budget() {
    api::AnalysisBudget b;
    b.maximum_nodes=8'000'000;
    b.maximum_records=32'000'000;
    b.maximum_evaluations=2'000'000;
    b.maximum_comparisons=4'000'000;
    b.maximum_location_calls=1'100'000;
    b.maximum_traces=1024;
    return b;
}
api::MaterialTopologyOptions options() {
    api::MaterialTopologyOptions result;
    result.version="published";
    result.geometry_version="geometry";
    result.budget=budget();
    return result;
}
api::Input input(api::Coordinates coordinates,std::string expression) {
    api::Input result;
    result.coordinates=coordinates;
    result.functions={{{"level"},std::move(expression)}};
    result.materials={{"inside"},{"outside"}};
    result.rules={{{"minus"},{"inside"},"level<0"},{{"plus"},{"outside"},"level>0"}};
    result.surfaces={{{"interface"},{"level"},geometry::MaterialId{"inside"},geometry::MaterialId{"outside"}}};
    return result;
}
api::ImplicitTopologyOutcome build(api::Input input,std::size_t sectors,std::string radial_max="1") {
    const std::vector<std::string> r{"0",std::move(radial_max)},z{"0","1"};
    const api::CylindricalGridView layout{"external","background",{2,0},r,z,api::FullTurnUniformSectors{sectors},{5,-7,11}};
    return take(api::build_material_topology(take(api::check(std::move(input))),layout,options()));
}
api::ImplicitTopologySnapshot published(api::ImplicitTopologyOutcome outcome) {
    if(!outcome.snapshot){
        const auto& last=outcome.failures.back().diagnostics.back();
        throw std::runtime_error(last.code+" "+last.location+" "+last.message);
    }
    return std::move(*outcome.snapshot);
}
bool diagnosed(const api::ImplicitTopologyOutcome& result,const std::string& code) {
    for(const auto& failure:result.failures)
        for(const auto& diagnostic:failure.diagnostics)
            if(diagnostic.code==code)return true;
    return false;
}

void verify_cut(const api::ImplicitTopologySnapshot& graph) {
    expect(graph.cells().size()==4&&graph.fragments().size()==6&&graph.faces().size()==25&&graph.incidences().size()==32,"actual four-sector cut topology counts");
    expect(graph.features().size()==50&&graph.edge_uses().size()==92,"actual cut edge and point skeleton");
    expect(graph.version()=="published"&&graph.backend()==api::ImplicitTopologyBackend::MaterialSupport,"formal material backend and version");
    const api::ExactPhysicalPoint point{api::Coordinates::XYZ,{"1/4","1/3","1/2"}};
    const api::ExactPhysicalPoint radial{api::Coordinates::RPhiZ,{"1","0","1/2"}};
    auto components=take(graph.material_components({{"inside"},std::nullopt,budget()}));
    expect(components.result&&components.result->components.size()==1,"inside sectors receive their original opening connectivity");
    unsigned embedded=0,radial_hits=0,axis_faces=0;
    for(const auto& f:graph.faces()){
        if(f.geometry.grid_face()&&f.geometry.grid_face()->axis==0&&f.geometry.grid_face()->fixed_index==5)++axis_faces;
        if(f.role==geometry::FaceRole::MaterialInterface){
            ++embedded;
            expect(f.direction.source==geometry::SourceId{"level"}&&f.surface_tags==std::vector<geometry::SurfaceTag>{{"interface"}},"EB owns original source and scoped surface tag");
            expect(f.sides[0].sigma==1&&f.sides[1].sigma==-1&&
                (*take(graph.fragment(*f.sides[0].fragment))).material==geometry::MaterialId{"inside"}&&
                (*take(graph.fragment(*f.sides[1].fragment))).material==geometry::MaterialId{"outside"},"EB uses original negative-to-positive sides");
            const auto support=f.geometry.finite_support();
            const auto hit=take(support.query(point,budget()));
            const auto value=take(support.piece(0).source(0).query(point,budget()));
            expect(value.exact_value=="0"&&value.exact_gradient&&(*value.exact_gradient)[0]=="1","actual source value and physical gradient");
            if(hit.location==api::FacePointState::Interior){
                const auto direction=take(graph.finite_direction(f.id));
                const auto bindings=take(direction.bindings());
                expect(bindings.sources.size()==1&&bindings.sources[0].source_sides==std::array<unsigned,2>{0,1},"formal direction uses actual original sides");
                const auto normal=take(graph.reference_normals(f.id,point));
                expect(normal.finite_normals.size()==1&&(*normal.finite_normals[0].normal.exact_ray)[0]=="1","embedded normal at true support point");
                const auto* positive=take(graph.fragment(*f.sides[1].fragment));
                const auto use=*std::find_if(positive->incidences.begin(),positive->incidences.end(),[&](auto id){return take(graph.incidence(id))->face==f.id;});
                const auto outward=take(graph.outward_normals(use,point));
                expect(outward.sigma==-1&&(*outward.finite_normals.at(0).normal.exact_ray)[0]=="-1","outward normal reverses the positive side");
            }
        }else if(f.geometry.grid_face()&&f.geometry.grid_face()->axis==0){
            const auto hit=take(f.geometry.query(radial,budget()));
            if(hit.location&&hit.location!=api::FacePointState::Outside){
                const auto normal=take(graph.reference_normals(f.id,radial));
                expect((*normal.finite_normals.at(0).normal.exact_ray)[0]=="1","outer radius has the true cylindrical reference direction");
                ++radial_hits;
            }
        }
    }
    expect(embedded==2&&radial_hits==2&&axis_faces==0,"axis has no radial area and two radial sectors meet the seam");
    std::size_t interiors=0;
    for(const auto& fragment:graph.fragments()){
        const auto location=take(fragment.volume.query(api::PhysicalPoint{api::Coordinates::RPhiZ,{"0.5","0.3","0.5"}},budget()));
        if(location.state==api::FragmentPointState::Interior){
            expect(fragment.material==geometry::MaterialId{"outside"},"physical material at independent polar point");
            ++interiors;
        }
    }
    expect(interiors==1,"physical point belongs to one fragment interior");
}

// Derive the ordered closure directly from occurrences, without using the
// publisher's reverse incidences. A one-sector seam can repeat a fragment.
void verify_closure(const api::ImplicitTopologySnapshot& graph){
    using Faces=std::vector<api::ImplicitFaceId>;
    using Bodies=std::vector<api::ImplicitFragmentId>;
    std::vector<Faces> faces(graph.features().size());
    std::vector<Bodies> bodies(graph.features().size());
    const auto insert=[](auto& list,const auto& id){
        if(std::find(list.begin(),list.end(),id)==list.end())list.push_back(id);
    };
    for(const auto& face:graph.faces()){
        const auto add=[&](const auto& occurrence){
            expect(occurrence.face==face.id,"occurrence belongs to this face");
            const auto row=occurrence.feature.ordinal();
            insert(faces.at(row),face.id);
            for(const auto& side:face.sides)if(side.fragment)insert(bodies.at(row),*side.fragment);
        };
        for(const auto& id:face.edge_uses)add(graph.edge_uses().at(id.ordinal()));
        for(const auto& id:face.point_uses)add(graph.point_uses().at(id.ordinal()));
    }
    for(const auto& feature:graph.features()){
        const auto row=feature.id.ordinal();
        expect(feature.faces==faces.at(row)&&feature.fragments==bodies.at(row),
               "feature closure keeps first occurrence order and only real fragments");
    }
}
void many_sectors(){
    constexpr std::size_t n=128;
    const auto graph=published(build(input(api::Coordinates::RPhiZ,"r*cos(phi)-2"),n));
    verify_closure(graph);
    expect(std::count_if(graph.features().begin(),graph.features().end(),[](const auto& f){
        return f.fragments.size()==n;
    })==3,"both axis endpoints and the axis segment touch every sector");
}

void external_grid() {
    many_sectors();
    const auto xyz=published(build(input(api::Coordinates::XYZ,"x-0.25"),4));
    const auto phi=published(build(input(api::Coordinates::RPhiZ,"r*cos(phi)-0.25"),4));
    const auto old=published(build(input(api::Coordinates::RThetaZ,"r*cos(theta)-0.25"),4));
    for(const auto& graph:{xyz,phi,old})verify_cut(graph);
    expect(xyz.identity_key()!=phi.identity_key()&&phi.identity_key()!=old.identity_key(),"publication identity retains checked original source");
    const auto same=published(build(input(api::Coordinates::XYZ,"x-0.25"),4,"1.0"));
    expect(same.identity_key()==xyz.identity_key()&&same.signature()==xyz.signature(),"equivalent raw grid edge spellings share canonical layout");
    const auto changed=published(build(input(api::Coordinates::XYZ,"x-0.25"),4,"2"));
    expect(changed.identity_key()!=xyz.identity_key()&&changed.faces()[0].geometry.definition_key()!=xyz.faces()[0].geometry.definition_key()
        &&changed.fragments()[0].volume.key()!=xyz.fragments()[0].volume.key(),"retained handles distinguish layouts under the same grid version");
    expect(!changed.face(xyz.faces()[0].id),"foreign physical topology IDs are rejected");

    const auto pure=published(build(input(api::Coordinates::RPhiZ,"r*cos(phi)-2"),1));
    verify_closure(xyz);
    verify_closure(pure);
    expect(pure.cells()[0].cell.index==std::array<std::int64_t,3>{5,-7,11}&&pure.fragments().size()==1
        &&pure.faces().size()==4&&pure.incidences().size()==5,"one full-turn cell preserves signed global indexing and only real faces");
    const auto seam=std::find_if(pure.faces().begin(),pure.faces().end(),[](const auto& f){return f.role==geometry::FaceRole::OrdinaryChannel;});
    expect(seam!=pure.faces().end()&&seam->sides[0].fragment==seam->sides[1].fragment&&
        seam->sides[0].sigma==1&&seam->sides[1].sigma==-1,"periodic self-face has both incidences");
    const auto normal=take(pure.reference_normals(seam->id,{api::Coordinates::XYZ,{"0","0","1/2"}}));
    expect(normal.finite_normals.size()==1&&(*normal.finite_normals[0].normal.exact_ray)[1]=="1","angular seam uses a finite physical direction on its axis edge");
    const auto axis=take(pure.fragments()[0].volume.query(api::ExactPhysicalPoint{api::Coordinates::XYZ,{"0","0","1/2"}}));
    expect(axis.state==api::FragmentPointState::Interior,"axis is interior to the full-turn volume");
    const auto decimal=take(pure.fragments()[0].volume.query(api::PhysicalPoint{api::Coordinates::RPhiZ,{"0.5","0.2","0.5"}}));
    expect(decimal.state==api::FragmentPointState::Interior,"ordinary SI decimal point works with default query budget");
    const auto wall=std::find_if(pure.faces().begin(),pure.faces().end(),[](const auto& f){return f.direction.axis==0;});
    expect(wall!=pure.faces().end(),"real radial wall is present");
    const api::ExactPhysicalPoint wall_point{api::Coordinates::RPhiZ,{"1","1/5","1/2"}};
    const auto wall_normal=take(pure.reference_normals(wall->id,wall_point));
    expect(wall_normal.state==api::GeometryQueryState::Complete&&wall_normal.finite_normals.at(0).normal.target_reached,
        "cylindrical angular normal enclosure works with default query budget");
    api::NormalQueryRequest stringent;
    stringent.maximum_component_width="1e-10000";
    const auto narrow=take(pure.reference_normals(wall->id,wall_point,stringent));
    expect(narrow.state==api::GeometryQueryState::Unresolved&&narrow.diagnostics.front().code=="CYLINDRICAL_NORMAL_PRECISION",
        "an unattained valid width retains capability evidence");

    const auto unsupported=build(input(api::Coordinates::RPhiZ,"r*cos(phi)-0.25"),3);
    expect(!unsupported.snapshot&&diagnosed(unsupported,"CYLINDRICAL_SECTION_SCOPE"),"unsupported true cut preserves concrete native limitations");
    const auto pole=build(input(api::Coordinates::RPhiZ,"1/phi"),4);
    expect(!pole.snapshot&&diagnosed(pole,"DIVISION_DOMAIN"),"original source failures survive public construction");
    const std::vector<std::string> r{"0","1"},z{"0","1"},angles{"0",".3","6"};
    const api::CylindricalGridView view{"nonuniform","background",{},r,z,api::CylindricalAngularEdges{angles,true}};
    const auto layout=take(api::build_material_topology(take(api::check(input(api::Coordinates::XYZ,"x-2"))),view,options()));
    expect(!layout.snapshot&&diagnosed(layout,"CYLINDRICAL_ANGULAR_LAYOUT_UNSUPPORTED"),"nonuniform real external angular layout is explicitly diagnosed");
}

void external_binary_grid() {
    const auto definition=take(api::check(input(api::Coordinates::XYZ,"x-2")));
    const auto cut_definition=take(api::check(input(api::Coordinates::XYZ,"x-0.25")));
    const std::vector<float> float_r{0,0.1f};
    const double double_r[]{0,0.1},unit_r[]{0,1};
    const std::vector<double> z{0,1};
    const auto binary_layout=[&](api::BinaryGridEdgesView radial,std::size_t sectors){
        return api::CylindricalBinaryGridView{"external","background",{2,0},radial,z,
            api::FullTurnUniformSectors{sectors},{5,-7,11}};
    };
    const auto float_graph=published(take(api::build_material_topology(definition,binary_layout(float_r,1),options())));
    const auto double_graph=published(take(api::build_material_topology(definition,binary_layout({double_r,2},1),options())));
    const auto decimal_graph=published(build(input(api::Coordinates::XYZ,"x-2"),1,"0.1"));
    expect(float_graph.identity_key()!=double_graph.identity_key()&&double_graph.identity_key()!=decimal_graph.identity_key(),
        "float, double and original decimal store their different exact physical outer edges");
    const api::ExactPhysicalPoint true_double_wall{api::Coordinates::XYZ,{"3602879701896397/36028797018963968","0","1/2"}};
    const api::ExactPhysicalPoint true_float_wall{api::Coordinates::XYZ,{"13421773/134217728","0","1/2"}};
    const auto f=float_graph.fragments()[0].volume;
    const auto d=double_graph.fragments()[0].volume;
    expect(take(f.query(true_double_wall)).state==api::FragmentPointState::Interior&&
        take(d.query(true_double_wall)).state==api::FragmentPointState::Boundary&&
        take(d.query(true_float_wall)).state==api::FragmentPointState::Outside&&
        take(f.query(true_float_wall)).state==api::FragmentPointState::Boundary,
        "binary floating grid boundaries use the represented value, with no decimal rounding");
    const auto cut=published(take(api::build_material_topology(cut_definition,binary_layout({unit_r,2},4),options())));
    const auto same_cut=published(build(input(api::Coordinates::XYZ,"x-0.25"),4));
    expect(cut.identity_key()==same_cut.identity_key()&&cut.signature()==same_cut.signature(),"identical binary and decimal layouts share the cut topology");
    verify_cut(cut);

    const auto subnormal=std::numeric_limits<double>::denorm_min();
    const std::vector<double> thin{0,subnormal};
    const auto narrow=published(take(api::build_material_topology(definition,binary_layout(thin,1),options())));
    expect(narrow.fragments()[0].volume.scope().upper[0].size()>256,"tiny native edge retains its full rational representation");
    const double bad[]{0,std::numeric_limits<double>::infinity()};
    const auto malformed=take(api::build_material_topology(definition,binary_layout({bad,2},1),options()));
    expect(!malformed.snapshot&&diagnosed(malformed,"FACE_GRID_NUMBER"),"binary nonfinite grid data is rejected before construction");
}
api::ImplicitTopologyOutcome aligned_grid(api::Input spec,const std::vector<std::string>& radial,
    const std::vector<std::string>& z,std::size_t sectors){
    const api::CylindricalGridView layout{"external","background",{2,0},radial,z,api::FullTurnUniformSectors{sectors},{5,-7,11}};
    auto policy=options();
    policy.limits.maximum_cells=(radial.size()-1)*(z.size()-1)*sectors;
    return take(api::build_material_topology(take(api::check(std::move(spec))),layout,policy));
}
std::array<std::size_t,3> roles(const api::ImplicitTopologySnapshot& graph){
    std::array<std::size_t,3> counts{};
    for(const auto& face:graph.faces()){
        if(face.role==geometry::FaceRole::OrdinaryChannel)++counts[0];
        else if(face.role==geometry::FaceRole::MaterialInterface)++counts[1];
        else ++counts[2];
    }
    return counts;
}
void aligned_radial_case(api::Coordinates coordinates,const char* expression,
    const api::ExactVector3& gradient,int direction){
    const auto graph=published(aligned_grid(input(coordinates,expression),{"0","1"},{"0","1"},4));
    expect(graph.cells().size()==4&&graph.fragments().size()==8&&graph.faces().size()==32&&graph.incidences().size()==44&&
        roles(graph)==std::array<std::size_t,3>{8,4,20},"actual radial aligned topology counts");
    for(std::size_t i=0;i<graph.cells().size();++i){
        const auto& cell=graph.cells()[i];
        expect(cell.cell.index==std::array<std::int64_t,3>{5,static_cast<std::int64_t>(i)-7,11}&&cell.fragments.size()==2,"native subdivision does not alter the actual host cell or count");
        for(const auto& id:cell.fragments){
            const auto* fragment=take(graph.fragment(id));
            expect(fragment->volume.scope().cell==cell.cell&&fragment->volume.scope().lower[0]=="0"&&
                fragment->volume.scope().upper[0]=="1","fragment publishes the original mother-cell bounds");
        }
    }
    const api::ExactPhysicalPoint interior_wall{api::Coordinates::XYZ,{"3/10","2/5","1/2"}};
    const api::ExactPhysicalPoint seam_wall{api::Coordinates::XYZ,{"1/2","0","1/2"}};
    const api::ExactPhysicalPoint edge_wall{api::Coordinates::XYZ,{"3/10","2/5","0"}};
    unsigned interiors=0,seams=0,edges=0;
    for(const auto& face:graph.faces()){
        if(face.role!=geometry::FaceRole::MaterialInterface)continue;
        expect(!face.geometry.grid_face()&&face.geometry.cell()&&face.geometry.cell()->index[0]==5,
            "new interior EB has an actual mother cell and no synthetic host face");
        expect(face.direction.source==geometry::SourceId{"level"}&&face.surface_tags==std::vector<geometry::SurfaceTag>{{"interface"}}&&
            face.sides[0].sigma==1&&face.sides[1].sigma==-1&&
            take(graph.fragment(*face.sides[0].fragment))->material.value=="inside"&&
            take(graph.fragment(*face.sides[1].fragment))->material.value=="outside","material sides use the original function and signs");
        const auto support=face.geometry.finite_support();
        const auto hit=take(support.query(interior_wall,budget()));
        const auto source=take(support.piece(0).source(0).query(interior_wall));
        expect(source.state==api::GeometryQueryState::Complete&&source.domain==api::Domain::Valid&&source.exact_value=="0"&&
            source.exact_gradient==gradient,"original gradient magnitude survives independently of the unit physical normal");
        if(hit.location==api::FacePointState::Interior){
            ++interiors;
            const auto normal=take(graph.reference_normals(face.id,interior_wall));
            expect(normal.state==api::GeometryQueryState::Complete&&normal.finite_normals.size()==1&&
                normal.finite_normals[0].normal.binary64_enclosure,"actual curved reference normal is usable at default budget");
            const auto& n=*normal.finite_normals[0].normal.binary64_enclosure;
            expect(n[0].lower<=direction*.6&&direction*.6<=n[0].upper&&n[0].upper-n[0].lower<1e-12&&
                n[1].lower<=direction*.8&&direction*.8<=n[1].upper&&n[2].lower==0&&n[2].upper==0,
                "curved radial unit normal agrees with an independent physical point");
            const auto other=take(support.query({api::Coordinates::XYZ,{"3/20","1/5","1/2"}},budget()));
            expect(other.location==api::FacePointState::Outside,"radial support accepts no point off the real cylinder");
            for(const auto& use:take(graph.fragment(*face.sides[1].fragment))->incidences){
                if(take(graph.incidence(use))->face!=face.id)continue;
                const auto outward=take(graph.outward_normals(use,interior_wall));
                expect(outward.sigma==-1&&outward.finite_normals[0].normal.binary64_enclosure->at(0).lower<=-direction*.6&&
                    -direction*.6<=outward.finite_normals[0].normal.binary64_enclosure->at(0).upper,"positive material outward reverses the reference");
            }
        }
        seams+=take(support.query(seam_wall,budget())).location==api::FacePointState::Boundary;
        const auto edge=take(support.query(edge_wall,budget()));
        if(edge.location==api::FacePointState::Boundary){
            ++edges;
            expect(edge.boundary_occurrences.size()==1&&edge.boundary_occurrences[0].parameter_direction()==direction,
                "the circular edge orientation follows the actual radial EB reference");
        }
    }
    expect(interiors==1&&seams==2&&edges==1,"curved section has a true periodic seam and circular cap edge");
    unsigned inside=0;
    for(const auto& fragment:graph.fragments()){
        const auto hit=take(fragment.volume.query(api::ExactPhysicalPoint{api::Coordinates::XYZ,{"3/20","1/5","1/2"}}));
        if(hit.state==api::FragmentPointState::Interior){
            ++inside;
            expect(fragment.material.value==(direction>0?"inside":"outside"),"actual side of radius owns the physical volume point");
        }
    }
    expect(inside==1,"strict physical point selects one fragment");
}

void aligned_radial(){
    aligned_radial_case(api::Coordinates::RPhiZ,"r-0.5",{"3/5","4/5","0"},1);
    aligned_radial_case(api::Coordinates::XYZ,"x*x+y*y-0.25",{"3/5","4/5","0"},1);
    aligned_radial_case(api::Coordinates::XYZ,"1-4*(x^2+y^2)",{"-12/5","-16/5","0"},-1);
    aligned_radial_case(api::Coordinates::RThetaZ,"-(r+r-1)",{"-6/5","-8/5","0"},-1);

    const std::vector<std::string> radial{"0","0.25","0.5","1"},z{"0","0.25","0.5","1"};
    const auto coincident=published(aligned_grid(input(api::Coordinates::RPhiZ,"r-.5"),radial,z,1));
    expect(coincident.cells().size()==9&&coincident.fragments().size()==9&&roles(coincident)==std::array<std::size_t,3>{18,3,9},
        "one genuine interface on a host edge per axial slab, including periodic self-sides");
    for(const auto& row:coincident.faces()){
        if(row.role==geometry::FaceRole::MaterialInterface)
            expect(row.geometry.grid_face()&&row.geometry.grid_face()->fixed_index==7,"coincident EB inherits the actual host radial key");
        if(row.direction.axis==1)
            expect(row.sides[0].fragment==row.sides[1].fragment&&row.sides[0].sigma==-row.sides[1].sigma,"single sector retains two self-incidences");
    }
    const auto non_decimal=published(aligned_grid(input(api::Coordinates::RPhiZ,"3*r-1"),radial,z,1));
    expect(non_decimal.cells().size()==9&&non_decimal.fragments().size()==12,"nonterminating rational cut lives in private true support");
    unsigned thirds=0;
    const api::ExactPhysicalPoint one_third{api::Coordinates::XYZ,{"1/3","0","3/8"}};
    for(const auto& face:non_decimal.faces())if(face.role==geometry::FaceRole::MaterialInterface){
        expect(!face.geometry.grid_face()&&face.geometry.cell()->index[0]==6,"r=1/3 does not leak into the host lattice");
        const auto hit=take(face.geometry.query(one_third,budget()));
        if(hit.location==api::FacePointState::Outside)continue;
        ++thirds;
        expect(take(face.geometry.finite_support().piece(0).source(0).query(one_third)).exact_value=="0","exact rational source proof at its nondecimal cut");
    }
    expect(thirds==1,"exact rational wall is located in precisely one axial slab");

    const auto axis=published(aligned_grid(input(api::Coordinates::RPhiZ,"r"),{"0","1"},{"0","1"},1));
    expect(axis.fragments().size()==1&&roles(axis)==std::array<std::size_t,3>{1,0,3},"zero on the axis creates no radial face");
    expect(take(axis.fragments().front().volume.query(api::ExactPhysicalPoint{api::Coordinates::XYZ,{"0","0","1/2"}})).state==
        api::FragmentPointState::Boundary,"a source zero on the axis remains an actual lower-dimensional closure");
    const auto outside=published(aligned_grid(input(api::Coordinates::RPhiZ,"r-1"),{"0","1"},{"0","1"},1));
    expect(outside.fragments().size()==1&&roles(outside)==std::array<std::size_t,3>{1,0,3},"zero on the outer radius stays the physical exterior face");
    const auto irrational=aligned_grid(input(api::Coordinates::XYZ,"x*x+y*y-0.2"),{"0","1"},{"0","1"},4);
    expect(!irrational.snapshot&&diagnosed(irrational,"CYLINDRICAL_ALIGNED_RADIUS_EXACT"),"nonrepresentable true radius retains its specific proof diagnostic");
}
void aligned_axial_case(api::Coordinates coordinates,const char* expression,const std::string& slope,int direction){
    const auto graph=published(aligned_grid(input(coordinates,expression),{"0","1"},{"0","1"},4));
    expect(graph.cells().size()==4&&graph.fragments().size()==8&&graph.faces().size()==28&&graph.incidences().size()==40&&
        roles(graph)==std::array<std::size_t,3>{8,4,16},"actual axial aligned topology counts");
    for(const auto& cell:graph.cells()){
        expect(cell.cell.index[2]==11&&cell.fragments.size()==2,"private cap keeps the actual axial host index");
        for(const auto& id:cell.fragments){
            const auto* fragment=take(graph.fragment(id));
            expect(fragment->volume.scope().cell==cell.cell&&fragment->volume.scope().lower[2]=="0"&&
                fragment->volume.scope().upper[2]=="1","axial fragment retains the entire background host scope");
        }
    }
    const api::ExactPhysicalPoint disk{api::Coordinates::XYZ,{"3/10","2/5","1/2"}};
    const api::ExactPhysicalPoint axis{api::Coordinates::XYZ,{"0","0","1/2"}};
    const api::ExactPhysicalPoint rim{api::Coordinates::XYZ,{"3/5","4/5","1/2"}};
    const api::ExactPhysicalPoint seam{api::Coordinates::RPhiZ,{"1/2","0","1/2"}};
    unsigned interiors=0,axes=0,edges=0,seams=0;
    for(const auto& face:graph.faces()){
        if(face.role!=geometry::FaceRole::MaterialInterface)continue;
        expect(!face.geometry.grid_face()&&face.geometry.cell()->index[2]==11&&face.direction.source==geometry::SourceId{"level"},
            "new cap is an original source surface in the actual host cell");
        expect(face.sides[0].sigma==1&&face.sides[1].sigma==-1&&
            take(graph.fragment(*face.sides[0].fragment))->material.value=="inside","cap direction uses actual original sides");
        const auto support=face.geometry.finite_support();
        const auto value=take(support.piece(0).source(0).query(disk));
        expect(value.exact_value=="0"&&value.exact_gradient==api::ExactVector3{{"0","0",slope}},
            "the original axial value and full gradient are exact in physical XYZ");
        const auto located=take(support.query(disk,budget()));
        if(located.location==api::FacePointState::Interior){
            ++interiors;
            const auto physical=take(graph.reference_normals(face.id,disk));
            expect(physical.state==api::GeometryQueryState::Complete&&
                physical.finite_normals[0].normal.exact_ray==api::ExactVector3{{"0","0",direction>0?"1":"-1"}},"actual cap normal follows its original source");
            expect(take(support.query({api::Coordinates::XYZ,{"3/10","2/5","3/4"}},budget())).location==api::FacePointState::Outside,
                "no volume displacement is mistaken for axial face support");
        }
        const auto center=take(support.query(axis,budget()));
        if(center.location==api::FacePointState::Boundary){
            ++axes;
            const auto normal=take(graph.reference_normals(face.id,axis));
            expect(normal.state==api::GeometryQueryState::Complete&&
                normal.finite_normals[0].normal.exact_ray==api::ExactVector3{{"0","0",direction>0?"1":"-1"}},
                "the true cap carries its physical normal to the collapsed chart axis");
        }
        const auto circular=take(support.query(rim,budget()));
        if(circular.location==api::FacePointState::Boundary){
            ++edges;
            expect(circular.lowest_atom_dimension==1&&circular.boundary_occurrences.size()==1&&
                circular.boundary_occurrences[0].parameter_direction()==direction,"cap rim is a real circular edge oriented by the EB reference");
        }
        seams+=take(support.query(seam,budget())).location==api::FacePointState::Boundary;
    }
    expect(interiors==1&&axes==4&&edges==1&&seams==2,"quarter-disk axes, seam and rim retain exactly their native incidence");
    unsigned witnesses=0;
    for(const auto& cell:graph.fragments()){
        const auto location=take(cell.volume.query(api::ExactPhysicalPoint{api::Coordinates::XYZ,{"3/10","2/5","1/4"}}));
        if(location.state==api::FragmentPointState::Interior){
            ++witnesses;
            expect(cell.material.value==(direction>0?"inside":"outside"),"source side of z owns the true interior");
        }
    }
    expect(witnesses==1,"one strict physical point belongs to one axial fragment");
}
void aligned_axial(){
    aligned_axial_case(api::Coordinates::XYZ,"z-.5","1",1);
    aligned_axial_case(api::Coordinates::RPhiZ,"z-0.5","1",1);
    aligned_axial_case(api::Coordinates::RThetaZ,"2-4*z","-4",-1);

    const std::vector<std::string> radial{"0","0.25","0.5","1"},z{"-1","0","0.5","1"};
    const auto aligned=published(aligned_grid(input(api::Coordinates::XYZ,"z-.5"),radial,z,1));
    expect(aligned.cells().size()==9&&aligned.fragments().size()==9&&roles(aligned)==std::array<std::size_t,3>{18,3,9},
        "single sector axial host-edge cut uses only the actual host supports");
    for(const auto& face:aligned.faces())if(face.role==geometry::FaceRole::MaterialInterface)
        expect(face.geometry.grid_face()&&face.geometry.grid_face()->fixed_index==13,"coincident cap retains the true original host face key");
    const auto inserted=published(aligned_grid(input(api::Coordinates::XYZ,"3*z-1"),radial,z,1));
    expect(inserted.cells().size()==9&&inserted.fragments().size()==12,"an exact nondecimal height never inserts a host cell");
    unsigned thirds=0;
    const api::ExactPhysicalPoint one_third{api::Coordinates::XYZ,{"1/8","0","1/3"}};
    for(const auto& f:inserted.faces())if(f.role==geometry::FaceRole::MaterialInterface){
        expect(!f.geometry.grid_face()&&f.geometry.cell()->index[2]==12,"new cap has its actual old host slab");
        const auto hit=take(f.geometry.query(one_third,budget()));
        if(hit.location==api::FacePointState::Outside)continue;
        ++thirds;
        expect(take(f.geometry.finite_support().piece(0).source(0).query(one_third)).exact_value=="0","nondecimal height is certified exactly");
    }
    expect(thirds==1,"nondecimal cap is physically trimmed to the actual host ring");
    const auto exit=published(aligned_grid(input(api::Coordinates::RPhiZ,"z-1"),{"0","1"},{"0","1"},1));
    expect(exit.fragments().size()==1&&roles(exit)==std::array<std::size_t,3>{1,0,3},"one-sided zero on an axial domain cap stays exterior");
    const auto nonsupported=aligned_grid(input(api::Coordinates::RPhiZ,"r*z-0.1"),{"0","1"},{"0","1"},4);
    expect(!nonsupported.snapshot&&diagnosed(nonsupported,"CYLINDRICAL_SECTION_PLANE"),"a genuine mixed radial-height law remains outside the proved families");
}
}

int main() try {
    external_grid();
    external_binary_grid();
    aligned_radial();
    aligned_axial();
    std::cout<<"public cylindrical external grid checks passed\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<error.what()<<'\n';
    return 1;
}

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 11:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
