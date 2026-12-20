// SPDX-License-Identifier: GPL-3.0-only
#include "hall_channel/hall_geometry.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algoplasma/geometry/cylindrical_ml.hpp>
#include <algoplasma/geometry/active_material_interface_index.hpp>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
using Index=std::array<std::int64_t,3>;
using Shape=std::array<std::size_t,3>;
constexpr Index c0{-12,71,-13},f0{31,-25,18};
constexpr Shape ratio{6,2,2};
std::size_t checks=0;
void expect(bool pass,const char* what){
    ++checks;
    if(!pass)throw std::runtime_error(what);
}
template<class T>T take(g::Result<T> x){
    if(!x){
        const auto& d=x.diagnostics.front();
        throw std::runtime_error(d.code+": "+d.message+" @ "+d.location);
    }
    return std::move(*x.value);
}
template<class T>void rejects(const g::Result<T>& x,const char* code){
    if(x||x.diagnostics.empty()||x.diagnostics.front().code!=code)
        throw std::runtime_error(std::string("expected ")+code+", found "+
            (x.diagnostics.empty()?"no diagnostics":x.diagnostics.front().code));
    expect(!x.diagnostics.front().location.empty(),"layout rejection needs a real location");
}
v::MaterialTopologyOptions options(std::size_t eval=5000){
    v::MaterialTopologyOptions o;
    o.geometry_version="original law";
    o.version="layout test";
    o.budget.maximum_nodes=o.budget.maximum_comparisons=1<<20;
    o.budget.maximum_records=1<<23;
    o.budget.maximum_evaluations=eval;
    return o;
}
v::CheckedDefinition source(v::Coordinates coordinates,const std::string& expression="-1",bool positive=false){
    v::Input in;
    in.coordinates=coordinates;
    in.functions={{{"f"},expression}};
    in.materials={{"M"}};
    in.rules={{{"region"},{"M"},positive?"f>0":"f<0"}};
    return take(v::check(in));
}
template<class Active>
std::vector<v::FineCellPresence> inventory(const Shape& shape,Active is_active,bool ghosts){
    std::vector<v::FineCellPresence> result;
    for(std::size_t r=0;r<shape[0];++r)for(std::size_t a=0;a<shape[1];++a)for(std::size_t z=0;z<shape[2];++z){
        const bool active=is_active(r,a,z);
        if(active||ghosts)result.push_back({{f0[0]+static_cast<std::int64_t>(r),f0[1]+static_cast<std::int64_t>(a),
            f0[2]+static_cast<std::int64_t>(z)},active});
    }
    return result;
}
struct Fixture {
    std::vector<std::string> cr{"0",".070"},cz{"0",".025",".070"};
    std::vector<std::string> fr{"0",".0175",".035",".0425",".050",".060",".070"},
        fz{"0",".0125",".025",".0475",".070"};
    v::CylindricalGridView c()const{return {"coarse signed","root",{0,0},cr,cz,v::FullTurnUniformSectors{4},c0};}
    v::CylindricalGridView f(bool halo)const{return {"fine signed","root",{1,0},fr,fz,v::FullTurnUniformSectors{8},f0,halo};}
};
v::ExactPhysicalPoint polar(const char* r,const char* phi,const char* z){return {v::Coordinates::RPhiZ,{r,phi,z}};}
void complete_next_mg(const Fixture& layout,const v::HierarchyLevel& coarse){
    const std::vector<std::string> z{"0",".070"};
    const v::CylindricalGridView target{"single turn","MG",{0,1},layout.cr,z,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(coarse,target,{{1,4,2},"root inherited",options(0).budget,{}}));
    const auto budget=options().budget;
    expect(mg.cells().size()==1&&mg.fragments().size()==1&&mg.fragments()[0].children.size()==8&&
        mg.fragments()[0].roots.size()==100&&mg.consumption().evaluations==0,
        "next MG consumes the complete coarse graph with exactly four direct and 96 inherited roots");
    const auto id=mg.fragments()[0].id;
    for(const char* z_at:{"1/100","1/20"}){
        unsigned seam=0;
        const auto p=polar("1/100","0",z_at);
        for(const auto& face:mg.faces()){
            if(face.role!=g::FaceRole::OrdinaryChannel||take(face.geometry.query(p,budget)).location!=v::FacePointState::Interior)continue;
            expect(face.sides[0].fragment==id&&face.sides[1].fragment==id&&face.sides[0].sigma==-face.sides[1].sigma&&
                face.geometry.grid_face()->axis==1,"genuine full-turn seam keeps its two actual oriented self occurrences");
            ++seam;
        }
        expect(seam==1,"direct or inherited axial band retains its own real seam once");
        expect(take(mg.query(id,p,budget)).state==v::FragmentPointState::Interior&&
            take(mg.query(id,polar("0","0",z_at),budget)).state==v::FragmentPointState::Interior,
            "single-turn ordinary seam and pure axis lie inside the combined material");
    }
}
void bands(bool above,bool cylindrical_source){
    const Fixture layout;
    const auto d=source(cylindrical_source?v::Coordinates::RPhiZ:v::Coordinates::XYZ,cylindrical_source?"z-.2":"-1");
    const auto rows=inventory({6,8,4},[&](auto,auto,auto z){return (z>=2)==above;},above);
    // The ledger also counts physical box enclosures and certified angular frames.
    const auto graph=take(v::build_ml_material_topology(d,layout.c(),layout.f(above),{ratio,rows},options(740)));
    expect(graph.coarse().cells().size()==8&&graph.coarse().fragments().size()==8&&graph.fine().cells().size()==96&&
        graph.fine().fragments().size()==96&&graph.consumption().evaluations<=740,
        "the total work budget admits 4 direct and 96 effective cells, less than the full fine domain alone");
    const auto* connection=graph.connection();
    expect(connection&&connection->coarse().cells().size()==4&&connection->fine().cells().size()==96&&
        connection->interface_pieces().size()==48&&connection->consumption().evaluations==0,
        "two actual source windows and their exact physical join");
    expect(connection->coarse().consumption().evaluations<=32&&
        connection->fine().consumption().evaluations<=690,
        "source proof work has actual axial-window scope and applies to no inactive cells");
    std::set<std::size_t> inherited_roots;
    const auto& c=graph.coarse();
    const auto& f=graph.fine();
    expect(c.source()&&c.source()->identity_key()==f.identity_key(),"coarse child links own the authentic effective fine level");
    for(const auto& cell:c.cells()){
        expect(cell.fragments.size()==1&&cell.covered==((cell.key.index[2]>c0[2])==above),"host covered assignment is physical");
        const auto* parent=take(c.fragment(cell.fragments[0]));
        if(!cell.covered){
            expect(parent->children.empty()&&parent->roots.size()==1&&
                take(graph.active_fragment(parent->roots.front().fragment)).fragment==parent->id,
                "direct body carries its actual source root and active address");
            continue;
        }
        expect(parent->children.size()==24&&parent->roots.size()==24,"one inherited cell has all 24 exact roots and children");
        for(std::size_t i=0;i<parent->children.size();++i){
            const auto& child=parent->children[i];
            const auto* body=take(f.fragment(child.fragment));
            const auto& root=parent->roots[i];
            expect(child.layer.ml==1&&body->roots.size()==1&&body->roots.front().fragment==root.fragment&&
                root.volume.key()==body->roots.front().volume.key()&&take(graph.active_fragment(root.fragment)).fragment==child.fragment,
                "inherited ancestry is the original live fine fragment, attached exactly once");
            expect(inherited_roots.insert(root.fragment.ordinal()).second,"true fine body has a unique covered parent");
        }
    }
    expect(inherited_roots.size()==96,"all effective and only effective roots inherited");
    unsigned coarse_open=0,fine_open=0;
    for(const auto& face:c.faces()){
        if(!face.ml_interface)continue;
        ++coarse_open;
        expect(face.role==g::FaceRole::OrdinaryChannel&&face.sides[0].fragment&&face.sides[1].fragment&&
            face.sides[0].layer->ml==0&&face.sides[1].layer->ml==0&&face.sides[0].sigma==-face.sides[1].sigma,
            "logical coarse interface has both actual same-layer owners");
    }
    for(const auto& face:f.faces()){
        if(!face.ml_interface)continue;
        ++fine_open;
        expect(face.role==g::FaceRole::OrdinaryChannel&&face.sides[0].fragment&&face.sides[1].fragment&&
            face.sides[0].layer->ml==(above?0u:1u)&&face.sides[1].layer->ml==(above?1u:0u)&&face.sides[0].sigma==-face.sides[1].sigma,
            "fine active face has true coarse neighbour and ordinary role");
    }
    expect(coarse_open==4&&fine_open==48,"formal coarse faces occur once and every fine patch stays addressable");
    unsigned on=0;
    const auto point=polar("1/100","1/10","1/40");
    for(std::size_t i=0;i<connection->interface_pieces().size();++i){
        const auto& piece=connection->interface_pieces()[i];
        const auto coarse=take(graph.active_fragment(piece.sides[0].fragment)),fine=take(graph.active_fragment(piece.sides[1].fragment));
        expect(coarse.layer.ml==0&&fine.layer.ml==1&&take(connection->opposite(i,piece.sides[0].fragment))==piece.sides[1].fragment,
            "apply shared original and real formal active addresses in both directions");
        if(take(piece.geometry.query(point)).location!=v::FacePointState::Interior)continue;
        ++on;
        const auto normals=take(piece.outward_normals(0,point));
        expect(piece.role==g::FaceRole::OrdinaryChannel&&piece.direction.role()==piece.role&&normals.finite_normals.size()==1&&
            normals.finite_normals[0].normal.exact_ray==v::ExactVector3{{"0","0",above?"1":"-1"}},
            "common physical piece carries the actual outward direct z sign");
    }
    expect(on==1,"one actual local common support at this physical point");
    complete_next_mg(layout,c);
}
void empty_and_full(){
    const Fixture layout;
    const auto input=source(v::Coordinates::RPhiZ);
    const std::vector<v::FineCellPresence> none;
    const auto empty=take(v::build_ml_material_topology(input,layout.c(),layout.f(true),{ratio,none},options(70)));
    expect(!empty.connection()&&empty.coarse().cells().size()==8&&empty.fine().cells().empty()&&
        empty.consumption().evaluations<=70,"coarse-only path does not publish any fine geometry");
    const auto full=inventory({6,8,4},[](auto,auto,auto){return true;},false);
    const auto filled=take(v::build_ml_material_topology(input,layout.c(),layout.f(false),{ratio,full},options(1400)));
    expect(!filled.connection()&&filled.coarse().cells().size()==8&&filled.fine().cells().size()==192&&
        filled.consumption().evaluations<=1400,"fine-only path publishes no direct coarse geometry");
    for(const auto& body:filled.coarse().fragments())
        expect(body.children.size()==24&&body.roots.size()==24,"fine-only parent is assembled from every true child");
    rejects(v::build_ml_material_topology(input,layout.c(),layout.f(true),{ratio,full},options()),"CYLINDRICAL_ML_AXIAL_LAYOUT");
    auto partial=full;
    partial.front().effective=false;
    rejects(v::build_ml_material_topology(input,layout.c(),layout.f(false),{ratio,partial},options()),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
    const auto cut=inventory({6,8,4},[](auto,auto,auto z){return z<2;},false);
    rejects(v::build_ml_material_topology(source(v::Coordinates::RPhiZ,"r",true),layout.c(),layout.f(false),
        {ratio,cut},options()),"CYLINDRICAL_ML_AXIAL_SUPPORT");
    const auto other=inventory({6,8,4},[](auto,auto a,auto){return a<2;},false);
    rejects(v::build_ml_material_topology(input,layout.c(),layout.f(false),{ratio,other},options()),"CYLINDRICAL_ML_AXIAL_LAYOUT");
    auto central=layout;
    central.cz={"0",".025",".045",".070"};
    central.fz={"0",".0125",".025",".035",".045",".0575",".070"};
    const auto middle=inventory({6,8,6},[](auto,auto,auto z){return z==2||z==3;},false);
    rejects(v::build_ml_material_topology(input,central.c(),central.f(false),{ratio,middle},options()),
        "CYLINDRICAL_ML_AXIAL_LAYOUT");
    rejects(v::build_ml_material_topology(input,layout.c(),layout.f(false),{ratio,cut},options(102)),"ANALYSIS_EVALUATION_BUDGET");
}
void binary_geometry(){
    const std::vector<float> r{0,.125f},z{0,.125f,.25f};
    const std::vector<double> y{0,.0625,.125},w{0,.0625,.125,.1875,.25};
    const v::CylindricalBinaryGridView c{"binary coarse","v",{0,0},r,z,v::FullTurnUniformSectors{1},c0};
    const v::CylindricalBinaryGridView f{"binary fine","v",{1,0},y,w,v::FullTurnUniformSectors{2},f0};
    const auto rows=inventory({2,2,4},[](auto,auto,auto z){return z<2;},false);
    const auto result=take(v::build_ml_material_topology(source(v::Coordinates::XYZ),c,f,{{2,2,2},rows},options(70)));
    expect(result.connection()&&result.connection()->interface_pieces().size()==4&&result.consumption().evaluations<=70&&
        result.coarse().fragments().size()==2&&result.fine().fragments().size()==8,
        "actual binary exact views and a one-sector parent use original window support");
    const auto seam=polar("1/32","0","1/32");
    const auto bound=std::find_if(result.coarse().fragments().begin(),result.coarse().fragments().end(),[&](const auto& b){
        return result.coarse().cells()[b.cell].covered;
    });
    expect(bound!=result.coarse().fragments().end()&&take(result.coarse().query(bound->id,seam,options().budget)).state==
        v::FragmentPointState::Interior,"whole-turn inherited parent treats true periodic closure as interior");
}
v::CheckedDefinition hall(v::Coordinates coords,bool reversed,bool unit=false){
    v::Input in;
    in.coordinates=coords;
    in.materials={{"plasma"},{"wall"}};
    in.parameters=unit?std::vector<v::Parameter>{{"a",".75"},{"b",".25"},{"c",".5"},{"R","1"}}:
        hall_channel::parameters();
    const auto f=hall_channel::expression(coords);
    in.functions={{{"F"},reversed?"-("+f+")":f}};
    in.rules={{{"gas"},{"plasma"},reversed?"F>0":"F<0"},{{"solid"},{"wall"},reversed?"F<0":"F>0"}};
    in.surfaces={{{"Hall physical wall"},{"F"},g::MaterialId{reversed?"wall":"plasma"},
        g::MaterialId{reversed?"plasma":"wall"}}};
    return take(v::check(in));
}
v::ExactPhysicalPoint witness(int q,int half,int r){
    int x=half?3:4,y=half?4:3;
    for(int i=0;i<q;++i){const auto old=x;x=-y;y=old;}
    return {v::Coordinates::XYZ,{std::to_string(x*r)+"/5000",std::to_string(y*r)+"/5000","1/40"}};
}
void axial_ray(const v::FaceNormalQuery& normal,int z){
    expect(normal.state==v::GeometryQueryState::Complete&&normal.finite_normals.size()==1&&
        normal.finite_normals.front().normal.exact_ray==v::ExactVector3{{"0","0",std::to_string(z)}},
        "true pointwise axial source or grid direction");
}
void mixed_hall(bool above,v::Coordinates coords,bool reversed){
    const Fixture layout;
    const auto input=hall(coords,reversed);
    const auto rows=inventory({6,8,4},[&](auto,auto,auto z){return (z>=2)==above;},above);
    const auto run=take(v::build_ml_material_topology(input,layout.c(),layout.f(above),{ratio,rows},options()));
    const auto* join=run.connection();
    expect(join&&join->interface_pieces().size()==48&&run.coarse().cells().size()==8&&run.coarse().fragments().size()==16&&
        run.fine().cells().size()==96&&run.fine().fragments().size()==96&&
        join->coarse().cells().size()==4&&join->fine().cells().size()==96&&join->consumption().nodes>0,
        "Hall actual layout preserves the expected cells, components and common pieces");
    expect(join->coarse().fragments().size()==(above?12u:4u),"actual direct coarse side has three lower materials or one upper component");
    const auto& c=run.coarse();
    const auto& f=run.fine();
    std::size_t inherited=0,direct=0;
    std::set<std::size_t> fine_roots;
    for(const auto& parent:c.fragments()){
        const auto& cell=c.cells()[parent.cell];
        if(!cell.covered){
            ++direct;
            expect(parent.children.empty()&&parent.roots.size()==1&&
                join->coarse().fragment(parent.roots.front().fragment),"direct root has its actual source and is never inherited");
            continue;
        }
        ++inherited;
        expect(parent.children.size()==(above?24u:8u)&&parent.roots.size()==parent.children.size(),
            "a lower parent has three connected components, not one union by material");
        for(const auto& root:parent.roots){
            expect(join->fine().fragment(root.fragment)&&fine_roots.insert(root.fragment.ordinal()).second,
                "witness windows never join the root inventory");
        }
    }
    expect(inherited==(above?4u:12u)&&direct==(above?12u:4u)&&fine_roots.size()==96,"actual connected child provenance");
    const auto budget=options().budget;
    std::array<unsigned,2> coarse_roles{},fine_roles{};
    for(const auto& face:c.faces())if(face.ml_interface)++coarse_roles[face.role==g::FaceRole::MaterialInterface?0:1];
    for(const auto& face:f.faces())if(face.ml_interface)++fine_roles[face.role==g::FaceRole::MaterialInterface?0:1];
    expect(coarse_roles==std::array<unsigned,2>{8,4}&&fine_roles==std::array<unsigned,2>{32,16},
        "only actual logical role faces are published at the outlet");
    std::set<std::size_t> hit_pieces;
    for(int q=0;q<4;++q)for(int half=0;half<2;++half)for(int r:{10,25,40,46,55,65}){
        const auto p=witness(q,half,r);
        const auto side_out=above?1:-1;
        const auto eb=r<35||r>50;
        const auto role=eb?g::FaceRole::MaterialInterface:g::FaceRole::OrdinaryChannel;
        const auto direction=eb&&!reversed?-1:1;
        for(std::size_t i=0;i<join->interface_pieces().size();++i){
            const auto& piece=join->interface_pieces()[i];
            if(take(piece.geometry.query(p)).location!=v::FacePointState::Interior)continue;
            expect(hit_pieces.insert(i).second&&piece.role==role,"distinct open witnesses own each exact physical patch");
            expect(piece.geometry.grid_face()->grid!=piece.sides[1].volume.scope().cell.grid,
                "physical proof remains distinct from actual active roots");
            const auto cid=take(run.active_fragment(piece.sides[0].fragment)),fid=take(run.active_fragment(piece.sides[1].fragment));
            expect(cid.layer.ml==0&&fid.layer.ml==1&&take(join->opposite(i,piece.sides[0].fragment))==piece.sides[1].fragment&&
                take(join->opposite(i,piece.sides[1].fragment))==piece.sides[0].fragment,
                "formal bodies can be reached from the original connection ids");
            const auto match_formal=[&](const v::HierarchyLevel& h,const v::HierarchyFragmentAddress& selected,bool fine){
                unsigned count=0;
                for(const auto& face:h.faces()){
                    if(!face.ml_interface||take(face.geometry.query(p,budget)).location!=v::FacePointState::Interior)continue;
                    ++count;
                    expect(face.role==role&&face.sides[0].fragment&&face.sides[1].fragment&&
                        face.sides[0].sigma==1&&face.sides[1].sigma==-1,"real formal face keeps signed source roles");
                    const auto chosen=face.sides[0].fragment==selected.fragment?0u:1u;
                    expect(face.sides[chosen].fragment==selected.fragment&&face.sides[chosen].layer->ml==selected.layer.ml,
                        "formal role face owns the actual active endpoint");
                    if(fine)expect(face.original_face==piece.sides[1].original_face&&
                        face.geometry.finite_support().same_owner(piece.geometry.finite_support()),
                        "formal fine record retains original ID and precisely the common geometry");
                    axial_ray(take(face.finite_direction().reference_normals(p)),direction);
                    axial_ray(take(face.outward_normals(chosen,p)),fine?-side_out:side_out);
                    if(eb){
                        const auto bindings=take(face.finite_direction().bindings());
                        expect(bindings.sources.size()==1&&bindings.sources.front().source_sides==std::array<unsigned,2>{0,1}&&
                            bindings.sources.front().source.source().value=="F","formal EB uses the zero set's own negative and positive ends");
                    }
                }
                expect(count==1,"one exact formal support in this layer");
            };
            match_formal(c,cid,false);match_formal(f,fid,true);
            axial_ray(take(piece.direction.reference_normals(p)),direction);
            axial_ray(take(piece.outward_normals(0,p)),side_out);
            axial_ray(take(piece.outward_normals(1,p)),-side_out);
            const auto out=witness(q,1-half,r);
            expect(take(piece.geometry.query(out)).location==v::FacePointState::Outside&&
                take(piece.outward_normals(0,out)).finite_normals.empty(),"the other strict sector half is outside this true common support");
            if(r==10){
                const auto s=piece.geometry.finite_support().piece(0).source(0);
                const auto native=take(s.query(p,budget));
                expect(native.exact_gradient&&(*native.exact_gradient)[2]==(reversed?"64":"-64"),
                    "source query preserves the original Hall magnitude from the narrow proof");
            }
        }
    }
    expect(hit_pieces.size()==48,"all real mixed layout patches are independently located");
    for(const int r:{35,50}){
        const auto rim=witness(0,0,r);
        std::array<unsigned,2> roles{};
        for(const auto& tile:join->interface_pieces()){
            const auto hit=take(tile.geometry.query(rim,budget));
            if(hit.location==v::FacePointState::Outside)continue;
            expect(hit.location==v::FacePointState::Boundary,"the shared physical rim is closed in each true role");
            const auto eb=tile.role==g::FaceRole::MaterialInterface;
            ++roles[eb?0:1];
            axial_ray(take(tile.direction.reference_normals(rim)),eb&&!reversed?-1:1);
        }
        expect(roles==std::array<unsigned,2>{1,1},"a Hall rim touches only its actual cap and ordinary opening");
    }
    const std::vector<std::string> z{"0",".070"};
    const v::CylindricalGridView target{"mixed parent","MG",{0,1},layout.cr,z,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(c,target,{{1,4,2},"mixed parent",options(0).budget,{}}));
    expect(mg.fragments().size()==3&&mg.consumption().evaluations==0,"mixed complete logical coarse graph remains usable by MG");
    std::size_t n=0;
    for(const auto& body:mg.fragments())n+=body.roots.size();
    expect(n==(above?108u:100u),"MG roots remain confined to active source windows");
}
void only_axial_and_clip(){
    auto layout=Fixture{};
    layout.cr=layout.fr={"0",".035",".050",".070"};
    auto fine=layout.f(false);
    fine.angular=v::FullTurnUniformSectors{4};
    const auto input=hall(v::Coordinates::RPhiZ,false);
    const auto rows=inventory({3,4,4},[](auto,auto,auto z){return z<2;},false);
    auto graph=take(v::build_ml_material_topology(input,layout.c(),fine,{{1,1,2},rows},options()));
    expect(graph.connection()&&graph.connection()->interface_pieces().size()==12,
        "physical axial refinement permits equal transverse resolution in the narrow proof");
    auto renamed_coarse=layout.c();
    renamed_coarse.id="another physical coarse grid";
    auto renamed=take(v::build_ml_material_topology(input,renamed_coarse,fine,{{1,1,2},rows},options()));
    expect(renamed.connection()->interface_pieces().front().geometry.key()!=
        graph.connection()->interface_pieces().front().geometry.key(),"proof identity depends on both genuine donor namespaces");
    const Fixture crossing;
    auto coarse_cross=crossing.c();
    auto fine_cross=crossing.f(false);
    const v::CylindricalGridView uncut{fine_cross.id,fine_cross.version,fine_cross.layer,crossing.cr,
        crossing.fz,fine_cross.angular,f0};
    const auto upper=inventory({1,8,4},[](auto,auto,auto z){return z>=2;},false);
    const auto all_roles=take(v::build_ml_material_topology(input,coarse_cross,uncut,{{1,2,2},upper},options()));
    expect(all_roles.connection()&&all_roles.connection()->interface_pieces().size()==24,
        "one uncut real fine face in each sector provides both separate physical caps and one ordinary opening");
}
v::ExactPhysicalPoint unit_outlet(int q,int half,int r,const char* z="1/2",const char* scale="/80"){
    int x=half?3:4,y=half?4:3;
    for(int i=0;i<q;++i){const auto old=x;x=-y;y=old;}
    return {v::Coordinates::XYZ,{std::to_string(x*r)+scale,std::to_string(y*r)+scale,z}};
}
void unfitted_fine_outlet(v::Coordinates coordinates,bool reversed){
    const auto input=hall(coordinates,reversed,true);
    const std::vector<double> cr{0,1},cz{0,.5,1},fr{0,.125,.5,.875,1},fz{0,.25,.5,.75,1};
    const v::CylindricalBinaryGridView coarse{"unit coarse signed","root",{0,0},cr,cz,v::FullTurnUniformSectors{4},c0};
    const v::CylindricalBinaryGridView fine{"unit fine signed","root",{1,0},fr,fz,v::FullTurnUniformSectors{8},f0,true};
    const auto rows=inventory({4,8,4},[](auto,auto,auto z){return z>=2;},true);
    const auto budget=options().budget;
    const auto graph=take(v::build_ml_material_topology(input,coarse,fine,{{4,2,2},rows},options()));
    const auto* join=graph.connection();
    expect(join&&join->interface_pieces().size()==48&&graph.coarse().fragments().size()==16&&graph.fine().cells().size()==64&&
        graph.fine().fragments().size()==64&&join->fine().cells().size()==64,
        "the physical outlet retains all and only actual active fragments and exact common supports");
    std::size_t embedded=0,ordinary=0;
    std::map<std::size_t,std::array<std::size_t,2>> donor_roles;
    for(const auto& piece:join->interface_pieces()){
        const bool eb=piece.role==g::FaceRole::MaterialInterface;
        expect(eb||piece.role==g::FaceRole::OrdinaryChannel,"the physical interface has no artificial exterior role");
        eb?++embedded:++ordinary;
        ++donor_roles[piece.sides[1].original_face.ordinal()][eb?0:1];
    }
    expect(embedded==32&&ordinary==16&&donor_roles.size()==32,
        "exact cuts in two native fine rings give extra wall and gas supports");
    expect(std::count_if(donor_roles.begin(),donor_roles.end(),[](const auto& row){return row.second==std::array<std::size_t,2>{1,1};})==16,
        "the same active fine donor and occurrence can supply both roles");
    const std::array<int,6> radii{1,3,6,10,13,15};
    for(int q=0;q<4;++q)for(int half=0;half<2;++half)for(std::size_t j=0;j<radii.size();++j){
        const auto p=unit_outlet(q,half,radii[j]);
        const bool eb=j!=2&&j!=3;
        std::vector<std::size_t> found;
        for(std::size_t i=0;i<join->interface_pieces().size();++i)
            if(take(join->interface_pieces()[i].geometry.query(p,budget)).location==v::FacePointState::Interior)found.push_back(i);
        expect(found.size()==1,"exact outlet witness belongs to one relative-open common piece");
        const auto index=found.front();
        const auto& piece=join->interface_pieces()[index];
        expect(piece.role==(eb?g::FaceRole::MaterialInterface:g::FaceRole::OrdinaryChannel)&&
            piece.sides[0].donor_grid_sigma==1&&piece.sides[1].donor_grid_sigma==-1,
            "every true clipped support has its own physical role and both raw grid occurrences");
        const auto& from=piece.sides[1];
        const auto& opposite=piece.sides[0];
        const auto* original=take(join->fine().incidence(from.occurrence));
        expect(original->face==from.original_face&&original->fragment==from.fragment&&
            take(join->opposite(index,from.fragment))==opposite.fragment&&
            take(join->opposite(index,opposite.fragment))==from.fragment,"both actual source sides and stable window IDs resolve from this common support");
        const auto inverse=take(join->interface_pieces(from.fragment));
        expect(std::find(inverse.begin(),inverse.end(),index)!=inverse.end(),"fine inverse incidence retains every certified split piece");
        const auto formal=take(graph.active_fragment(from.fragment));
        unsigned matches=0;
        for(const auto& face:graph.fine().faces())if(face.ml_interface&&face.original_face==from.original_face&&
            take(face.geometry.query(p,budget)).location==v::FacePointState::Interior){
            ++matches;
            expect(face.role==piece.role&&face.geometry.finite_support().same_owner(piece.geometry.finite_support())&&
                (face.sides[0].fragment==formal.fragment||face.sides[1].fragment==formal.fragment),
                "formal fine rows retain the active donor ID and exactly their own support and active body");
        }
        expect(matches==1,"a strict point belongs to only its actual formal fine role");
        axial_ray(take(piece.direction.reference_normals(p)),eb&&!reversed?-1:1);
        axial_ray(take(piece.outward_normals(0,p)),1);axial_ray(take(piece.outward_normals(1,p)),-1);
        if(j>=1&&j<=4){
            const auto other=unit_outlet(q,half,radii[j%2?j+1:j-1]);
            expect(take(from.donor.face().query(other,budget)).location==v::FacePointState::Interior&&
                take(piece.geometry.query(other,budget)).location==v::FacePointState::Outside&&
                take(piece.outward_normals(1,other)).finite_normals.empty(),
                "another role in the same genuine donor does not leak into this common support or its normal");
        }
    }
    for(const int r:{4,12}){
        const auto rim=unit_outlet(0,0,r);
        std::optional<v::FiniteFeatureRef> arc;
        unsigned owners=0;
        for(const auto& piece:join->interface_pieces()){
            const auto hit=take(piece.geometry.query(rim,budget));
            if(hit.location==v::FacePointState::Outside)continue;
            ++owners;
            expect(hit.location==v::FacePointState::Boundary&&hit.lowest_atom_dimension==1,"actual wall radius at the outlet is a finite rim");
            const auto use=std::find_if(hit.boundary_occurrences.begin(),hit.boundary_occurrences.end(),[](const auto& item){return item.dimension()==1;});
            expect(use!=hit.boundary_occurrences.end()&&use->feature()&&take(use->feature()->query(rim,budget)).hit,"both common roles recover the true circular rim");
            const auto feature=*use->feature();
            if(arc)expect(arc->same_owner(feature)&&arc->key()==feature.key(),"ordinary and EB supports share one actual rim feature");
            else arc=feature;
        }
        expect(owners==2,"the physical rim has one EB and one ordinary closure in its azimuthal sector");
    }
    const std::vector<double> z{0,1};
    const v::CylindricalBinaryGridView target{"unfitted parent","MG",{0,1},cr,z,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(graph.coarse(),target,{{1,4,2},"unfitted parent",options(0).budget,{}}));
    std::size_t roots=0;
    for(const auto& body:mg.fragments())roots+=body.roots.size();
    expect(mg.fragments().size()==3&&roots==76&&mg.consumption().evaluations==0,
        "complete coarse classification is reusable by MG with only real active roots");
}
void unfitted_above_outlet(bool above,bool si,bool fitted=false){
    const auto input=hall(above?v::Coordinates::RPhiZ:v::Coordinates::XYZ,!above,!si);
    const std::vector<double> cr{0,si?.070:1},cz{0,si?1./32:17./32,si?.070:1},fz{0,cz[1]/2,cz[1],si?.048:49./64,cz[2]};
    const std::vector<double> fr=fitted?std::vector<double>{0,.125,.25,.75,1}:
        si?std::vector<double>{0,.0175,.040,.060,.070}:std::vector<double>{0,.125,.5,.875,1};
    const v::CylindricalBinaryGridView coarse{"upper plane coarse","root",{0,0},cr,cz,v::FullTurnUniformSectors{4},c0};
    const v::CylindricalBinaryGridView fine{"upper plane fine","root",{1,0},fr,fz,v::FullTurnUniformSectors{8},f0,true};
    const auto rows=inventory({4,8,4},[&](auto,auto,auto z){return (z>=2)==above;},true);
    const auto budget=options().budget;
    const auto graph=take(v::build_ml_material_topology(input,coarse,fine,{{4,2,2},rows},options()));
    const auto* join=graph.connection();
    expect(join&&join->interface_pieces().size()==(fitted?32u:48u)&&graph.fine().cells().size()==64,
        "publish every native atom above the outlet, including both parts of a formal split aperture");
    const auto count_formal=[](const v::HierarchyLevel& level){
        return std::count_if(level.faces().begin(),level.faces().end(),[](const auto& f){return f.ml_interface;});
    };
    expect(count_formal(graph.coarse())==4&&count_formal(graph.fine())==32,
        "the physical whole aperture is one ordinary formal face per actual host at each level");
    std::set<std::size_t> hit;
    std::map<std::size_t,std::vector<std::size_t>> donor_atoms;
    const auto point=[&](int q,int half,int r){
        return unit_outlet(q,half,r,si?"1/32":"17/32",si?"/8000":"/80");
    };
    const auto radii=fitted?std::vector<int>{1,3,8,15}:si?std::vector<int>{15,40,58,66,84,104}:
        std::vector<int>{1,3,6,10,13,15};
    for(int q=0;q<4;++q)for(int half=0;half<2;++half)for(const auto r:radii){
        const auto p=point(q,half,r);
        const auto grid_sign=above?1:-1;
        for(std::size_t i=0;i<join->interface_pieces().size();++i){
            const auto& tile=join->interface_pieces()[i];
            const auto support=take(tile.geometry.query(p,budget));
            if(support.location!=v::FacePointState::Interior)continue;
            expect(hit.insert(i).second&&support.pieces.size()==1&&tile.role==g::FaceRole::OrdinaryChannel,
                "each exact open witness locates one genuinely finite ordinary common atom");
            expect(tile.sides[0].donor_grid_sigma==grid_sign&&tile.sides[1].donor_grid_sigma==-grid_sign,
                "both original window grid occurrences refer to the real physical side");
            for(std::size_t side=0;side<2;++side){
                const auto& donor=tile.sides[side];
                const auto& snapshot=side==0?join->coarse():join->fine();
                const auto* use=take(snapshot.incidence(donor.occurrence));
                expect(use->face==donor.original_face&&use->fragment==donor.fragment&&
                    take(join->opposite(i,donor.fragment))==tile.sides[1-side].fragment,"real source incidence round trips");
                const auto inverse=take(join->interface_pieces(donor.fragment));
                expect(std::count(inverse.begin(),inverse.end(),i)==1,"reverse index owns the selected tile exactly once");
                const auto donor_support=take(donor.donor.face().query(p,budget));
                expect(std::any_of(donor_support.pieces.begin(),donor_support.pieces.end(),[&](const auto& raw){
                    return raw.piece.same_object(donor.donor);
                }),"both sides retain the actual donor piece supporting this physical atom");
                axial_ray(take(tile.outward_normals(side,p)),side==0?grid_sign:-grid_sign);
            }
            axial_ray(take(tile.direction.reference_normals(p)),1);
            const auto out=point(q,1-half,r);
            expect(take(tile.geometry.query(out,budget)).location==v::FacePointState::Outside&&
                take(tile.direction.reference_normals(out)).finite_normals.empty(),"an adjacent open angle does not leak into the exact tile");
            donor_atoms[tile.sides[1].original_face.ordinal()].push_back(i);
        }
    }
    expect(hit.size()==join->interface_pieces().size()&&donor_atoms.size()==32,"all atomic tiles and formal fine carriers are reached once");
    if(!fitted)expect(std::count_if(donor_atoms.begin(),donor_atoms.end(),[](const auto& entry){return entry.second.size()==2;})==16,
        "two native radial divisions share their true formal fine occurrences without duplication");
    if(!si&&!fitted)for(int q=0;q<4;++q)for(int half=0;half<2;++half)for(const auto r:{4,12}){
        const auto p=point(q,half,r);
        std::map<std::size_t,std::vector<v::FiniteFeatureRef>> found;
        for(const auto& tile:join->interface_pieces()){
            const auto hit=take(tile.geometry.query(p,budget));
            if(hit.location==v::FacePointState::Outside)continue;
            expect(hit.location==v::FacePointState::Boundary&&hit.lowest_atom_dimension==1,
                "both closed proof tiles include the shared true circular subdivision curve");
            auto feature=std::find_if(hit.boundary_occurrences.begin(),hit.boundary_occurrences.end(),
                [](const auto& occurrence){return occurrence.dimension()==1;});
            expect(feature!=hit.boundary_occurrences.end()&&feature->feature()&&take(feature->feature()->query(p,budget)).hit,
                "the shared subdivision curve has a live native finite support");
            found[tile.sides[1].original_face.ordinal()].push_back(*feature->feature());
        }
        expect(found.size()==1&&found.begin()->second.size()==2&&
            found.begin()->second[0].same_owner(found.begin()->second[1])&&found.begin()->second[0].key()==found.begin()->second[1].key(),
            "both tilings identify the same closed circular curve and same genuine fine donor face");
        unsigned formals=0;
        for(const auto& face:graph.fine().faces()){
            if(!face.ml_interface)continue;
            const auto hit=take(face.geometry.query(p,budget));
            if(hit.location==v::FacePointState::Outside)continue;
            ++formals;
            expect(face.original_face.ordinal()==found.begin()->first&&face.role==g::FaceRole::OrdinaryChannel&&
                hit.location==v::FacePointState::Interior&&!hit.boundary&&hit.artificial_seam&&hit.pieces.size()==2,
                "the logical opening owns both native pieces and treats their artificial seam as interior");
            const auto normals=take(face.finite_direction().reference_normals(p));
            expect(normals.state==v::GeometryQueryState::Complete&&normals.finite_normals.size()==2&&
                std::all_of(normals.finite_normals.begin(),normals.finite_normals.end(),[](const auto& n){
                    return n.normal.exact_ray==v::ExactVector3{{"0","0","1"}};
                }),"both native pieces retain the same grid-positive direction at their common closure");
        }
        expect(formals==1,"the subdivision curve does not duplicate a formal opening");
    }
    const std::vector<double> z{0,cz.back()};
    const v::CylindricalBinaryGridView target{"above outlet parent","MG",{0,1},cr,z,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(graph.coarse(),target,{{1,4,2},"above outlet parent",options(0).budget,{}}));
    std::size_t roots=0;
    for(const auto& body:mg.fragments())roots+=body.roots.size();
    expect(mg.fragments().size()==3&&roots==join->coarse().fragments().size()+join->fine().fragments().size()&&
        mg.consumption().evaluations==0,"connected apertures survive MG and retain each real active volume source once");
}
void radial_bands(){
    Fixture layout;
    layout.cr={"0",".04",".07"};layout.fr={"0",".02",".04",".055",".07"};
    const auto input=source(v::Coordinates::RPhiZ,"-(1+r+z)");
    const Shape refinement{2,2,2};
    const v::ExactPhysicalPoint p{v::Coordinates::XYZ,{"4/125","3/125","1/128"}};
    for(const bool inner:{true,false}){
        const auto rows=inventory({4,8,4},[&](auto r,auto,auto){return (r<2)==inner;},true);
        const v::CylindricalMLCoverageView covered{refinement,rows};
        const auto graph=take(v::build_ml_material_topology(input,layout.c(),layout.f(true),covered,options()));
        expect(graph.coarse().cells().size()==16&&graph.coarse().fragments().size()==16&&
            graph.fine().cells().size()==64&&graph.fine().fragments().size()==64,
            "one radial band publishes only the true 8 direct coarse and 64 effective fine roots");
        for(const auto& body:graph.coarse().fragments()){
            const auto& cell=graph.coarse().cells()[body.cell];
            const bool inherited=(cell.key.index[0]==c0[0])==inner;
            expect(cell.covered==inherited&&body.children.size()==(inherited?8:0)&&
                body.roots.size()==(inherited?8:1),"physical radial parent inherits only its complete actual children");
            for(const auto& root:body.roots){
                const auto layer=root.volume.scope().cell.layer.ml;
                expect(layer==(inherited?1u:0u),"logical coarse support preserves the generation of each root");
            }
        }
        for(const auto& cell:graph.fine().cells())
            expect((cell.key.index[0]<f0[0]+2)==inner,"inactive radial allocation never appears as a fine host");
        const auto* join=graph.connection();
        expect(join&&join->interface_pieces().size()==32,"exact radial cover consists of 32 actual aperture tiles");
        std::size_t located=0;
        const auto budget=options().budget;
        for(const auto& tile:join->interface_pieces()){
            const auto hit=take(tile.geometry.query(p,budget));
            expect(tile.role==g::FaceRole::OrdinaryChannel&&tile.geometry.grid_face()&&tile.geometry.grid_face()->axis==0&&
                tile.sides[0].sigma==(inner?-1:1)&&tile.sides[1].sigma==(inner?1:-1),
                "radial ordinary aperture preserves true physical orientation in both coverage directions");
            if(hit.location==v::FacePointState::Outside)continue;
            ++located;
            expect(hit.location==v::FacePointState::Interior&&
                take(graph.active_fragment(tile.sides[0].fragment)).layer.ml==0&&
                take(graph.active_fragment(tile.sides[1].fragment)).layer.ml==1&&
                !take(tile.outward_normals(0,p)).finite_normals.empty()&&
                !take(tile.outward_normals(1,p)).finite_normals.empty(),
                "point inside an actual radial tile has both real active endpoints and outward normals");
        }
        expect(located==1,"one only actual finite radial tile accepts its strict interior witness");
        for(const auto* level:{&graph.coarse(),&graph.fine()}){
            std::size_t count=0;
            for(const auto& face:level->faces())if(face.ml_interface){
                ++count;
                expect(face.role==g::FaceRole::OrdinaryChannel&&face.sides[0].fragment&&face.sides[1].fragment,
                    "formal radial aperture is shared by two true incident bodies");
            }
            expect(count==(level==&graph.coarse()?8:32),"the two formal layers retain their own radial aperture discretization");
        }
        const auto all=take(v::build_ml_material_topology(input,std::vector<v::CylindricalGridView>{layout.c(),layout.f(true)},
            std::vector<v::CylindricalMLCoverageView>{covered},options()));
        expect(all.interface_pieces().size()==32&&take(all.level(0))->identity_key()==graph.coarse().identity_key()&&
            take(all.level(1))->identity_key()==graph.fine().identity_key(),"list and paired form share one exact radial host result");
        const std::vector<std::string> r{"0",".07"},z{"0",".07"};
        const v::CylindricalGridView parent{"radial MG","next",{0,1},r,z,v::FullTurnUniformSectors{1}};
        const auto mg=take(v::coarsen_material_topology(graph.coarse(),parent,{{2,4,2},"radial band inherited",options(0).budget,{}}));
        expect(mg.fragments().size()==1&&mg.fragments().front().roots.size()==72&&mg.consumption().evaluations==0,
            "the logical coarse grid coarsens a connected actual material using all and only active roots");
        auto incomplete=rows;
        const auto missing=std::find_if(incomplete.begin(),incomplete.end(),[](const auto& row){return row.effective;});
        missing->effective=false;
        rejects(v::build_ml_material_topology(input,layout.c(),layout.f(true),{refinement,incomplete},options()),
            "CYLINDRICAL_ML_PARTIAL_COVERAGE");
    }
}
void radial_hall(unsigned boundary,bool inner,v::Coordinates coordinates,bool reversed){
    const std::array<const char*,3> radii{".035",".0425",".050"};
    const std::array<const char*,3> inner_edges{".0175",".02125",".025"};
    const std::array<const char*,3> outer_edges{".0525",".05625",".060"};
    const std::array<int,3> witness_r{140,170,200};
    Fixture layout;
    layout.cr={"0",radii.at(boundary),".070"};
    layout.fr={"0",inner_edges.at(boundary),radii.at(boundary),outer_edges.at(boundary),".070"};
    const auto rows=inventory({4,8,4},[&](auto r,auto,auto){return (r<2)==inner;},true);
    const Shape refinement{2,2,2};
    const auto checked=hall(coordinates,reversed);
    const v::CylindricalMLCoverageView coverage{refinement,rows};
    const auto graph=take(v::build_ml_material_topology(checked,layout.c(),layout.f(true),coverage,options()));
    const auto* join=graph.connection();
    const auto crossing=boundary==1||(boundary==0&&!inner)||(boundary==2&&inner);
    const auto fine_roots=crossing?80u:64u;
    const auto direct_roots=boundary==1||!crossing?12u:8u;
    expect(join&&join->interface_pieces().size()==32&&join->coarse().fragments().size()==direct_roots&&
        join->fine().fragments().size()==fine_roots&&graph.coarse().fragments().size()==(boundary==1?24u:20u),
        "actual radial Hall windows publish precisely the physical active bodies and inherited parent components");

    unsigned curved=0;
    for(const auto& tile:join->interface_pieces()){
        curved+=tile.role==g::FaceRole::MaterialInterface;
        for(std::size_t k=0;k<tile.sides.size();++k){
            const auto& side=tile.sides[k];
            const auto& donor=k==0?join->coarse():join->fine();
            const auto* occurrence=take(donor.incidence(side.occurrence));
            expect(occurrence->face==side.original_face&&occurrence->fragment==side.fragment&&
                (take(graph.active_fragment(side.fragment)).layer.ml==k)&&
                take(join->opposite(&tile-join->interface_pieces().data(),side.fragment))==tile.sides[1-k].fragment,
                "exact proof tiles keep actual donor occurrences and both active reverse links");
        }
    }
    expect(curved==(boundary==1?0u:16u),"only the below-outlet inner and outer cylindrical walls are embedded boundaries");
    for(const auto* level:{&graph.coarse(),&graph.fine()}){
        unsigned ord=0,eb=0;
        for(const auto& face:level->faces())if(face.ml_interface){
            (face.role==g::FaceRole::OrdinaryChannel?ord:eb)++;
            expect(face.sides[0].fragment&&face.sides[1].fragment,"formal radial face owns both actual bodies");
        }
        const auto expected=level==&graph.coarse()?8u:32u;
        expect(ord+eb==expected&&eb==(boundary==1?0u:expected/2),"each layer publishes its own unsplit finite partition of the radial seam");
    }
    const int r=witness_r.at(boundary);
    for(const bool above:{false,true}){
        const v::ExactPhysicalPoint at{v::Coordinates::XYZ,
            {std::to_string(4*r)+"/20000",std::to_string(3*r)+"/20000",above?"29/800":"1/160"}};
        unsigned located=0;
        const bool eb=!above&&boundary!=1;
        const int direction=eb?((boundary==0)!=reversed?-1:1):1;
        for(const auto& tile:join->interface_pieces()){
            if(take(tile.geometry.query(at)).location!=v::FacePointState::Interior)continue;
            ++located;
            expect((tile.role==g::FaceRole::MaterialInterface)==eb&&tile.sides[0].sigma==direction*(inner?-1:1)&&
                tile.sides[1].sigma==-tile.sides[0].sigma,"a real sector on the radius carries true role and signed reference ray");
            const auto n=take(tile.direction.reference_normals(at));
            expect(n.state==v::GeometryQueryState::Complete&&n.finite_normals.size()==1&&
                n.finite_normals.front().source.has_value()==eb,"only actual radial walls have an effective original source");
        }
        expect(located==1,"strict witness matches exactly one radial coarse-fine common tile");
    }
    const std::vector<std::string> r0{"0",".070"},z0{"0",".070"};
    const v::CylindricalGridView target{"radial Hall MG","root",{0,1},r0,z0,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(graph.coarse(),target,{{2,4,2},"full radial Hall MG",options(0).budget,{}}));
    unsigned roots=0;
    for(const auto& fragment:mg.fragments())roots+=fragment.roots.size();
    expect(mg.fragments().size()==3&&roots==direct_roots+fine_roots&&mg.consumption().evaluations==0,
        "MG retains each real active root and all three material components without evaluating the original again");
}
void radial_channel_artificial_end(unsigned width,v::Coordinates coordinates){
    Fixture fixture;
    fixture.cr={".125",".5",".875"};
    const std::array<std::vector<std::string>,3> radial_edges{{
        {".125",".21875",".5",".59375",".875"},
        {".125",".375",".5",".625",".875"},
        {".125",".4990234375",".5",".5009765625",".875"}}};
    fixture.fr=radial_edges.at(width);
    fixture.cz={"0",".25",".875"};
    fixture.fz={"0",".0625",".1875",".25",".328125",".5625",".875"};
    v::Input data;
    data.coordinates=coordinates;
    const std::string r=coordinates==v::Coordinates::XYZ?"sqrt(x*x+y*y)":"r";
    data.functions={{{"original_channel"},"(max(abs(z/.375),abs("+r+"/.3125))-1)*(1-max(abs(z/.375),abs(("+r+"-1)/.3125)))"}};
    data.materials={{"plasma"},{"wall"}};
    data.rules={{{"gas"},{"plasma"},"original_channel<0"},{{"wall"},{"wall"},"original_channel>0"}};
    const auto input=take(v::check(data));
    const Shape refinement{2,2,3};
    const v::ExactPhysicalPoint seam{v::Coordinates::XYZ,{"2/5","3/10","3/8"}};
    for(const bool inner:{true,false}){
        const auto rows=inventory({4,8,6},[&](auto r,auto,auto){return (r<2)==inner;},true);
        const auto layout=take(v::build_ml_material_topology(input,fixture.c(),fixture.f(true),{refinement,rows},options()));
        const auto* joined=layout.connection();
        expect(joined&&joined->interface_pieces().size()==56,"one native outlet split per sector gives all real radial common patches");
        std::size_t ends=0;
        for(const auto& piece:joined->interface_pieces()){
            expect(piece.role==g::FaceRole::OrdinaryChannel,"channel centre remains ordinary across its complete radial support");
            const auto hit=take(piece.geometry.query(seam));
            if(hit.location==v::FacePointState::Outside)continue;
            ++ends;
            expect(hit.location==v::FacePointState::Boundary&&hit.lowest_atom_dimension==1&&
                piece.sides[0].donor.face().piece_count()>1&&piece.sides[1].donor.face().piece_count()>1,
                "two true native subpieces share one artificial circle and preserve both source donors");
        }
        expect(ends==2,"both closed common radial subpieces cover the outlet projection");
        for(const auto* layer:{&layout.coarse(),&layout.fine()}){
            unsigned count=0;
            for(const auto& face:layer->faces())if(face.ml_interface){
                const auto hit=take(face.geometry.query(seam));
                if(hit.location==v::FacePointState::Outside)continue;
                ++count;
                expect(hit.location==v::FacePointState::Interior&&face.role==g::FaceRole::OrdinaryChannel&&
                    hit.artificial_seam&&hit.pieces.size()==2,
                    "the logical finite aperture stays connected across the artificial native split");
            }
            expect(count==1,"one exact formal aperture owns the physical interior point");
        }
        if(width&&inner){
            const auto exact_budget=layout.consumption().evaluations;
            expect(joined->consumption().evaluations>0&&exact_budget>0,
                "ordinary short proof computations are recorded on the original analysis ledger");
            rejects(v::build_ml_material_topology(input,fixture.c(),fixture.f(true),{refinement,rows},options(exact_budget-1)),
                "ANALYSIS_EVALUATION_BUDGET");
            const auto recovered=take(v::build_ml_material_topology(input,fixture.c(),fixture.f(true),{refinement,rows},options(exact_budget)));
            expect(recovered.coarse().identity_key()==layout.coarse().identity_key()&&
                recovered.connection()->interface_pieces().size()==joined->interface_pieces().size(),
                "the same source, layout and exact quota succeed on retry");
        }
    }
}

void squared_radius_layout(v::Coordinates coordinates,bool radial,bool fine_high,unsigned levels){
    const bool reverse=coordinates==v::Coordinates::XYZ;
    v::Input input;
    input.coordinates=coordinates;
    input.functions={{{"radial_square"},reverse?"y^2+x^2":"r*r"},
        {{"wall"},reverse?"3*((5/8)^2-radial_square)":"3*(radial_square-(5/8)^2)"}};
    input.materials={{"inside"},{"outside"}};
    input.rules={{{"inner"},{"inside"},reverse?"wall>0":"wall<0"},{{"outer"},{"outside"},reverse?"wall<0":"wall>0"}};
    const auto definition=take(v::check(std::move(input)));
    const auto run=options();
    const std::vector<std::string> unit{"0","1"},rs{"0",".625","1"},zs{"0",".5","1"};
    const auto axis=radial?0u:2u;
    std::vector<v::CylindricalGridView> hosts;
    std::vector<std::vector<v::FineCellPresence>> inventories(levels-1);
    std::vector<v::CylindricalMLCoverageView> coverage;
    constexpr unsigned first=41;
    for(std::int64_t l=0;l<levels;++l){
        const auto sectors=4u<<l;
        const Index origin{-29+11*l,47-13*l,-59+5*l};
        hosts.push_back({"physical radial square", "coordinates", {first+static_cast<unsigned>(l),0},
            radial?rs:unit,radial?unit:zs,v::FullTurnUniformSectors{sectors},origin});
        if(l==0)continue;
        for(unsigned j=0;j<sectors;++j){
            auto here=origin;
            here[axis]+=fine_high;
            here[1]+=j;
            inventories[l-1].push_back({here,true});
        }
        coverage.push_back({{1,2,1},inventories[l-1]});
    }
    const auto result=take(v::build_ml_material_topology(definition,hosts,coverage,run));
    const auto n=4u<<(levels-1);
    expect(result.interface_pieces().size()==n*(radial?1u:2u),"each actual finite coarse/fine opening is split by the original squared wall");
    const v::ExactPhysicalPoint inside{v::Coordinates::XYZ,{"3/10","2/5","1/2"}};
    const v::ExactPhysicalPoint wall{v::Coordinates::XYZ,{"3/8","1/2","1/2"}};
    std::size_t hits=0;
    for(std::size_t row=0;row<result.interface_pieces().size();++row){
        const auto& piece=result.interface_pieces()[row];
        expect(piece.role==(radial?g::FaceRole::MaterialInterface:g::FaceRole::OrdinaryChannel)&&
            take(result.intermediate_sources(row)).size()==levels-2,
            "the true original role and ordered intermediate source survive the complete native layout");
        if(take(piece.geometry.query(radial?wall:inside,run.budget)).location!=v::FacePointState::Interior)continue;
        ++hits;
        if(radial){
            const auto source=piece.geometry.finite_support().piece(0).source(0);
            const auto jet=take(source.query(wall,run.budget));
            expect(source.source().value=="wall"&&jet.exact_value=="0"&&jet.exact_gradient==
                v::ExactVector3{reverse?"-9/4":"9/4",reverse?"-3":"3","0"},
                "the original squared source, scale and Cartesian gradient survive finite patch publication");
            const auto on_axis=take(source.query({v::Coordinates::XYZ,{"0","0","1/2"}},run.budget));
            expect(on_axis.exact_gradient==v::ExactVector3{"0","0","0"},
                "the original squared source has a true zero gradient on the physical axis");
        }
        for(unsigned s=0;s<2;++s){
            const auto endpoint=piece.sides[s].active;
            const auto* body=take(take(result.level(endpoint.layer.ml))->fragment(endpoint.fragment));
            const auto& donor=piece.sides[s].original;
            expect(body->material.value==(!radial||(s==0)==fine_high?"inside":"outside")&&
                donor.donor_grid_sigma==((s==0)==fine_high?1:-1),"the finite interface uses both actual materials and outward occurrences");
        }
    }
    expect(hits==1,"a strict point belongs to one physical common patch");
    auto zero=run.budget;zero.maximum_evaluations=0;
    const v::CylindricalGridView target{"physical domain","MG",{first,1},unit,unit,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*take(result.level(first)),target,
        {{radial?2u:1u,4u,radial?1u:2u},"one material domain",zero,{}}));
    expect(mg.fragments().size()==2&&mg.consumption().evaluations==0,"a real squared wall remains in zero-evaluation hierarchy coarsening");
    if(!radial){
        const std::string factor="1"+std::string(90,'0');
        v::Input large;
        large.coordinates=v::Coordinates::RPhiZ;
        large.functions={{{"wall"},factor+"*((r*r-4/9)*"+factor+")"}};
        large.materials={{"inside"},{"outside"}};
        large.rules={{{"inner"},{"inside"},"wall<0"},{{"outer"},{"outside"},"wall>0"}};
        const auto limited=v::build_ml_material_topology(take(v::check(std::move(large))),hosts,coverage,run);
        rejects(limited,"AFFINE_BIT_BUDGET");
    }
}
void rz_host_block(){
    const std::vector<std::string> coarse{"0",".25",".5","1"},
        fine{"0",".125",".25",".375",".5",".75","1"},unit{"0","1"};
    const std::vector<v::CylindricalGridView> grids{
        {"r-z coarse","root",{0,0},coarse,coarse,v::FullTurnUniformSectors{4},c0},
        {"r-z fine","root",{1,0},fine,fine,v::FullTurnUniformSectors{8},f0,true},
    };
    auto rows=inventory({6,8,6},[](auto r,auto,auto z){return (r==2||r==3)&&(z==2||z==3);},true);
    std::reverse(rows.begin(),rows.end());
    const std::vector<v::CylindricalMLCoverageView> coverage{{{2,2,2},rows}};
    const auto model=source(v::Coordinates::RPhiZ);
    auto run=options();
    run.budget.maximum_nodes=run.budget.maximum_comparisons=1<<26;
    run.budget.maximum_records=1<<27;
    const auto h=take(v::build_ml_material_topology(model,grids,coverage,run));
    const auto& lo=*take(h.level(0));
    const auto& hi=*take(h.level(1));
    const auto outer=take(h.active_sources(0)),inner=take(h.active_sources(1));
    std::set<Index> direct;
    for(const auto& window:outer)for(const auto& cell:window.cells())
        expect(direct.insert(cell.cell.index).second,"an actual coarse cell belongs to one raw r-z window");
    expect(outer.size()==8&&inner.size()==1&&direct.size()==32&&hi.cells().size()==32&&lo.cells().size()==36&&
        lo.source()&&lo.source()->identity_key()==hi.identity_key(),"the center block has eight direct coarse windows and one fine window");
    rejects(h.active_source(0),"CYLINDRICAL_ML_MULTIPLE_ACTIVE_SOURCES");
    std::map<std::pair<int,int>,unsigned> cuts;
    for(std::size_t row=0;row<h.interface_pieces().size();++row){
        const auto& piece=h.interface_pieces()[row];
        const auto& a=piece.sides[0];const auto& b=piece.sides[1];
        const auto* axis=piece.geometry.grid_face();
        expect(axis&&(axis->axis==0||axis->axis==2)&&a.active.layer.ml==0&&b.active.layer.ml==1&&
            take(h.opposite(row,a.active.fragment)).fragment==b.active.fragment&&a.original.sigma==-b.original.sigma&&
            piece.role==g::FaceRole::OrdinaryChannel,"r-z cross-level opening has actual reciprocal native occurrences");
        ++cuts[{axis->axis,b.original.sigma}];
    }
    const std::map<std::pair<int,int>,unsigned> expected{{{0,-1},16},{{0,1},16},{{2,-1},16},{{2,1},16}};
    expect(cuts==expected,"each of the four actual faces of the center block has sixteen finite openings");
    unsigned seams=0,immediate=0;
    for(std::size_t row=0;row<lo.faces().size();++row){
        const auto& face=lo.faces()[row];
        if(face.role==g::FaceRole::PhysicalExterior){
            const auto* axis=face.geometry.grid_face();
            expect(axis&&(axis->axis==0||axis->axis==2)&&
                (axis->fixed_index==c0[axis->axis]||axis->fixed_index==c0[axis->axis]+3),
                "a temporary raw window end is excluded from the exterior of the formal r-z layer");
            continue;
        }
        expect(face.sides[0].fragment&&face.sides[1].fragment&&face.sides[0].layer->ml==0&&face.sides[1].layer->ml==0&&
            face.sides[0].sigma==-face.sides[1].sigma,"a formal coarse connector has two actual same-layer oriented bodies");
        const auto& a=*take(lo.fragment(*face.sides[0].fragment));
        const auto& b=*take(lo.fragment(*face.sides[1].fragment));
        if(a.roots.size()==1&&b.roots.size()==1&&*a.roots.front().fragment.namespace_key()!=*b.roots.front().fragment.namespace_key()){
            expect(!face.ml_interface&&face.role==g::FaceRole::OrdinaryChannel,"coarse window seams are physical same-level ordinary faces");
            ++seams;
        }
        if(face.ml_interface)for(const auto& source:take(lo.immediate_face_sources(row))){
            expect(source.source_to_face_sign==1&&hi.faces().at(source.face_row).ml_interface,
                "an r-z formal coarse opening owns an actual immediate fine face");
            ++immediate;
        }
    }
    expect(seams==32&&immediate==64,"each native seam and immediately finer opening occurs once");
    auto zero=run.budget;zero.maximum_evaluations=0;
    const v::CylindricalGridView target{"whole r-z","MG",{0,1},unit,unit,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(lo,target,{{3,4,3},"center roots",zero,{}}));
    expect(mg.fragments().size()==1&&mg.fragments().front().roots.size()==64&&mg.consumption().evaluations==0,
        "whole-domain r-z MG retains all sixty-four real original material bodies with zero source evaluations");
    std::set<std::pair<std::string_view,std::size_t>> roots;
    for(const auto& root:mg.fragments().front().roots)
        expect(roots.emplace(*root.fragment.namespace_key(),root.fragment.ordinal()).second,"the r-z MG root appears once");
    std::find_if(rows.begin(),rows.end(),[](const auto& row){return row.effective;})->effective=false;
    rejects(v::build_ml_material_topology(model,grids,coverage,run),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
}

void curved_height_band(bool radial,bool high){
    const bool shift_r=!radial&&high,shift_z=radial&&high;
    const std::vector<std::string> cr=shift_r?std::vector<std::string>{"0",".375","1"}:std::vector<std::string>{"0",".5","1"},
        fr=shift_r?std::vector<std::string>{"0",".1875",".375",".6875","1"}:std::vector<std::string>{"0",".25",".5",".75","1"},
        cz=shift_z?std::vector<std::string>{"0",".5","1"}:std::vector<std::string>{"0",".375","1"},
        fz=shift_z?std::vector<std::string>{"0",".25",".5",".75","1"}:std::vector<std::string>{"0",".1875",".375",".6875","1"},
        unit{"0","1"};
    const std::vector<v::CylindricalGridView> grids{
        {"height coarse","root",{0,0},cr,cz,v::FullTurnUniformSectors{4},c0},
        {"height fine","root",{1,0},fr,fz,v::FullTurnUniformSectors{8},f0,true},
    };
    const auto rows=inventory({4,8,4},[&](auto r,auto,auto z){return ((radial?r:z)>=2)==high;},false);
    const v::CylindricalMLCoverageView coverage{{2,2,2},rows};
    v::Input input;
    input.coordinates=v::Coordinates::RPhiZ;
    input.functions={{{"h"},"z-1/4-r*r/2"}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"low"},{"below"},"h<0"},{{"high"},{"above"},"h>0"}};
    input.surfaces={{{"height wall"},{"h"},g::MaterialId{"below"},g::MaterialId{"above"}}};
    const auto definition=take(v::check(input));
    const auto run=options(20000);
    const auto build=[&](const auto& request){return v::build_ml_material_topology(definition,grids,{coverage},request);};
    const auto tree=take(build(run));
    const auto coarse=take(tree.active_source(0)),fine=take(tree.active_source(1));
    const auto a=take(tree.level(0)),b=take(tree.level(1));
    const auto pair=take(v::build_ml_material_topology(definition,grids[0],grids[1],coverage,run));
    const auto* connection=pair.connection();
    struct Reference {std::size_t coarse,fine,contacts,walls,below,above;};
    // Axial then radial, with low and high fine windows in each pair.
    const std::array<std::array<Reference,2>,2> reference{{
        {{{12,80,32,20,68,24},{16,88,40,32,32,72}}},
        {{{12,80,32,20,40,52},{12,88,40,28,52,48}}},
    }};
    const auto& expected=reference[radial][high];
    expect(connection&&connection->coarse().identity_key()==coarse->identity_key()&&
        connection->fine().identity_key()==fine->identity_key()&&coarse->cells().size()==8&&fine->cells().size()==64,
        "native two-view and list entrances publish the same actual active height windows");
    expect(coarse->fragments().size()==expected.coarse&&fine->fragments().size()==expected.fine&&
        tree.interface_pieces().size()==expected.contacts&&connection->interface_pieces().size()==tree.interface_pieces().size(),
        "curved height bands preserve the physical inventory and fitted or unfitted finite apertures");
    for(std::size_t row=0;row<tree.interface_pieces().size();++row){
        const auto& tile=tree.interface_pieces()[row];
        const auto& pair_tile=connection->interface_pieces()[row];
        expect(tile.role==g::FaceRole::OrdinaryChannel&&tile.direction.role()==tile.role&&
            pair_tile.role==tile.role&&pair_tile.direction.role()==tile.role&&take(tree.intermediate_sources(row)).empty(),
            "both public entrances use an ordinary direction on the common height opening");
        const std::array owners{coarse,fine};
        for(std::size_t side=0;side<owners.size();++side){
            const auto& raw=tile.sides[side].original;
            const auto& other=pair_tile.sides[side];
            const auto* occurrence=take(owners[side]->incidence(raw.occurrence));
            const auto* donor=take(owners[side]->face(raw.original_face));
            const auto* host=donor->geometry.grid_face();
            expect(donor->role==g::FaceRole::PhysicalExterior&&
                take(owners[side]->finite_direction(donor->id)).role()==donor->role&&host&&host->axis==(radial?0:2),
                "each active donor retains its one-sided original direction and physical host face");
            const int sign=(high?-1:1)*(side?1:-1);
            expect(occurrence->face==donor->id&&occurrence->fragment==raw.fragment&&occurrence->sigma==sign&&
                raw.donor.same_object(donor->geometry.finite_support().piece(0))&&raw.original_face==other.original_face&&
                raw.occurrence==other.occurrence&&raw.fragment==other.fragment,
                "both public entrances retain the same one-sided original occurrence");
        }
    }
    std::size_t sources=0;
    for(std::size_t row=0;row<a->faces().size();++row)if(a->faces()[row].ml_interface)
        for(const auto& source:take(a->immediate_face_sources(row))){
            expect(b->faces().at(source.face_row).ml_interface&&source.source_to_face_sign==1,
                "a height-band aperture retains its actual immediately finer formal face");
            ++sources;
        }
    expect(sources==tree.interface_pieces().size(),"each complete fine aperture contributes exactly once");
    auto zero=run.budget;zero.maximum_evaluations=0;
    const auto index=take(v::build_active_material_interface_index(tree,zero));
    expect(index.select({"below"},{"above"},"height wall").size()==expected.walls&&index.consumption().evaluations==0,
        "height EB stay native and preserve their original tag");
    const v::CylindricalGridView parent{"whole height","MG",{0,1},unit,unit,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*a,parent,{{2,4,2},"height",zero,{}}));
    expect(mg.fragments().size()==2&&mg.consumption().evaluations==0,"whole-domain height MG keeps both connected phases without new evaluation");
    for(const auto& body:mg.fragments())
        expect(body.roots.size()==(body.material.value=="below"?expected.below:expected.above),"height MG retains precisely the active native roots");
    if(!high){
        auto cap=run;cap.budget.maximum_records=tree.consumption().records;
        expect(bool(build(cap)),"the recorded height-band allowance suffices exactly");
        --cap.budget.maximum_records;
        rejects(build(cap),"ANALYSIS_RECORD_BUDGET");
    }
}

enum class NestedRZMaterial { Pure, Wall, Insert };
void nested_rz_host_blocks(NestedRZMaterial material){
    const auto wall=material==NestedRZMaterial::Wall,insert=material==NestedRZMaterial::Insert;
    const std::vector<std::string> coarse{"0",".25",".5","1"},
        middle{"0",".125",".25",".375",".5",".75","1"},
        fine{"0",".0625",".125",".1875",".25",".3125",".375",".4375",".5",".625",".75",".875","1"},
        unit{"0","1"};
    constexpr Index leaf{-81,23,39};
    const std::vector<v::CylindricalGridView> grids{
        {"r-z root","native",{0,0},coarse,coarse,v::FullTurnUniformSectors{4},c0},
        {"r-z middle","native",{1,0},middle,middle,v::FullTurnUniformSectors{8},f0,true},
        {"r-z leaf","native",{2,0},fine,fine,v::FullTurnUniformSectors{16},leaf,true},
    };
    const auto rows=inventory({6,8,6},[](auto r,auto,auto z){return 2<=r&&r<4&&2<=z&&z<4;},false);
    auto deeper=inventory({12,16,12},[](auto r,auto,auto z){return 4<=r&&r<6&&4<=z&&z<6;},false);
    for(auto& row:deeper)for(unsigned i=0;i<3;++i)row.index[i]+=leaf[i]-f0[i];
    const std::vector<v::CylindricalMLCoverageView> coverage{{{2,2,2},rows},{{2,2,2},deeper}};
    const auto run=options(20000);
    const auto definition=[&]{
        if(material==NestedRZMaterial::Pure)return source(v::Coordinates::RPhiZ);
        v::Input split;
        split.coordinates=v::Coordinates::RPhiZ;
        split.functions={{{"p"},insert?"max(max(19/64-r,r-21/64),max(18/64-z,z-22/64))":"r-1/4"}};
        split.materials={{"in"},{"out"}};
        split.rules={{{"inside"},{"in"},"p<0"},{{"outside"},{"out"},"p>0"}};
        split.surfaces={{{"wall"},{"p"},g::MaterialId{"in"},g::MaterialId{"out"}}};
        return take(v::check(split));
    }();
    const auto h=take(v::build_ml_material_topology(definition,grids,coverage,run));
    std::array<std::size_t,3> active{},joined{};
    std::size_t embedded=0;
    const auto top=take(h.level(0));
    const auto mid=take(h.level(1));
    const auto fine_level=take(h.level(2));
    const auto mid_raw=take(h.active_sources(1));
    for(unsigned rank=0;rank<3;++rank)
        for(const auto& window:take(h.active_sources(rank)))active[rank]+=window.cells().size();
    for(std::size_t row=0;row<h.interface_pieces().size();++row){
        const auto& piece=h.interface_pieces()[row];
        const auto a=piece.sides[0].active.layer.ml,b=piece.sides[1].active.layer.ml;
        expect(a<b&&b<=2&&(piece.role==g::FaceRole::OrdinaryChannel||piece.role==g::FaceRole::MaterialInterface),
            "nested r-z connects actual different-layer bodies");
        embedded+=piece.role==g::FaceRole::MaterialInterface;
        ++joined[a==0?b-1:2];
        const auto chain=take(h.intermediate_sources(row));
        expect(chain.size()==b-a-1,"each skipped layer supplies its owned original evidence");
        if(chain.empty())continue;
        const auto& trace=chain.front();
        const auto* x=take(trace.proof.incidence(trace.occurrences[0]));
        const auto* y=take(trace.proof.incidence(trace.occurrences[1]));
        const auto& body=*take(mid->fragment(trace.inherited.fragment));
        expect(trace.inherited.layer.ml==1&&x->face==y->face&&x->sigma==-y->sigma&&x->fragment!=y->fragment&&
            std::none_of(mid_raw.begin(),mid_raw.end(),[&](const auto& other){return bool(other.face(x->face));})&&
            std::any_of(body.roots.begin(),body.roots.end(),[&](const auto& root){return root.fragment==piece.sides[1].original.fragment;}),
            "the owned two-sided witness and actual inherited body remain independently traceable");
        if(!wall&&!insert)continue;
        const auto* coarse_body=take(top->fragment(piece.sides[0].active.fragment));
        bool found=false;
        for(const auto outer:coarse_body->faces)
            for(const auto& contribution:take(top->immediate_face_sources(outer))){
                const auto* span=std::get_if<v::GeometricFaceRef>(&contribution.geometry);
                if(!span||!span->finite_support().same_owner(piece.geometry.finite_support()))continue;
                for(const auto& last:take(mid->immediate_face_sources(contribution.face_row)))
                    found|=fine_level->faces().at(last.face_row).original_face==piece.sides[1].original.original_face;
            }
        expect(found,"the actual finite skipped piece is traversable through both immediate formal layers");
    }
    const auto contacts=insert?joined[0]+joined[1]+joined[2]==336:joined==std::array<std::size_t,3>{48,64,64};
    expect(active==std::array<std::size_t,3>{32,24,64}&&contacts&&embedded==(wall?40:0),
        "both coincident ends have the exact nested r-z activity and interface counts");
    auto zero=run.budget;zero.maximum_evaluations=0;
    const v::CylindricalGridView target{"whole nested r-z","MG",{0,1},unit,unit,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*top,target,{{3,4,3},"nested roots",zero,{}}));
    std::map<std::string,std::size_t> roots;
    for(const auto& body:mg.fragments())roots.emplace(body.material.value,body.roots.size());
    const std::map<std::string,std::size_t> expected=material==NestedRZMaterial::Pure?
        std::map<std::string,std::size_t>{{"M",120}}:
        std::map<std::string,std::size_t>{{"in",insert?64u:12u},{"out",insert?120u:108u}};
    expect(roots==expected&&mg.fragments().size()==expected.size()&&mg.consumption().evaluations==0,
        "whole-domain MG consumes all actual nested roots with zero new evaluations");
    if(wall||insert){
        const auto index=take(v::build_active_material_interface_index(h,zero));
        const auto& faces=index.select({"in"},{"out"},"wall");
        expect(faces.size()==(insert?64:48)&&index.consumption().evaluations==0,"the active material walls retain their input tag");
        if(insert)for(const auto row:faces){
            const auto& face=index.faces().at(row);
            expect(std::holds_alternative<v::ImplicitFaceId>(face.origin)&&face.sides[0].active.layer.ml==2&&
                face.sides[1].active.layer.ml==2&&face.geometry.finite_support().piece_count()==2,
                "each folded insert wall keeps its two native finest finite parts");
        }
    }
}

void angular_height_band(bool upper){
    v::Input input;
    input.coordinates=upper?v::Coordinates::RPhiZ:v::Coordinates::XYZ;
    input.functions={{{"h"},upper?"-(z-.5-r*(cos(phi)+2*sin(phi))/8)":"z-.5-(x+2*y)/8"}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"lower"},{"below"},upper?"h>0":"h<0"},{{"higher"},{"above"},upper?"h<0":"h>0"}};
    input.surfaces={{{"inclined wall"},{"h"},g::MaterialId{upper?"above":"below"},g::MaterialId{upper?"below":"above"}}};
    const auto definition=take(v::check(input));
    const std::vector<std::string> unit{"0","1"},fr{"0",".5","1"},z{"0",".5","1"};
    const std::vector<v::CylindricalGridView> hosts{
        {"angular coarse","root",{0,0},unit,z,v::FullTurnUniformSectors{4},c0},
        {"angular fine","root",{1,0},fr,z,v::FullTurnUniformSectors{8},f0},
    };
    auto rows=inventory({2,8,2},[&](auto,auto,auto k){return (k==1)==upper;},true);
    const v::CylindricalMLCoverageView cover{{2,2,1},rows};
    const auto run=options();
    const auto build=[&](const auto& o){return v::build_ml_material_topology(definition,hosts,{cover},o);};
    const auto tree=take(build(run));
    const auto pair=take(v::build_ml_material_topology(definition,hosts[0],hosts[1],cover,run));
    const auto* coarse=take(tree.active_source(0));
    const auto* fine=take(tree.active_source(1));
    const auto* lo=take(tree.level(0));
    const auto* hi=take(tree.level(1));
    const auto* connection=pair.connection();
    expect(connection&&connection->coarse().identity_key()==coarse->identity_key()&&
        connection->fine().identity_key()==fine->identity_key()&&pair.coarse().identity_key()==lo->identity_key()&&
        pair.fine().identity_key()==hi->identity_key(),"both overloads publish the same angular active scopes and formal layers");
    expect(coarse->cells().size()==4&&fine->cells().size()==16&&coarse->fragments().size()==7&&fine->fragments().size()==26,
        "only the actual, nonoverlapped angular half-slabs have native cells and material bodies");
    for(const auto& cell:coarse->cells())expect(cell.cell.index[2]==c0[2]+!upper,"direct ownership belongs to the real coarse end");
    for(const auto& cell:fine->cells())expect(cell.cell.index[2]==f0[2]+upper,"fine ownership belongs to the real selected end");
    expect(tree.interface_pieces().size()==20&&connection->interface_pieces().size()==20,
        "the actual diameter cuts produce twenty complete fine openings");
    for(std::size_t i=0;i<tree.interface_pieces().size();++i){
        const auto& common=tree.interface_pieces()[i];
        expect(common.role==g::FaceRole::OrdinaryChannel&&common.direction.role()==common.role,
            "the two-sided ordinary face owns its own direction role");
        for(const auto side:{0u,1u}){
            const auto& end=common.sides[side].original;
            const auto& original=side?*fine:*coarse;
            const auto* face=take(original.face(end.original_face));
            const auto* occurrence=take(original.incidence(end.occurrence));
            const auto sign=(upper!=bool(side))?1:-1;
            expect(face->role==g::FaceRole::PhysicalExterior&&take(original.finite_direction(face->id)).role()==face->role&&
                face->direction.axis==2&&occurrence->face==face->id&&occurrence->fragment==end.fragment&&
                end.sigma==sign&&end.donor_grid_sigma==sign&&end.occurrence==connection->interface_pieces()[i].sides[side].occurrence,
                "native one-sided donors preserve their actual incidence and outward axis");
        }
    }
    std::size_t coarse_ends=0;
    std::set<std::size_t> fine_ends;
    for(std::size_t row=0;row<lo->faces().size();++row)if(lo->faces()[row].ml_interface){
        ++coarse_ends;
        for(const auto& entry:take(lo->immediate_face_sources(row)))
            expect(entry.source_to_face_sign==1&&hi->faces().at(entry.face_row).ml_interface&&fine_ends.insert(entry.face_row).second,
                "each full fine opening has one immediate formal relation");
    }
    expect(coarse_ends==6&&fine_ends.size()==20,"all real coarse openings are covered by their exact finer faces");
    const auto zero=options(0).budget;
    const auto index=take(v::build_active_material_interface_index(tree,zero));
    expect(index.faces().size()==13&&index.consumption().evaluations==0&&
        index.select({"below"},{"above"},"inclined wall").size()==13,"the active index keeps the three and ten actual native walls");
    const std::vector<std::string> fine_z{upper?".5":"0",upper?"1":".5"};
    const v::CylindricalGridView whole{"angular domain","MG",{0,1},unit,unit,v::FullTurnUniformSectors{1}};
    const v::CylindricalGridView local{"angular slab","MG",{1,1},unit,fine_z,v::FullTurnUniformSectors{1}};
    const auto measure=[&](const auto& mg,std::size_t below,std::size_t above){
        expect(mg.fragments().size()==2&&mg.consumption().evaluations==0,
            "whole and fine-only MG retain the two material components without evaluations");
        for(const auto& body:mg.fragments()){
            const auto lower=body.material.value=="below";
            expect(body.roots.size()==(lower?below:above),"MG retains the actual original roots of each material");
        }
    };
    measure(take(v::coarsen_material_topology(*lo,whole,{{1,4,2},"whole angular grid",zero,{}})),upper?14:19,upper?19:14);
    measure(take(v::coarsen_material_topology(*hi,local,{{2,8,1},"angular fine crop",zero,{}})),upper?10:16,upper?16:10);
    if(!upper){
        const v::CylindricalGridView all_fine{"entire fine host","MG",{1,1},unit,z,v::FullTurnUniformSectors{1}};
        rejects(v::coarsen_material_topology(*hi,all_fine,{{2,8,1},"inactive children",zero,{}}),"MG_CHILD_MISSING");
        auto limit=run;
        limit.budget.maximum_records=tree.consumption().records;
        expect(bool(build(limit)),"the recorded whole build allowance suffices exactly");
        --limit.budget.maximum_records;
        rejects(build(limit),"ANALYSIS_RECORD_BUDGET");
        std::find_if(rows.begin(),rows.end(),[](const auto& row){return row.effective;})->effective=false;
        rejects(build(run),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
    }
}

enum class ChordBand {Line, Wings, Parabola};
void chord_height_band(ChordBand shape,bool upper){
    const auto wings=shape==ChordBand::Wings,parabola=shape==ChordBand::Parabola;
    const std::string cap=wings?".71875":parabola?".53125":".5625";
    const std::vector<std::string> whole{"0","1"},z{"0",cap,"1"};
    const auto cr=wings?std::vector<std::string>{"0",".625","1"}:whole;
    const auto fr=wings?std::vector<std::string>{"0",".3125",".625",".8125","1"}:std::vector<std::string>{"0",".5","1"};
    const std::vector<v::CylindricalGridView> grid{
        {"chord coarse","host",{0,0},cr,z,v::FullTurnUniformSectors{4},c0},
        {"chord fine","host",{1,0},fr,z,v::FullTurnUniformSectors{4},f0},
    };
    v::Input input;
    input.coordinates=upper?v::Coordinates::RPhiZ:v::Coordinates::XYZ;
    const std::string x=upper?"(r*cos(phi))":"x",y=upper?"(r*sin(phi))":"y";
    const auto law=parabola?"z-.25-"+x+"*"+x+"/2":"z-.5-("+x+(wings?"+"+y:"")+")/4";
    input.functions={{{"h"},upper?"-("+law+")":law}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"low"},{"below"},upper?"h>0":"h<0"},{{"high"},{"above"},upper?"h<0":"h>0"}};
    input.surfaces={{{"offset wall"},{"h"},g::MaterialId{upper?"above":"below"},g::MaterialId{upper?"below":"above"}}};
    const auto definition=take(v::check(input));
    auto rows=inventory({fr.size()-1,4,2},[&](auto,auto,auto k){return (k==1)==upper;},true);
    const v::CylindricalMLCoverageView coverage{{2,1,1},rows};
    const auto run=options();
    const auto build=[&](const auto& o){return v::build_ml_material_topology(definition,grid,{coverage},o);};
    const auto tree=take(build(run));
    const auto pair=take(v::build_ml_material_topology(definition,grid[0],grid[1],coverage,run));
    const auto coarse=take(tree.active_source(0)),fine=take(tree.active_source(1));
    const auto lo=take(tree.level(0)),hi=take(tree.level(1));
    const auto* joined=pair.connection();
    const auto expected=wings?23u:12u;
    expect(joined&&joined->coarse().identity_key()==coarse->identity_key()&&joined->fine().identity_key()==fine->identity_key()&&
        pair.coarse().identity_key()==lo->identity_key()&&pair.fine().identity_key()==hi->identity_key()&&
        joined->interface_pieces().size()==expected&&tree.interface_pieces().size()==expected,
        "both public overloads retain the same active chord windows and complete fine contacts");
    expect(coarse->cells().size()==4*(cr.size()-1)&&fine->cells().size()==4*(fr.size()-1),
        "the original windows contain only the actual masked host cells");
    const std::array<const v::ImplicitTopologySnapshot*,2> original{coarse,fine};
    for(std::size_t row=0;row<tree.interface_pieces().size();++row){
        const auto& piece=tree.interface_pieces()[row];
        expect(piece.role==g::FaceRole::OrdinaryChannel&&piece.direction.role()==piece.role,
            "an actual horizontal chord opening uses the ordinary two-sided direction");
        for(std::size_t side=0;side<original.size();++side){
            const auto& end=piece.sides[side].original;
            const auto* face=take(original[side]->face(end.original_face));
            const auto* incidence=take(original[side]->incidence(end.occurrence));
            expect(face->role==g::FaceRole::PhysicalExterior&&take(original[side]->finite_direction(face->id)).role()==face->role&&
                incidence->face==face->id&&incidence->fragment==end.fragment&&incidence->sigma==end.sigma&&
                end.sigma==((upper!=bool(side))?1:-1)&&end.occurrence==joined->interface_pieces()[row].sides[side].occurrence,
                "the fully trimmed opening retains each actual one-sided native incidence");
        }
    }
    if(wings){
        const auto wing=[&](std::array<std::string,3> point){
            for(const auto& patch:tree.interface_pieces())
                if(take(patch.geometry.query({v::Coordinates::XYZ,point},run.budget)).location==v::FacePointState::Interior)
                    return patch.sides[0].original.original_face;
            throw std::runtime_error("missing original active chord wing");
        };
        const auto east=wing({"2/3","1/32","23/32"}),north=wing({"1/32","2/3","23/32"});
        expect(east!=north&&*take(coarse->face(east))->geometry.grid_face()==*take(coarse->face(north))->geometry.grid_face(),
            "two same-material wings on one actual coarse cap keep separate finite faces");
    }
    std::size_t coarse_rows=0;
    std::set<std::size_t> fine_rows;
    for(std::size_t row=0;row<lo->faces().size();++row)if(lo->faces()[row].ml_interface){
        ++coarse_rows;
        for(const auto& entry:take(lo->immediate_face_sources(row)))
            expect(entry.source_to_face_sign==1&&hi->faces().at(entry.face_row).ml_interface&&fine_rows.insert(entry.face_row).second,
                "every full fine chord opening has one actual immediate coarse relation");
    }
    expect(coarse_rows==(wings?13u:parabola?8u:6u)&&fine_rows.size()==expected,
        "immediate source ranges cover all actual coarse and fine chord rows");
    const auto zero=options(0).budget;
    const auto index=take(v::build_active_material_interface_index(tree,zero));
    const std::array<std::size_t,2> walls=wings?(upper?std::array<std::size_t,2>{9,5}:std::array<std::size_t,2>{4,18}):
        upper?std::array<std::size_t,2>{4,4}:std::array<std::size_t,2>{parabola?4u:2u,8};
    auto actual_walls=walls;
    for(std::size_t side=0;side<original.size();++side)
        actual_walls[side]=std::count_if(original[side]->faces().begin(),original[side]->faces().end(),
            [](const auto& face){return face.role==g::FaceRole::MaterialInterface;});
    expect(actual_walls==walls&&index.consumption().evaluations==0&&
        index.select({"below"},{"above"},"offset wall").size()==walls[0]+walls[1]&&index.faces().size()==walls[0]+walls[1],
        "only actual native walls enter the zero-evaluation material index");
    const std::vector<std::string> local_z{upper?cap:"0",upper?"1":cap};
    const v::CylindricalGridView domain{"whole chord domain","MG",{0,1},whole,whole,v::FullTurnUniformSectors{1}};
    const v::CylindricalGridView local{"chord fine slab","MG",{1,1},whole,local_z,v::FullTurnUniformSectors{1}};
    const auto all=take(v::coarsen_material_topology(*lo,domain,{{cr.size()-1,4,2},"whole chord",zero,{}}));
    const auto part=take(v::coarsen_material_topology(*hi,local,{{fr.size()-1,4,1},"local chord",zero,{}}));
    const auto roots=[&](const auto& level,bool fine_only){
        std::array<std::multiset<std::size_t>,2> out;
        std::set<std::pair<std::string,std::size_t>> used;
        for(const auto& body:level.fragments()){
            out[body.material.value=="above"].insert(body.roots.size());
            for(const auto& root:body.roots){
                const auto actual_fine=*root.fragment.namespace_key()==fine->identity_key();
                const auto* active=actual_fine?fine:coarse;
                expect((!fine_only||actual_fine)&&take(active->fragment(root.fragment))->material==body.material&&
                    used.emplace(*root.fragment.namespace_key(),root.fragment.ordinal()).second,
                    "each MG root belongs once to the actual active window and correct material");
            }
        }
        expect(level.consumption().evaluations==0,"MG consumes real chord connectivity without evaluating the source");
        return out;
    };
    const auto domain_roots=roots(all,false),slab_roots=roots(part,true);
    expect(domain_roots[0]==std::multiset<std::size_t>{wings?(upper?13u:20u):(upper?8u:parabola?12u:10u)}&&
        domain_roots[1]==std::multiset<std::size_t>{wings?(upper?25u:26u):12u},
        "the whole domain keeps the physical two-material components and all active roots");
    expect(slab_roots[0]==(parabola&&upper?std::multiset<std::size_t>{2,2}:
        std::multiset<std::size_t>{wings?(upper?5u:16u):(upper?4u:8u)})&&
        slab_roots[1]==std::multiset<std::size_t>{wings?(upper?16u:18u):8u},
        "independent fine MG preserves the two disconnected lower islands where the parabola requires them");
    if(wings&&!upper){
        const v::CylindricalGridView invalid{"whole fine host","MG",{1,1},whole,z,v::FullTurnUniformSectors{1}};
        rejects(v::coarsen_material_topology(*hi,invalid,{{fr.size()-1,4,1},"inactive chord children",zero,{}}),"MG_CHILD_MISSING");
        auto budget=run;
        budget.budget.maximum_records=tree.consumption().records;
        expect(bool(build(budget)),"the measured chord build fits the exact shared record budget");
        --budget.budget.maximum_records;
        rejects(build(budget),"ANALYSIS_RECORD_BUDGET");
        std::find_if(rows.begin(),rows.end(),[](const auto& row){return row.effective;})->effective=false;
        rejects(build(run),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
        rows=inventory({fr.size()-1,4,2},[](auto r,auto,auto){return r>=2;},false);
        rejects(build(run),"CYLINDRICAL_ML_AXIAL_SUPPORT");
    }
}

v::CheckedDefinition cap_definition(unsigned kind,bool upper,bool reflect=false){
    // At fixed z the four cuts are x+y=1/4, x+2y=0, x+y=7/8 and |x|=3/4.
    // Count one opening per strict sign component, including both outer wings.
    const std::string x=upper?"(r*cos(phi))":"x",y=upper?"(r*sin(phi))":"y";
    const auto tilted="z-.5-("+x+(reflect?"-":"+")+y+")/4";
    const std::array<std::string,4> laws{tilted,"z-.5-("+x+"+2*"+y+")/8",tilted,"z-.25-"+x+"*"+x+"/2"};
    v::Input input;
    input.coordinates=upper?v::Coordinates::RPhiZ:v::Coordinates::XYZ;
    input.functions={{{"h"},upper?"-("+laws[kind]+")":laws[kind]}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"low"},{"below"},upper?"h>0":"h<0"},{{"high"},{"above"},upper?"h<0":"h>0"}};
    input.surfaces={{{"slope"},{"h"},g::MaterialId{upper?"above":"below"},g::MaterialId{upper?"below":"above"}}};
    return take(v::check(input));
}

void radial_chord_block(unsigned kind,bool shell,bool upper){
    const bool wings=kind==2,parabola=kind==3;
    const std::size_t n=wings?4:8,nz=parabola?2:1;
    const auto definition=cap_definition(kind,shell,wings&&shell);
    using Edges=std::vector<std::string>;
    const Edges z{"0",parabola?".53125":wings?".71875":".5625","1"};
    const Edges fz=parabola?Edges{"0",".375",".53125",".625","1"}:z;
    const Edges r{"0",parabola?".8125":".625","1"},fr{"0",parabola?".40625":".3125",r[1],parabola?".90625":".8125","1"};
    const std::vector<v::CylindricalGridView> grid{
        {"parent","block",{0,0},r,z,v::FullTurnUniformSectors{4},c0},
        {"child","block",{1,0},fr,fz,v::FullTurnUniformSectors{n},f0}};
    auto rows=inventory({4,n,2*nz},[&](auto i,auto,auto k){return (i>=2)==shell&&(k>=nz)==upper;},true);
    const v::CylindricalMLCoverageView coverage{{2,n/4,nz},rows};
    auto run=options();
    const auto zero=options(0).budget;
    const auto build=[&](const auto& opt){return v::build_ml_material_topology(definition,grid,{coverage},opt);};
    const auto tree=take(build(run));
    const auto* coarse=take(tree.active_source(0));
    const auto* fine=take(tree.active_source(1));
    expect(coarse->cells().size()==12&&fine->cells().size()==2*n*nz,"only the actual full-turn block is active");
    const auto full=[&](const auto& host){
        auto out=take(v::build_material_topology(definition,host,run));
        expect(bool(out.snapshot),"a complete original graph is required for the cached path");
        return std::move(*out.snapshot);
    };
    const auto a=full(grid[0]),b=full(grid[1]);
    const auto cached=take(v::connect_cylindrical_ml_faces(a,b,coverage,zero));
    expect(cached.consumption().evaluations==0,"connecting cached radial and axial donors never re-evaluates the law");
    // Count strict intervals in each octant. With four sectors the cut
    // at z=23/32 has two separate wings in the first or last quadrant.
    const auto lateral=wings?(upper?5u:9u):parabola?(upper?20u:28u):(upper?12u:14u);
    const auto caps=wings?(shell?14u:9u):parabola?(shell?24u:20u):(shell?20u:22u);
    const auto check=[&](const auto& pieces,const auto& parent,const auto& child,auto original){
        std::set<std::size_t> donors;
        std::size_t count=0;
        for(const auto& piece:pieces){
            const auto& left=original(piece.sides[0]);
            const auto& right=original(piece.sides[1]);
            const int axis=piece.geometry.grid_face()->axis;
            const int sigma=(axis==0?shell:upper)?1:-1;
            count+=axis==0;
            expect((axis==0||axis==2)&&piece.role==g::FaceRole::OrdinaryChannel&&
                take(parent.fragment(left.fragment))->material==take(child.fragment(right.fragment))->material&&
                left.donor_grid_sigma==sigma&&right.donor_grid_sigma==-sigma&&donors.insert(right.original_face.ordinal()).second,
                "each native child has one parent of the same material with the opposite incidence");
        }
        expect(count==lateral&&pieces.size()==lateral+caps,"radial and axial partitions have independent tangential extents");
        if(!wings||upper)return;
        std::set<std::size_t> parents;
        for(bool north:{false,true}){
            const std::string x=north?"7/40":"3/5",magnitude=north?"3/5":"7/40";
            const std::string y=shell?"-"+magnitude:magnitude;
            const v::ExactPhysicalPoint point{v::Coordinates::XYZ,{x,y,"71/100"}};
            std::size_t hits=0;
            for(const auto& piece:pieces){
                if(take(piece.geometry.query(point,run.budget)).location!=v::FacePointState::Interior)continue;
                ++hits;
                const auto& left=original(piece.sides[0]);
                const auto* face=take(parent.face(left.original_face));
                const auto normal=take(piece.outward_normals(0,point));
                // Reflect y for the shell. The outward ray flips with the
                // placement, leaving its y component negative both times.
                const std::string sign=shell?"":"-";
                expect(take(face->geometry.query(point,run.budget)).location==v::FacePointState::Interior&&
                    take(parent.fragment(left.fragment))->material.value=="above"&&parents.insert(left.original_face.ordinal()).second&&
                    normal.finite_normals.size()==1&&normal.finite_normals[0].normal.exact_ray==v::ExactVector3{{sign+x,"-"+magnitude,"0"}},
                    "the parent wing and radial outward ray must agree at the exact physical point");
            }
            expect(hits==1,"one strict radial hit");
        }
        // At phi=0 the first and last sectors share an edge, not a third opening.
        const v::ExactPhysicalPoint seam{v::Coordinates::XYZ,{"5/8","0","71/100"}};
        std::size_t edges=0;
        for(const auto& piece:pieces){
            const auto loc=take(piece.geometry.query(seam,run.budget)).location;
            if(loc==v::FacePointState::Outside)continue;
            const auto& left=original(piece.sides[0]);
            const auto* face=take(parent.face(left.original_face));
            expect(loc==v::FacePointState::Boundary&&take(face->geometry.query(seam,run.budget)).location==loc&&
                take(parent.fragment(left.fragment))->material.value=="above","both original radial faces share the seam");
            ++edges;
        }
        expect(edges==2,"a full turn closes exactly once");
    };
    check(cached.interface_pieces(),a,b,[](const auto& end)->const auto&{return end;});
    check(tree.interface_pieces(),*coarse,*fine,[](const auto& end)->const auto&{return end.original;});
    const Edges domain{"0","1"};
    const v::CylindricalGridView target{"whole","MG",{0,1},domain,domain,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*take(tree.level(0)),target,{{2,4,2},"block",zero,{}}));
    std::size_t roots=0;
    for(const auto& volume:mg.fragments())roots+=volume.roots.size();
    expect(mg.fragments().size()==2&&roots==coarse->fragments().size()+fine->fragments().size()&&
        mg.consumption().evaluations==0,"both materials retain all active roots after MG");
    if(kind==0&&!shell&&!upper){
        run.budget.maximum_records=tree.consumption().records;
        expect(bool(build(run)),"the exact record limit permits both faces");
        --run.budget.maximum_records;
        rejects(build(run),"ANALYSIS_RECORD_BUDGET");
        v::MaterialTopologyLimits limits;
        limits.maximum_pieces=lateral+caps-1;
        rejects(v::connect_cylindrical_ml_faces(a,b,coverage,zero,limits),"CYLINDRICAL_ML_BUDGET");
        // Pure radial bands, diagonal pairs and L-shaped masks must not
        // acquire mixed-block support merely because each face is valid.
        for(unsigned mask:{3u,9u,7u}){
            const auto other=inventory({4,n,2},[&](auto i,auto,auto k){return mask&(1u<<(i/2*2+k));},false);
            rejects(v::connect_cylindrical_ml_faces(a,b,{{2,2,1},other},zero),"CYLINDRICAL_ML_SUPPORT");
        }
    }
}


void check_split_caps(const v::CylindricalMLHierarchy& tree,unsigned kind,bool upper,bool shell,std::size_t split){
    const auto* base=take(tree.level(0));
    const auto* middle=take(tree.level(1));
    const auto* leaf=take(tree.level(2));
    const std::array<const v::ImplicitTopologySnapshot*,3> native{
        take(tree.active_source(0)),take(tree.active_source(1)),take(tree.active_source(2))};
    std::array<std::size_t,3> counts{};
    std::set<std::size_t> witnesses;
    std::set<std::pair<unsigned,std::size_t>> donors;
    for(std::size_t row=0;row<tree.interface_pieces().size();++row){
        const auto& piece=tree.interface_pieces()[row];
        const auto& a=piece.sides[0];const auto& b=piece.sides[1];
        const auto l=a.active.layer.ml,r=b.active.layer.ml;
        const auto sign=(l?shell:upper)?1:-1;
        const auto chain=take(tree.intermediate_sources(row));
        expect(l<r&&r<=2&&chain.size()==r-l-1&&piece.geometry.grid_face()->axis==(l?0:2)&&
            piece.role==g::FaceRole::OrdinaryChannel&&a.original.donor_grid_sigma==sign&&b.original.donor_grid_sigma==-sign&&
            take(native[l]->fragment(a.original.fragment))->material==take(native[r]->fragment(b.original.fragment))->material&&
            take(tree.opposite(row,a.active.fragment)).fragment==b.active.fragment&&
            take(tree.opposite(row,b.active.fragment)).fragment==a.active.fragment&&
            piece.geometry.finite_support().piece(0).same_object(b.original.donor)&&
            donors.emplace(r,b.original.original_face.ordinal()).second,"each complete fine opening has two actual active endpoints");
        ++counts[l+r-1]; // 0-1, 0-2, 1-2
        if(chain.empty())continue;
        const auto& step=chain.front();
        const auto* x=take(step.proof.incidence(step.occurrences[0]));
        const auto* y=take(step.proof.incidence(step.occurrences[1]));
        const auto& inherited=*take(middle->fragment(step.inherited.fragment));
        expect(x->face==y->face&&x->fragment!=y->fragment&&x->sigma==-sign&&y->sigma==sign&&
            take(step.proof.face(x->face))->geometry.finite_support().piece(0).same_object(step.donor)&&
            std::any_of(inherited.roots.begin(),inherited.roots.end(),[&](const auto& root){return root.fragment==b.original.fragment;}),
            "a skipped row uses both occurrences of one middle face and inherits the actual leaf");
        witnesses.insert(x->face.ordinal());
    }
    // Count connected strict signs along each radial row. At x+y=1/4 the
    // octants are monotone. At x+y=7/8 one sector has two distinct wings.
    const std::array<std::size_t,5> mid_prefix{0,12,22,32,42},fine_prefix{0,38,76,112,148};
    const auto inner=kind==0?mid_prefix[split]:kind==2?(split==2?9u:15u):8u;
    const auto outer=kind==0?42-inner:kind==2?23-inner:16u;
    const auto fine_inner=kind==0?fine_prefix[split]:kind==2?(split==2?17u:29u):16u;
    const auto fine_outer=kind==0?148-fine_inner:kind==2?43-fine_inner:28u;
    const auto lateral=kind==0?(split==1?(upper?22u:28u):(upper?24u:26u)):kind==2?(upper?5u:9u):(upper?4u:8u);
    expect(counts==std::array<std::size_t,3>{shell?inner:outer,shell?fine_outer:fine_inner,lateral}&&
        witnesses.size()==(shell?outer:inner),"the skipped and direct portions partition the cap once");

    std::set<std::size_t> sources;
    std::size_t shared=0;
    for(std::size_t row=0;row<base->faces().size();++row){
        const auto& face=base->faces()[row];
        if(!face.ml_interface||face.source_face)continue;
        bool direct=false,inherited=false;
        for(const auto& link:take(base->immediate_face_sources(row))){
            const auto& mid=middle->faces().at(link.face_row);
            expect(sources.insert(link.face_row).second&&link.source_to_face_sign==1&&mid.ml_interface,
                "one immediate middle face cannot be claimed twice");
            if(!mid.source_face){direct=true;continue;}
            inherited=true;
            const auto down=take(middle->immediate_face_sources(link.face_row));
            expect(down.size()==1&&down.front().face_row==*mid.source_face&&
                leaf->faces().at(*mid.source_face).geometry.finite_support().same_owner(mid.geometry.finite_support()),
                "a skipped cap preserves the complete actual leaf support");
        }
        shared+=direct&&inherited;
    }
    expect(sources.size()==counts[0]+counts[1]&&shared==(split==2?0u:6u),
        "a split inside a coarse row retains one parent opening with both types of children");
    if(kind==2&&split==3){
        // At z=23/32 the two x+y<7/8 wings are separate above r=5/8.
        // Cross the change of resolution at r=13/16 inside each wing.
        const auto parent=[&](bool north,bool outer_band){
            const std::string x=outer_band?"5/6":"2/3",y=outer_band?"1/96":"1/32";
            const v::ExactPhysicalPoint p{v::Coordinates::XYZ,{north?y:x,north?x:y,"23/32"}};
            const auto owns=[&](const auto& g){return take(g.query(p,options().budget)).location==v::FacePointState::Interior;};
            std::optional<std::size_t> found;
            for(std::size_t i=0;i<tree.interface_pieces().size();++i){
                const auto& tile=tree.interface_pieces()[i];
                if(tile.geometry.grid_face()->axis!=2||!owns(tile.geometry))continue;
                const auto& id=tile.sides[0].original.original_face;
                const auto inherited=outer_band==shell;
                expect(!found&&tile.sides[1].active.layer.ml==(inherited?2u:1u)&&owns(take(native[0]->face(id))->geometry),
                    "each point lies in exactly one opening and in its real coarse wing");
                if(inherited){
                    const auto step=take(tree.intermediate_sources(i)).at(0);
                    const auto mid=take(step.proof.incidence(step.occurrences[0]))->face;
                    expect(owns(take(step.proof.face(mid))->geometry),"the skipped wing owns the same point");
                }
                found=id.ordinal();
            }
            return found.value();
        };
        const auto east=parent(false,false),north=parent(true,false);
        expect(east!=north&&parent(false,true)==east&&parent(true,true)==north,
            "the two sides of the split retain the same wing without merging its neighbor");
    }
    const std::vector<std::string> unit{"0","1"};
    const v::CylindricalGridView target{"whole","MG",{0,1},unit,unit,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*base,target,{{2,4,2},"split caps",options(0).budget,{}}));
    std::size_t roots=0;
    for(const auto& volume:mg.fragments())roots+=volume.roots.size();
    expect(mg.fragments().size()==2&&mg.consumption().evaluations==0&&
        roots==native[0]->fragments().size()+native[1]->fragments().size()+native[2]->fragments().size(),
        "MG inherits all three active sources without evaluating the expression");
}

void coincident_height_caps(unsigned kind,bool upper,std::size_t split=0,bool shell=false){
    const std::array<std::string,4> cuts{".5625",".5",".71875",".53125"};
    const std::array<std::size_t,4> intermediate{42,40,23,24},openings{148,144,43,44};
    const std::size_t m=kind<2?8:4,n=kind<2?16:4;
    const auto definition=cap_definition(kind,upper);
    const std::vector<std::string> z{"0",cuts[kind],"1"},cr{"0",".625","1"},mr{"0",".3125",".625",".8125","1"},
        fr{"0",".15625",".3125",".46875",".625",".71875",".8125",".90625","1"};
    const Index start{-85,29,55};
    const std::vector<v::CylindricalGridView> grid{
        {"coarse cap","host",{0,0},cr,z,v::FullTurnUniformSectors{4},c0},
        {"middle cap","host",{1,0},mr,z,v::FullTurnUniformSectors{m},f0},
        {"fine cap","host",{2,0},fr,z,v::FullTurnUniformSectors{n},start}};
    auto slab=[&](auto,auto,auto k){return (k==1)==upper;};
    const auto middle=inventory({4,m,2},slab,true);
    auto leaf=inventory({8,n,2},[&](auto i,auto j,auto k){
        return slab(i,j,k)&&(!split||((i>=2*split)==shell));
    },false);
    for(auto& row:leaf)for(unsigned d=0;d<3;++d)row.index[d]+=start[d]-f0[d];
    const auto build=[&](const auto& o){
        return v::build_ml_material_topology(definition,grid,{{{2,m/4,1},middle},{{2,n/m,1},leaf}},o);
    };
    auto run=options();
    if(split==1&&!upper&&!shell&&kind==0){
        v::Input input;
        input.functions={{{"h"},"z-.25-(x*x+y*y)/2"}};
        input.materials={{"below"},{"above"}};
        input.rules={{{"low"},{"below"},"h<0"},{{"high"},{"above"},"h>0"}};
        input.surfaces={{{"wall"},{"h"},g::MaterialId{"below"},g::MaterialId{"above"}}};
        const auto radial=take(v::check(input));
        const auto reject=[&](auto o){
            const auto result=v::build_ml_material_topology(radial,grid,{{{2,m/4,1},middle},{{2,n/m,1},leaf}},o);
            rejects(result,"CYLINDRICAL_ML_AXIAL_SUPPORT");
            return result.diagnostics.front();
        };
        auto tight=run;
        tight.budget.maximum_records=71099; // Original rejection threshold for this exact host.
        const auto wide_error=reject(run),tight_error=reject(tight);
        expect(wide_error.location==tight_error.location&&wide_error.message==tight_error.message,
            "a radial law must not pay for a speculative three-host chord proof");
    }
    // A cap diameter alone cannot certify this radial join.
    if(split&&kind==1){
        const auto original=build(run);
        rejects(original,"CYLINDRICAL_ML_AXIAL_SUPPORT");
        if(!upper&&!shell){
            run.budget.maximum_records=79406;
            run.budget.maximum_comparisons=459; // Original root-comparison limit at this cap.
            const auto tight=build(run);
            rejects(tight,"CYLINDRICAL_ML_AXIAL_SUPPORT");
            expect(tight.diagnostics.front().message==original.diagnostics.front().message&&
                tight.diagnostics.front().location==original.diagnostics.front().location,
                "a diameter is excluded before the split-cap work starts");
            --run.budget.maximum_comparisons;
            rejects(build(run),"ANALYSIS_COMPARISON_BUDGET");
        }
        return;
    }
    const auto tree=take(build(run));
    if(split){
        check_split_caps(tree,kind,upper,shell,split);
        if(kind==0&&!upper&&shell&&split==1){
            run.budget.maximum_records=tree.consumption().records;
            expect(bool(build(run)),"both portions fit the measured common record budget");
            --run.budget.maximum_records;
            rejects(build(run),"ANALYSIS_RECORD_BUDGET");
            leaf.pop_back();
            rejects(build(options()),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
        }
        return;
    }
    const auto* coarse=take(tree.active_source(0));
    const auto* fine=take(tree.active_source(2));
    const auto* mid=take(tree.level(1));
    expect(take(tree.active_sources(1)).empty()&&coarse->cells().size()==8&&fine->cells().size()==8*n,
        "the middle layer is inherited and contributes no active cells");
    expect(tree.interface_pieces().size()==openings[kind],"the complete fine cap retains every finite opening");
    std::set<std::size_t> actual,proofs;
    for(std::size_t row=0;row<tree.interface_pieces().size();++row){
        const auto& piece=tree.interface_pieces()[row];
        const auto& a=piece.sides[0];const auto& b=piece.sides[1];
        const auto chain=take(tree.intermediate_sources(row));
        expect(a.active.layer.ml==0&&b.active.layer.ml==2&&chain.size()==1&&
            take(tree.opposite(row,a.active.fragment)).fragment==b.active.fragment&&
            piece.role==g::FaceRole::OrdinaryChannel&&piece.direction.role()==piece.role,
            "only actual endpoints are adjacent across a skipped layer");
        const auto& step=chain.front();
        const auto* left=take(step.proof.incidence(step.occurrences[0]));
        const auto* right=take(step.proof.incidence(step.occurrences[1]));
        const auto* face=take(step.proof.face(left->face));
        const auto& body=*take(mid->fragment(step.inherited.fragment));
        const auto sign=upper?1:-1;
        expect(left->face==right->face&&left->fragment!=right->fragment&&left->sigma==-sign&&right->sigma==sign&&
            face->role==g::FaceRole::OrdinaryChannel&&face->geometry.finite_support().piece(0).same_object(step.donor)&&
            step.inherited.layer.ml==1&&std::any_of(body.roots.begin(),body.roots.end(),[&](const auto& root){
                return root.fragment==b.original.fragment;
            }),"a real two-sided middle donor leads to the inherited component of this fine fragment");
        expect(take(coarse->fragment(a.original.fragment))->material==body.material&&
            take(fine->fragment(b.original.fragment))->material==body.material&&
            a.original.donor_grid_sigma==sign&&b.original.donor_grid_sigma==-sign&&
            piece.geometry.finite_support().piece(0).same_object(b.original.donor)&&
            actual.insert(b.original.original_face.ordinal()).second,"each common opening owns one complete fine donor");
        proofs.insert(face->id.ordinal());
    }
    expect(proofs.size()==intermediate[kind],"every original middle cap component has descendants");
    if(kind==2){
        // Two points in different wings of one cell face, at the same radius.
        const auto locate=[&](const v::ExactPhysicalPoint& p){
            std::optional<std::size_t> result;
            for(std::size_t i=0;i<tree.interface_pieces().size();++i){
                const auto& tile=tree.interface_pieces()[i];
                if(take(tile.geometry.query(p,run.budget)).location!=v::FacePointState::Interior)continue;
                const auto step=take(tree.intermediate_sources(i)).front();
                const auto* face=take(step.proof.face(take(step.proof.incidence(step.occurrences[0]))->face));
                const auto* parent=take(coarse->face(tile.sides[0].original.original_face));
                expect(!result&&take(face->geometry.query(p,run.budget)).location==v::FacePointState::Interior&&
                    take(parent->geometry.query(p,run.budget)).location==v::FacePointState::Interior,
                    "middle and coarse occurrences must own the same actual wing as the fine opening");
                axial_ray(take(tile.outward_normals(0,p)),upper?1:-1);
                axial_ray(take(tile.outward_normals(1,p)),upper?-1:1);
                result=i;
            }
            return result.value();
        };
        const auto east=locate({v::Coordinates::XYZ,{"2/3","1/32","23/32"}});
        const auto north=locate({v::Coordinates::XYZ,{"1/32","2/3","23/32"}});
        expect(east!=north&&!take(tree.intermediate_sources(east)).front().donor.same_object(
            take(tree.intermediate_sources(north)).front().donor),"the two disconnected wings keep distinct middle donors");
    }
    auto zero=options(0).budget;
    const std::vector<std::string> domain{"0","1"};
    const v::CylindricalGridView target{"whole","MG",{0,1},domain,domain,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*take(tree.level(0)),target,{{2,4,2},"caps",zero,{}}));
    std::size_t roots=0;
    for(const auto& volume:mg.fragments())roots+=volume.roots.size();
    expect(mg.fragments().size()==2&&roots==coarse->fragments().size()+fine->fragments().size()&&
        mg.consumption().evaluations==0,"coarsening uses the actual active roots without re-evaluating the height");
    if(kind==0&&!upper){
        run.budget.maximum_records=tree.consumption().records;
        expect(bool(build(run)),"the exact record budget suffices for both adjacent proofs");
        --run.budget.maximum_records;
        rejects(build(run),"ANALYSIS_RECORD_BUDGET");
        leaf.pop_back();
        rejects(build(options()),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
    }
}


void curved_height_block(bool interior){
    v::Input input;
    input.coordinates=v::Coordinates::RPhiZ;
    input.functions={{{"height"},"z-1/4-r*r/2"}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"lower"},{"below"},"height<0"},{{"upper"},{"above"},"height>0"}};
    input.surfaces={{{"height wall"},{"height"},g::MaterialId{"below"},g::MaterialId{"above"}}};
    const auto definition=take(v::check(input));
    const std::vector<std::string> cr=interior?std::vector<std::string>{"0",".25",".75","1"}:std::vector<std::string>{"0",".5","1"};
    const std::vector<std::string> cz=interior?std::vector<std::string>{"0",".25",".5","1"}:std::vector<std::string>{"0",".375","1"};
    const std::vector<std::string> fr=interior?std::vector<std::string>{"0",".125",".25",".5",".75",".875","1"}:
        std::vector<std::string>{"0",".25",".5",".75","1"};
    const std::vector<std::string> fz=interior?std::vector<std::string>{"0",".125",".25",".375",".5",".75","1"}:
        std::vector<std::string>{"0",".1875",".375",".6875","1"};
    const std::size_t begin=interior?2:0;
    const std::vector<v::CylindricalGridView> hosts{
        {"curved r-z coarse","host",{0,0},cr,cz,v::FullTurnUniformSectors{4},c0},
        {"curved r-z fine","host",{1,0},fr,fz,v::FullTurnUniformSectors{8},f0},
    };
    auto rows=inventory({fr.size()-1,8,fz.size()-1},[&](auto r,auto,auto z){
        return begin<=r&&r<begin+2&&begin<=z&&z<begin+2;
    },true);
    const auto build=[&](const auto& run){return v::build_ml_material_topology(definition,hosts,{{{2,2,2},rows}},run);};
    auto run=options();
    const auto tree=take(build(run));
    const auto coarse=take(tree.active_sources(0)),fine=take(tree.active_sources(1));
    expect(coarse.size()==1&&fine.size()==1&&coarse[0].cells().size()==(interior?32u:12u)&&fine[0].cells().size()==32,
        "curved blocks publish one native window per layer with exactly its active host cells");
    expect(coarse[0].fragments().size()==(interior?44u:16u)&&fine[0].fragments().size()==48,
        "a height wall contributes only the positive-volume fragments on the actual active grid");
    const auto fine_level=take(tree.level(1)),coarse_level=take(tree.level(0));
    std::array<std::size_t,3> ends{};
    for(const auto& piece:tree.interface_pieces()){
        const auto& a=piece.sides[0].original;
        const auto& b=piece.sides[1].original;
        const auto* face=take(fine[0].face(b.original_face));
        const auto* left=take(coarse[0].fragment(a.fragment));
        const auto* right=take(fine[0].fragment(b.fragment));
        expect(face->direction.axis&&face->role==g::FaceRole::PhysicalExterior&&
            take(fine[0].finite_direction(face->id)).role()==face->role&&
            piece.role==g::FaceRole::OrdinaryChannel&&piece.direction.role()==piece.role&&
            a.sigma==-b.sigma&&left->material==right->material,
            "a common curved opening binds two real same-material occurrences with opposing directions");
        expect(take(coarse[0].incidence(a.occurrence))->face==a.original_face&&
            take(fine[0].incidence(b.occurrence))->face==b.original_face&&
            piece.geometry.finite_support().same_owner(face->geometry.finite_support()),
            "the common opening retains the complete fine support with its actual two source IDs");
        ++ends.at(*face->direction.axis);
    }
    const auto end_count=interior?40u:16u;
    expect(ends==std::array<std::size_t,3>{end_count,0,end_count},"native trims give the exact radial and axial positive-area openings");
    std::set<std::size_t> finer;
    for(std::size_t i=0;i<coarse_level->faces().size();++i)if(coarse_level->faces()[i].ml_interface)
        for(const auto& child:take(coarse_level->immediate_face_sources(i))){
            expect(finer.insert(child.face_row).second&&fine_level->faces().at(child.face_row).ml_interface&&
                child.source_to_face_sign==1,"each fine contact has one immediate relation with the same finite reference");
        }
    expect(finer.size()==tree.interface_pieces().size(),"every curved opening has a final formal source row");
    const auto zero=options(0).budget;
    const auto index=take(v::build_active_material_interface_index(tree,zero));
    expect(index.consumption().evaluations==0&&index.faces().size()==(interior?28u:20u)&&
        index.select({"below"},{"above"},"height wall").size()==index.faces().size(),"the active index keeps each native tagged wall");
    for(const auto& face:index.faces()){
        const auto* id=std::get_if<v::ImplicitFaceId>(&face.origin);
        expect(id&&(coarse[0].face(*id)||fine[0].face(*id)),"every remaining height wall comes from an actual original window");
    }
    const std::vector<std::string> unit{"0","1"},patch_r{fr[begin],fr[begin+2]},patch_z{fz[begin],fz[begin+2]};
    const v::CylindricalGridView domain{"whole curved block","MG",{0,1},unit,unit,v::FullTurnUniformSectors{1}};
    const v::CylindricalGridView patch{"effective fine rectangle","MG",{1,1},patch_r,patch_z,v::FullTurnUniformSectors{1}};
    const auto verify_mg=[&](const auto& result,std::size_t lower,std::size_t upper){
        expect(result.fragments().size()==2&&result.consumption().evaluations==0,
            "MG on the actual domain or fine rectangle uses inherited topology without evaluations");
        for(const auto& f:result.fragments())
            expect(f.roots.size()==(f.material.value=="below"?lower:upper),"both MG materials retain the exact original roots");
    };
    verify_mg(take(v::coarsen_material_topology(*coarse_level,domain,
        {{cr.size()-1,4,cz.size()-1},"curved whole grid",zero,{}})),interior?52u:40u,interior?40u:24u);
    const auto fine_mg=take(v::coarsen_material_topology(*fine_level,patch,{{2,8,2},"curved fine grid",zero,{}}));
    verify_mg(fine_mg,interior?24u:32u,interior?24u:16u);
    const auto verify_contacts=[&](const auto& current,const auto& previous){
        std::set<std::size_t> original_rows;
        for(std::size_t row=0;row<current.faces().size();++row){
            const auto& face=current.faces()[row];
            if(!face.ml_interface)continue;
            expect(face.role==g::FaceRole::OrdinaryChannel&&face.finite_direction().role()==face.role&&face.source_face&&
                original_rows.insert(*face.source_face).second,
                "local MG retains distinct ordinary cross-layer rows and their finite reference");
            const auto previous_row=*face.source_face;
            const auto& old=previous.faces().at(previous_row);
            const auto local=face.sides[0].layer->ml==current.layer().ml?0u:1u;
            const auto& local_side=face.sides[local];
            const auto& other_side=face.sides[1-local];
            const auto& original_other=old.sides[1-local];
            expect(local_side.layer->mg==current.layer().mg&&other_side.layer->ml==0&&other_side.layer->mg==0&&
                other_side.fragment==original_other.fragment&&other_side.sigma==original_other.sigma&&
                local_side.sigma==old.sides[local].sigma&&local_side.sigma==-other_side.sigma,
                "local MG changes only the owner on the level being coarsened");
            const auto* owner=take(current.fragment(*local_side.fragment));
            std::size_t references=0;
            for(const auto& body:current.fragments())references+=std::count(body.faces.begin(),body.faces.end(),row);
            expect(references==1&&std::count(owner->faces.begin(),owner->faces.end(),row)==1,
                "a foreign owner ordinal cannot enter the local incidence table");
            const auto immediate=take(current.immediate_face_sources(row));
            expect(immediate.size()==1&&immediate.front().face_row==previous_row&&immediate.front().source_to_face_sign==1,
                "the retained MG contact can be traced to its exact preceding face");
        }
        expect(original_rows.size()==tree.interface_pieces().size(),"no cross-layer face can be absorbed into a local MG body");
    };
    verify_contacts(fine_mg,*fine_level);
    if(!interior){
        const v::CylindricalGridView first_patch{"effective fine rectangle","MG",{1,1},patch_r,patch_z,v::FullTurnUniformSectors{2}};
        const v::CylindricalGridView final_patch{"effective fine rectangle","MG",{1,2},patch_r,patch_z,v::FullTurnUniformSectors{1}};
        const auto first=take(v::coarsen_material_topology(*fine_level,first_patch,{{2,4,2},"curved fine step 1",zero,{}}));
        const auto final=take(v::coarsen_material_topology(first,final_patch,{{1,2,1},"curved fine step 2",zero,{}}));
        verify_contacts(first,*fine_level);
        verify_contacts(final,first);
        verify_mg(final,32,16);
        auto cap=run;
        cap.limits.maximum_fragments=47;
        rejects(build(cap),"TOPOLOGY_FRAGMENT_BUDGET");
        cap=run;
        cap.limits.maximum_cells=127;
        rejects(build(cap),"FACE_GRID_COUNT_BUDGET");
    }else{
        std::reverse(rows.begin(),rows.end());
        const auto reordered=take(build(run));
        for(const auto ml:{0u,1u}){
            const auto* first=take(tree.level(ml));
            const auto* second=take(reordered.level(ml));
            expect(first->identity_key()==second->identity_key()&&second->fragment(first->fragments().front().id),
                "reordering effective and ghost inputs preserves the same formal hierarchy identity");
            expect(take(tree.active_source(ml))->identity_key()==take(reordered.active_source(ml))->identity_key(),
                "reordered rows publish the same actual geometric activity mask");
        }
        rows=inventory({fr.size()-1,8,fz.size()-1},[&](auto r,auto,auto z){return begin<=r&&r<begin+2&&z<2;},true);
        const auto shifted=take(build(run));
        for(const auto ml:{0u,1u}){
            const auto* first=take(tree.level(ml));
            const auto* second=take(shifted.level(ml));
            expect(first->identity_key()!=second->identity_key()&&
                take(tree.active_source(ml))->identity_key()!=take(shifted.active_source(ml))->identity_key(),
                "equal-size curvature masks with different axial coverage have distinct native and formal identities");
            rejects(second->fragment(first->fragments().front().id),"HIERARCHY_FRAGMENT_FOREIGN");
        }
    }
}

void curved_height_nested_blocks(){
    v::Input input;
    input.coordinates=v::Coordinates::RPhiZ;
    input.functions={{{"height"},"z-1/4-r*r/2"}};
    input.materials={{"below"},{"above"}};
    input.rules={{{"lower"},{"below"},"height<0"},{{"upper"},{"above"},"height>0"}};
    input.surfaces={{{"height wall"},{"height"},g::MaterialId{"below"},g::MaterialId{"above"}}};
    const auto definition=take(v::check(input));
    const std::vector<std::string> cr{"0",".5","1"},cz{"0",".375","1"};
    const std::vector<std::string> mr{"0",".25",".5",".75","1"},mz{"0",".1875",".375",".6875","1"};
    const std::vector<std::string> fr{"0",".125",".25",".375",".5",".625",".75",".875","1"},
        fz{"0",".09375",".1875",".28125",".375",".53125",".6875",".84375","1"};
    const Index leaf0{4,7,-38};
    const std::vector<v::CylindricalGridView> grids{
        {"height coarse","host",{0,0},cr,cz,v::FullTurnUniformSectors{4},c0},
        {"height middle","host",{1,0},mr,mz,v::FullTurnUniformSectors{8},f0},
        {"height leaf","host",{2,0},fr,fz,v::FullTurnUniformSectors{16},leaf0},
    };
    const auto middle=inventory({4,8,4},[](auto r,auto,auto z){return r<2&&z<2;},true);
    const auto run=options();
    const auto leaf_rows=[&](std::size_t r0,std::size_t z0,std::size_t width){
        auto leaf=inventory({8,16,8},[&](auto r,auto,auto z){
            return r0<=r&&r<r0+width&&z0<=z&&z<z0+width;
        },false);
        for(auto& row:leaf)for(std::size_t a=0;a<3;++a)row.index[a]+=leaf0[a]-f0[a];
        return leaf;
    };
    const auto assemble=[&](const std::vector<v::FineCellPresence>& leaf,const v::MaterialTopologyOptions& options){
        return v::build_ml_material_topology(definition,grids,{{{2,2,2},middle},{{2,2,2},leaf}},options);
    };
    const auto build=[&](std::size_t r0,std::size_t z0,std::size_t width){
        return take(assemble(leaf_rows(r0,z0,width),run));
    };
    const auto corner=build(0,0,2),edge=build(2,2,2),entire=build(0,0,4),shifted=build(0,2,2);
    for(const auto ml:{0u,1u,2u}){
        const auto* lo=take(corner.level(ml));
        const auto* hi=take(shifted.level(ml));
        expect(lo->identity_key()!=hi->identity_key(),"a translated innermost rectangle changes every owning formal identity");
        rejects(hi->fragment(lo->fragments().front().id),"HIERARCHY_FRAGMENT_FOREIGN");
    }
    const auto no_evaluations=options(0).budget;
    const std::vector<std::string> ends{"0","1"};
    const v::CylindricalGridView target{"whole nested height","MG",{0,1},ends,ends,v::FullTurnUniformSectors{1}};
    const auto verify=[&](const auto& graph,Shape contacts,Shape walls,std::array<std::size_t,2> roots){
        Shape counts{},actual_walls{};
        std::optional<std::string> witness_identity;
        for(std::size_t i=0;i<graph.interface_pieces().size();++i){
            const auto& piece=graph.interface_pieces()[i];
            const auto coarse=piece.sides[0].active.layer.ml,fine=piece.sides[1].active.layer.ml;
            ++counts.at(coarse?2u:fine-1);
            expect(piece.role==g::FaceRole::OrdinaryChannel&&piece.direction.role()==piece.role,
                "the actual finite common openings retain grid-positive ordinary directions");
            const auto evidence=take(graph.intermediate_sources(i));
            expect(evidence.size()==fine-coarse-1,"every crossed formal layer contributes exactly one physical witness");
            if(evidence.empty())continue;
            const auto& mid=evidence.front();
            const auto* left=take(mid.proof.incidence(mid.occurrences[0]));
            const auto* right=take(mid.proof.incidence(mid.occurrences[1]));
            const auto* face=take(mid.proof.face(left->face));
            expect(left->face==right->face&&left->fragment!=right->fragment&&left->sigma==-right->sigma&&
                mid.inherited.layer.ml==1&&face->role==g::FaceRole::OrdinaryChannel&&
                face->geometry.finite_support().piece(0).same_object(mid.donor),
                "a skipped middle layer retains the two real opposite occurrences of its native finite opening");
            if(!witness_identity)witness_identity=mid.proof.identity_key();
            expect(*witness_identity==mid.proof.identity_key(),"all skipped ends share one canonical intermediate proof graph");
        }
        for(const auto ml:{0u,1u,2u})for(const auto& window:take(graph.active_sources(ml)))
            for(const auto& face:window.faces())actual_walls[ml]+=face.role==g::FaceRole::MaterialInterface;
        expect(counts==contacts&&actual_walls==walls,"three-layer openings and native height walls match the physical grid");
        const auto index=take(v::build_active_material_interface_index(graph,no_evaluations));
        expect(index.faces().size()==walls[0]+walls[1]+walls[2]&&index.consumption().evaluations==0,
            "the active index contains only genuinely active original walls");
        const auto mg=take(v::coarsen_material_topology(*take(graph.level(0)),target,{{2,4,2},"whole height",no_evaluations,{}}));
        expect(mg.fragments().size()==2&&mg.consumption().evaluations==0,"whole-domain MG consumes certified native roots");
        for(const auto& body:mg.fragments())
            expect(body.roots.size()==roots[body.material.value=="below"?0u:1u],"height evidence adds no extra active roots");
    };
    verify(corner,{32,0,64},{4,16,0},{96,24});
    verify(edge,{16,64,64},{4,8,32},{96,48});
    verify(entire,{0,128,0},{4,0,64},{232,104});
    expect(take(entire.active_sources(1)).empty()&&!take(entire.level(1))->fragments().empty(),
        "an entirely covered middle layer still has real inherited formal bodies");
    auto partial=leaf_rows(2,2,2);
    partial.pop_back();
    rejects(assemble(partial,run),"CYLINDRICAL_ML_PARTIAL_COVERAGE");
    rejects(assemble(leaf_rows(4,0,2),run),"CYLINDRICAL_ML_CHILD_SCOPE");
    auto limited=run;
    limited.budget.maximum_records=edge.consumption().records-1;
    rejects(assemble(leaf_rows(2,2,2),limited),"ANALYSIS_RECORD_BUDGET");
}

void rz_material_blocks(bool elbow){
    v::Input split;
    split.coordinates=v::Coordinates::RPhiZ;
    split.functions={{{"wall"},elbow?"max(r-1/2,z-1/2)":"r-1/4"}};
    split.materials={{"inside"},{"outside"}};
    split.rules={{{"low"},{"inside"},"wall<0"},{{"high"},{"outside"},"wall>0"}};
    split.surfaces={{{"physical wall"},{"wall"},g::MaterialId{"inside"},g::MaterialId{"outside"}}};
    const auto definition=take(v::check(split));
    const std::vector<std::string> unit{"0","1"};
    const std::vector<std::string> coarse=elbow?std::vector<std::string>{"0",".5","1"}:std::vector<std::string>{"0",".25",".5","1"};
    const std::vector<std::string> fine=elbow?std::vector<std::string>{"0",".25",".5",".75","1"}:
        std::vector<std::string>{"0",".125",".25",".375",".5",".75","1"};
    const std::vector<v::CylindricalGridView> grids{
        {"material r-z","coarse",{0,0},coarse,coarse,v::FullTurnUniformSectors{4},c0},
        {"material r-z","fine",{1,0},fine,fine,v::FullTurnUniformSectors{8},f0,true},
    };
    auto rows=inventory({fine.size()-1,8,fine.size()-1},
        [](auto r,auto,auto z){return (r==2||r==3)&&(z==2||z==3);},true);
    const std::vector<v::CylindricalMLCoverageView> coverage{{{2,2,2},rows}};
    auto run=options();
    run.budget.maximum_nodes=run.budget.maximum_comparisons=1<<26;
    run.budget.maximum_records=1<<28;
    const auto build=[&](const auto& o){return v::build_ml_material_topology(definition,grids,coverage,o);};
    const auto host=take(build(run));
    const auto& lo=*take(host.level(0));
    const auto& hi=*take(host.level(1));
    const auto active=take(host.active_sources(0)),fine_active=take(host.active_sources(1));
    expect(active.size()==1&&fine_active.size()==1&&active[0].cells().size()==(elbow?12u:32u)&&fine_active[0].cells().size()==32,
        "material blocks publish precisely the actual coarse and fine original cells");
    const auto cross=elbow?0u:16u;
    const auto n=elbow?32u:64u;
    expect(host.interface_pieces().size()==n&&std::count_if(host.interface_pieces().begin(),host.interface_pieces().end(),
        [](const auto& p){return p.role==g::FaceRole::MaterialInterface;})==cross,
        "actual mixed and ordinary pieces give the independent layer cut counts");
    auto zero=run.budget;zero.maximum_evaluations=0;
    const auto eb=take(v::build_active_material_interface_index(host,zero));
    expect(eb.faces().size()==8+cross&&eb.select({"inside"},{"outside"},"physical wall").size()==8+cross&&
        eb.consumption().evaluations==0,"the active index includes every actual finite tagged wall");
    unsigned native=0;
    std::map<std::int64_t,v::ImplicitFragmentId> corner;
    for(const auto& face:eb.faces()){
        expect(face.sides[0].material.value=="inside"&&face.sides[1].material.value=="outside"&&
            face.sides[0].sigma==1&&face.sides[1].sigma==-1,"material cuts retain the original orientation");
        if(const auto* id=std::get_if<v::ImplicitFaceId>(&face.origin)){
            ++native;
            const auto* raw=take(active.front().face(*id));
            expect(raw->role==g::FaceRole::MaterialInterface&&raw->geometry.finite_support().same_owner(face.geometry.finite_support()),
                "same-level source resolves in the actual original snapshot");
            if(elbow){
                const auto* inside=take(active.front().fragment(*raw->sides[0].fragment));
                const auto sector=inside->volume.scope().cell.index[1];
                const auto bound=corner.emplace(sector,inside->id);
                expect(bound.first->second==inside->id,"both original corner walls retain one actual inside body");
            }
        }else expect(host.interface_pieces().at(std::get<std::size_t>(face.origin)).role==g::FaceRole::MaterialInterface,
                    "a mixed-layer wall retains its actual cross-layer row origin");
    }
    expect(native==8&&(!elbow||corner.size()==4),"the original active snapshot owns the eight genuine same-level walls");
    unsigned sources=0;
    for(std::size_t row=0;row<lo.faces().size();++row)if(lo.faces()[row].ml_interface)
        for(const auto& entry:take(lo.immediate_face_sources(row))){
            expect(hi.faces().at(entry.face_row).ml_interface&&entry.source_to_face_sign==1,
                "every true finer face resolves its actual immediate relation");
            ++sources;
        }
    expect(sources==n,"formal source rows cover all common pieces exactly once");
    const v::CylindricalGridView target{"whole material r-z","MG",{0,1},unit,unit,v::FullTurnUniformSectors{1}};
    const auto extent=coarse.size()-1;
    const auto mg=take(v::coarsen_material_topology(lo,target,{{extent,4,extent},"original active roots",zero,{}}));
    expect(mg.fragments().size()==2&&mg.consumption().evaluations==0,"whole-domain MG recognizes both original materials without evaluation");
    for(const auto& body:mg.fragments())
        expect(body.roots.size()==(body.material.value=="inside"?(elbow?4u:12u):(elbow?40u:52u)),
            "MG retains exactly the real active roots of each material");
    if(elbow){
        std::reverse(rows.begin(),rows.end());
        const auto reordered=take(build(run));
        expect(take(reordered.active_source(0))->identity_key()==active.front().identity_key(),
            "reversing effective and ghost rows leaves the original activity identity stable");
        auto cap=run;cap.budget.maximum_records=host.consumption().records;
        expect(static_cast<bool>(build(cap)),"all material joins fit the measured shared record allowance");
        --cap.budget.maximum_records;
        rejects(build(cap),"ANALYSIS_RECORD_BUDGET");
    }else{
        split.functions[0].expression="r*r+z-3/8";
        const auto curved=take(v::build_ml_material_topology(take(v::check(split)),grids,coverage,run));
        const auto curved_index=take(v::build_active_material_interface_index(curved,zero));
        expect(curved.interface_pieces().size()==80&&curved_index.faces().size()==20,
            "a certified decreasing quadratic height retains its ordinary contacts and native walls");
        split.functions[0].expression="r*r*r+z-3/8";
        const auto unresolved=v::build_ml_material_topology(take(v::check(split)),grids,coverage,run);
        rejects(unresolved,"CYLINDRICAL_ML_AXIAL_SUPPORT");
        expect(unresolved.diagnostics.front().location.find("material r-z")!=std::string::npos&&
            unresolved.diagnostics.front().location.find("functions/wall")!=std::string::npos&&
            unresolved.diagnostics.front().message.find("actual height host")!=std::string::npos,
            "an unproved nonorthogonal wall identifies the actual active window and its original source");
    }
}
}
int main() try {
    squared_radius_layout(v::Coordinates::RPhiZ,true,false,2);
    squared_radius_layout(v::Coordinates::XYZ,true,true,4);
    squared_radius_layout(v::Coordinates::XYZ,false,false,2);
    const auto start=std::chrono::steady_clock::now();
    bands(false,true);
    bands(true,false);
    empty_and_full();
    binary_geometry();
    radial_bands();
    rz_host_block();
    angular_height_band(false);
    angular_height_band(true);
    for(const auto shape:{ChordBand::Line,ChordBand::Wings,ChordBand::Parabola})
        for(const auto upper:{false,true})chord_height_band(shape,upper);
    for(const auto upper:{false,true})for(unsigned kind=0;kind<4;++kind)coincident_height_caps(kind,upper);
    for(bool upper:{false,true})for(bool shell:{false,true}){
        for(unsigned kind=0;kind<4;++kind)coincident_height_caps(kind,upper,2,shell);
        for(unsigned split:{1u,3u})coincident_height_caps(0,upper,split,shell);
        coincident_height_caps(2,upper,3,shell);
    }
    for(bool shell:{false,true})for(bool upper:{false,true})for(unsigned kind:{0u,2u,3u})radial_chord_block(kind,shell,upper);
    curved_height_block(false);
    curved_height_block(true);
    curved_height_nested_blocks();
    curved_height_band(false,false);
    curved_height_band(false,true);
    curved_height_band(true,false);
    curved_height_band(true,true);
    nested_rz_host_blocks(NestedRZMaterial::Pure);
    nested_rz_host_blocks(NestedRZMaterial::Wall);
    nested_rz_host_blocks(NestedRZMaterial::Insert);
    rz_material_blocks(false);
    rz_material_blocks(true);
    radial_channel_artificial_end(0,v::Coordinates::RPhiZ);
    radial_channel_artificial_end(1,v::Coordinates::RPhiZ);
    radial_channel_artificial_end(2,v::Coordinates::RPhiZ);
    radial_channel_artificial_end(2,v::Coordinates::XYZ);
    for(unsigned boundary=0;boundary<3;++boundary)for(const bool inner:{false,true}){
        radial_hall(boundary,inner,v::Coordinates::RPhiZ,false);
        radial_hall(boundary,inner,v::Coordinates::XYZ,true);
    }
    mixed_hall(false,v::Coordinates::RPhiZ,false);
    mixed_hall(true,v::Coordinates::RPhiZ,true);
    mixed_hall(false,v::Coordinates::XYZ,true);
    mixed_hall(true,v::Coordinates::XYZ,false);
    only_axial_and_clip();
    unfitted_fine_outlet(v::Coordinates::RPhiZ,false);
    unfitted_fine_outlet(v::Coordinates::XYZ,true);
    unfitted_above_outlet(true,false);
    unfitted_above_outlet(false,false);
    unfitted_above_outlet(true,true);
    unfitted_above_outlet(false,true);
    unfitted_above_outlet(true,false,true);
    unfitted_above_outlet(false,false,true);
    std::cout<<checks<<" cylindrical axial layout checks in "
        <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<error.what()<<" after "<<checks<<" checks\n";
    return 1;
}

// 2026-12-13 13:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 11:44 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 12:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 16:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 14:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
