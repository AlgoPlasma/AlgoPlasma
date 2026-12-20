// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <set>
#include <stdexcept>

namespace geometry=algoplasma::geometry;
namespace api=algoplasma::geometry::implicit;
namespace {
unsigned checks=0;
void expect(bool value,const char* description) {
    ++checks;
    if(!value)throw std::runtime_error(description);
}
template<class T>T take(geometry::Result<T> result) {
    if(!result){
        const auto& d=result.diagnostics.front();
        throw std::runtime_error(d.code+" "+d.location+" "+d.message);
    }
    return std::move(*result.value);
}
api::AnalysisBudget construction() {
    api::AnalysisBudget budget;
    budget.maximum_nodes=1'073'741'824;
    budget.maximum_records=2'147'483'648ULL;
    budget.maximum_comparisons=536'870'912;
    budget.maximum_evaluations=33'554'432;
    budget.maximum_traces=262144;
    budget.maximum_location_calls=16'777'216;
    budget.line.maximum_refinement_steps=256;
    return budget;
}
api::AnalysisBudget inheritance() {
    auto budget=construction();
    budget.maximum_evaluations=0;
    return budget;
}
api::MaterialTopologyOptions initial() {
    api::MaterialTopologyOptions options;
    options.version="initial-ml0";
    options.geometry_version="original-signed-materials";
    options.budget=construction();
    return options;
}
api::MGCoarseningOptions step(const std::array<std::size_t,3>& ratio) {
    return {ratio,"requested-mg",inheritance(),{}};
}
api::CheckedDefinition definition(bool enclosed) {
    api::Input input;
    input.materials={{"A"},{"B"}};
    if(enclosed){
        input.functions={{{"left"},"x-.2"},{{"front"},"y-.2"},{{"floor"},"z-.2"},{{"cap"},"1.15-x-y-z"}};
        input.rules={{{"core"},{"A"},"left>0 && front>0 && floor>0 && cap>0"},
            {{"surrounding"},{"B"},"left<0 || front<0 || floor<0 || cap<0"}};
    }else{
        input.functions={{{"low"},"y-.25"},{{"high"},"y-.75"}};
        input.rules={{{"outside stripes"},{"A"},"low<0 || high>0"},{{"mid stripe"},{"B"},"low>0 && high<0"}};
    }
    return take(api::check(std::move(input)));
}
api::ImplicitTopologySnapshot build_original(bool enclosed) {
    auto grid=api::CartesianGrid3{"ml0","original grid",{},{{{"0","1","2","3","4"},{"0",".25",".75","1"},{"0","1"}}},
        {-7,9,11},false,false};
    if(enclosed)for(auto& axis:grid.edges)axis={"0",".5","1"};
    auto out=take(api::build_material_topology(definition(enclosed),grid,initial()));
    if(!out.snapshot){
        const auto& failure=out.failures.front();
        const auto& d=failure.diagnostics.front();
        throw std::runtime_error("original "+d.code+" "+d.location+" "+d.message);
    }
    return std::move(*out.snapshot);
}
api::HierarchyLevel base(bool enclosed) {
    return take(api::make_mg_base(build_original(enclosed),inheritance()));
}
template<class Build>
auto timed(const char* name,Build build) {
    const auto start=std::chrono::steady_clock::now();
    auto result=build();
    std::cout<<name<<' '<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" s\n";
    return result;
}
std::size_t count(const api::HierarchyLevel& level,geometry::FaceRole role){
    return std::count_if(level.faces().begin(),level.faces().end(),[&](const auto& face){return face.role==role;});
}
void inheritance_proof(const api::HierarchyLevel& level,const api::HierarchyLevel& before,std::size_t cancelled) {
    expect(level.consumption().evaluations==0&&level.source()&&level.source()->identity_key()==before.identity_key(),
        "one inspected step consumes actual previous level with zero original evaluations");
    expect(level.internalized_source_faces().size()==cancelled&&level.faces().size()+cancelled==before.faces().size(),
        "each source face is either retained or cancelled once");
    std::set<std::size_t> old_faces;
    for(const auto i:level.internalized_source_faces()){
        expect(old_faces.insert(i).second&&before.faces().at(i).role==geometry::FaceRole::OrdinaryChannel,
            "only actual ordinary source openings are cancelled");
    }
    for(std::size_t row=0;row<level.faces().size();++row){
        const auto& face=level.faces()[row];
        expect(face.source_face&&old_faces.insert(*face.source_face).second,"retained face links exactly one immediate source");
        const auto& original=before.faces().at(*face.source_face);
        const auto links=take(level.immediate_face_sources(row));
        expect(links.size()==1&&links.front().face_row==*face.source_face&&links.front().source_to_face_sign==1&&
            std::get<api::GeometricFaceRef>(links.front().geometry).finite_support().same_owner(original.geometry.finite_support()),
            "MG returns the same entire immediate support and direction, independently of deeper ancestry");
        expect(face.original_face==original.original_face&&face.geometry.key()==original.geometry.key()&&face.role==original.role,
            "each previous surviving face retains its own root geometry role and identity");
        for(std::size_t s=0;s<2;++s)
            expect(face.sides[s].sigma==original.sides[s].sigma&&bool(face.sides[s].fragment)==bool(original.sides[s].fragment),
                "actual oriented occurrences survive through parent binding");
    }
    std::set<std::size_t> covered_child,covered_roots;
    for(const auto& body:level.fragments()){
        std::set<std::size_t> roots;
        for(const auto& child:body.children){
            expect(child.layer.ml==before.layer().ml&&child.layer.mg==before.layer().mg&&
                covered_child.insert(child.fragment.ordinal()).second,"direct children are exactly at immediately previous layer");
            const auto* original=take(before.fragment(child.fragment));
            expect(original->material==body.material,"ordinary coarsening keeps actual material");
            for(const auto& root:original->roots)expect(roots.insert(root.fragment.ordinal()).second,"child root belongs to only one child");
        }
        for(const auto& root:body.roots)
            expect(roots.erase(root.fragment.ordinal())==1&&covered_roots.insert(root.fragment.ordinal()).second,
                "the root volume inventory is the actual union of direct sources");
        expect(roots.empty(),"all original volume supports are retained");
    }
    expect(covered_child.size()==before.fragments().size(),"every earlier fragment is owned by exactly one parent");
}
api::FragmentPointState located(const api::HierarchyLevel& level,const api::HierarchyFragmentRecord& f,
    std::array<std::string,3> coordinates) {
    const auto result=take(level.query(f.id,{api::Coordinates::XYZ,std::move(coordinates)},construction()));
    if(result.state==api::FragmentPointState::Unresolved&&!result.diagnostics.empty()){
        const auto& d=result.diagnostics.front();
        throw std::runtime_error(d.code+" "+d.location+" "+d.message);
    }
    return result.state;
}
bool has_diagnostic(const geometry::Result<api::HierarchyLevel>& result,const char* code) {
    return !result&&!result.diagnostics.empty()&&result.diagnostics.front().code==code;
}

void stripes() {
    const auto root=timed("band base",[]{return base(false);});
    expect(root.consumption().evaluations==0&&root.layer().mg==0&&root.cells().size()==12&&root.fragments().size()==12&&
        count(root,geometry::FaceRole::OrdinaryChannel)==9&&count(root,geometry::FaceRole::MaterialInterface)==8&&
        count(root,geometry::FaceRole::PhysicalExterior)==38,"real 12-cell initially published band geometry");
    api::CartesianGrid3 grid{"mg1","physical mg1",{0,1},{{{"0","2","4"},{"0",".25",".75","1"},{"0","1"}}},
        {13,-17,2},false,false};
    api::CartesianGrid3 final{"mg2","physical mg2",{0,2},{{{"0","4"},{"0","1"},{"0","1"}}},
        {-2,3,5},false,false};
    expect(has_diagnostic(api::coarsen_material_topology(root,grid,step({3,1,1})),"MG_NONDIVISIBLE"),"nondivisible axis rejected");
    auto misaligned=grid;
    misaligned.edges[0][1]="1.9";
    expect(has_diagnostic(api::coarsen_material_topology(root,misaligned,step({2,1,1})),"MG_GRID_ALIGNMENT"),"externally misaligned boundary rejected");
    expect(has_diagnostic(api::coarsen_material_topology(root,final,step({4,3,1})),"MG_LAYER_TRANSITION"),"direct skipping of a level is rejected");

    const auto level1=timed("band MG1",[&]{return take(api::coarsen_material_topology(root,grid,step({2,1,1})));});
    const auto level2=timed("band MG2",[&]{return take(api::coarsen_material_topology(level1,final,step({2,3,1})));});
    inheritance_proof(level1,root,6);
    inheritance_proof(level2,level1,3);
    expect(level1.cells().size()==6&&level1.fragments().size()==6&&count(level1,geometry::FaceRole::OrdinaryChannel)==3,
        "first anisotropic coarsening keeps the physically distinct components");
    expect(level2.cells().size()==1&&level2.fragments().size()==3&&count(level2,geometry::FaceRole::OrdinaryChannel)==0&&
        count(level2,geometry::FaceRole::MaterialInterface)==8&&count(level2,geometry::FaceRole::PhysicalExterior)==38,
        "second anisotropic step retains two disconnected A bands and actual EB/exterior pieces");
    std::size_t material_a=0;
    std::array<unsigned,3> membership{};
    for(const auto& f:level2.fragments()){
        material_a+=f.material.value=="A";
        expect(f.children.size()==2&&f.roots.size()==4,"both direct sources and four root supports are retained");
        for(std::size_t y=0;y<3;++y){
            const std::array<std::string,3> samples{"1/8","1/2","7/8"};
            const auto hit=located(level2,f,{"2",samples[y],"1/2"});
            if(hit!=api::FragmentPointState::Interior)continue;
            ++membership[y];
            expect((f.material.value=="B")== (y==1),"removed middle x seam has true local band material");
        }
    }
    expect(material_a==2&&membership==std::array<unsigned,3>{1,1,1},"same-material disconnected bands are independent");
}

void from_ml() {
    api::Input input;
    input.materials={{"A"},{"B"}};
    input.functions={{{"wall"},"x-5"}};
    input.rules={{{"inside"},{"A"},"wall<0"},{{"above"},{"B"},"wall>0"}};
    const api::CartesianGrid3 coarse{"coarse","active ml0",{},{{{"0","1","2","3","4"},{"0","1"},{"0","1"}}},
        {-7,9,11},false,false};
    const api::CartesianGrid3 fine{"fine","active ml1",{1,0},{{{"0",".5","1"},{"0",".5","1"},{"0",".5","1"}}},
        {2,-10,-20},false,false};
    const std::vector<std::array<std::int64_t,3>> covered{{-7,9,11}};
    const std::vector<api::GridCellRange> direct{{{-6,9,11},{-3,10,12}}};
    const api::StaticMLLayoutView layout{coarse,fine,{{2,-10,-20},{4,-8,-18}},{2,2,2},covered,direct};
    const auto composite=timed("two-level base",[&]{
        return take(api::build_ml_material_topology(take(api::check(std::move(input))),layout,initial()));
    });
    expect(composite.interface_pieces().size()==4&&count(composite.coarse(),geometry::FaceRole::OrdinaryChannel)==3,
        "complete ML0 includes its inherited-parent to directly resolved physical connection");
    const api::CartesianGrid3 grid{"ml-mg1","one step",{0,1},{{{"0","2","4"},{"0","1"},{"0","1"}}},
        {1,-2,8},false,false};
    const api::CartesianGrid3 final{"ml-mg2","two steps",{0,2},{{{"0","4"},{"0","1"},{"0","1"}}},
        {3,-4,9},false,false};
    const auto one=timed("two-level MG1",[&]{return take(api::coarsen_material_topology(composite.coarse(),grid,step({2,1,1})));});
    const auto two=timed("two-level MG2",[&]{return take(api::coarsen_material_topology(one,final,step({2,1,1})));});
    expect(one.consumption().evaluations==0&&two.consumption().evaluations==0&&
        one.internalized_source_faces().size()==2&&two.internalized_source_faces().size()==1,"both MG steps consume real complete geometry with zero original evaluations");
    expect(two.fragments().size()==1&&two.fragments()[0].children.size()==2&&two.fragments()[0].roots.size()==11,
        "final fragment preserves actual finest ML roots and every direct source");
    std::set<std::pair<std::string,std::size_t>> roots;
    for(const auto& original:two.fragments()[0].roots)
        expect(roots.emplace(*original.fragment.namespace_key(),original.fragment.ordinal()).second,"actual fine and coarse root namespaces remain distinct");
    expect(located(two,two.fragments()[0],{"1","1/4","1/4"})==api::FragmentPointState::Interior,
        "old coarse/fine join becomes interior only after physical MG cancellation");
}

api::CheckedDefinition cylinder_definition(bool cut){
    api::Input in;
    in.coordinates=api::Coordinates::RPhiZ;
    in.functions={{{"wall"},cut?"r-.5":"r-2"}};
    in.materials={{"A"},{"B"}};
    in.rules={{{"negative"},{"A"},"wall<0"},{{"positive"},{"B"},"wall>0"}};
    in.surfaces={{{"radial-wall"},{"wall"},geometry::MaterialId{"A"},geometry::MaterialId{"B"}}};
    return take(api::check(std::move(in)));
}
template<class Grid>
api::ImplicitTopologySnapshot cylinder_snapshot(const Grid& grid,bool cut){
    auto out=take(api::build_material_topology(cylinder_definition(cut),grid,initial()));
    if(!out.snapshot){
        const auto& d=out.failures.front().diagnostics.back();
        throw std::runtime_error(d.code+" "+d.location+" "+d.message);
    }
    return std::move(*out.snapshot);
}
api::ExactPhysicalPoint cylinder_point(api::Coordinates coordinates,const char* r,const char* phi,const char* z){
    return {coordinates,{r,phi,z}};
}
std::array<std::size_t,3> membership(const api::HierarchyLevel& level,const api::ExactPhysicalPoint& p){
    std::array<std::size_t,3> hits{};
    for(const auto& fragment:level.fragments()){
        const auto at=take(level.query(fragment.id,p));
        if(at.state==api::FragmentPointState::Interior)++hits[0];
        else if(at.state==api::FragmentPointState::Boundary)++hits[1];
        else if(at.state==api::FragmentPointState::Outside)++hits[2];
        else throw std::runtime_error("cylindrical hierarchy volume lookup is unresolved");
    }
    return hits;
}

void verify_cylindrical_step(const api::HierarchyLevel& before,const api::HierarchyLevel& after,std::size_t removed){
    expect(after.source()&&after.source()->identity_key()==before.identity_key()&&after.consumption().evaluations==0,
        "cylindrical MG links precisely its previous level with zero original evaluations");
    expect(after.faces().size()+removed==before.faces().size()&&after.internalized_source_faces().size()==removed,
        "actual cylindrical openings are either inherited or internalized once");
    std::set<std::size_t> original;
    for(const auto row:after.internalized_source_faces())
        expect(original.insert(row).second&&before.faces().at(row).role==geometry::FaceRole::OrdinaryChannel,
            "only a true ordinary opening was internalized");
    for(const auto& face:after.faces()){
        expect(face.source_face&&original.insert(*face.source_face).second,"retained finite face links one actual direct ancestor");
        const auto& source=before.faces().at(*face.source_face);
        expect(face.original_face==source.original_face&&face.role==source.role&&
            face.geometry.finite_support().same_owner(source.geometry.finite_support()),
            "retained cylindrical finite face has unchanged root owner and support");
        for(std::size_t side=0;side<2;++side){
            expect(face.sides[side].sigma==source.sides[side].sigma&&face.sides[side].fragment.has_value()==source.sides[side].fragment.has_value(),
                "periodic or material directions preserve their two actual signed occurrences");
            if(face.sides[side].fragment){
                const auto* body=take(after.fragment(*face.sides[side].fragment));
                expect(face.sides[side].layer&&face.sides[side].layer->mg==after.layer().mg&&
                    std::any_of(body->children.begin(),body->children.end(),[&](const auto& address){
                        return address.fragment==*source.sides[side].fragment;
                    }),"retained occurrence was remapped to its own actual parent");
            }
        }
    }
    std::set<std::size_t> claimed;
    for(const auto& body:after.fragments()){
        std::vector<api::ImplicitFragmentId> roots;
        for(const auto& child:body.children){
            expect(child.layer.mg==before.layer().mg&&claimed.insert(child.fragment.ordinal()).second,
                "previous body reaches exactly one parent by its actual identity");
            const auto* found=take(before.fragment(child.fragment));
            expect(found->material==body.material,"a cylindrical ordinary component merged unlike materials");
            for(const auto& root:found->roots)roots.push_back(root.fragment);
        }
        expect(roots.size()==body.roots.size(),"aggregated parent lost an actual root volume");
        for(std::size_t i=0;i<roots.size();++i)expect(roots[i]==body.roots[i].fragment,"root provenance remained stable and ordered");
    }
    expect(claimed.size()==before.fragments().size(),"actual previous cylindrical body is lacking its parent");
}
void angular_coarsening(){
    const std::vector<std::string> r{"0","1"},z{"0","1"};
    const api::CylindricalGridView fine{"cylinder0","n4",{3,0},r,z,api::FullTurnUniformSectors{4},{3,-10,7}};
    for(bool cut:{false,true}){
        const auto base=take(api::make_mg_base(cylinder_snapshot(fine,cut),inheritance()));
        const auto middle=[&]{
            const std::vector<std::string> target_r=r,target_z=z;
            const api::CylindricalGridView coarse{"cylinder1","n2",{3,1},target_r,target_z,api::FullTurnUniformSectors{2},{-8,91,1}};
            return take(api::coarsen_material_topology(base,coarse,step({1,2,1})));
        }();
        const api::CylindricalGridView coarse{"cylinder2","n1",{3,2},r,z,api::FullTurnUniformSectors{1},{5,-2,-30}};
        const auto final=take(api::coarsen_material_topology(middle,coarse,step({1,2,1})));
        const auto materials=cut?2u:1u;
        verify_cylindrical_step(base,middle,2*materials);
        verify_cylindrical_step(middle,final,materials);
        expect(middle.cells().size()==2&&middle.fragments().size()==2*materials&&final.cells().size()==1&&
            final.fragments().size()==materials&&final.cells().front().key.index==std::array<std::int64_t,3>{5,-2,-30},
            "angular MG uses independent target logical indices with actual integer nesting");
        for(const auto* level:{&middle,&final}){
            expect(level->cartesian_grid()==nullptr&&count(*level,geometry::FaceRole::MaterialInterface)==(cut?4u:0u)&&
                count(*level,geometry::FaceRole::PhysicalExterior)==(cut?20u:12u),"all original cylindrical wall and exterior finite pieces remain");
            const auto angular=level==&middle?2u:1u;
            expect(count(*level,geometry::FaceRole::OrdinaryChannel)==angular*materials,"only true target angular carriers remain");
            for(const auto coordinate:{api::Coordinates::XYZ,api::Coordinates::RPhiZ}){
                const auto axis=membership(*level,cylinder_point(coordinate,"0","0","1/2"));
                const auto seam=membership(*level,cylinder_point(coordinate,"1/4","0","1/2"));
                const auto cap=membership(*level,cylinder_point(coordinate,"0","0","0"));
                expect(seam[0]==(angular==1?1u:0u)&&seam[1]==(angular==1?0u:2u)&&
                    axis[0]==seam[0]&&axis[1]==seam[1]&&cap[0]==0&&cap[1]==angular,
                    "coarse volume excludes physical cap even where period and axis become interior");
            }
        }
        expect(membership(middle,cylinder_point(api::Coordinates::XYZ,"0","1/4","1/2"))[0]==1&&
            membership(middle,cylinder_point(api::Coordinates::XYZ,"-1/4","0","1/2"))[1]==2&&
            membership(final,cylinder_point(api::Coordinates::XYZ,"-1/4","0","1/2"))[0]==1,
            "old angular cuts become interior exactly at the step that eliminates them");
        for(const auto& face:final.faces()){
            if(face.role!=geometry::FaceRole::OrdinaryChannel)continue;
            expect(face.sides[0].fragment==face.sides[1].fragment&&face.geometry.grid_face()->fixed_index==-10&&
                face.geometry.grid_face()->grid=="cylinder0","target seam self-face retains the exact original angular carrier");
            const auto* owner=take(final.fragment(*face.sides[0].fragment));
            const auto p=cylinder_point(api::Coordinates::RPhiZ,owner->material.value=="A"?"1/4":"3/4","0","1/2");
            expect(take(face.geometry.query(p)).location==api::FacePointState::Interior&&
                take(face.outward_normals(0,p)).sigma==1&&take(face.outward_normals(1,p)).sigma==-1,
                "one actual retained seam remains queryable with both side signs");
        }
    }
}
void binary_coarsening(){
    const std::vector<float> r{.125f,.2f,.625f,.79f,.93f};
    const std::vector<double> z{.1,.2,.65,.84,1};
    const api::CylindricalBinaryGridView fine{"native-root","nonuniform",{2,0},r,z,api::FullTurnUniformSectors{6},{-4,-2,6}};
    const auto base=take(api::make_mg_base(cylinder_snapshot(fine,false),inheritance()));
    const auto middle=[&]{
        std::vector<float> parent_r{r[0],r[2],r[4]};
        std::vector<double> parent_z{z[0],z[2],z[4]};
        const api::CylindricalBinaryGridView target{"native-middle","nonuniform",{2,1},parent_r,parent_z,
            api::FullTurnUniformSectors{3},{6,-15,4}};
        auto level=take(api::coarsen_material_topology(base,target,step({2,2,2})));
        parent_r.assign(3,0);parent_z.assign(3,0);
        return level;
    }();
    const std::vector<float> final_r{r.front(),r.back()};
    const std::vector<double> final_z{z.front(),z.back()};
    const api::CylindricalBinaryGridView target{"native-last","nonuniform",{2,2},final_r,final_z,
        api::FullTurnUniformSectors{1},{-11,37,1}};
    const auto final=take(api::coarsen_material_topology(middle,target,step({2,3,2})));
    expect(middle.cells().size()==12&&middle.fragments().size()==12&&final.cells().size()==1&&
        final.fragments().size()==1&&final.fragments().front().roots.size()==96&&final.consumption().evaluations==0,
        "6→3→1 reuses non-quarter-turn frames and copied exact nonuniform binary axes");
    expect(membership(final,cylinder_point(api::Coordinates::RPhiZ,"1/5","0","1/10"))[2]==1&&
        membership(final,cylinder_point(api::Coordinates::XYZ,"0","0","1/2"))[2]==1&&
        membership(final,cylinder_point(api::Coordinates::XYZ,"1/8","0","1/2"))[1]==1&&
        membership(final,cylinder_point(api::Coordinates::RPhiZ,"5/8","0","1/2"))[0]==1,
        "annular inner wall remains real and internalized radial boundary becomes interior");
    const std::vector<float> displaced{r.front(),std::nextafter(r[2],r.back()),r.back()};
    const std::vector<double> parent_z{z[0],z[2],z[4]};
    const api::CylindricalBinaryGridView shifted{"target","shifted",{2,1},displaced,parent_z,
        api::FullTurnUniformSectors{3},{}};
    auto rejected=api::coarsen_material_topology(base,shifted,step({2,2,2}));
    expect(!rejected&&rejected.diagnostics.front().code=="MG_GRID_ALIGNMENT"&&
        rejected.diagnostics.front().location=="target/axis/0/edge/1","one binary ulp of radial misalignment is located exactly");
    rejected=api::coarsen_material_topology(base,shifted,step({2,4,2}));
    expect(!rejected&&rejected.diagnostics.front().code=="MG_NONDIVISIBLE"&&
        rejected.diagnostics.front().location=="target/axis/1","wrong integer angular nesting is diagnosed at the actual axis");
    const api::CylindricalBinaryGridView edges{"target","arbitrary arcs",{2,1},displaced,parent_z,
        api::CylindricalBinaryAngularEdges{parent_z,true},{}};
    rejected=api::coarsen_material_topology(base,edges,step({2,2,2}));
    expect(!rejected&&rejected.diagnostics.front().code=="CYLINDRICAL_ANGULAR_LAYOUT_UNSUPPORTED",
        "new angular arrangement cannot masquerade as an exact full-turn subset");
    const api::CartesianGrid3 wrong{"wrong kind","cartesian",{2,1},{{{"0","1"},{"0","1"},{"0","1"}}},{},false,false};
    rejected=api::coarsen_material_topology(base,wrong,step({2,2,2}));
    expect(!rejected&&rejected.diagnostics.front().code=="MG_GRID_KIND","mixed physical layout cannot create a guessed Cartesian parent");
}
void enclosed_cylinder(){
    api::Input in;
    in.coordinates=api::Coordinates::RPhiZ;
    in.functions={{{"shell"},"max(abs(r-.5)-.125,abs(z-.5)-.125)"}};
    in.materials={{"inside"},{"outside"}};
    in.rules={{{"core"},{"inside"},"shell<0"},{{"domain"},{"outside"},"shell>0"}};
    const auto definition=take(api::check(std::move(in)));
    const std::vector<std::string> splits{"0",".25",".5",".75","1"},extent{"0","1"};
    const api::CylindricalGridView fine{"enclosed-native","n4",{1,0},splits,splits,api::FullTurnUniformSectors{4},{}};
    auto original=take(api::build_material_topology(definition,fine,initial()));
    expect(original.snapshot.has_value(),"actual cylindrical enclosing shell snapshot needed");
    const auto base=take(api::make_mg_base(*original.snapshot,inheritance()));
    const api::CylindricalGridView target{"enclosed-parent","n1",{1,1},extent,extent,api::FullTurnUniformSectors{1},{}};
    const auto coarse=take(api::coarsen_material_topology(base,target,step({4,4,4})));
    expect(coarse.cells().size()==1&&coarse.fragments().size()==2&&coarse.consumption().evaluations==0,
        "parent preserves fully enclosed physical material even without a coarse physical exterior contact");
    const auto core=std::find_if(coarse.fragments().begin(),coarse.fragments().end(),[](const auto& f){return f.material.value=="inside";});
    expect(core!=coarse.fragments().end()&&core->roots.size()==16,"true enclosed core keeps every actual fine body");
    for(const auto face:core->faces)expect(coarse.faces()[face].role!=geometry::FaceRole::PhysicalExterior,
        "periodic seam is not a physical exterior contact of the enclosed body");
    expect(take(coarse.query(core->id,cylinder_point(api::Coordinates::XYZ,"3/10","2/5","1/2"),construction())).state==
        api::FragmentPointState::Interior,"old radial/axial plane intersection is interior to the inherited material");
    expect(take(coarse.query(core->id,cylinder_point(api::Coordinates::RPhiZ,"1/2","0","1/4"),construction())).state==
        api::FragmentPointState::Outside,"finite enclosed core does not leak into its actual surrounding material");
}
void true_axis_zero(){
    api::Input in;
    in.coordinates=api::Coordinates::RPhiZ;
    in.functions={{{"radius"},"r"}};
    in.materials={{"outside"}};
    in.rules={{{"positive"},{"outside"},"radius>0"}};
    const auto definition=take(api::check(std::move(in)));
    const std::vector<std::string> r{"0","1"},z{"0","1"};
    const api::CylindricalGridView fine{"axis-root","n4",{3,0},r,z,api::FullTurnUniformSectors{4},{-2,4,6}};
    const api::CylindricalGridView direct{"independent","n1",{3,0},r,z,api::FullTurnUniformSectors{1},{8,-4,6}};
    const api::CylindricalGridView mid{"axis-coarse","n2",{3,1},r,z,api::FullTurnUniformSectors{2},{}};
    const api::CylindricalGridView last{"axis-final","n1",{3,2},r,z,api::FullTurnUniformSectors{1},{}};
    const auto base_for=[&](const api::CylindricalGridView& view){
        const auto built=take(api::build_material_topology(definition,view,initial()));
        expect(built.snapshot.has_value(),"known original low-dimensional cylindrical axis evidence missing");
        return take(api::make_mg_base(*built.snapshot,inheritance()));
    };
    const auto base=base_for(fine),reference=base_for(direct);
    const auto first=take(api::coarsen_material_topology(base,mid,step({1,2,1})));
    const auto final=take(api::coarsen_material_topology(first,last,step({1,2,1})));
    const auto zero=cylinder_point(api::Coordinates::RPhiZ,"0","0","1/2");
    expect(membership(final,zero)==membership(reference,zero)&&membership(final,zero)[1]==1&&
        count(final,geometry::FaceRole::MaterialInterface)==0,
        "real original axis zero remains a physical low-dimensional boundary without a false EB face");
    expect(membership(final,cylinder_point(api::Coordinates::XYZ,"1/4","0","1/2"))[0]==1,
        "true low-dimensional axis does not turn the rest of the angular seam into a material boundary");
}
void cylinder_steps(){angular_coarsening();binary_coarsening();enclosed_cylinder();true_axis_zero();}
}

int main(int argc,char** argv)try{
    if(argc>1&&std::string(argv[1])=="ml")from_ml();
    else if(argc>1&&std::string(argv[1])=="cylindrical-steps")cylinder_steps();
    else if(argc>1)throw std::runtime_error("unknown MG case");
    else stripes();
    std::cout<<checks<<" MG checks passed\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<error.what()<<'\n';
    return 1;
}

// 2026-12-03 00:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
