// SPDX-License-Identifier: GPL-3.0-only
#include "topology_cases.hpp"
#include "topology_detail.hpp"
#include <cmath>
#include <iostream>
#include <set>
using namespace algoplasma::geometry;
using namespace topology_cases;
namespace {
int checks=0;
void check(bool yes,const std::string& message){++checks;if(!yes)throw std::runtime_error(message);}
template<class T> void rejects(const Result<T>& r,const std::string& code) {
    check(!r,"failure expected: "+code);check(!r.value,"failure has no snapshot");check(!r.diagnostics.empty(),"diagnostic required");
    check(r.diagnostics[0].code==code,"expected "+code+", got "+r.diagnostics[0].code);check(!r.diagnostics[0].location.empty(),"diagnostic has location");
}
TopologySnapshot build(DefinitionInput d,BuildRequest r=grid()){return take(build_topology(take(prepare_geometry(std::move(d))),r));}
void summary(const std::string& name,const TopologyView& g) {
    std::cout<<name<<": cells="<<g.cells().size()<<" fragments="<<g.fragments().size()<<" faces="<<g.faces().size()<<" incidences="<<g.incidences().size()<<" convex="<<g.statistics().convex_pieces<<"\n";
    check(take(validate_topology(g)),"published invariants");
}

void faces(const std::string& examples) {
    auto scoped=build(take(read_json_file(examples+"/three_materials.json")),grid({"-1","1"},{"-1","1"}));summary("scoped-three-material",scoped);
    check(scoped.fragments().size()==3&&roles(scoped,FaceRole::MaterialInterface)==3,"scoped three-material adjacency");
    check(scoped.statistics().convex_pieces==4,"hidden y continuation remains auxiliary");
    auto aligned=build(cut(),grid({"0","1/2","1"},{"0","1"}));summary("grid-aligned",aligned);
    check(aligned.fragments().size()==2&&roles(aligned,FaceRole::MaterialInterface)==1,"grid-aligned interface exactly once");
    check(roles(aligned,FaceRole::OrdinaryChannel)==0,"grid-aligned material interface is not ordinary");
    auto apert=build(apertures(),grid({"0","1","2"},{"0","3"}));summary("two-apertures",apert);
    check(apert.fragments().size()==4&&apert.faces().size()==11&&apert.incidences().size()==16,"two-cell analytic totals 4/11/16");
    std::vector<std::pair<Exact,Exact>> intervals;unsigned solid=0;
    for(const auto& f:apert.faces())if(f.role==FaceRole::OrdinaryChannel) {
        check(f.supports.size()==1,"each aperture has one support interval");const auto& s=TopologyAccess::faces(apert)[f.supports[0]];
        check(s.first.x()==1&&s.second.x()==1,"canonical shared x=1 support");
        if(f.sides[0].material.value=="fluid")intervals.emplace_back(s.first.y(),s.second.y());else ++solid;
    }
    std::sort(intervals.begin(),intervals.end());check(intervals==std::vector<std::pair<Exact,Exact>>{{0,1},{2,3}},"two independent fluid openings at exact intervals");
    check(solid==1,"one solid shared channel");
    auto dual=build(double_interface(),grid({"0","2"},{"0","3"}));summary("same-cell-two-interfaces",dual);
    check(dual.fragments().size()==3&&dual.faces().size()==10&&dual.incidences().size()==14,"same-cell analytic totals 3/10/14");
    unsigned ab=0,ac=0,bc=0;
    for(const auto& f:dual.faces())if(f.role==FaceRole::MaterialInterface) {
        std::set<std::string> pair{f.sides[0].material.value,f.sides[1].material.value};
        if(pair==std::set<std::string>{"A","B"})++ab;
        if(pair==std::set<std::string>{"A","C"}){++ac;check(f.supports.size()==3,"left C boundary has three smooth support pieces");}
        if(pair==std::set<std::string>{"B","C"}){++bc;check(f.supports.size()==3,"right C boundary has three smooth support pieces");}
    }
    check(ab==2&&ac==1&&bc==1,"two AB interfaces and one multi-support interface to each side of C");
    auto tags=build(segmented());summary("condition-segments",tags);
    check(tags.fragments().size()==2&&roles(tags,FaceRole::MaterialInterface)==2,"condition segmentation preserves body connectivity");
    std::set<std::string> labels;for(const auto& f:tags.faces())if(f.role==FaceRole::MaterialInterface)labels.insert(f.surfaces[0].value);
    check(labels==std::set<std::string>{"lower_wall","upper_wall"},"condition labels remain distinct");
    auto reverse=build(segmented(true));summary("opposite-effective-directions",reverse);
    check(reverse.fragments().size()==2&&roles(reverse,FaceRole::MaterialInterface)==2,"opposite canonical directions do not merge despite equal tags/materials");
    std::set<std::string> negative_materials;for(const auto& f:reverse.faces())if(f.role==FaceRole::MaterialInterface)negative_materials.insert(f.sides[0].material.value);
    check(negative_materials.size()==2,"both effective negative-side choices are retained");
}
void connectivity() {
    auto g=build(rectangle("9/10","11/10","0","1"),grid({"0","2"},{"0","1","2"}));summary("local-global-road",g);
    check(g.cells()[0].fragments.size()==3&&g.cells()[1].fragments.size()==1,"bottom has two fluid branches plus solid, top one fluid");
    check(take(material_components(g,{"fluid"})).count==1,"top row reconnects global material");
    check(take(material_components(g,{"fluid"},std::vector<std::size_t>{0})).count==2,"restricted bottom query cannot leave its scope");
    auto point=build(point_contact());summary("point-contact",point);
    check(point.fragments().size()==4,"opposite open quadrants do not connect at a point");
    check(take(material_components(point,{"fluid"})).count==2,"point contact is not an ordinary channel");
    bool center=false;for(const auto& f:point.features())if(f.kind==FeatureKind::Vertex&&TopologyAccess::features(point)[f.support].points[0]==Point2(q("1/2"),q("1/2"))) {
        center=true;check(f.fragments.size()==4,"point feature retains all four incident volume branches");
    }check(center,"contact point is queryable");
    auto narrow=rectangle("2/5","3/5","0","99999999999999999999/100000000000000000000");auto thin=build(narrow);summary("positive-1e-20-gap",thin);
    check(thin.fragments().size()==2,"positive rational gap keeps exterior fluid connected");
    bool gap=false;for(const auto& p:TopologyAccess::volumes(thin))if(p.region.material.value=="fluid"&&p.interior.y()>1-q("1e-20"))gap=true;
    check(gap,"positive-width channel has retained exact support");
    auto zero=build(rectangle("2/5","3/5","0","1"));summary("zero-gap",zero);check(zero.fragments().size()==3,"zero gap separates two fluid branches");
    for(auto& source:narrow.sources)if(source.operation==Operation::Affine) {
        for(auto& a:source.coefficients)a=exact_string(q(a)*q("1e-40"));source.offset=exact_string(q(source.offset)*q("1e-40"));
    }
    std::reverse(narrow.sources.begin(),narrow.sources.end());std::reverse(narrow.partition.begin(),narrow.partition.end());std::reverse(narrow.regions.begin(),narrow.regions.end());
    check(build(narrow).semantic_signature()==thin.semantic_signature(),"positive scaling and declaration order preserve exact semantic signature");
}
void rz_case() {
    auto r=build(rz(uniform()),grid({"0","1","2"},{"0","1","2"}));summary("RZ-axis",r);
    check(r.geometry_kind()==GeometryKind::FullRevolutionRZ,"explicit rotating-control-volume kind");
    check(r.fragments().size()==4&&r.faces().size()==10,"axis removes two finite faces from 2x2 Cartesian count");
    check(roles(r,FaceRole::OrdinaryChannel)==4&&roles(r,FaceRole::PhysicalExterior)==6,"axis is neither channel nor physical exterior");
    check(std::count_if(r.features().begin(),r.features().end(),[](const auto& f){return f.kind==FeatureKind::Axis;})==2,"two axis features");
    auto cart=build(rectangle());auto rzcut=build(rz(rectangle()));check(rzcut.fragments().size()==cart.fragments().size()&&rzcut.faces().size()==cart.faces().size()-1,"same r-z cut topology, axis has zero physical face");
    rejects(build_topology(take(prepare_geometry(rz(uniform(),false))),grid()),"TOPOLOGY_CAPABILITY");
}
void local() {
    auto formal=build(rectangle());auto signature=formal.semantic_signature();SubdivisionRequest request{formal.version(),{2,2},{}};
    auto first=take(subdivide(formal,0,request));summary("local-island-2x2",first);
    check(first.purpose()==TopologyPurpose::IntegrationSubdivision&&first.cells().size()==4,"integration identity and exact nested blocks");
    check(first.fragments().size()==8&&first.faces().size()==20,"four quarter island cells, each two branches");
    check(first.root_cell()==formal.cells()[0].id&&!first.path().empty(),"root and path are explicit");
    for(std::size_t f=0;f<first.fragments().size();++f) {
        const auto& p=first.fragment_parents()[f];check(p.parent==p.root,"first-level parent is formal root");
        auto found=std::find_if(formal.fragments().begin(),formal.fragments().end(),[&](const auto& r){return r.id==p.root;});
        check(found!=formal.fragments().end()&&found->material==first.fragments()[f].material,"correct unique formal fragment parent");
    }
    unsigned seams=0,physical=0;for(const auto& p:first.face_parents()) {
        if(p.origin==FaceOrigin::ArtificialSeam){++seams;check(!p.root&&!p.parent,"new artificial seam has no fictitious formal face");}
        else {++physical;check(p.parent&&p.root&&p.parent_support&&p.root_support,"physical support has full parent and root restriction");}
    }
    // Each outer side has 3 inherited primitive intervals; the midpoint splits the middle
    // interval, giving 4*4 exterior pieces, plus 8 island pieces and 8 artificial pieces.
    std::cout<<"local-support-provenance: artificial="<<seams<<" physical="<<physical<<"\n";
    check(seams==8&&physical==24,"eight artificial and twenty-four physical restricted support pieces");
    SubdivisionRequest again{first.version(),{2,2},{}};auto second=take(subdivide(first,0,again));summary("recursive-local",second);
    check(second.root_cell()==formal.cells()[0].id&&second.path()!=first.path(),"recursive path extends with same root");
    for(const auto& p:second.fragment_parents())check(std::any_of(first.fragments().begin(),first.fragments().end(),[&](const auto& f){return f.id==p.parent;}),"direct parent belongs to immediate graph");
    unsigned existing=0,inherited=0;for(const auto& f:second.faces())for(const auto& side:f.sides)existing+=side.kind==SideKind::ExistingEntity;
    for(const auto& p:second.face_parents())inherited+=p.origin==FaceOrigin::InheritedArtificialSeam;
    check(existing>0&&inherited>0,"recursive block boundary references existing entities and inherited artificial seams");
    unsigned second_physical=0,second_new=0;
    for(std::size_t p=0;p<second.face_parents().size();++p) {
        const auto& m=second.face_parents()[p];
        if(m.origin==FaceOrigin::ArtificialSeam)++second_new;
        if(m.root) {
            ++second_physical;const auto& source=TopologyAccess::faces(formal)[*m.root_support];
            const auto& child=TopologyAccess::faces(second)[p];ExactKernel::Segment_2 segment(source.first,source.second);
            check(segment.has_on(child.first)&&segment.has_on(child.second),"recursive support is exactly contained in formal root segment");
            const auto& direct=first.face_parents()[*m.parent_support];
            check(m.root==direct.root&&m.root_support==direct.root_support,"recursive root FaceId and support index compose directly");
            check(m.root_direction==m.parent_direction*direct.root_direction,"recursive support direction signs compose");
        }
    }
    check(second_physical==6&&inherited==4&&second_new==2,"recursive quarter has six physical, four inherited and two new seam supports");
    check(formal.semantic_signature()==signature,"formal graph unchanged by both subdivision levels");
    auto aligned=build(cut());auto aligned_local=take(subdivide(aligned,0,{aligned.version(),{2,2},{}}));summary("aligned-local",aligned_local);
    check(aligned_local.fragments().size()==4&&roles(aligned_local,FaceRole::MaterialInterface)==2,"true interface on subdivision line retained in both rows");
    check(roles(aligned_local,FaceRole::OrdinaryChannel)==2,"only horizontal artificial channels exist");
    auto u=build(rectangle("3/4","5/4","3/4","2"),grid({"0","2"},{"0","2"}));auto ul=take(subdivide(u,0,{u.version(),{1,2},{}}));summary("U-shape-local",ul);
    unsigned upper_fluid=0;std::set<std::string> parents;for(auto f:ul.cells()[1].fragments)if(ul.fragments()[f].material.value=="fluid"){++upper_fluid;parents.insert(ul.fragment_parents()[f].parent.value);}
    check(upper_fluid==2&&parents.size()==1,"one U parent legitimately splits into two upper local branches");
    auto plain=build(uniform());auto thirds=take(subdivide(plain,0,{plain.version(),{3,1},{}}));summary("integer-3x1",thirds);
    check(thirds.fragments().size()==3&&thirds.faces().size()==10,"integer refinement is not hard-coded to two");
    const auto& boxes=TopologyAccess::boxes(thirds);check(boxes[0].x1==q("1/3")&&boxes[1].x1==q("2/3"),"thirds are exactly nested rational coordinates");
    rejects(subdivide(formal,0,{"stale",{2,2},{}}),"STALE_PARENT");rejects(subdivide(formal,9,request),"NEED_SOURCE_DATA");
    rejects(subdivide(formal,0,{formal.version(),{0,2},{}}),"INVALID_SUBDIVISION");rejects(subdivide(formal,0,{formal.version(),{1,1},{}}),"INVALID_SUBDIVISION");
}

void threads() {
    std::optional<std::string> original;
    for(unsigned n:{1u,2u,4u})for(bool reverse:{false,true}) {
        auto r=benchmark_grid(8,n);r.reverse_cell_order=reverse;auto g=build(apertures(),r);summary("threads-"+std::to_string(n)+(reverse?"-reverse":"-forward"),g);
        if(original)check(*original==g.semantic_signature(),"full exact semantics identical across threads/task order");else original=g.semantic_signature();
        check(take(material_components(g,{"fluid"})).count==1&&take(material_components(g,{"solid"})).count==1,"parallel result retains analytic material components");
    }
}
}
int main(int argc, char** argv) try {
    if (argc == 2 && std::string(argv[1]) == "threads") {
        threads();
    } else {
        if (argc != 2) throw std::runtime_error("expected fixtures or threads");
        faces(argv[1]);
        connectivity();
        rz_case();
        local();
    }
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 15:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:31 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
