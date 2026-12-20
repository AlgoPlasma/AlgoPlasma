// SPDX-License-Identifier: GPL-3.0-only
#include "hall_channel/hall_geometry.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include "boundary_preparation_detail.hpp"
#include "cylindrical_active_material_faces.hpp"
#include "cylindrical_grid_detail.hpp"
#include "cylindrical_ml_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include "hierarchy_ml_detail.hpp"
#include <algorithm>
#include <cmath>
#include <future>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <type_traits>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
namespace {
using Index=std::array<std::int64_t,3>;
using Shape=std::array<std::size_t,3>;
const std::array<Index,3> origin{{{-9,71,-13},{31,-20,8},{-50,14,-23}}};
const std::array<Shape,2> ratios{{{6,2,2},{1,2,2}}};
std::size_t checks=0;
void expect(bool yes,const char* what){++checks;if(!yes)throw std::runtime_error(what);}
template<class T>T take(g::Result<T> result){
    if(!result){const auto& e=result.diagnostics.front();throw std::runtime_error(e.code+" "+e.location+" "+e.message);}
    return std::move(*result.value);
}
v::MaterialTopologyOptions options(){
    v::MaterialTopologyOptions out;
    out.geometry_version="Hall original";out.version="three physical levels";
    out.budget.maximum_nodes=out.budget.maximum_comparisons=1<<21;
    out.budget.maximum_records=1<<24;
    out.budget.maximum_evaluations=12000;
    return out;
}
void outer_join(const d::CylindricalMLParentChain& chain,const v::MaterialTopologyOptions& run,d::AnalysisWork& work,
    unsigned base,bool coincident,std::size_t fine_atoms){
    const auto joined=take(d::build_cylindrical_ml_outer_join_with_work(chain,run,work));
    expect(joined&&joined->active.interface_pieces().size()==fine_atoms&&bool(joined->second_proof)==coincident,
        "there is one actual outer connection with complete finite support from both active ends");
    const auto& active=joined->active;
    expect(active.coarse().identity_key()==chain.active.sources[0]->identity_key()&&
        active.fine().identity_key()==chain.active.sources[coincident?2:1]->identity_key(),
        "coarse and ultimate fine endpoints are the actual original live windows");
    std::size_t walls=0;
    std::vector<unsigned> descendant(joined->first_proof.interface_pieces().size(),0);
    for(std::size_t i=0;i<active.interface_pieces().size();++i){
        const auto& face=active.interface_pieces()[i];
        const auto& lo=face.sides[0];const auto& hi=face.sides[1];
        const auto* left=take(active.coarse().fragment(lo.fragment));const auto* right=take(active.fine().fragment(hi.fragment));
        expect(lo.volume.scope().cell.layer.ml==base&&hi.volume.scope().cell.layer.ml==base+(coincident?2u:1u)&&
            take(active.opposite(i,lo.fragment))==hi.fragment&&take(active.opposite(i,hi.fragment))==lo.fragment,
            "both directions expose the real coarse and ultimate fine fragments on each atom");
        const bool eb=face.role==g::FaceRole::MaterialInterface;
        walls+=eb;
        expect(eb==(left->material!=right->material)&&lo.sigma==-hi.sigma&&lo.donor_grid_sigma==-hi.donor_grid_sigma,
            "each physical piece keeps the required matched real-wall or ordinary role and incidence");
        const auto owner=coincident?2:1;
        const auto sector=hi.volume.scope().cell.index[1]-origin[owner][1];
        const auto phi=std::to_string(157*(2*sector+1))+"/"+std::to_string(50*chain.active.hosts[owner]->shape[1]);
        bool found=false;
        for(const char* r:{"7/800","21/800","31/800","37/800","11/200","13/200"}){
            const v::ExactPhysicalPoint p{v::Coordinates::RPhiZ,{r,phi,"1/40"}};
            if(take(face.geometry.query(p,run.budget)).location!=v::FacePointState::Interior)continue;
            found=true;
            for(const auto& side:face.sides){
                const auto fit=take(side.donor.face().query(p,run.budget));
                expect(std::any_of(fit.pieces.begin(),fit.pieces.end(),[&](const auto& occurrence){
                    return occurrence.piece.same_object(side.donor);
                }),"an actual open atom lies in its exact original donor piece on both sides");
            }
            const auto n=take(face.outward_normals(0,p));
            expect(n.finite_normals.size()==1&&n.finite_normals.front().normal.exact_ray==v::ExactVector3{{"0","0","-1"}},
                "the actual direct upper region has the same downward outward ray on each finite portion");
            break;
        }
        expect(found,"an independent strict physical point resolves every actual finite tile");
        if(coincident){
            const auto before=joined->middle_pieces.at(i);
            const auto& first=joined->first_proof.interface_pieces()[before];
            const auto& second=joined->second_proof->interface_pieces()[i];
            ++descendant[before];
            expect(first.sides[1].donor.same_object(second.sides[0].donor)&&first.sides[1].occurrence!=second.sides[0].occurrence&&
                first.sides[1].sigma==-second.sides[0].sigma&&first.role==second.role&&second.role==face.role&&
                face.geometry.finite_support().same_owner(second.geometry.finite_support()),
                "both adjacent proofs retain the same actual intermediate finite owner and the opposite original middle incidences");
        }
    }
    expect(walls==2*fine_atoms/3,"the closed outlet caps occupy exactly the two wall-side bands");
    if(coincident)expect(std::all_of(descendant.begin(),descendant.end(),[](auto n){return n==2;}),
        "the two child atoms partition each true intermediate piece completely");
    if(coincident&&base==3&&fine_atoms==96){
        const auto independent=take(d::build_cylindrical_ml_outer_join_with_work(chain,run,work));
        d::AnalysisScope scope(work);
        bool rejected=false;
        try{
            (void)d::compose_cylindrical_ml_window_proofs(joined->first_proof,*independent->second_proof,run.limits,work);
        }catch(const d::Failure& e){rejected=e.diagnostic.code=="CYLINDRICAL_ML_PROOF_CHAIN";}
        expect(rejected,"identically indexed independently rebuilt proof windows cannot substitute for the actual shared middle owner");
    }
}
v::CheckedDefinition hall(v::Coordinates coords,bool invert,bool binary=false,const char* outlet=nullptr){
    v::Input input;
    input.coordinates=coords;
    input.parameters=binary?std::vector<v::Parameter>{{"a",".75"},{"b",".25"},{"c",outlet?outlet:".5"},{"R","1"}}:
        hall_channel::parameters();
    const auto original=hall_channel::expression(coords);
    input.functions={{{"F"},invert?"-("+original+")":original}};
    input.materials={{"plasma"},{"wall"}};
    input.rules={{{"gas"},{"plasma"},invert?"F>0":"F<0"},{{"solid"},{"wall"},invert?"F<0":"F>0"}};
    return take(v::check(input));
}
std::vector<v::FineCellPresence> inventory(std::size_t level,Shape shape,d::CylindricalMLBand band,bool ghosts,unsigned axis=2){
    std::vector<v::FineCellPresence> out;
    for(std::size_t a=0;a<shape[0];++a)for(std::size_t b=0;b<shape[1];++b)for(std::size_t c=0;c<shape[2];++c){
        const auto k=Shape{a,b,c}[axis];
        const bool valid=band.lower<=k&&k<band.upper;
        if(valid||ghosts)out.push_back({{origin[level][0]+static_cast<std::int64_t>(a),origin[level][1]+static_cast<std::int64_t>(b),
            origin[level][2]+static_cast<std::int64_t>(c)},valid});
    }
    return out;
}
struct Layout {
    std::vector<std::string> cr{"0",".070"},fr{"0",".0175",".035",".0425",".050",".060",".070"};
    std::array<std::vector<std::string>,3> z{{{"0",".025",".070"},{"0",".0125",".025",".0475",".070"},
        {"0",".00625",".0125",".01875",".025",".03625",".0475",".05875",".070"}}};
    std::array<v::CylindricalGridView,3> views(unsigned base,bool ghosts)const{
        return {{{"Hall hosts","0",{base,0},cr,z[0],v::FullTurnUniformSectors{4},origin[0]},
            {"Hall hosts","1",{base+1,0},fr,z[1],v::FullTurnUniformSectors{8},origin[1],ghosts},
            {"Hall hosts","2",{base+2,0},fr,z[2],v::FullTurnUniformSectors{16},origin[2],ghosts}}};
    }
};

void windows(v::Coordinates coords,unsigned base,bool coincident,bool full,bool ghosts){
    const auto input=hall(coords,ghosts);
    auto run=options();
    d::AnalysisWork work{run.budget,{}};
    const d::CylindricalMLBand deepest{coincident?2u:0u,full||coincident?4u:2u};
    auto mid=inventory(1,{6,8,4},{0,2},ghosts),leaf=inventory(2,{6,16,8},deepest,ghosts);
    if(ghosts){std::reverse(mid.begin(),mid.end());std::reverse(leaf.begin(),leaf.end());}
    const std::array<v::CylindricalMLCoverageView,2> coverage{{{ratios[0],mid},{ratios[1],leaf}}};
    auto active=take(d::build_cylindrical_ml_active_windows_with_work(input,Layout{}.views(base,ghosts),coverage,run,work));
    expect(active.effective[0].upper==2&&active.effective[1].upper==2&&active.effective[2].lower==deepest.lower&&
        active.effective[2].upper==deepest.upper&&active.ratios==ratios,"complete nested effective parent bands are certified");
    const std::array<std::size_t,3> n{4,full?0u:48u,full?384u:192u};
    const std::array<std::size_t,3> low{1,coincident?0u:full?2u:1u,deepest.lower};
    for(std::size_t i=0;i<active.sources.size();++i){
        expect(active.direct[i].lower==low[i]&&bool(active.sources[i])==bool(n[i]),"only each nonempty actual window is published");
        if(!active.sources[i])continue;
        const auto& src=*active.sources[i];
        expect(src.cells().size()==n[i]&&src.fragments().size()==n[i],"actual active Hall cells all have their real material volume");
        for(const auto& cell:src.cells())expect(cell.cell.layer.ml==base+i&&cell.cell.index[2]>=origin[i][2]+static_cast<std::int64_t>(low[i])&&
            cell.cell.index[2]<origin[i][2]+static_cast<std::int64_t>(active.direct[i].upper),"origins and physical activity remain tied to the live owner");
        for(const auto& frag:src.fragments()){
            expect(frag.volume.scope().cell.layer.ml==base+i,"no proof or ghost is substituted for an active source volume");
            for(std::size_t j=0;j<active.sources.size();++j)if(j!=i&&active.sources[j])
                expect(!active.sources[j]->fragment(frag.id),"raw body IDs do not alias another actual level with the same host name");
        }
    }
    const auto chain=take(d::build_cylindrical_ml_parent_chain_with_work(std::move(active),run,work));
    expect(chain.middle&&chain.coarse&&chain.middle->coarse().cells().size()==96&&chain.coarse->cells.size()==8&&
        chain.coarse->fragments.size()==16&&chain.coarse->source&&chain.coarse->source->identity_key()==chain.middle->coarse().identity_key(),
        "logical ML0 inherits already constructed immediate physical ML1 bodies");
    if(full)expect(!chain.middle->connection(),"whole effective middle coverage requires no material analysis or active interface on ML1");
    else expect(chain.middle->connection()&&chain.middle->connection()->interface_pieces().size()==96&&
        std::all_of(chain.middle->connection()->interface_pieces().begin(),chain.middle->connection()->interface_pieces().end(),
            [](const auto& piece){return piece.role==g::FaceRole::OrdinaryChannel;}),
        "the middle parent assembly uses a true same-material face proof across its active axial join");
    std::set<std::pair<unsigned,std::size_t>> roots;
    std::set<std::size_t> children;
    std::size_t inherited=0;
    for(const auto& fragment:chain.coarse->fragments){
        const auto& cell=chain.coarse->cells[fragment.cell];
        expect(cell.key.layer.ml==base,"top parent IDs retain the actual shifted physical level");
        if(cell.covered){
            ++inherited;
            expect(fragment.children.size()==8&&fragment.roots.size()==(full?32u:20u),"every parent preserves eight immediate children and all actual leaves");
        }else expect(fragment.children.empty()&&fragment.roots.size()==1,"a direct ML0 body has its root without invented fine children");
        unsigned inherited_children=0;
        for(const auto& child:fragment.children){
            const auto* local=take(chain.middle->coarse().fragment(child.fragment));
            expect(child.layer.ml==base+1&&children.insert(child.fragment.ordinal()).second&&
                chain.middle_parents[child.fragment.ordinal()]==fragment.id&&local->material==fragment.material,
                "each actual immediate ML1 body has a unique correct top parent and a reverse lookup");
            if(!local->children.empty()){
                ++inherited_children;
                expect(local->children.size()==4&&local->roots.size()==4&&
                    std::all_of(local->children.begin(),local->children.end(),[&](const auto& i){return i.layer.ml==base+2;}),
                    "the middle inherited body refers to four actual ML2 children before root flattening");
            }else expect(local->roots.size()==1,"a direct middle body retains exactly its own original root");
        }
        if(cell.covered)expect(inherited_children==(full?8u:4u),"the intermediate direct and inherited halves survive in each parent");
        std::set<bool> wall_sides;
        for(const auto& root:fragment.roots){
            const auto& physical=root.volume.scope().cell;
            const auto layer=physical.layer.ml-base;
            expect(layer<chain.active.sources.size()&&chain.active.sources[layer]&&
                chain.active.sources[layer]->fragment(root.fragment)&&roots.insert({layer,root.fragment.ordinal()}).second,
                "each root is one real active volume and occurs in only one highest parent");
            if(fragment.material.value=="wall")wall_sides.insert(physical.index[0]-origin[layer][0]<2);
        }
        if(fragment.material.value=="wall")expect(wall_sides.size()==1,"inner and outer same-name walls remain distinct physical components");
    }
    expect(inherited==12&&children.size()==96&&roots.size()==n[0]+n[1]+n[2],"parent chains cover all original active leaves exactly once");
    outer_join(chain,run,work,base,coincident||full,coincident||full?96:48);
}
void errors(){
    const auto input=hall(v::Coordinates::RPhiZ,false);
    const auto run=options();
    const Layout layout;
    const auto actual=layout.views(3,true);
    const auto mid=inventory(1,{6,8,4},{0,2},true);
    auto leaf=inventory(2,{6,16,8},{4,6},true);
    const std::array<v::CylindricalMLCoverageView,2> coverage{{{ratios[0],mid},{ratios[1],leaf}}};
    const auto reject=[&](const auto& input_views,v::AnalysisBudget budget,const char* code){
        d::AnalysisWork work{budget,{}};
        const auto result=d::build_cylindrical_ml_active_windows_with_work(input,input_views,coverage,run,work);
        expect(!result&&result.diagnostics.front().code==code&&!result.diagnostics.front().location.empty(),
            "unsupported validity or exhausted budget fails with an actual diagnostic");
    };
    reject(actual,run.budget,"CYLINDRICAL_ML_CHILD_SCOPE");
    leaf=inventory(2,{6,16,8},{0,2},true);
    leaf.front().effective=false;
    reject(actual,run.budget,"CYLINDRICAL_ML_PARTIAL_COVERAGE");
    leaf.front().effective=true;
    auto tiny=run.budget;tiny.maximum_records=10;
    reject(actual,tiny,"ANALYSIS_RECORD_BUDGET");
    d::AnalysisWork retry{run.budget,{}};
    expect(d::build_cylindrical_ml_active_windows_with_work(input,actual,coverage,run,retry).value.has_value(),"fresh work retries the same caller input successfully");
}
void binary(){
    const auto input=hall(v::Coordinates::XYZ,true,true);
    const std::vector<double> cr{0,1},fr{0,.125,.25,.5,.75,.875,1},cz{0,.5,1},mz{0,.25,.5,.75,1},
        fz{0,.125,.25,.375,.5,.625,.75,.875,1};
    const std::array<v::CylindricalBinaryGridView,3> views{{{"binary","0",{4,0},cr,cz,v::FullTurnUniformSectors{4},origin[0]},
        {"binary","1",{5,0},fr,mz,v::FullTurnUniformSectors{8},origin[1],true},
        {"binary","2",{6,0},fr,fz,v::FullTurnUniformSectors{16},origin[2],true}}};
    const auto mid=inventory(1,{6,8,4},{0,2},true),leaf=inventory(2,{6,16,8},{2,4},true);
    const std::array<v::CylindricalMLCoverageView,2> coverage{{{ratios[0],mid},{ratios[1],leaf}}};
    const auto run=options();d::AnalysisWork work{run.budget,{}};
    const auto actual=take(d::build_cylindrical_ml_active_windows_with_work(input,views,coverage,run,work));
    expect(actual.hosts[2]->axial_edges[4]==d::Rational(1)/d::Rational(2)&&actual.sources[2]&&
        actual.sources[2]->fragments().size()==192&&actual.sources[1]&&actual.sources[1]->fragments().size()==48,
        "exact binary host views preserve activity and the original crossing plane");
    const std::vector<v::CylindricalBinaryGridView> list(views.begin(),views.end());
    const std::vector<v::CylindricalMLCoverageView> valid(coverage.begin(),coverage.end());
    const auto published=take(v::build_ml_material_topology(input,list,valid,run));
    expect(published.interface_pieces().size()==192&&take(published.level(6))->fragments().size()==192&&
        std::count_if(published.interface_pieces().begin(),published.interface_pieces().end(),[](const auto& patch){
            return patch.sides[0].active.layer.ml==4&&patch.sides[1].active.layer.ml==6&&patch.intermediate.has_value();
        })==96,"the public binary list owns its true coincident outlet and middle provenance");
}
void two_walls_in_one_cell(bool full){
    const auto input=hall(v::Coordinates::RPhiZ,false);
    const auto run=options();
    Layout support;
    support.fr=support.cr;
    const auto views=support.views(7,true);
    const auto mid=inventory(1,{1,8,4},{0,2},true),leaf=inventory(2,{1,16,8},{full?0u:2u,4},true);
    const std::array<v::CylindricalMLCoverageView,2> coverage{{{{1,2,2},mid},{{1,2,2},leaf}}};
    d::AnalysisWork work{run.budget,{}};
    auto active=take(d::build_cylindrical_ml_active_windows_with_work(input,views,coverage,run,work));
    if(!full){
        auto tiny=run.budget;tiny.maximum_nodes=1;
        d::AnalysisWork limited{tiny,{}};
        const auto rejected=d::build_cylindrical_ml_parent_chain_with_work(active,run,limited);
        expect(!rejected&&limited.failure&&rejected.diagnostics.front().code=="ANALYSIS_NODE_BUDGET",
            "the parent assembly cannot publish a partial hierarchy on exhaustion");
    }
    const auto chain=take(d::build_cylindrical_ml_parent_chain_with_work(std::move(active),run,work));
    expect(chain.middle&&(!full?chain.active.sources[1]&&chain.active.sources[1]->fragments().size()==24:!chain.active.sources[1])&&
        chain.active.sources[2]->fragments().size()==(full?192u:96u)&&
        chain.coarse->fragments.size()==16,"both actual walls coexist as separate fragments even in the same radial host cell");
    unsigned walls=0;
    for(const auto& parent:chain.coarse->fragments){
        if(parent.material.value!="wall")continue;
        ++walls;
        expect(parent.children.size()==4&&parent.roots.size()==(full?16u:10u),"each separated wall has its own four immediate bodies and all active roots");
        std::set<bool> sides;
        for(const auto& root:parent.roots){
            const auto& cell=root.volume.scope().cell;
            const auto layer=cell.layer.ml-7;
            const auto& host=*chain.active.hosts[layer];
            const auto j=cell.index[1]-origin[layer][1],k=cell.index[2]-origin[layer][2];
            const auto phi=std::to_string(157*(2*j+1))+"/"+std::to_string(50*host.shape[1]);
            const auto height=d::text((host.axial_edges[k]+host.axial_edges[k+1])/2);
            const v::ExactPhysicalPoint left{v::Coordinates::RPhiZ,{"1/50",phi,height}},right{v::Coordinates::RPhiZ,{"3/50",phi,height}};
            const auto in=[&](const auto& p){return take(root.volume.query(p,run.budget)).state==v::FragmentPointState::Interior;};
            const auto a=in(left),b=in(right);
            expect(a!=b,"actual bounded source volume occupies exactly one wall inside its shared real host cell");
            sides.insert(a);
        }
        expect(sides.size()==1,"an inherited wall never joins its different same-material sibling in the same cell");
    }
    expect(walls==8,"both distinct wall branches in each of four true covered parent sectors remain traceable");
    outer_join(chain,run,work,7,true,48);
}
void source_identity(){
    const auto original=hall(v::Coordinates::RPhiZ,false);
    const auto changed=hall(v::Coordinates::RPhiZ,true);
    const auto run=options();
    const Layout layout;
    const auto views=layout.views(3,true);
    const auto mid=inventory(1,{6,8,4},{0,2},true),leaf=inventory(2,{6,16,8},{0,4},true);
    const std::array<v::CylindricalMLCoverageView,2> coverage{{{ratios[0],mid},{ratios[1],leaf}}};
    const auto publish=[&](const auto& def,const auto& hosts,const auto& opts){
        d::AnalysisWork work{opts.budget,{}};
        return take(d::build_cylindrical_ml_active_windows_with_work(def,hosts,coverage,opts,work));
    };
    const auto active=publish(original,views,run);
    const auto replace=[&](const auto& alternative,const char* code){
        auto mixed=active;
        mixed.sources[2]=alternative.sources[2];
        d::AnalysisWork work{run.budget,{}};
        const auto result=d::build_cylindrical_ml_parent_chain_with_work(std::move(mixed),run,work);
        const auto& diagnostic=result.diagnostics;
        expect(!result&&!diagnostic.empty()&&diagnostic.front().code==code&&diagnostic.front().location=="Hall hosts/2/ML5"&&
            work.used.evaluations==0,"substituted sources are rejected at the actual expected host before ancestry assembly");
    };
    replace(publish(changed,views,run),"CYLINDRICAL_ML_DEFINITION");
    replace(publish(hall(v::Coordinates::RPhiZ,false),views,run),"CYLINDRICAL_ML_DEFINITION");
    auto other_id=views;other_id[2].id="different actual leaf owner";
    replace(publish(original,other_id,run),"CYLINDRICAL_ML_CHILD_SCOPE");
    auto other_version=views;other_version[2].version="different host version";
    replace(publish(original,other_version,run),"CYLINDRICAL_ML_CHILD_SCOPE");
    replace(publish(original,layout.views(4,true),run),"CYLINDRICAL_ML_CHILD_SCOPE");
    auto changed_options=run;changed_options.geometry_version="different source proof version";
    replace(publish(original,views,changed_options),"CYLINDRICAL_ML_VERSION");
    auto changed_grid=layout;changed_grid.z[2][1]=".007";
    replace(publish(original,changed_grid.views(3,true),run),"CYLINDRICAL_ML_CHILD_SCOPE");
    changed_grid=layout;changed_grid.fr[1]=".02";
    replace(publish(original,changed_grid.views(3,true),run),"CYLINDRICAL_ML_CHILD_SCOPE");
    d::AnalysisWork retry{run.budget,{}};
    expect(take(d::build_cylindrical_ml_parent_chain_with_work(active,run,retry)).coarse->fragments.size()==16,
        "the original exact active window remains reusable after rejecting substitutions");
}
std::vector<v::HierarchyIntermediateSource> public_hierarchy(bool coincident,bool full){
    constexpr unsigned base=7;
    const auto hierarchy=[&]{
        const Layout layout;
        const auto borrowed=layout.views(base,true);
        const std::vector<v::CylindricalGridView> grids(borrowed.begin(),borrowed.end());
        const auto mid=inventory(1,{6,8,4},{0,2},true);
        const auto fine=inventory(2,{6,16,8},{coincident?2u:0u,coincident||full?4u:2u},true);
        const std::vector<v::CylindricalMLCoverageView> coverage{{ratios[0],mid},{ratios[1],fine}};
        return take(v::build_ml_material_topology(hall(v::Coordinates::XYZ,coincident),grids,coverage,options()));
    }();
    const auto* coarse=take(hierarchy.level(base));
    const auto* middle=take(hierarchy.level(base+1));
    const auto* fine=take(hierarchy.level(base+2));
    expect(coarse->source()&&coarse->source()->identity_key()==middle->identity_key()&&
        middle->source()&&middle->source()->identity_key()==fine->identity_key(),"the owned public hierarchy keeps the two distinct immediate parent steps");
    expect(!hierarchy.level(base-1)&&bool(hierarchy.active_source(base+1))!=full,"actual layer lookup distinguishes inheritance and original active storage");
    const auto middle_sources=take(hierarchy.active_sources(base+1));
    expect(middle_sources.size()==(full?0u:1u)&&
        (full||middle_sources.front().cells().data()==take(hierarchy.active_source(base+1))->cells().data()),
        "the owned plural accessor distinguishes a completely inherited middle layer from an actual native window");
    std::array<std::size_t,3> counts{};
    std::vector<v::HierarchyIntermediateSource> retained;
    const auto skip_middle=coincident||full;
    const auto run=options();
    for(std::size_t i=0;i<hierarchy.interface_pieces().size();++i){
        const auto& piece=hierarchy.interface_pieces()[i];
        const auto& a=piece.sides[0];const auto& b=piece.sides[1];
        const auto x=a.active.layer.ml-base,y=b.active.layer.ml-base;
        expect(x<y&&y<3&&take(hierarchy.opposite(i,a.active.fragment)).fragment==b.active.fragment&&
            take(hierarchy.opposite(i,b.active.fragment)).fragment==a.active.fragment,"public reverse incidence exposes only actual active neighbors");
        for(const auto& side:piece.sides){
            const auto* level=take(hierarchy.level(side.active.layer.ml));
            const auto* body=take(level->fragment(side.active.fragment));
            const auto* source=take(hierarchy.active_source(side.active.layer.ml));
            const auto* occurrence=take(source->incidence(side.original.occurrence));
            expect(!level->cells()[body->cell].covered&&body->children.empty()&&occurrence->fragment==side.original.fragment&&
                occurrence->face==side.original.original_face,"every published composite side keeps its real formal leaf and original occurrence");
        }
        ++counts[x==0?y-1:2];
        expect(piece.intermediate.has_value()==(x==0&&y==2),"only the coincident physical outer crossing has a covered intermediate provenance");
        const auto chain=take(hierarchy.intermediate_sources(i));
        expect(chain.size()==(piece.intermediate?1u:0u),"the common source query follows the actual intermediate layer count");
        if(const auto& middle_proof=piece.intermediate){
            const auto* body=take(middle->fragment(middle_proof->inherited.fragment));
            const auto* first=take(middle_proof->proof.incidence(middle_proof->occurrences[0]));
            const auto* second=take(middle_proof->proof.incidence(middle_proof->occurrences[1]));
            expect(middle->cells()[body->cell].covered&&middle_proof->inherited.layer.ml==base+1&&first->face==second->face&&
                first->sigma==-second->sigma,"the inherited middle body and exact shared witness are both queryable after release");
            const auto& source=chain.front();
            expect(source.inherited.fragment==middle_proof->inherited.fragment&&source.inherited.layer.ml==base+1&&
                take(source.proof.incidence(middle_proof->occurrences[0]))==first&&
                source.donor.same_object(middle_proof->donor)&&source.occurrences==middle_proof->occurrences,
                "the common query preserves the same actual proof owner, bounded donor and opposite occurrences as the legacy optional");
            if(retained.empty())retained=chain;
        }
    }
    const auto outside=hierarchy.intermediate_sources(hierarchy.interface_pieces().size());
    expect(!outside&&outside.diagnostics.front().code=="HIERARCHY_INTERFACE_ADDRESS"&&!outside.diagnostics.front().location.empty(),
        "an unknown active piece row has a location and never borrows a neighboring proof");
    expect(counts==std::array<std::size_t,3>{skip_middle?0u:48u,skip_middle?96u:0u,full?0u:96u},
        "the composite contains each genuine crossing once at its actual two active levels");
    std::size_t immediate_outer=0;
    for(std::size_t row=0;row<coarse->faces().size();++row){
        const auto& face=coarse->faces()[row];
        if(!face.ml_interface||face.source_face)continue;
        const auto links=take(coarse->immediate_face_sources(row));
        expect(!links.empty(),"every directly coupled logical coarse opening has its actual immediate fine contributions");
        immediate_outer+=links.size();
        for(const auto& link:links){
            const auto& immediate=middle->faces().at(link.face_row);
            expect(immediate.role==face.role&&link.source_to_face_sign==1&&
                std::holds_alternative<v::GeometricFaceRef>(link.geometry),"original shaped support and relative direction remain accessible");
            if(skip_middle){
                const auto lower=take(middle->immediate_face_sources(link.face_row));
                expect(lower.size()==1&&lower.front().face_row==*immediate.source_face&&
                    fine->faces().at(lower.front().face_row).geometry.finite_support().same_owner(immediate.geometry.finite_support()),
                    "a coincident older three-host interface walks through the real immediate middle layer before the leaf");
            }
        }
    }
    expect(immediate_outer==counts[0]+counts[1],"coarse lineage preserves each bounded support once while keeping its logical faces");
    for(const char* r:{"1/50","1/25","3/50"}){
        const v::ExactPhysicalPoint p{v::Coordinates::RPhiZ,{r,"1/5","1/40"}};
        const bool wall=std::string_view(r)!="1/25";
        unsigned occupied=0;
        for(const auto& face:coarse->faces()){
            const auto fit=take(face.geometry.query(p,run.budget));
            if(fit.location!=v::FacePointState::Interior)continue;
            expect(face.ml_interface&&face.role==(wall?g::FaceRole::MaterialInterface:g::FaceRole::OrdinaryChannel)&&
                face.sides[0].fragment&&face.sides[1].fragment&&face.sides[0].layer->ml==base&&face.sides[1].layer->ml==base,
                "the complete logical coarse layer has the real outlet roles and two local owners");
            ++occupied;
        }
        expect(occupied==1,"there is no leftover one-sided window end or repeated formal face at the physical join");
    }
    auto zero=run.budget;zero.maximum_evaluations=0;
    const std::vector<std::string> r{"0",".070"},z{"0",".070"};
    const v::CylindricalGridView target{"physical top MG","target",{base,1},r,z,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*coarse,target,{{1,4,2},"three-layer root",zero,{}}));
    std::size_t total=0;
    for(const auto& body:mg.fragments())total+=body.roots.size();
    expect(mg.fragments().size()==3&&total==(full?388u:244u)&&mg.consumption().evaluations==0,
        "all logical coarse faces are consumable by zero-evaluation MG into the three physical domains");
    return retained;
}
void public_two_layers(){
    const auto original=hall(v::Coordinates::RPhiZ,false);
    const Layout layout;
    const auto views=layout.views(7,true);
    const auto valid=inventory(1,{6,8,4},{0,2},true);
    const std::vector<v::CylindricalMLCoverageView> coverage{{ratios[0],valid}};
    const auto run=options();
    const std::vector<v::CylindricalGridView> grids{views[0],views[1]};
    const auto list=take(v::build_ml_material_topology(original,grids,coverage,run));
    const auto established=take(v::build_ml_material_topology(original,views[0],views[1],coverage[0],run));
    expect(take(list.level(7))->identity_key()==established.coarse().identity_key()&&
        take(list.level(8))->identity_key()==established.fine().identity_key()&&
        list.interface_pieces().size()==established.connection()->interface_pieces().size(),
        "the two-view list preserves the established layers and all physical interfaces");
    const std::vector<v::CylindricalGridView> wrong{views[0]};
    const auto failed=v::build_ml_material_topology(original,wrong,coverage,run);
    expect(!failed&&failed.diagnostics.front().code=="CYLINDRICAL_ML_LEVEL_COUNT"&&
        !list.opposite(list.interface_pieces().size(),list.interface_pieces().front().sides[0].active.fragment),
        "unsupported layer counts and unknown composite pieces report their actual scope");
}
void upper_ordinary_cut(v::Coordinates coords,bool inverted){
    const auto original=hall(coords,inverted,true,".625");
    const std::vector<double> r{0,1},z0{0,.375,.625,1},z1{0,.125,.375,.4375,.625,.875,1};
    std::vector<double> z2{0};
    for(std::size_t i=1;i<z1.size();++i){
        const auto size=z1[i]-z1[i-1];
        z2.push_back(z1[i-1]+size/4);z2.push_back(z1[i-1]+size/2);z2.push_back(z1[i]);
    }
    const auto mid=inventory(1,{1,8,6},{4,6},true),leaf=inventory(2,{1,16,18},{12,15},false);
    const std::vector<v::CylindricalMLCoverageView> coverage{{{1,2,2},mid},{{1,2,3},leaf}};
    const auto run=options();
    constexpr unsigned base=7;
    const std::vector<v::CylindricalBinaryGridView> grids{{"upper","host",{base,0},r,z0,v::FullTurnUniformSectors{4},origin[0]},
        {"upper","host",{base+1,0},r,z1,v::FullTurnUniformSectors{8},origin[1],true},
        {"upper","host",{base+2,0},r,z2,v::FullTurnUniformSectors{16},origin[2]}};
    const std::vector<double> mid_z(z1.begin()+4,z1.end()),leaf_z(z2.begin()+12,z2.end());
    auto mid_first=origin[1],leaf_first=origin[2];
    mid_first[2]+=4;leaf_first[2]+=12;
    const v::CylindricalBinaryGridView m{"upper","host",{base+1,0},r,mid_z,v::FullTurnUniformSectors{8},mid_first};
    const v::CylindricalBinaryGridView f{"upper","host",{base+2,0},r,leaf_z,v::FullTurnUniformSectors{16},leaf_first};
    const auto pair=take(v::build_ml_material_topology(original,m,f,coverage[1],run));
    expect(pair.connection()&&pair.connection()->interface_pieces().size()==48&&
        std::all_of(pair.connection()->interface_pieces().begin(),pair.connection()->interface_pieces().end(),[](const auto& p){
            return p.role==g::FaceRole::OrdinaryChannel;
        }),"the two-layer ordinary upper join uses all actual native pieces from the active extent");
    if(!inverted){
        auto tight=run;
        tight.budget.maximum_evaluations=pair.consumption().evaluations-1;
        const auto stopped=v::build_ml_material_topology(original,m,f,coverage[1],tight);
        expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_EVALUATION_BUDGET",
            "the bounded ordinary refinement retains its actual proof work charge");
        ++tight.budget.maximum_evaluations;
        const auto retry=take(v::build_ml_material_topology(original,m,f,coverage[1],tight));
        expect(retry.connection()->interface_pieces().size()==48&&retry.consumption().evaluations==pair.consumption().evaluations,
            "fresh sufficient budget recovers exactly the certified two-layer join");
    }
    const auto graph=take(v::build_ml_material_topology(original,grids,coverage,run));
    const auto* top=take(graph.level(base));
    const auto* middle=take(graph.level(base+1));
    const auto* fine=take(graph.level(base+2));
    expect(graph.interface_pieces().size()==96&&top->cells().size()==12&&fine->cells().size()==48,
        "the reflected three-layer case has two real joins and all actual host cells");
    std::array<unsigned,3> counts{};
    for(const auto& piece:graph.interface_pieces()){
        const auto a=piece.sides[0].active.layer.ml,b=piece.sides[1].active.layer.ml;
        expect(b==base+2,"the true active endpoint at each necessary join is on the actual finest layer");
        if(a==base)++counts[piece.role==g::FaceRole::MaterialInterface?0:1];
        else{
            expect(a==base+1&&piece.role==g::FaceRole::OrdinaryChannel,"the upper join remains strictly ordinary");
            ++counts[2];
            const auto sector=piece.sides[1].original.volume.scope().cell.index[1]-origin[2][1];
            const auto phi=std::to_string(157*(2*sector+1))+"/800";
            bool hit=false;
            for(const char* r:{"1/8","1/2","7/8"}){
                const v::ExactPhysicalPoint p{v::Coordinates::RPhiZ,{r,phi,"7/8"}};
                if(take(piece.geometry.query(p,run.budget)).location!=v::FacePointState::Interior)continue;
                hit=true;
                for(const auto& side:piece.sides){
                    const auto probe=take(side.original.donor.face().query(p,run.budget));
                    expect(std::any_of(probe.pieces.begin(),probe.pieces.end(),[&](const auto& raw){
                        return raw.piece.same_object(side.original.donor);
                    }),"an interior point of the refined atom lies in its original donor piece on each side");
                }
                break;
            }
            expect(hit,"each ordinary common subpiece has an independent strict interior witness");
        }
    }
    expect(counts==std::array<unsigned,3>{32,16,48},"actual backward outlet has two wall caps, plasma opening and three-piece ordinary tiles at the separate internal join");
    for(const char* radius:{"1/4","3/4"}){
        const v::ExactPhysicalPoint p{v::Coordinates::RPhiZ,{radius,"1/5","7/8"}};
        unsigned atoms=0;
        for(const auto& piece:graph.interface_pieces()){
            const auto hit=take(piece.geometry.query(p,run.budget));
            if(hit.location==v::FacePointState::Outside)continue;
            ++atoms;
            expect(hit.location==v::FacePointState::Boundary&&hit.lowest_atom_dimension==1&&
                piece.sides[0].active.layer.ml==base+1&&piece.role==g::FaceRole::OrdinaryChannel,
                "both closed atoms meet on the actual ordinary radial subdivision curve");
            for(std::size_t i=0;i<2;++i){
                const auto n=take(piece.outward_normals(i,p));
                expect(n.finite_normals.size()==1&&n.finite_normals.front().normal.exact_ray==v::ExactVector3{{"0","0",i?"1":"-1"}},
                    "ordinary atoms retain the exact opposite physical outward directions");
            }
        }
        for(const auto* level:{middle,fine}){
            unsigned formal=0;
            for(const auto& face:level->faces()){
                const auto hit=take(face.geometry.query(p,run.budget));
                if(hit.location==v::FacePointState::Outside)continue;
                ++formal;
                expect(face.ml_interface&&face.role==g::FaceRole::OrdinaryChannel&&hit.location==v::FacePointState::Interior&&
                    hit.artificial_seam&&!hit.boundary&&hit.pieces.size()==2,"each logical host body keeps its one full ordinary opening with an interior seam");
            }
            expect(formal==1,"the partition preserves one physical opening on the actual formal layer");
        }
        expect(atoms==2,"both closed common tiles retain the finite artificial subdivision curve");
    }
    auto zero=run.budget;zero.maximum_evaluations=0;
    const std::vector<double> whole_z{0,1};
    const v::CylindricalBinaryGridView target{"upper","MG",{base,1},r,whole_z,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*top,target,{{1,4,3},"upper channel parents",zero,{}}));
    std::size_t roots=0;
    for(const auto& parent:mg.fragments())roots+=parent.roots.size();
    expect(mg.fragments().size()==3&&roots==80&&mg.consumption().evaluations==0,
        "the two actual lower walls and the connected gas remain three physical MG volumes with exact roots");
}
void outer_ordinary_parity(){
    constexpr unsigned base=52;
    const auto original=hall(v::Coordinates::RPhiZ,false,true,".625");
    const std::vector<double> r{0,1},z0{0,.625,.875,1},z1{0,.3125,.625,.75,.875,.9375,1};
    std::vector<double> z2{0};
    for(std::size_t i=1;i<z1.size();++i){
        const auto size=z1[i]-z1[i-1];
        z2.push_back(z1[i-1]+size/4);z2.push_back(z1[i-1]+size/2);z2.push_back(z1[i]);
    }
    const std::vector<v::CylindricalBinaryGridView> grids{{"same host","same version",{base,0},r,z0,v::FullTurnUniformSectors{4},origin[0]},
        {"same host","same version",{base+1,0},r,z1,v::FullTurnUniformSectors{8},origin[1],true},
        {"same host","same version",{base+2,0},r,z2,v::FullTurnUniformSectors{16},origin[2],true}};
    const auto mid=inventory(1,{1,8,6},{0,4},true);
    const auto run=options();
    const auto first=take(v::build_ml_material_topology(original,grids[0],grids[1],{{1,2,2},mid},run));
    expect(first.connection()&&first.connection()->interface_pieces().size()==24,"the established two-host ordinary interface has 24 actual atoms");
    const std::array<d::CylindricalMLBand,3> plans{{{0,0},{0,6},{6,12}}};
    for(std::size_t i=0;i<plans.size();++i){
        const auto leaf=inventory(2,{1,16,18},plans[i],true);
        const std::vector<v::CylindricalMLCoverageView> covers{{{1,2,2},mid},{{1,2,3},leaf}};
        const auto graph=take(v::build_ml_material_topology(original,grids,covers,run));
        const bool coincident=i==2;
        const auto* top=take(graph.level(base));
        const auto* last=take(graph.level(base+(coincident?2:1)));
        expect(take(graph.level(base+2))->cells().empty()==(i==0),"the third host can be empty, active far away or meet the same finite plane");
        std::size_t outer=0;
        for(const auto& piece:graph.interface_pieces()){
            if(piece.sides[0].active.layer.ml!=base)continue;
            ++outer;
            const auto& active=piece.sides[1];
            expect(piece.role==g::FaceRole::OrdinaryChannel&&active.active.layer.ml==last->layer().ml&&
                piece.intermediate.has_value()==coincident,"ordinary outer pieces retain the actual neighboring physical level and provenance");
            if(coincident){
                const auto& intermediate=*piece.intermediate;
                const auto* left=take(intermediate.proof.incidence(intermediate.occurrences[0]));
                const auto* right=take(intermediate.proof.incidence(intermediate.occurrences[1]));
                expect(left->face==right->face&&left->sigma==-right->sigma,
                    "coincident refinement preserves actual opposed intermediate occurrences on the same shared proof");
            }
            const auto j=active.original.volume.scope().cell.index[1]-origin[coincident?2:1][1];
            const auto phi=std::to_string(157*(2*j+1))+"/"+(coincident?"800":"400");
            bool found=false;
            for(const char* radius:{"1/8","1/2","7/8"}){
                const v::ExactPhysicalPoint p{v::Coordinates::RPhiZ,{radius,phi,"7/8"}};
                if(take(piece.geometry.query(p,run.budget)).location!=v::FacePointState::Interior)continue;
                found=true;
                for(const auto& side:piece.sides){
                    const auto hit=take(side.original.donor.face().query(p,run.budget));
                    expect(std::any_of(hit.pieces.begin(),hit.pieces.end(),[&](const auto& candidate){
                        return candidate.piece.same_object(side.original.donor);
                    }),"each refined outer atom belongs to its actual donor piece on both physical sides");
                }
                break;
            }
            expect(found,"every actual outer atom has a distinct strict radial witness in its own sector");
        }
        expect(outer==(coincident?48u:24u)&&graph.interface_pieces().size()==outer+(i==0?0u:48u),
            "empty and remote third layers preserve the outer two-layer support, and coincidence refines it once");
        const v::ExactPhysicalPoint p{v::Coordinates::RPhiZ,{"1/4","1/5","7/8"}};
        for(const auto* layer:{top,last}){
            unsigned hits=0;
            for(const auto& face:layer->faces()){
                const auto where=take(face.geometry.query(p,run.budget));
                if(where.location==v::FacePointState::Outside)continue;
                ++hits;
                expect(face.role==g::FaceRole::OrdinaryChannel&&where.location==v::FacePointState::Interior&&where.artificial_seam,
                    "formal outer apertures preserve the whole ordinary support through the artificial circular seam");
            }
            expect(hits==1,"each actual connected formal aperture occurs exactly once");
        }
        auto zero=run.budget;zero.maximum_evaluations=0;
        const std::vector<double> whole_z{0,1};
        const v::CylindricalBinaryGridView target{"same host","outer MG",{base,1},r,whole_z,v::FullTurnUniformSectors{1}};
        const auto mg=take(v::coarsen_material_topology(*top,target,{{1,4,3},"outer ordinary",zero,{}}));
        std::size_t roots=0;
        for(const auto& volume:mg.fragments())roots+=volume.roots.size();
        expect(mg.fragments().size()==3&&roots==std::array<std::size_t,3>{68,308,148}[i]&&mg.consumption().evaluations==0,
            "the parity cases preserve both true walls and plasma through zero-evaluation MG");
    }
}

d::CylindricalActiveMaterialFaces named_material_index(bool radial,unsigned mode,bool two_layers=false){
    const bool inverted=mode!=0;
    const auto coordinates=mode==1?v::Coordinates::XYZ:v::Coordinates::RPhiZ;
    auto input=hall(coordinates,false).input();
    const std::string radius=coordinates==v::Coordinates::XYZ?"sqrt(x*x+y*y)":"r";
    input.functions={{{"inner"},"b-"+radius},{{"outer"},radius+"-a"},{{"exit"},"z-c"}};
    if(inverted)for(auto& term:input.functions)term.expression="-("+term.expression+")";
    const g::MaterialId gas{"plasma"},solid{"wall"};
    input.rules={{{"gas"},gas,inverted?"exit<0||(inner>0&&outer>0)":"exit>0||(inner<0&&outer<0)"},
        {{"solid"},solid,inverted?"exit>0&&(inner<0||outer<0)":"exit<0&&(inner>0||outer>0)"}};
    const auto& barrel_minus=inverted?solid:gas;
    const auto& barrel_plus=inverted?gas:solid;
    const auto& end_minus=barrel_plus;
    const auto& end_plus=barrel_minus;
    if(!two_layers)input.surfaces={{{"inner wall"},{"inner"},barrel_minus,barrel_plus},
        {{"outer wall"},{"outer"},barrel_minus,barrel_plus},{{"exit"},{"exit"},end_minus,end_plus},
        {{"inner wildcard"},{"inner"},{},{}},{{"incorrect inner"},{"inner"},barrel_plus,barrel_minus},
        {{"incorrect exit"},{"exit"},end_plus,end_minus}};

    Layout layout;
    if(radial){
        layout.cr={"0",".035",".070"};layout.fr={"0",".0175",".035",".0525",".070"};layout.z[2]=layout.z[1];
    }
    const auto views=layout.views(10,true);
    const auto axis=radial?0u:2u;
    const auto c=inventory(1,{layout.fr.size()-1,8,4},{0,2},true,axis);
    const auto f=inventory(2,{layout.fr.size()-1,16,layout.z[2].size()-1},
        {mode==1?(radial?1u:2u):0u,mode==0?(radial?1u:2u):(radial?2u:4u)},true,axis);
    const std::array<v::CylindricalMLCoverageView,2> coverage{{{radial?Shape{2,2,2}:ratios[0],c},
        {radial?Shape{1,2,1}:ratios[1],f}}};
    const auto count=two_layers?2u:3u;
    auto budget=options().budget;
    const auto graph=take(v::build_ml_material_topology(take(v::check(std::move(input))),
        std::vector<v::CylindricalGridView>(views.begin(),views.begin()+count),
        std::vector<v::CylindricalMLCoverageView>(coverage.begin(),coverage.begin()+count-1),options()));
    budget.maximum_evaluations=0;
    const auto index=take(v::build_active_material_interface_index(graph,budget));
    expect(index.consumption().evaluations==0&&index.consumption().records>0,
        "active material indexing accounts for graph work without evaluating any function");
    if(radial&&mode==0){
        auto limited=budget;
        limited.maximum_records=index.consumption().records;
        d::AnalysisWork work{limited,{}};
        work.used.records=1;
        const auto stopped=d::index_cylindrical_active_material_faces_with_work(graph,work);
        expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
            "the index uses the caller's remaining shared record budget");
        const auto retry=take(d::index_cylindrical_active_material_faces(graph,limited));
        expect(retry.faces().size()==index.faces().size()&&retry.consumption().records==index.consumption().records,
            "an identical hierarchy can be retried at its exact full budget after an incomplete build");
    }
    return index;
}

void active_material_faces(){
    const g::MaterialId gas{"plasma"},solid{"wall"};
    for(bool radial:{false,true})for(unsigned mode=0;mode<3;++mode){
        const auto index=named_material_index(radial,mode);
        const auto inner=radial?(mode?32u:16u):(mode==2?64u:40u);
        const auto outer=radial?4u:inner;
        const auto outlet=radial?(mode==2?36u:28u):(mode?64u:32u);
        const auto& rows=index.select(gas,solid);
        expect(rows.size()==inner+outer+outlet&&rows.size()==index.faces().size()&&
            &rows==&index.select(solid,gas),"the unordered material pair visits each physical active face once");
        expect(index.select(gas,solid,"inner wall").size()==inner&&index.select(gas,solid,"outer wall").size()==outer&&
            index.select(gas,solid,"exit").size()==outlet&&index.select(gas,solid,"inner wildcard")==index.select(gas,solid,"inner wall"),
            "real inner, outer, and outlet sources have their separate material and label counts");
        expect(index.select(gas,solid,"incorrect inner").empty()&&index.select(gas,solid,"incorrect exit").empty()&&
            index.select(gas,solid,"not declared").empty()&&index.select(gas,gas).empty(),
            "wrong source ordering and unknown labels never match the unordered material index");
        const auto& hierarchy=index.hierarchy();
        std::set<std::pair<unsigned,std::size_t>> local;
        std::set<std::size_t> common;
        for(auto i:rows){
            const auto& face=index.faces().at(i);
            const auto& a=face.sides[0];
            const auto& b=face.sides[1];
            expect(a.material!=b.material&&a.sigma==-b.sigma&&face.direction.role()==g::FaceRole::MaterialInterface&&
                face.geometry.finite_support().same_owner(face.direction.geometry()),
                "each row retains its actual finite geometry and signed material interface direction");
            for(const auto& side:face.sides){
                const auto* level=take(hierarchy.level(side.active.layer.ml));
                const auto* volume=take(level->fragment(side.active.fragment));
                expect(!level->cells()[volume->cell].covered&&volume->material==side.material,
                    "each side belongs to its actual active formal body, with inherited parents excluded");
            }
            if(const auto* donor=std::get_if<v::ImplicitFaceId>(&face.origin)){
                const auto* source=take(hierarchy.active_source(a.active.layer.ml));
                const auto* original=take(source->face(*donor));
                expect(a.active.layer.ml==b.active.layer.ml&&local.emplace(a.active.layer.ml,donor->ordinal()).second&&
                    original->surface_tags==face.surface_tags&&original->geometry.finite_support().same_owner(face.geometry.finite_support()),
                    "a true same-layer face appears once with unchanged labels and finite ownership");
            }else{
                const auto row=std::get<std::size_t>(face.origin);
                const auto& original=hierarchy.interface_pieces().at(row);
                expect(common.insert(row).second&&a.active.layer.ml==10&&b.active.layer.ml==(mode?12u:11u)&&
                    a.active.fragment==original.sides[0].active.fragment&&b.active.fragment==original.sides[1].active.fragment&&
                    face.geometry.finite_support().same_owner(original.geometry.finite_support()),
                    "one actual cross-layer face keeps the correct possibly nonadjacent active endpoints and support");
            }
        }
        expect(common.size()==(radial?inner:outlet),"only true cross-layer EB enters the total interface census");
        const v::ExactPhysicalPoint point{v::Coordinates::RPhiZ,{radial?"7/200":"1/100","1/5",radial?"1/160":"1/40"}};
        std::size_t hits=0;
        for(const auto& face:index.faces()){
            if(!std::holds_alternative<std::size_t>(face.origin)||
                take(face.geometry.query(point)).location!=v::FacePointState::Interior)continue;
            ++hits;
            const auto ref=take(face.direction.reference_normals(point));
            expect(ref.finite_normals.size()==1&&ref.finite_normals.front().source&&
                ref.finite_normals.front().source->source().value==(radial?"inner":"exit"),
                "a retained bounded material face reads the correct original physical normal");
            for(std::size_t s=0;s<2;++s){
                const auto outward=take(face.outward_normals(s,point));
                expect(outward.sigma==face.sides[s].sigma&&outward.finite_normals.size()==1,
                    "both actual active endpoints have their own physical outward normal");
            }
            expect(!face.outward_normals(2,point),"invalid actual side cannot supply an outward normal");
        }
        expect(hits==1,"exact physical support resolves a single retained cross-layer material face");
    }
    const auto untagged=named_material_index(false,0,true);
    expect(untagged.faces().size()==32+32&&untagged.select(gas,solid).size()==untagged.faces().size()&&
        std::all_of(untagged.faces().begin(),untagged.faces().end(),[](const auto& face){return face.surface_tags.empty();}),
        "the same pair retrieves all real material faces from two layers without any configured label");
}

void active_material_face_handles(){
    using Index=v::CylindricalActiveMaterialInterfaceIndex;
    static_assert(std::is_same_v<Index,d::CylindricalActiveMaterialFaces>);
    static_assert(std::is_nothrow_copy_constructible_v<Index>&&std::is_nothrow_copy_assignable_v<Index>);
    static_assert(std::is_nothrow_move_constructible_v<Index>&&std::is_nothrow_move_assignable_v<Index>);

    const g::MaterialId gas{"plasma"},solid{"wall"};
    auto index=named_material_index(false,0,true);
    {
        const auto previous=index;
        const auto& prior_rows=previous.select(gas,solid);
        const auto replacement=named_material_index(true,2);
        const auto& replacement_rows=replacement.select(gas,solid,"inner wall");
        index=replacement;
        expect(&index.faces()==&replacement.faces() && &index.hierarchy()==&replacement.hierarchy() &&
            &index.select(solid,gas,"inner wall")==&replacement_rows,
            "copy assignment shares the complete immutable hierarchy and indices");
        expect(prior_rows.size()==64&&previous.hierarchy().active_source(11) && &index.faces()!=&previous.faces(),
            "a prior handle preserves its independent rows and source after assignment");
        expect(replacement_rows.size()==32&&!index.hierarchy().active_source(11),
            "selection and hierarchy always come from the same successfully assigned snapshot");
    }
    auto limited=options().budget;
    limited.maximum_records=1;
    limited.maximum_evaluations=0;
    const auto failed=d::index_cylindrical_active_material_faces(index.hierarchy(),limited);
    expect(!failed&&failed.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET"&&index.select(gas,solid,"inner wall").size()==32,
        "budget failure leaves a previously assigned index and its borrowed keys intact");
    auto retry=take(d::index_cylindrical_active_material_faces(index.hierarchy(),options().budget));
    index=std::move(retry);
    expect(index.faces().size()==72&&index.select(gas,solid,"inner wall").size()==32&&index.consumption().evaluations==0,
        "move assignment from a complete retry still owns the actual active material pairs");

    const v::ExactPhysicalPoint point{v::Coordinates::RPhiZ,{"7/200","1/5","1/160"}};
    const auto& rows=index.select(gas,solid,"inner wall");
    const auto picked=std::find_if(rows.begin(),rows.end(),[&](auto row){
        return take(index.faces().at(row).geometry.query(point)).location==v::FacePointState::Interior;
    });
    expect(picked!=rows.end(),"one actual indexed source supports the independent wall position");
    const auto row=*picked;
    const auto read=[index,point,gas,solid,row]{
        for(unsigned pass=0;pass<96;++pass){
            if(index.select(solid,gas,"inner wall").size()!=32||!take(index.hierarchy().active_sources(11)).empty())return false;
            const auto& face=index.faces().at(row);
            if(take(face.geometry.query(point)).location!=v::FacePointState::Interior)return false;
            const auto sigma=pass%2;
            const auto normal=take(face.outward_normals(sigma,point));
            if(normal.state!=v::GeometryQueryState::Complete||normal.finite_normals.size()!=1||normal.sigma!=face.sides[sigma].sigma)
                return false;
        }
        return true;
    };
    auto left=std::async(std::launch::async,read),right=std::async(std::launch::async,read);
    expect(left.get()&&right.get(),"independent readers share the same owned rows, original windows and finite outward directions");
}

void public_separate_bands(){
    auto input=hall(v::Coordinates::RPhiZ,false,true).input();
    input.functions={{{"F"},"1"}};
    input.materials={{"plasma"}};
    input.rules={{{"gas"},{"plasma"},"F>0"}};
    const auto pure=take(v::check(std::move(input)));
    auto run=options();
    constexpr Shape ratio{1,2,2};
    const auto build=[&](const auto& grids,unsigned axis,unsigned mask,const auto& definition){
        const Shape shape=axis==0?Shape{4,8,4}:Shape{1,8,8};
        auto rows=inventory(1,shape,{0,shape[axis]},true,axis);
        for(auto& site:rows){
            const auto k=site.index[axis]-origin[1][axis];
            site.effective=(mask>>(k/ratio[axis]))&1u;
        }
        const auto result=take(v::build_ml_material_topology(definition,grids,{{ratio,rows}},run));
        if(axis==0&&mask==5){
            auto exact=run;
            const auto& used=result.consumption();
            exact.budget.maximum_nodes=used.nodes;
            exact.budget.maximum_evaluations=used.evaluations;
            exact.budget.maximum_records=used.records;
            exact.budget.maximum_comparisons=used.comparisons;
            exact.budget.maximum_location_calls=used.location_calls;
            exact.budget.maximum_refinement_steps=used.refinement_steps;
            exact.budget.maximum_traces=used.line_analyses;
            --exact.budget.maximum_records;
            const auto stopped=v::build_ml_material_topology(definition,grids,{{ratio,rows}},exact);
            expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
                "reported consumption includes preflight, all original windows, all proofs and formal layers");
            ++exact.budget.maximum_records;
            const auto retry=take(v::build_ml_material_topology(definition,grids,{{ratio,rows}},exact));
            expect(retry.consumption().records==used.records&&retry.consumption().evaluations==used.evaluations&&
                take(retry.level(10))->identity_key()==take(result.level(10))->identity_key(),
                "exact whole-call capacity reproduces the same complete public graph");
        }
        if(axis==0&&mask==4){
            const auto old=v::build_ml_material_topology(definition,grids[0],grids[1],{ratio,rows},run);
            expect(!old&&old.diagnostics.front().code=="CYLINDRICAL_ML_AXIAL_LAYOUT",
                "the two-view entry retains its single end-band contract");
            rows.push_back(rows.front());
            const auto duplicate=v::build_ml_material_topology(definition,grids,{{ratio,rows}},run);
            expect(!duplicate&&duplicate.diagnostics.front().code=="CYLINDRICAL_ML_CHILD_DUPLICATE",
                "duplicate validity rows fail before window dispatch");
            rows.pop_back();
            rows.erase(std::find_if(rows.begin(),rows.end(),[](const auto& row){return row.effective;}));
            const auto partial=v::build_ml_material_topology(definition,grids,{{ratio,rows}},run);
            expect(!partial&&partial.diagnostics.front().code=="CYLINDRICAL_ML_PARTIAL_COVERAGE",
                "a missing child fails before recognizing an otherwise complete radial band");
            for(auto& row:rows)row.effective=false;
            for(auto& row:rows){
                const auto r=row.index[0]-origin[1][0],z=(row.index[2]-origin[1][2])/2;
                row.effective=(r==0&&z==0)||(r==1&&z==1);
            }
            const auto checker=v::build_ml_material_topology(definition,grids,{{ratio,rows}},run);
            const auto checker_pair=v::build_ml_material_topology(definition,grids[0],grids[1],{ratio,rows},run);
            expect(!checker&&!checker_pair&&checker.diagnostics.front().code==checker_pair.diagnostics.front().code&&
                checker.diagnostics.front().location==checker_pair.diagnostics.front().location,
                "a checkerboard retains the old physical mismatch diagnostic");
        }
        return result;
    };
    const auto radial=[&](unsigned mask,const auto& definition){
        const std::vector<std::string> r{"0",".125",".25",".75","1"},c{"0",".5","1"},f{"0",".25",".5",".75","1"};
        const std::vector<v::CylindricalGridView> grids{{"public bands","coarse",{10,0},r,c,v::FullTurnUniformSectors{4},origin[0]},
            {"public bands","fine",{11,0},r,f,v::FullTurnUniformSectors{8},origin[1],mask!=15}};
        return build(grids,0,mask,definition);
    };
    const auto axial=[&](unsigned mask){
        const std::vector<double> r{0,1},c{0,1,2,3,4},f{0,.5,1,1.5,2,2.5,3,3.5,4};
        const std::vector<v::CylindricalBinaryGridView> grids{{"public bands","coarse",{10,0},r,c,v::FullTurnUniformSectors{4},origin[0]},
            {"public bands","fine",{11,0},r,f,v::FullTurnUniformSectors{8},origin[1],mask!=15}};
        return build(grids,2,mask,pure);
    };
    for(unsigned axis:{0u,2u})for(unsigned mask=0;mask<16;++mask){
        const auto graph=axis==0?radial(mask,pure):axial(mask);
        const auto* coarse=take(graph.level(10));
        const auto* fine=take(graph.level(11));
        unsigned covered=0,cuts=0,fine_runs=0,coarse_runs=0;
        bool prior=false;
        for(unsigned k=0;k<4;++k){
            const bool active=(mask>>k)&1u;
            covered+=active;
            cuts+=k!=0&&prior!=active;
            fine_runs+=active&&(k==0||!prior);
            coarse_runs+=!active&&(k==0||prior);
            prior=active;
        }
        const auto stride=axis==0?8u:4u;
        expect(coarse->cells().size()==4*stride&&fine->cells().size()==covered*stride*4&&
            graph.interface_pieces().size()==cuts*(axis==0?32u:8u),
            "each mask publishes exactly its valid actual cells and one physical tiling per resolution change");
        for(const auto* level:{coarse,fine})for(const auto& cell:level->cells()){
            const auto finer=level==fine;
            const auto k=(cell.key.index[axis]-origin[finer][axis])/(finer?ratio[axis]:1);
            const bool active=(mask>>k)&1u;
            const auto* body=take(level->fragment(cell.fragments.front()));
            expect(cell.fragments.size()==1&&(finer?active&&!cell.covered:active==cell.covered)&&
                body->roots.size()==(cell.covered?4u:1u)&&body->children.size()==(cell.covered?4u:0u),
                "activity and inheritance use physical coordinates after releasing all host input views");
        }
        for(std::size_t i=0;i<graph.interface_pieces().size();++i){
            const auto& face=graph.interface_pieces()[i];
            expect(face.role==g::FaceRole::OrdinaryChannel&&face.sides[0].active.layer.ml==10&&
                face.sides[1].active.layer.ml==11&&
                take(graph.opposite(i,face.sides[0].active.fragment)).fragment==face.sides[1].active.fragment&&
                take(graph.opposite(i,face.sides[1].active.fragment)).fragment==face.sides[0].active.fragment,
                "both opposite queries reach the actual active cells");
        }
        for(const auto& [layer,count]:{std::pair{10u,coarse_runs},std::pair{11u,fine_runs}}){
            const auto source=graph.active_source(layer);
            expect(count==1?bool(source):!source&&source.diagnostics.front().code==
                (count==0?"CYLINDRICAL_ML_NEED_SOURCE_DATA":"CYLINDRICAL_ML_MULTIPLE_ACTIVE_SOURCES"),
                "the legacy raw source accessor identifies exactly one native window");
            const auto windows=take(graph.active_sources(layer));
            expect(windows.size()==count&&
                (count!=1||windows.front().faces().data()==take(source)->faces().data()),
                "plural access retains the native snapshot objects for a zero, single or multiple-window layer");
            std::optional<std::int64_t> previous;
            for(const auto& window:windows){
                const auto low=window.cells().front().cell.index[axis],high=window.cells().back().cell.index[axis];
                expect(window.cells().front().cell.layer.ml==layer&&(!previous||*previous<low),
                    "original snapshots increase along the selected physical axis");
                previous=high;
            }
        }
    }
    const auto missing=radial(11,pure).active_sources(12);
    expect(!missing&&missing.diagnostics.front().code=="CYLINDRICAL_ML_LAYER","unknown layer differs from an empty known layer");
    const auto detached=take(radial(11,pure).active_sources(11));
    const auto& first=detached.front().faces().front();
    const auto& last=detached.back().faces().front();
    expect(first.id.ordinal()==last.id.ordinal()&&first.id!=last.id&&take(detached.front().face(first.id))==&first&&
        take(detached.back().face(last.id))==&last&&!detached.back().face(first.id),
        "equal ordinals remain distinct across the owned source list after all input and hierarchy handles are released");
    for(const auto coords:{v::Coordinates::RPhiZ,v::Coordinates::XYZ})for(bool reversed:{false,true}){
        const auto graph=radial(5,hall(coords,reversed,true));
        const auto& pieces=graph.interface_pieces();
        const auto walls=std::count_if(pieces.begin(),pieces.end(),[](const auto& piece){return piece.role==g::FaceRole::MaterialInterface;});
        expect(pieces.size()==96&&walls==32,"three radial transitions preserve two genuine named walls and all ordinary opening patches");
        const auto* coarse=take(graph.level(10));
        const std::vector<std::string> all{"0","1"};
        const v::CylindricalGridView target{"public bands","MG",{10,1},all,all,v::FullTurnUniformSectors{1}};
        auto zero=run.budget;
        zero.maximum_evaluations=0;
        const auto collapsed=take(v::coarsen_material_topology(*coarse,target,{{4,4,2},"collapsed",zero,{}}));
        expect(collapsed.fragments().size()==3&&collapsed.consumption().evaluations==0,
            "the full coarse graph retains the disconnected walls and connected plasma for MG without evaluating the source");
    }
}

void three_separated_bands(bool radial){
    constexpr unsigned base=23;
    const auto run=options();
    const auto axis=radial?0u:2u;
    constexpr Shape ratio{1,2,2};
    auto input=hall(v::Coordinates::XYZ,!radial).input();
    if(radial){
        input.functions={{{"inner"},"b-sqrt(x*x+y*y)"},{{"outer"},"sqrt(x*x+y*y)-a"},{{"exit"},"z-c"}};
        input.rules={{{"gas"},{"plasma"},"exit>0||(inner<0&&outer<0)"},
            {{"solid"},{"wall"},"exit<0&&(inner>0||outer>0)"}};
        input.surfaces={{{"inner"},{"inner"},g::MaterialId{"plasma"},g::MaterialId{"wall"}},
            {{"outer"},{"outer"},g::MaterialId{"plasma"},g::MaterialId{"wall"}},
            {{"outlet"},{"exit"},g::MaterialId{"wall"},g::MaterialId{"plasma"}}};
    }else{
        input.functions={{{"F"},"1"}};
        input.materials={{"plasma"}};
        input.rules={{{"gas"},{"plasma"},"F>0"}};
    }
    const auto definition=take(v::check(std::move(input)));
    const auto geometry=[&](bool empty,bool single=false){
        const std::vector<std::string> r=radial?std::vector<std::string>{"0",".0175",".025",".035",".05",".06",".07"}:
            std::vector<std::string>{"0","1"};
        std::array<std::vector<std::string>,3> z{{{"0",".025",".07"},{"0",".0125",".025",".0475",".07"},
            {"0",".00625",".0125",".01875",".025",".03625",".0475",".05875",".07"}}};
        if(!radial)for(std::size_t i=0;i<z.size();++i){
            z[i].clear();
            const auto q=1u<<i;
            for(unsigned k=0;k<=4*q;++k)z[i].push_back(std::to_string(double(k)/q));
        }
        const auto build=[&](const auto& hosts){
            const auto valid=[&](unsigned layer){
                const auto nr=r.size()-1,nz=z[layer].size()-1;
                const auto count=radial?nr:nz;
                auto rows=inventory(layer,{nr,4u<<layer,nz},{0,count},true,axis);
                for(auto& row:rows){
                    const auto k=row.index[axis]-origin[layer][axis];
                    if(layer==1){
                        row.effective=empty?(radial?(1<=k&&k<=2)||k==4:k<2||(4<=k&&k<6)):(radial?k>=1:k<6);
                    }else{
                        const bool first=radial?k==2:k==2||k==3;
                        const bool second=radial?k==4:k==8||k==9;
                        row.effective=!empty&&(first||(!single&&second));
                    }
                }
                std::reverse(rows.begin(),rows.end());
                return rows;
            };
            const auto middle=valid(1),fine=valid(2);
            const std::vector<v::CylindricalMLCoverageView> covers{{ratio,middle},{ratio,fine}};
            const auto all=take(v::build_ml_material_topology(definition,hosts,covers,run));
            if(empty){
                using View=typename std::decay_t<decltype(hosts)>::value_type;
                const auto two=take(v::build_ml_material_topology(definition,std::vector<View>{hosts[0],hosts[1]},
                    std::vector<v::CylindricalMLCoverageView>{covers[0]},run));
                expect(take(all.active_sources(base+2)).empty()&&take(all.level(base+2))->cells().empty()&&
                    all.interface_pieces().size()==two.interface_pieces().size(),
                    "a validated empty extra host leaves the two-level physical graph complete");
                for(auto ml:{base,base+1})
                    expect(take(all.level(ml))->identity_key()==take(two.level(ml))->identity_key(),
                        "the original two-host multi-band identities survive the empty third host");
                for(std::size_t row=0;row<two.interface_pieces().size();++row){
                    const auto& a=two.interface_pieces()[row];const auto& b=all.interface_pieces()[row];
                    expect(a.geometry.key()==b.geometry.key()&&a.sides[0].active.fragment==b.sides[0].active.fragment&&
                        a.sides[1].active.fragment==b.sides[1].active.fragment,
                        "adding the empty host preserves the real interface rows and both active ends");
                }
            }else if(!radial){
                auto tight=run;
                tight.budget.maximum_records=all.consumption().records-1;
                const auto stopped=v::build_ml_material_topology(definition,hosts,covers,tight);
                expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","one allowance covers all three native layers and both join stages");
                ++tight.budget.maximum_records;
                const auto retry=take(v::build_ml_material_topology(definition,hosts,covers,tight));
                expect(retry.consumption().records==all.consumption().records&&
                    take(retry.level(base))->identity_key()==take(all.level(base))->identity_key(),
                    "fresh exact capacity reconstructs the same inherited three-level graph");
            }
            return all;
        };
        if(radial){
            const std::vector<v::CylindricalGridView> hosts{
                {"three split","native",{base,0},r,z[0],v::FullTurnUniformSectors{4},origin[0]},
                {"three split","native",{base+1,0},r,z[1],v::FullTurnUniformSectors{8},origin[1],true},
                {"three split","native",{base+2,0},r,z[2],v::FullTurnUniformSectors{16},origin[2],true}};
            return build(hosts);
        }
        const std::vector<double> rr{0,1},a{0,1,2,3,4},b{0,.5,1,1.5,2,2.5,3,3.5,4},
            c{0,.25,.5,.75,1,1.25,1.5,1.75,2,2.25,2.5,2.75,3,3.25,3.5,3.75,4};
        const std::vector<v::CylindricalBinaryGridView> hosts{
            {"three split","native",{base,0},rr,a,v::FullTurnUniformSectors{4},origin[0]},
            {"three split","native",{base+1,0},rr,b,v::FullTurnUniformSectors{8},origin[1],true},
            {"three split","native",{base+2,0},rr,c,v::FullTurnUniformSectors{16},origin[2],true}};
        return build(hosts);
    };
    (void)geometry(true);
    const auto single=geometry(false,true);
    const auto single_leaf=take(single.active_sources(base+2));
    expect(single_leaf.size()==1&&single_leaf.front().cells().size()==(radial?128u:32u)&&
        single.interface_pieces().size()==(radial?288u:40u),
        "one strictly interior finest band uses the same physical joins and owning hierarchy");
    const auto graph=geometry(false);
    const std::array<std::size_t,3> cells=radial?std::array<std::size_t,3>{48,160,256}:
        std::array<std::size_t,3>{16,48,64};
    const std::array<std::size_t,3> active=radial?std::array<std::size_t,3>{8,96,256}:
        std::array<std::size_t,3>{4,32,64};
    std::array<std::vector<v::ImplicitTopologySnapshot>,3> sources;
    for(std::size_t i=0;i<sources.size();++i){
        const auto layer=base+static_cast<unsigned>(i);
        const auto& level=*take(graph.level(layer));
        sources[i]=take(graph.active_sources(layer));
        std::size_t count=0;
        for(const auto& source:sources[i])count+=source.cells().size();
        expect(level.cells().size()==cells[i]&&level.fragments().size()==cells[i]&&count==active[i]&&
            sources[i].size()==std::array<std::size_t,3>{1,3,2}[i],
            "three real layers expose every active window and omit all ghost roots");
        const auto* next=i+1<sources.size()?take(graph.level(layer+1)):nullptr;
        expect(bool(level.source())==bool(next)&&(!next||level.source()->identity_key()==next->identity_key()),
            "the formal source retains the immediately finer level");
        for(const auto& body:level.fragments()){
            const auto& cell=level.cells().at(body.cell);
            expect(body.children.size()==(cell.covered?4u:0u),"a covered cell keeps its four real immediate child bodies");
            std::set<std::pair<std::string,std::size_t>> backed;
            for(const auto& child:body.children){
                expect(child.layer.ml==layer+1&&next,"an immediate parent never jumps across a physical layer");
                for(const auto& root:take(next->fragment(child.fragment))->roots)
                    expect(backed.emplace(*root.fragment.namespace_key(),root.fragment.ordinal()).second,
                        "the next layer contributes each true inherited root only once");
            }
            expect(body.roots.size()==(cell.covered?backed.size():1u),"formal parents retain the entire actual leaf inventory");
            for(const auto& root:body.roots)if(cell.covered)
                expect(backed.count({*root.fragment.namespace_key(),root.fragment.ordinal()})==1,"inherited roots belong to one actual immediate child");
        }
        for(const auto& face:level.faces())if(face.source_face){
            const auto& original=next->faces().at(*face.source_face);
            expect(face.original_face==original.original_face&&face.role==original.role&&
                face.geometry.finite_support().same_owner(original.geometry.finite_support()),
                "inherited geometry names the final immediate formal row after replacement");
        }
    }
    std::array<unsigned,3> pieces{};
    for(std::size_t i=0;i<graph.interface_pieces().size();++i){
        const auto& face=graph.interface_pieces()[i];
        const auto& a=face.sides[0];const auto& b=face.sides[1];
        const auto slot=a.active.layer.ml-base;
        expect(slot<2&&b.active.layer.ml==a.active.layer.ml+1&&!face.intermediate&&
            take(graph.opposite(i,a.active.fragment)).fragment==b.active.fragment&&
            take(graph.opposite(i,b.active.fragment)).fragment==a.active.fragment,
            "every transition uses one actual pair of adjacent active volumes");
        for(const auto& side:face.sides){
            unsigned owners=0;
            for(const auto& raw:sources[side.active.layer.ml-base])if(const auto found=raw.incidence(side.original.occurrence)){
                ++owners;
                expect((*found.value)->face==side.original.original_face&&(*found.value)->fragment==side.original.fragment,
                    "occurrence and finite donor keep their exact native bindings");
            }
            expect(owners==1,"a face-local ordinal resolves only in its actual native window namespace");
        }
        ++pieces[face.role==g::FaceRole::MaterialInterface?2:slot];
    }
    expect(pieces==(radial?std::array<unsigned,3>{32,384,128}:std::array<unsigned,3>{8,64,0}),
        "only the two genuine barrel cuts add embedded boundary patches");
    auto zero=run.budget;
    zero.maximum_evaluations=0;
    const auto index=take(v::build_active_material_interface_index(graph,zero));
    expect(index.faces().size()==(radial?180u:0u)&&index.select({"wall"},{"plasma"},"outlet").size()==(radial?52u:0u)&&
        index.consumption().evaluations==0,"the public index also includes native material faces from the independent coarse region");
    const std::vector<std::string> r{"0",radial?".07":"1"},z{"0",radial?".07":"4"};
    const v::CylindricalGridView target{"three split","MG",{base,1},r,z,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*take(graph.level(base)),target,
        {{radial?6u:1u,4u,radial?2u:4u},"collapsed",zero,{}}));
    std::size_t roots=0;
    for(const auto& fragment:mg.fragments())roots+=fragment.roots.size();
    expect(mg.fragments().size()==(radial?3u:1u)&&roots==active[0]+active[1]+active[2]&&mg.consumption().evaluations==0,
        "MG of the complete physical coarse layer preserves all roots and disconnected Hall walls");
}

void coincident_split_proofs(){
    constexpr unsigned base=29;
    constexpr Shape ratio{1,2,2};
    const auto exercise=[&](const auto& hosts,const v::CheckedDefinition& definition,unsigned axis,
        const std::vector<v::FineCellPresence>& middle,const std::vector<v::FineCellPresence>& leaf,
        bool high,std::size_t inner,std::size_t outer,std::size_t walls){
        const std::array<v::CylindricalMLCoverageView,2> covers{{{ratio,middle},{ratio,leaf}}};
        const auto run=options();
        d::AnalysisWork work{run.budget,{}};
        const auto result=take(d::prove_cylindrical_ml_coincident_bands_with_work(definition,hosts,covers,run,work));
        const auto& proof=result.outer;
        const auto& actual=proof.active;
        const auto& neighbor=result.inner.windows().at(result.outer_fine_window);
        expect(result.top.axis==axis&&neighbor.scope.fine&&proof.second_proof&&
            actual.coarse().cells().data()==result.top.sources[0]->cells().data()&&actual.fine().cells().data()==neighbor.snapshot.cells().data(),
            "the outer proof is bound to the actual top and touching finest native windows");
        std::size_t inner_count=0;
        for(const auto& join:result.inner.joins())inner_count+=join.connection.interface_pieces().size();
        expect(inner_count==inner&&actual.interface_pieces().size()==outer&&proof.middle_pieces.size()==outer,
            "the true outer and separated inner transitions have distinct certified coverings");
        std::size_t wall_count=0;
        for(std::size_t i=0;i<actual.interface_pieces().size();++i){
            const auto& piece=actual.interface_pieces()[i];
            const auto& first=proof.first_proof.interface_pieces().at(proof.middle_pieces[i]);
            const auto& second=proof.second_proof->interface_pieces().at(i);
            const auto& a=piece.sides[0];const auto& b=piece.sides[1];
            const auto fine_volume=b.volume.scope().cell;
            const auto sector=fine_volume.index[1]-origin[2][1];
            const auto axial_row=fine_volume.index[2]-origin[2][2];
            const auto phi=std::to_string(157*(2*sector+1))+"/800";
            const std::array<const char*,8> height{"1/320","3/320","5/320","7/320","49/1600","67/1600","85/1600","103/1600"};
            const v::ExactPhysicalPoint point{v::Coordinates::RPhiZ,axis==0?
                v::ExactVector3{"7/200",phi,height.at(axial_row)}:v::ExactVector3{"1/2",phi,high?"1":"3"}};
            expect(a.volume.scope().cell.layer.ml==base&&fine_volume.layer.ml==base+2&&
                a.donor_grid_sigma==(high?1:-1)&&b.donor_grid_sigma==-a.donor_grid_sigma&&
                take(piece.geometry.query(point)).location==v::FacePointState::Interior,
                "each exact physical tile owns one actual ML0/ML2 pair and the proper physical orientation");
            const auto& m0=first.sides[1];const auto& m1=second.sides[0];
            expect(proof.first_proof.fine().faces().data()==proof.second_proof->coarse().faces().data()&&
                m0.donor.same_object(m1.donor)&&m0.occurrence!=m1.occurrence&&m0.sigma==-m1.sigma&&
                first.role==second.role&&piece.geometry.finite_support().same_owner(second.geometry.finite_support()),
                "the lower and upper proofs share one finite middle donor with two opposing occurrences");
            for(unsigned side=0;side<2;++side){
                const auto normal=take(piece.outward_normals(side,point));
                expect(normal.finite_normals.size()==1&&normal.sigma==piece.sides[side].sigma,
                    "both finest evidence directions are evaluable on the shared finite tile");
            }
            wall_count+=piece.role==g::FaceRole::MaterialInterface;
        }
        expect(wall_count==walls&&result.consumption.records==work.used.records,"the private result owns the exact wall census and accounts for its shared build");
        using View=typename std::decay_t<decltype(hosts)>::value_type;
        const std::vector<View> public_hosts(hosts.begin(),hosts.end());
        const std::vector<v::CylindricalMLCoverageView> public_coverage(covers.begin(),covers.end());
        const auto graph=take(v::build_ml_material_topology(definition,public_hosts,public_coverage,run));
        const auto* coarse=take(graph.level(base));
        const auto* mid=take(graph.level(base+1));
        const auto* fine=take(graph.level(base+2));
        expect(graph.interface_pieces().size()==outer+inner&&coarse->source()&&mid->source(),
            "public graph publishes the inner and coincident outer interfaces with genuine adjacent source layers");
        std::set<std::size_t> mid_rows;
        unsigned logical=0,contributions=0;
        for(std::size_t row=0;row<coarse->faces().size();++row){
            const auto& face=coarse->faces()[row];
            if(!face.ml_interface||face.source_face)continue;
            ++logical;
            const auto links=take(coarse->immediate_face_sources(row));
            expect(links.size()==(axis==0?16u:4u),"each coarse logical face keeps all actual immediate clipped contributions");
            for(const auto& link:links){
                ++contributions;
                const auto& middle_face=mid->faces().at(link.face_row);
                const auto lower=take(mid->immediate_face_sources(link.face_row));
                expect(mid_rows.insert(link.face_row).second&&lower.size()==1&&
                    std::get<v::GeometricFaceRef>(link.geometry).finite_support().same_owner(middle_face.geometry.finite_support())&&
                    std::get<v::GeometricFaceRef>(lower.front().geometry).finite_support().same_owner(
                        fine->faces().at(lower.front().face_row).geometry.finite_support())&&link.source_to_face_sign==1,
                    "each real coarse contribution names an actual formal middle row with the correct next finite source");
            }
        }
        expect(logical==(axis==0?8u:4u)&&contributions==outer,
            "separated far bands do not split the near coarse logical faces into separate observations");
        if(axis==2&&high){
            auto tight=run;
            tight.budget.maximum_records=graph.consumption().records-1;
            const auto limited=v::build_ml_material_topology(definition,public_hosts,public_coverage,tight);
            expect(!limited&&limited.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
                "the total public build charges the retained face-source records in the same allowance");
            ++tight.budget.maximum_records;
            const auto replay=take(v::build_ml_material_topology(definition,public_hosts,public_coverage,tight));
            expect(replay.consumption().records==graph.consumption().records&&
                replay.interface_pieces().size()==graph.interface_pieces().size(),"whole-call capacity is sufficient on retry");
        }
        if(axis==2&&!high){
            auto tight=run.budget;
            tight.maximum_records=work.used.records;
            d::AnalysisWork limited{tight,{}};
            limited.used.records=1;
            const auto rejected=d::prove_cylindrical_ml_coincident_bands_with_work(definition,hosts,covers,run,limited);
            expect(!rejected&&rejected.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","the caller gets an honest shared quota failure");
            d::AnalysisWork retry{tight,{}};
            const auto replay=take(d::prove_cylindrical_ml_coincident_bands_with_work(definition,hosts,covers,run,retry));
            expect(replay.outer.active.interface_pieces().size()==outer&&replay.consumption.records==work.used.records,
                "exact retry recreates the certified coincident split without consuming an old draft");
        }
    };
    auto source=hall(v::Coordinates::RPhiZ,false,true).input();
    source.functions={{{"F"},"1"}};
    source.materials={{"plasma"}};
    source.rules={{{"gas"},{"plasma"},"F>0"}};
    const auto pure=take(v::check(std::move(source)));
    const std::vector<double> r{0,1},c{0,1,2,3,4},m{0,.5,1,1.5,2,2.5,3,3.5,4},
        f{0,.25,.5,.75,1,1.25,1.5,1.75,2,2.25,2.5,2.75,3,3.25,3.5,3.75,4};
    const std::array<v::CylindricalBinaryGridView,3> axial{{
        {"coincident split","native",{base,0},r,c,v::FullTurnUniformSectors{4},origin[0]},
        {"coincident split","native",{base+1,0},r,m,v::FullTurnUniformSectors{8},origin[1],true},
        {"coincident split","native",{base+2,0},r,f,v::FullTurnUniformSectors{16},origin[2],true}}};
    for(bool high:{false,true}){
        const auto middle=inventory(1,{1,8,8},high?d::CylindricalMLBand{2,8}:d::CylindricalMLBand{0,6},true);
        auto leaf=inventory(2,{1,16,16},{0,16},true);
        for(auto& row:leaf){
            const auto k=row.index[2]-origin[2][2];
            row.effective=high?(4<=k&&k<6)||(12<=k&&k<14):(2<=k&&k<4)||(10<=k&&k<12);
        }
        exercise(axial,pure,2,middle,leaf,high,48,16,0);
    }
    const std::vector<std::string> rings{"0",".0175",".025",".035",".045",".05",".06",".07"};
    Layout layout;layout.cr=layout.fr=rings;
    const auto radial=layout.views(base,true);
    const auto middle=inventory(1,{7,8,4},{3,7},true,0);
    for(unsigned remote:{5u,6u}){
        auto leaf=inventory(2,{7,16,8},{0,7},true,0);
        for(auto& row:leaf){
            const auto k=row.index[0]-origin[2][0];
            row.effective=k==3||k==remote;
        }
        for(bool reversed:{false,true})exercise(radial,hall(reversed?v::Coordinates::XYZ:v::Coordinates::RPhiZ,reversed),
            0,middle,leaf,true,remote==5?384:256,128,64);
    }
}

void full_middle_windows(){
    constexpr unsigned base=31;
    constexpr Shape ratio{1,2,1};
    const auto run=options();
    const auto exercise=[&](const auto& hosts,const v::CheckedDefinition& definition,bool radial){
        const auto axis=radial?0u:2u;
        const Shape middle=radial?Shape{6,8,2}:Shape{1,8,6},fine=radial?Shape{6,16,2}:Shape{1,16,6};
        const auto mid=inventory(1,middle,{0,6},true,axis);
        for(unsigned mask:{0u,20u,21u,32u,42u,63u}){
            auto effective=inventory(2,fine,{0,6},true,axis);
            for(auto& site:effective)site.effective=(mask>>(site.index[axis]-origin[2][axis]))&1u;
            std::reverse(effective.begin(),effective.end());
            const std::vector<v::CylindricalMLCoverageView> coverage{{ratio,mid},{ratio,effective}};
            const auto graph=take(v::build_ml_material_topology(definition,hosts,coverage,run));
            const auto* top=take(graph.level(base));
            const auto* parent=take(graph.level(base+1));
            const auto* leaf=take(graph.level(base+2));
            const auto empty=graph.active_source(base);
            expect(take(graph.active_sources(base)).empty()&&!empty&&
                empty.diagnostics.front().code=="CYLINDRICAL_ML_NEED_SOURCE_DATA"&&top->source()&&
                top->source()->identity_key()==parent->identity_key(),
                "full coverage owns a physical top layer without generating a top native window");
            const auto width=radial?2u:1u;
            std::array<unsigned,2> root_counts{};
            unsigned tiles=0;
            for(unsigned k=0;k<6;++k){
                const bool active=(mask>>k)&1u;
                root_counts[active]+=(active?16u:8u)*width;
                if(k&&active!=bool((mask>>(k-1))&1u))tiles+=16*width;
            }
            expect(top->cells().size()==24*width&&parent->cells().size()==48*width&&leaf->cells().size()==root_counts[1]&&
                graph.interface_pieces().size()==tiles,"the full top and middle lattices and physical interfaces match the actual selected mask");
            for(unsigned s=0;s<2;++s){
                const auto windows=take(graph.active_sources(base+1+s));
                std::size_t roots=0;
                for(const auto& native:windows)roots+=native.fragments().size();
                expect(roots==root_counts[s],"each layer publishes exactly its own native material roots");
            }
            std::set<std::pair<std::string,std::size_t>> roots;
            for(const auto& body:top->fragments()){
                expect(top->cells().at(body.cell).covered&&body.children.size()==2,"every top body inherits its two real same-material middle children");
                for(const auto& child:body.children)
                    expect(child.layer.ml==base+1&&take(parent->fragment(child.fragment))->material==body.material,
                        "the immediate parent chain does not skip an inherited middle body");
                for(const auto& root:body.roots)
                    expect(roots.emplace(*root.fragment.namespace_key(),root.fragment.ordinal()).second,
                        "native volume identity is counted only once on the complete coarse layer");
            }
            expect(roots.size()==root_counts[0]+root_counts[1],"all physical native roots reach the complete top");
            for(std::size_t row=0;row<top->faces().size();++row){
                const auto& face=top->faces()[row];
                const auto immediate=take(top->immediate_face_sources(row));
                expect(face.source_face&&immediate.size()==1&&immediate.front().face_row==*face.source_face&&
                    std::get<v::GeometricFaceRef>(immediate.front().geometry).finite_support().same_owner(
                        parent->faces().at(*face.source_face).geometry.finite_support()),
                    "every surviving top face retains its exact immediately finer whole formal support");
            }
            for(const auto& joint:graph.interface_pieces()){
                expect(joint.sides[0].active.layer.ml==base+1&&joint.sides[1].active.layer.ml==base+2&&!joint.intermediate,
                    "the actual exchange only uses adjacent middle and finest sources");
                const auto cell=joint.sides[1].original.volume.scope().cell.index;
                const auto knot=cell[axis]-origin[2][axis]+(joint.sides[1].original.donor_grid_sigma>0);
                const auto sector=cell[1]-origin[2][1];
                const std::array<const char*,7> radii{"0","7/400","1/40","7/200","1/20","3/50","7/100"};
                const auto phi=std::to_string(157*(2*sector+1))+"/800";
                const v::ExactPhysicalPoint point{v::Coordinates::RPhiZ,{radial?radii.at(knot):"1/2",phi,
                    radial?(cell[2]==origin[2][2]?"1/80":"1/20"):std::to_string(knot)}};
                expect(take(joint.geometry.query(point)).location==v::FacePointState::Interior,
                    "each common piece has a strict point at the actual layer transition");
                for(unsigned s=0;s<2;++s)
                    expect(take(joint.outward_normals(s,point)).finite_normals.size()==1,"both actual ML ends expose a physical outward normal");
            }
            if(mask==20||mask==21){
                auto zero=run.budget;
                zero.maximum_evaluations=0;
                const auto index=take(v::build_active_material_interface_index(graph,zero));
                expect(index.faces().size()==(radial?(mask==20?88u:96u):0u)&&index.consumption().evaluations==0,
                    "every true native and shared material surface is visible in the zero-evaluation active index");
                const std::vector<std::string> r{"0",radial?".07":"1"},z{"0",radial?".07":"6"};
                const v::CylindricalGridView target{"fully inherited","coarse MG",{base,1},r,z,v::FullTurnUniformSectors{1}};
                const auto mg=take(v::coarsen_material_topology(*top,target,{{radial?6u:1u,4u,radial?2u:6u},"full",zero,{}}));
                std::set<std::pair<std::string,std::size_t>> copied;
                for(const auto& body:mg.fragments())for(const auto& root:body.roots)
                    copied.emplace(*root.fragment.namespace_key(),root.fragment.ordinal());
                expect(copied==roots&&mg.fragments().size()==(radial?3u:1u)&&mg.consumption().evaluations==0,
                    "the inherited complete coarse lattice supports MG with all physical root components");
            }
            if(mask==20&&!radial){
                auto halo_hosts=hosts;
                halo_hosts[1].halo=true;
                const auto false_halo=v::build_ml_material_topology(definition,halo_hosts,coverage,run);
                expect(!false_halo&&false_halo.diagnostics.front().code=="CYLINDRICAL_ML_AXIAL_LAYOUT",
                    "a declared middle halo still requires an actual inactive allocation");
                auto incomplete=mid;
                incomplete.pop_back();
                const std::vector<v::CylindricalMLCoverageView> incomplete_parents{{ratio,incomplete},{ratio,effective}};
                const auto missing=v::build_ml_material_topology(definition,hosts,incomplete_parents,run);
                expect(!missing&&missing.diagnostics.front().code=="CYLINDRICAL_ML_PARTIAL_COVERAGE"&&
                    !missing.diagnostics.front().location.empty(),"preflight rejects a real incomplete parent before considering the full branch");
                auto limited=run;
                limited.budget.maximum_records=graph.consumption().records-1;
                const auto stopped=v::build_ml_material_topology(definition,hosts,coverage,limited);
                expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
                    "the public allowance accounts for all windows and full top inheritance together");
                ++limited.budget.maximum_records;
                const auto retry=take(v::build_ml_material_topology(definition,hosts,coverage,limited));
                expect(retry.consumption().records==graph.consumption().records&&retry.interface_pieces().size()==tiles,
                    "the exact total records suffice for a fresh clean retry");
            }
        }
    };
    auto input=hall(v::Coordinates::RPhiZ,false,true).input();
    input.functions={{{"F"},"1"}};
    input.materials={{"plasma"}};
    input.rules={{{"gas"},{"plasma"},"F>0"}};
    const auto pure=take(v::check(std::move(input)));
    const std::vector<double> r{0,1},z{0,1,2,3,4,5,6};
    const std::vector<v::CylindricalBinaryGridView> axial{
        {"whole middle","native",{base,0},r,z,v::FullTurnUniformSectors{4},origin[0]},
        {"whole middle","native",{base+1,0},r,z,v::FullTurnUniformSectors{8},origin[1]},
        {"whole middle","native",{base+2,0},r,z,v::FullTurnUniformSectors{16},origin[2]}};
    exercise(axial,pure,false);
    const std::vector<std::string> rings{"0",".0175",".025",".035",".05",".06",".07"},ends{"0",".025",".07"};
    const std::vector<v::CylindricalGridView> radial{
        {"whole middle","native",{base,0},rings,ends,v::FullTurnUniformSectors{4},origin[0]},
        {"whole middle","native",{base+1,0},rings,ends,v::FullTurnUniformSectors{8},origin[1]},
        {"whole middle","native",{base+2,0},rings,ends,v::FullTurnUniformSectors{16},origin[2]}};
    exercise(radial,hall(v::Coordinates::XYZ,true),true);
}

void multiple_middle_windows(){
    constexpr unsigned base=41;
    const Shape ratio{1,2,1};
    const auto run=options();
    const auto exercise=[&](const auto& hosts,const v::CheckedDefinition& definition,unsigned axis,unsigned middle,unsigned leaf){
        const bool radial=axis==0;
        const unsigned nz=radial?2:6,nr=radial?6:1,section_size=radial?2:1;
        auto mid=inventory(1,{nr,8,nz},{0,6},true,axis);
        auto fine=inventory(2,{nr,16,nz},{0,6},true,axis);
        const auto mark=[&](auto& cells,unsigned layer,unsigned mask){
            for(auto& cell:cells)cell.effective=(mask>>(cell.index[axis]-origin[layer][axis]))&1u;
        };
        mark(mid,1,middle);mark(fine,2,leaf);
        std::reverse(mid.begin(),mid.end());
        const std::vector<v::CylindricalMLCoverageView> coverage{{ratio,mid},{ratio,fine}};
        const auto graph=take(v::build_ml_material_topology(definition,hosts,coverage,run));
        std::array<unsigned,6> owner{};
        std::array<std::size_t,3> roots{},windows{};
        std::size_t common=0,outer=0;
        for(unsigned k=0;k<6;++k){
            const auto level=(leaf>>k&1)?2u:(middle>>k&1)?1u:0u;
            owner[k]=level;
            roots[level]+=(4u<<level)*section_size;
            if(!k||level!=owner[k-1])++windows[level];
            if(k&&level!=owner[k-1])common+=(4u<<std::max(level,owner[k-1]))*section_size;
            if(k&&std::min(level,owner[k-1])==0&&std::max(level,owner[k-1])==2)outer+=16*section_size;
        }
        for(unsigned level=0;level<3;++level){
            const auto originals=take(graph.active_sources(base+level));
            const auto singleton=graph.active_source(base+level);
            std::size_t count=0;
            for(const auto& original:originals)count+=original.fragments().size();
            expect(count==roots[level]&&originals.size()==windows[level]&&bool(singleton)==(windows[level]==1),
                "each layer exposes exactly its maximal original windows, even when formal bodies have no active roots");
        }
        expect(graph.interface_pieces().size()==common,"the composite contains exactly the physical resolution changes");
        std::size_t crossed=0;
        for(std::size_t row=0;row<common;++row){
            const auto& piece=graph.interface_pieces()[row];
            std::array<std::size_t,2> cells{};
            for(unsigned side=0;side<2;++side){
                const auto& end=piece.sides[side];
                const auto physical=end.active.layer.ml-base;
                const auto* level=take(graph.level(end.active.layer.ml));
                const auto& cell=level->cells().at(take(level->fragment(end.active.fragment))->cell);
                cells[side]=cell.key.index[axis]-origin[physical][axis];
                expect(!cell.covered&&owner.at(cells[side])==physical&&cell.key==end.original.volume.scope().cell&&
                    take(graph.opposite(row,end.active.fragment)).fragment==piece.sides[1-side].active.fragment,
                    "each physical piece connects its two actual uncovered original fragments");
            }
            expect(std::max(cells[0],cells[1])-std::min(cells[0],cells[1])==1,
                "the two actual sources are adjacent along the selected axis");
            crossed+=piece.intermediate.has_value();
        }
        expect(crossed==outer,"only actual ML0/2 connections preserve a common intermediate proof");

        auto zero=run.budget;
        zero.maximum_evaluations=0;
        const auto index=take(v::build_active_material_interface_index(graph,zero));
        if(radial){
            std::size_t eb=(4u<<std::max(owner[2],owner[3]))+(4u<<std::max(owner[3],owner[4]));
            for(auto i:{0u,1u,2u,4u,5u})eb+=4u<<owner[i];
            expect(index.faces().size()==eb,"both barrel walls and all outlet caps occur once in the active material index");
        }else expect(index.faces().empty(),"pure physical windows carry no material interface");
        const std::vector<std::string> r{"0",radial?".07":"1"},z{"0",radial?".07":"6"};
        const auto top=take(graph.level(base));
        const auto mid_level=take(graph.level(base+1));
        const v::CylindricalGridView target{"multiple middle MG","next",{base,1},r,z,v::FullTurnUniformSectors{1}};
        const auto mg=take(v::coarsen_material_topology(*top,target,{{nr,4,nz},"complete",zero,{}}));
        std::size_t retained=0;
        for(const auto& body:mg.fragments())retained+=body.roots.size();
        expect(retained==roots[0]+roots[1]+roots[2]&&mg.fragments().size()==(radial?3u:1u)&&mg.consumption().evaluations==0,
            "MG of the complete top layer retains all material branches and actual source roots");
        auto mid_target=target;
        mid_target.layer.ml=base+1;
        const auto gap=v::coarsen_material_topology(*mid_level,mid_target,{{nr,8,nz},"gap",zero,{}});
        auto missing=origin[1];
        while(middle>>(missing[axis]-origin[1][axis])&1u)++missing[axis];
        const auto missing_middle=d::cell_address({hosts[1].id,hosts[1].version,hosts[1].layer,missing});
        expect(!gap&&gap.diagnostics.front().code=="MG_CHILD_MISSING"&&gap.diagnostics.front().location==missing_middle,
            "sparse formal middle layers locate the actual missing child when used as complete MG input");
        auto fine_target=target;
        fine_target.layer.ml=base+2;
        const auto fine_gap=v::coarsen_material_topology(*take(graph.level(base+2)),fine_target,{{nr,16,nz},"gap",zero,{}});
        missing=origin[2];
        while(leaf>>(missing[axis]-origin[2][axis])&1u)++missing[axis];
        const auto missing_fine=d::cell_address({hosts[2].id,hosts[2].version,hosts[2].layer,missing});
        expect(!fine_gap&&fine_gap.diagnostics.front().code=="MG_CHILD_MISSING"&&fine_gap.diagnostics.front().location==missing_fine,
            "sparse finest layers report the first missing real fine cell before any coarsening");
        if(!radial&&middle==45&&leaf==36){
            auto full=run;
            full.budget.maximum_records=graph.consumption().records-1;
            const auto stopped=v::build_ml_material_topology(definition,hosts,coverage,full);
            expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","one short outer ledger fails atomically");
            ++full.budget.maximum_records;
            expect(take(v::build_ml_material_topology(definition,hosts,coverage,full)).consumption().records==graph.consumption().records,
                "the exact allowance recreates all actual windows and formal rows");
            mark(fine,2,leaf|2u);
            const std::vector<v::CylindricalMLCoverageView> escaped{{ratio,mid},{ratio,fine}};
            const auto bad=v::build_ml_material_topology(definition,hosts,escaped,run);
            expect(!bad&&bad.diagnostics.front().code=="CYLINDRICAL_ML_CHILD_SCOPE"&&
                !bad.diagnostics.front().location.empty(),"a complete fine section in a hole has no actual middle parent");
        }
    };
    auto input=hall(v::Coordinates::RPhiZ,false,true).input();
    input.functions={{{"F"},"1"}};
    input.materials={{"plasma"}};
    input.rules={{{"gas"},{"plasma"},"F>0"}};
    const auto pure=take(v::check(std::move(input)));
    const std::vector<double> r{0,1},z{0,1,2,3,4,5,6};
    const std::vector<v::CylindricalBinaryGridView> axial{
        {"middle holes","native",{base,0},r,z,v::FullTurnUniformSectors{4},origin[0]},
        {"middle holes","native",{base+1,0},r,z,v::FullTurnUniformSectors{8},origin[1],true},
        {"middle holes","native",{base+2,0},r,z,v::FullTurnUniformSectors{16},origin[2],true}};
    const std::vector<std::string> radial_edges{"0",".0175",".025",".035",".05",".06",".07"},ends{"0",".025",".07"};
    const std::vector<v::CylindricalGridView> radial{
        {"middle holes","native",{base,0},radial_edges,ends,v::FullTurnUniformSectors{4},origin[0]},
        {"middle holes","native",{base+1,0},radial_edges,ends,v::FullTurnUniformSectors{8},origin[1],true},
        {"middle holes","native",{base+2,0},radial_edges,ends,v::FullTurnUniformSectors{16},origin[2],true}};
    for(const auto& [middle,leaf]:std::array<std::pair<unsigned,unsigned>,5>{{{45,36},{45,45},{45,4},{45,32},{30,18}}}){
        exercise(axial,pure,2,middle,leaf);
        exercise(radial,hall(v::Coordinates::RPhiZ,false),0,middle,leaf);
        exercise(radial,hall(v::Coordinates::XYZ,true),0,middle,leaf);
    }
}

void partial_window_contacts(bool mixed,bool fine_high){
    const auto run=options();
    auto input=hall(v::Coordinates::XYZ,true).input();
    if(!mixed){
        input.functions={{{"F"},"1"}};
        input.materials={{"plasma"}};
        input.rules={{{"gas"},{"plasma"},"F>0"}};
    }
    const auto def=take(v::check(std::move(input)));
    const std::vector<std::string> rlo{"0",".035"},rhi{".035",".05",".07"},near{"0",".035",".05"};
    const std::vector<std::string> lo{"0",".025"},hi{".025",".07"},
        lo_fine=mixed?lo:std::vector<std::string>{"0",".0125",".025"},
        hi_fine=mixed?hi:std::vector<std::string>{".025",".05",".07"},
        whole=mixed?std::vector<std::string>{"0",".025",".07"}:std::vector<std::string>{"0",".07"};
    const auto view=[&](unsigned level,const auto& r,const auto& z,const char* name,Index first){
        return v::CylindricalGridView{name,"actual version",{17+level,0},r,z,v::FullTurnUniformSectors{4u<<level},first};
    };
    const auto make=[&](const auto& grid){
        auto built=take(v::build_material_topology(def,grid,run));
        if(!built.snapshot)throw std::runtime_error(built.failures.front().diagnostics.back().code);
        return std::move(*built.snapshot);
    };
    const auto coarse=make(view(0,fine_high?rlo:rhi,whole,"actual coarse whole",origin[0]));
    const auto lower=make(view(2,fine_high?rhi:rlo,lo_fine,"actual fine lower",origin[2]));
    const auto upper=make(view(1,fine_high?rhi:rlo,hi_fine,"actual middle upper",origin[1]));
    const Index proof_origin{-57,-19,39};
    const auto prove=[&](const auto& a,const auto& b,std::size_t z){
        std::vector<v::FineCellPresence> cells;
        for(const auto& cell:b.cells())if(cell.cell.index[0]==proof_origin[0]+fine_high)cells.push_back({cell.cell.index,true});
        d::NumericExecutionScope numeric;
        d::AnalysisWork work{run.budget,{}};
        d::AnalysisScope scope(work);
        return d::connect_cylindrical_ml_with_work(a,b,{{1,2,z},cells},run.limits,work,d::CylindricalMLDonors::RadialProof);
    };
    const auto w0=make(view(0,near,lo,"lower radial witness",proof_origin));
    const auto w1=make(view(1,near,lo,"lower radial witness",proof_origin));
    const auto w2=make(view(2,near,lo_fine,"lower radial witness",proof_origin));
    const auto lower01=prove(w0,w1,1),lower12=prove(w1,w2,lo_fine.size()-1);
    const auto p0=make(view(0,near,hi,"upper radial witness",proof_origin));
    const auto p1=make(view(1,near,hi_fine,"upper radial witness",proof_origin));
    const auto upper01=prove(p0,p1,hi_fine.size()-1);
    const d::CylindricalMLWindowContact upper_contact{upper,upper01,nullptr,{{{0,8},{0,hi_fine.size()-1}}}};
    const d::CylindricalMLWindowContact lower_contact{lower,lower01,&lower12,{{{0,16},{0,lo_fine.size()-1}}}};
    const auto bind=[&](const auto& contacts,d::AnalysisWork& work,const auto& limits){
        return d::bind_cylindrical_ml_window_contacts_with_work(coarse,contacts,0,fine_high,limits,work);
    };
    const std::vector<d::CylindricalMLWindowContact> ordered{lower_contact,upper_contact},reversed{upper_contact,lower_contact};
    d::AnalysisWork work{run.budget,{}};
    const auto bound=take(bind(ordered,work,run.limits));
    std::array<std::vector<v::ImplicitFaceId>,2> raw;
    const auto check=[&](const auto& join,unsigned k){
        const auto& active=join.active;
        const auto n=k==0?16:8;
        const auto& z=k==0?lo_fine:hi_fine;
        expect(active.coarse().identity_key()==coarse.identity_key()&&
            active.fine().identity_key()==(k==0?lower:upper).identity_key()&&
            join.second_proof.has_value()==(k==0)&&active.interface_pieces().size()==n*(z.size()-1),
            "each region binds the same full coarse graph to its actual differently numbered fine window and owns its proof");
        std::set<std::pair<std::int64_t,std::int64_t>> sites;
        for(std::size_t i=0;i<active.interface_pieces().size();++i){
            const auto& piece=active.interface_pieces()[i];
            const auto& a=piece.sides[0];const auto& b=piece.sides[1];
            const auto host=origin[k==0?2:1];
            const auto ids=b.volume.scope().cell.index;
            const auto j=ids[1]-host[1],iz=ids[2]-host[2];
            const auto phi=std::to_string(157*(2*j+1))+"/"+std::to_string(50*n);
            const std::array<std::array<const char*,2>,2> sample{{{{"1/160","3/160"}},{{"3/80","3/50"}}}};
            const v::ExactPhysicalPoint point{v::Coordinates::RPhiZ,{"7/200",phi,mixed?(k==0?"1/80":"1/20"):sample[k][iz]}};
            expect(sites.emplace(j,iz).second&&take(piece.geometry.query(point)).location==v::FacePointState::Interior,
                "each exact point identifies one finite tile at its true physical contact");
            expect(take(active.opposite(i,a.fragment))==b.fragment&&take(active.opposite(i,b.fragment))==a.fragment&&
                a.donor_grid_sigma==(fine_high?1:-1)&&a.sigma==-b.sigma&&
                piece.role==(mixed&&k==0?g::FaceRole::MaterialInterface:g::FaceRole::OrdinaryChannel),
                "actual pair, reference orientation and material role follow physical location rather than any local face ordinal");
            expect(take(piece.outward_normals(0,point)).finite_normals.size()==1&&take(piece.outward_normals(1,point)).finite_normals.size()==1,
                "both true donors give outward directions at the strict contact point");
            for(const auto& side:piece.sides){
                const auto site=take(side.donor.face().query(point));
                expect(std::any_of(site.pieces.begin(),site.pieces.end(),[&](const auto& hit){return hit.piece.same_object(side.donor);}),
                    "the reported original finite piece, in its actual source owner, covers this physical tile");
            }
            const auto sector=a.volume.scope().cell.index[1]-origin[0][1];
            if(!mixed&&k==1){
                const v::ExactPhysicalPoint split{v::Coordinates::RPhiZ,{"7/200",phi,"1/40"}};
                const auto* original=take(coarse.face(a.original_face));
                expect(raw[0][sector]==a.original_face&&take(original->geometry.query(split)).location==v::FacePointState::Interior,
                    "both contacts preserve one original coarse aperture, including interior at the artificial cut");
            }
            if(raw[k].size()<4)raw[k].assign(4,a.original_face);
            raw[k][sector]=a.original_face;
            if(k==0){
                const auto& first=join.first_proof.interface_pieces().at(join.middle_pieces.at(i)).sides[1];
                const auto& last=join.second_proof->interface_pieces().at(i).sides[0];
                expect(first.donor.same_object(last.donor)&&first.occurrence!=last.occurrence&&first.sigma==-last.sigma,
                    "the composed contact retains the same exact native intermediate donor with both opposite occurrences");
            }
        }
    };
    check(bound[0],0);check(bound[1],1);
    d::AnalysisWork permuted{run.budget,{}};
    const auto exchanged=take(bind(reversed,permuted,run.limits));
    for(std::size_t k=0;k<bound.size();++k){
        const auto& original=bound[k].active.interface_pieces();
        const auto& reordered=exchanged[1-k].active.interface_pieces();
        expect(original.size()==reordered.size(),"each input contact retains its own actual support on permutation");
        for(std::size_t i=0;i<original.size();++i)
            expect(original[i].geometry.key()==reordered[i].geometry.key()&&original[i].sides[0].occurrence==reordered[i].sides[0].occurrence&&
                original[i].sides[1].occurrence==reordered[i].sides[1].occurrence,"input order leaves both exact source occurrences and finite support unchanged");
    }
    for(const auto& invalid:{std::vector<d::CylindricalMLWindowContact>{lower_contact},
        std::vector<d::CylindricalMLWindowContact>{lower_contact,upper_contact,lower_contact}}){
        d::AnalysisWork control{run.budget,{}};
        const auto stopped=bind(invalid,control,run.limits);
        expect(!stopped&&stopped.diagnostics.front().code=="CYLINDRICAL_ML_COVERAGE"&&!stopped.diagnostics.front().location.empty(),
            "omission or duplicate overlap cannot publish even two individually certified contacts");
    }
    if(mixed){
        const auto c=view(1,rhi,whole,"axial middle inventory",origin[1]);
        const auto f=view(2,rhi,whole,"axial fine inventory",origin[2]);
        const auto refined=inventory(2,{2,16,2},{0,1},false);
        const auto axial=take(v::build_ml_material_topology(def,c,f,{{1,2,1},refined},run));
        unsigned ordinary=0,eb=0;
        for(const auto& piece:axial.connection()->interface_pieces()){
            ordinary+=piece.role==g::FaceRole::OrdinaryChannel;
            eb+=piece.role==g::FaceRole::MaterialInterface;
        }
        expect(ordinary==16&&eb==16&&bound[0].active.interface_pieces().size()==16&&bound[1].active.interface_pieces().size()==8,
            "the three actual contact surfaces account for 32 EB and 24 ordinary pieces");
        auto cut=upper_contact;--cut.tangential[0].upper;
        d::AnalysisWork short_contact{run.budget,{}};
        const auto missing_sector=bind(std::vector<d::CylindricalMLWindowContact>{lower_contact,cut},short_contact,run.limits);
        expect(!missing_sector&&missing_sector.diagnostics.front().code=="CYLINDRICAL_ML_NEED_SOURCE_DATA"&&
            !missing_sector.diagnostics.front().location.empty(),"a proof tile outside the declared fine tangential range has no actual donor");
        auto limits=run.limits;limits.maximum_pieces=23;
        d::AnalysisWork short_quota{run.budget,{}};
        const auto above_quota=bind(ordered,short_quota,limits);
        expect(!above_quota&&above_quota.diagnostics.front().code=="CYLINDRICAL_ML_BUDGET",
            "the material limit counts both contacts together before publishing any of them");
        auto budget=run.budget;budget.maximum_records=work.used.records-1;
        d::AnalysisWork limited{budget,{}};
        const auto stopped=bind(ordered,limited,run.limits);
        expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","combined contact claims consume the shared allowance");
        ++budget.maximum_records;
        d::AnalysisWork retry{budget,{}};
        expect(take(bind(ordered,retry,run.limits)).size()==2&&retry.used.records==work.used.records&&retry.used.evaluations==0,
            "same exact allowance reproduces the full physical join with no original source evaluation");
    }
}

void mixed_axes_hierarchy(){
    constexpr unsigned base=51;
    auto source=hall(v::Coordinates::RPhiZ,false,true).input();
    source.functions={{{"F"},"1"}};
    source.materials={{"plasma"}};
    source.rules={{{"gas"},{"plasma"},"F>0"}};
    const auto pure=take(v::check(std::move(source)));
    const auto run=options();
    auto zero=run.budget;zero.maximum_evaluations=0;
    const std::vector<double> whole{0,1},halves{0,.5,1},quarters{0,.25,.5,.75,1};
    const std::array<const std::vector<double>*,3> cuts{&whole,&halves,&quarters};
    for(const unsigned axis:{0u,2u})for(const bool high:{false,true})for(const bool leaf_high:{false,true}){
        const auto tangent=2-axis;
        std::vector<v::CylindricalBinaryGridView> hosts;
        std::array<std::vector<v::FineCellPresence>,2> owners;
        for(unsigned s=0;s<3;++s){
            const auto sectors=4u<<s;
            hosts.push_back({"mixed axis","actual host",{base+s,0},axis==0?halves:*cuts[s],axis==2?halves:*cuts[s],
                v::FullTurnUniformSectors{sectors},origin[s],s!=0});
            if(s==0)continue;
            for(unsigned k=0;k<2;++k)for(unsigned t=0;t<(1u<<s);++t)for(unsigned j=0;j<sectors;++j){
                auto where=origin[s];where[axis]+=k;where[tangent]+=t;where[1]+=j;
                owners[s-1].push_back({where,k==high&&(s==1||(t>=2)==leaf_high)});
            }
        }
        const Shape ratio{axis==0?1u:2u,2,axis==2?1u:2u};
        const auto build=[&](const auto& settings){
            return v::build_ml_material_topology(pure,hosts,{{ratio,owners[0]},{ratio,owners[1]}},settings);
        };
        const auto graph=take(build(run));
        expect(graph.interface_pieces().size()==56,"a single directional change publishes all three contact surfaces");
        const std::array<std::size_t,3> roots{4,8,32};
        for(unsigned s=0;s<3;++s){
            const auto originals=take(graph.active_sources(base+s));
            expect(originals.size()==1&&originals.front().fragments().size()==roots[s],"each actual layer has exactly one original rectangular window");
        }
        const auto* top=take(graph.level(base));
        const auto* middle=take(graph.level(base+1));
        const auto see=[&](const auto& layer,const auto& point){
            auto row=layer.faces().size();
            for(std::size_t n=0;n<layer.faces().size();++n){
                if(take(layer.faces()[n].geometry.query(point)).location!=v::FacePointState::Interior)continue;
                expect(row==layer.faces().size(),"each strict point belongs to one formal opening at this level");
                row=n;
            }
            expect(row<layer.faces().size(),"the true ordinary opening contains each physical test point");
            return row;
        };
        std::set<std::size_t> coarse_rows;
        for(unsigned sector=0;sector<4;++sector){
            const auto point=[&](const char* t){
                return v::ExactPhysicalPoint{v::Coordinates::RPhiZ,{axis==0?"1/2":t,std::to_string(157*(8*sector+1))+"/800",axis==2?"1/2":t}};
            };
            const auto seam=point("1/2");
            const auto original=see(*top,seam);
            coarse_rows.insert(original);
            const auto sources=take(top->immediate_face_sources(original));
            unsigned boundary=0;
            for(const auto& contribution:sources){
                const auto hit=take(std::get<v::GeometricFaceRef>(contribution.geometry).query(seam));
                if(hit.location==v::FacePointState::Boundary){
                    expect(hit.lowest_atom_dimension==1,"the finer resolution transition retains its real curve");++boundary;
                }
            }
            expect(boundary==2,"both finite contributions meet on the interior curve of the coarse opening");
            for(const auto* t:{"1/8","3/8","5/8","7/8"}){
                const auto inside=point(t);
                expect(see(*top,inside)==original,"coarse ordinary opening remains one connected face across both contacts");
                const auto next=see(*middle,inside);
                unsigned hits=0;
                for(const auto& contribution:sources){
                    if(take(std::get<v::GeometricFaceRef>(contribution.geometry).query(inside)).location!=v::FacePointState::Interior)continue;
                    expect(contribution.face_row==next,"exact physical contribution gives the real immediately finer row");++hits;
                }
                expect(hits==1,"every open part of the coarse face is covered precisely once");
            }
        }
        expect(coarse_rows.size()==4,"one logical coarse opening is retained for each actual coarse sector");
        const v::CylindricalBinaryGridView target{"mixed axes","MG",{base,1},whole,whole,v::FullTurnUniformSectors{1}};
        const auto mg=take(v::coarsen_material_topology(*top,target,{{axis==0?2u:1u,4,axis==2?2u:1u},"all",zero,{}}));
        expect(mg.fragments().size()==1&&mg.fragments().front().roots.size()==44&&mg.consumption().evaluations==0,
            "full coarse MG preserves all three source windows without original evaluations");
        const std::vector<double> normal=high?std::vector<double>{.5,1}:std::vector<double>{0,.5};
        const std::vector<double> fine_tangent=leaf_high?std::vector<double>{.5,1}:std::vector<double>{0,.5};
        for(unsigned s:{1u,2u}){
            const auto* level=take(graph.level(base+s));
            auto full=hosts[s-1];full.layer={base+s,1};full.halo=false;
            const auto missing=v::coarsen_material_topology(*level,full,{ratio,"sparse whole host",zero,{}});
            const auto& host=hosts[s];
            std::optional<Index> first_missing;
            for(std::size_t i=0;i+1<host.radial_edges.size()&&!first_missing;++i)
                for(std::size_t j=0;j+1<host.axial_edges.size()&&!first_missing;++j){
                    const auto n=axis==0?i:j,t=axis==0?j:i;
                    if(n!=high||(s==2&&(t>=2)!=leaf_high)){
                        auto where=origin[s];where[0]+=i;where[2]+=j;first_missing=where;
                    }
                }
            expect(first_missing.has_value(),"a switched finer layer has actual missing host children");
            const auto expected=d::cell_address({host.id,host.version,host.layer,*first_missing});
            if(!missing){
                const auto& issue=missing.diagnostics.front();
                if(issue.code!="MG_CHILD_MISSING"||issue.location!=expected)
                    throw std::runtime_error("whole-host MG reported "+issue.code+" "+issue.location+" for "+expected);
            }
            expect(!missing,"the exact whole-host request must reject absent children on the sparse switched layer");

            auto shifted=axis==0?halves:*cuts[s-1];
            shifted.back()=std::nextafter(shifted.back(),2.0);
            const v::CylindricalBinaryGridView off_edge{full.id,full.version,full.layer,shifted,full.axial_edges,full.angular,full.first_cell};
            const auto misaligned=v::coarsen_material_topology(*level,off_edge,{ratio,"one ULP outside",zero,{}});
            expect(!misaligned&&misaligned.diagnostics.front().code=="MG_GRID_ALIGNMENT"&&
                misaligned.diagnostics.front().location==full.id+"/axis/0/edge/"+std::to_string(shifted.size()-1),
                "a whole-host shape with a wrong exact edge remains an alignment error");
            auto invalid_ratio=ratio;invalid_ratio[0]=7;
            const auto indivisible=v::coarsen_material_topology(*level,full,{invalid_ratio,"wrong ratio",zero,{}});
            expect(!indivisible&&indivisible.diagnostics.front().code=="MG_NONDIVISIBLE",
                "an infeasible ratio is still a grid error rather than a missing-child result");

            const auto& inner=s==1?whole:fine_tangent;
            const v::CylindricalBinaryGridView local{"mixed axes","cropped MG",{base+s,1},axis==0?normal:inner,
                axis==2?normal:inner,v::FullTurnUniformSectors{4u<<(s-1)}};
            const auto open=v::coarsen_material_topology(*level,local,{ratio,"actual crop",zero,{}});
            expect(!open&&open.diagnostics.front().code=="MG_SOURCE_OPEN_LAYER",
                "the aligned cropped target still reaches the check for true external-layer incidences");
            if(s==2){
                const auto native=take(v::make_mg_base(*take(graph.active_source(base+s)),zero));
                const auto local_mg=take(v::coarsen_material_topology(native,local,{ratio,"standalone native crop",zero,{}}));
                std::size_t total=0;
                for(const auto& body:local_mg.fragments())total+=body.roots.size();
                expect(total==roots[s]&&local_mg.consumption().evaluations==0,
                    "legal MG on a standalone original crop retains all native roots");
            }
        }
        if(axis==0&&high&&leaf_high){
            auto tight=run;tight.budget.maximum_records=graph.consumption().records-1;
            const auto limited=build(tight);
            expect(!limited&&limited.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","one missing record prevents a partial topology publication");
            ++tight.budget.maximum_records;
            expect(take(build(tight)).consumption().records==graph.consumption().records,"one shared exact allowance suffices on retry");
            for(auto& cell:owners[1])if(cell.index[0]==origin[2][0]&&cell.index[2]<origin[2][2]+2)cell.effective=true;
            const auto outside=build(run);
            expect(!outside&&outside.diagnostics.front().code=="CYLINDRICAL_ML_CHILD_SCOPE"&&
                !outside.diagnostics.front().location.empty(),"the dimensional change cannot cover a location outside its effective parent");
        }
    }

    const std::vector<std::string> r{"0",".035",".05",".07"},z{"0",".025",".07"},end{"0",".07"};
    std::vector<v::CylindricalGridView> hosts;
    std::array<std::vector<v::FineCellPresence>,2> owners;
    for(unsigned s=0;s<3;++s){
        const auto sectors=4u<<s;
        hosts.push_back({"Hall mixed axis","actual",{base+s,0},r,z,v::FullTurnUniformSectors{sectors},origin[s]});
        if(s==0)continue;
        for(unsigned i=1;i<3;++i)for(unsigned k=0;k<(s==1?2u:1u);++k)for(unsigned j=0;j<sectors;++j){
            auto where=origin[s];where[0]+=i;where[1]+=j;where[2]+=k;owners[s-1].push_back({where,true});
        }
    }
    const auto result=take(v::build_ml_material_topology(hall(v::Coordinates::XYZ,true),hosts,
        {{{1,2,1},owners[0]},{{1,2,1},owners[1]}},run));
    const auto eb=take(v::build_active_material_interface_index(result,zero));
    expect(result.interface_pieces().size()==56&&eb.faces().size()==52&&eb.consumption().evaluations==0,
        "Hall mixed axes preserve 56 genuine shared tiles and all 52 active EB");
    const v::CylindricalGridView target{"Hall mixed axis","MG",{base,1},end,end,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*take(result.level(base)),target,{{3,4,2},"all",zero,{}}));
    std::set<std::size_t> sizes;
    for(const auto& body:mg.fragments())sizes.insert(body.roots.size());
    expect(sizes==std::set<std::size_t>{4,16,36}&&mg.consumption().evaluations==0,
        "each original inner wall, outer wall and plasma branch survives the full coarse MG");
}

void fold_window_proofs(bool eb,bool sign_reverse,bool high,bool unequal){
    constexpr unsigned base=76;
    using Connection=v::CylindricalMLConnection;
    v::Input input;input.coordinates=v::Coordinates::XYZ;
    input.functions={{{"psi"},eb?(sign_reverse?".5-z":"z-.5"):"1"}};
    input.materials={{"A"}};
    if(eb){
        input.materials.push_back({"B"});
        input.rules={{{"lower"},{"A"},sign_reverse?"psi>0":"psi<0"},{{"upper"},{"B"},sign_reverse?"psi<0":"psi>0"}};
    }else input.rules={{{"whole"},{"A"},"psi>0"}};
    const auto definition=take(v::check(std::move(input)));
    const auto run=options();
    const auto counts=unequal?std::array<std::size_t,5>{4,12,24,48,96}:std::array<std::size_t,5>{4,8,16,32,64};
    const std::vector<std::string> r=unequal?std::vector<std::string>{"0",".5","1"}:std::vector<std::string>{"0","1"};
    const std::vector<std::string> z{"0",".5","1"};
    const auto first=[](unsigned stage){return Index{-31+3*static_cast<std::int64_t>(stage),61-7*static_cast<std::int64_t>(stage),
        -29+11*static_cast<std::int64_t>(stage)};};
    const auto native=[&](unsigned stage){
        const v::CylindricalGridView grid{"coincident stack","actual host",{base+stage,0},r,z,v::FullTurnUniformSectors{counts[stage]},first(stage)};
        d::AnalysisWork work{run.budget,{}};
        d::AnalysisScope scope(work);
        return d::publish_cylindrical_ml_window(definition,d::read_cylindrical_grid(grid,run.limits),run,work);
    };
    const auto pair=[&](const auto& a,const auto& b,unsigned next,bool fine_high,std::size_t factor){
        std::vector<v::FineCellPresence> cells;
        for(const auto& row:b.cells())if(row.cell.index[2]==first(next)[2]+fine_high)cells.push_back({row.cell.index,true});
        d::AnalysisWork work{run.budget,{}};
        d::AnalysisScope scope(work);
        return d::connect_cylindrical_ml_with_work(a,b,{{1,factor,1},cells},run.limits,work,d::CylindricalMLDonors::AxialProof);
    };
    std::vector<v::ImplicitTopologySnapshot> owners;
    for(unsigned s=0;s<counts.size();++s)owners.push_back(native(s));
    std::vector<Connection> adjacent;
    auto zero=run.budget;zero.maximum_evaluations=0;
    const auto fold=[&](const std::vector<Connection>& relations,d::AnalysisWork& work){
        return d::fold_cylindrical_ml_window_proofs_with_work(relations,run.limits,work);
    };
    for(unsigned s=1;s<counts.size();++s){
        adjacent.push_back(pair(owners[s-1],owners[s],s,high,counts[s]/counts[s-1]));
        d::AnalysisWork work{zero,{}};
        const auto chain=take(fold(adjacent,work));
        const auto& composed=chain.connection();
        expect(composed.coarse().identity_key()==owners.front().identity_key()&&composed.fine().identity_key()==owners[s].identity_key()&&
            composed.interface_pieces().size()==counts[s]*(r.size()-1)&&chain.consumption().evaluations==0,
            "any number of certified adjacent proofs preserves the two actual terminal owners and finest finite support without new evaluations");
        for(std::size_t row=0;row<composed.interface_pieces().size();++row){
            const auto& piece=composed.interface_pieces()[row];
            expect(piece.role==(eb?g::FaceRole::MaterialInterface:g::FaceRole::OrdinaryChannel)&&
                piece.sides[0].sigma==-piece.sides[1].sigma&&piece.sides[0].donor_grid_sigma==(high?1:-1),
                "the folded finite connection keeps the original surface role and both actual terminal directions");
            const auto trace=take(chain.evidence(row,work));
            expect(trace.size()==s-1,"one proof step exists for each actual intermediate physical layer");
            const auto indices=piece.sides[1].volume.scope().cell.index;
            const auto azimuth=std::to_string(157*(2*(indices[1]-first(s)[1])+1))+"/"+std::to_string(50*counts[s]);
            const v::ExactPhysicalPoint p{v::Coordinates::RPhiZ,{indices[0]==first(s)[0]?"1/4":"3/4",azimuth,"1/2"}};
            expect(take(piece.geometry.query(p)).location==v::FacePointState::Interior,
                "each folded item has its exact strict point on the real finest finite patch");
            for(unsigned i=0;i<trace.size();++i){
                const auto& step=trace[i];
                const auto* a=take(step.proof.incidence(step.occurrences[0]));
                const auto* b=take(step.proof.incidence(step.occurrences[1]));
                const auto finite=take(step.donor.face().query(p));
                expect(step.proof.faces().data()==owners[i+1].faces().data()&&a->face==b->face&&a->side!=b->side&&a->sigma==-b->sigma&&
                    std::any_of(finite.pieces.begin(),finite.pieces.end(),[&](const auto& hit){return hit.piece.same_object(step.donor);}),
                    "the same strict physical point reaches both original occurrences on every actual intermediate proof owner");
            }
        }
        const auto bad=chain.evidence(composed.interface_pieces().size(),work);
        expect(!bad&&bad.diagnostics.front().code=="HIERARCHY_INTERFACE_ADDRESS","invalid piece rows cannot read neighboring intermediate evidence");
        if(s==4&&unequal){
            auto tight=zero;tight.maximum_records=chain.consumption().records-1;
            d::AnalysisWork bounded{tight,{}};
            const auto stopped=fold(adjacent,bounded);
            expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
                "one short record aborts the shared proof ancestry without a partial result");
            ++tight.maximum_records;
            d::AnalysisWork retry{tight,{}};
            expect(take(fold(adjacent,retry)).consumption().records==tight.maximum_records,
                "fresh retry with the exact allowance retains the same finite proof chain");
        }
    }
    if(!unequal)return;
    bool wrong_ratio=false;
    try{(void)pair(owners[0],owners[1],1,high,counts[1]/counts[0]+1);}
    catch(const d::Failure& issue){wrong_ratio=issue.diagnostic.code=="CYLINDRICAL_ML_RATIO"&&!issue.diagnostic.location.empty();}
    expect(wrong_ratio,"a wrong integer ratio cannot supply a certified adjacent proof to the chain");
    const auto rejects=[&](const std::vector<Connection>& wrong,const char* code){
        d::AnalysisWork work{zero,{}};
        const auto result=fold(wrong,work);
        expect(!result&&result.diagnostics.front().code==code&&!result.diagnostics.front().location.empty(),
            "a different actual proof scope, direction or missing support retains its located diagnostic");
    };
    rejects({adjacent[0],adjacent[2]},"CYLINDRICAL_ML_PROOF_CHAIN");
    const auto replaced=pair(native(1),owners[2],2,high,counts[2]/counts[1]);
    rejects({adjacent[0],replaced},"CYLINDRICAL_ML_PROOF_CHAIN");
    const auto opposite=pair(owners[1],owners[2],2,!high,counts[2]/counts[1]);
    rejects({adjacent[0],opposite},"CYLINDRICAL_ML_PROOF_CHAIN");
    {
        d::AnalysisWork work{zero,{}};
        d::AnalysisScope scope(work);
        const auto a=d::restrict_cylindrical_ml_window_proof(adjacent[0],0,{0,1},run.limits,work);
        const auto b=d::restrict_cylindrical_ml_window_proof(adjacent[1],0,{0,1},run.limits,work);
        rejects({adjacent[0],b},"CYLINDRICAL_ML_COVERAGE");
        expect(take(fold({a,b},work)).connection().interface_pieces().size()==counts[2],
            "matching exactly bounded partial regions compose without inventing coverage elsewhere");
    }
    const auto skipped=take([&]{
        d::AnalysisWork work{zero,{}};
        return fold({adjacent[0],adjacent[1]},work);
    }()).connection();
    rejects({skipped,adjacent[2]},"CYLINDRICAL_ML_LAYERS");
}

void public_coincident_stack(unsigned hosts,bool radial,bool fine_high,bool material,bool reverse){
    constexpr unsigned base=118;
    v::Input input;input.coordinates=v::Coordinates::RPhiZ;
    const auto variable=radial?"r":"z";
    input.functions={{{"psi"},material?(reverse?".5-"+std::string(variable):std::string(variable)+"-.5"):"1"}};
    input.materials={{"A"}};
    if(material){
        input.materials.push_back({"B"});
        input.rules={{{"lower"},{"A"},reverse?"psi>0":"psi<0"},{{"upper"},{"B"},reverse?"psi<0":"psi>0"}};
    }else input.rules={{{"whole"},{"A"},"psi>0"}};
    const auto definition=take(v::check(std::move(input)));
    auto run=options();
    const std::vector<std::string> split{"0",".5","1"},whole{"0","1"};
    std::vector<v::CylindricalGridView> grids;
    std::vector<std::vector<v::FineCellPresence>> original_inventory(hosts-1);
    std::vector<v::CylindricalMLCoverageView> coverage;
    const auto starts=[](std::int64_t l){return Index{-9-7*l,47-3*l,-37+5*l};};
    const auto axis=radial?0u:2u;
    for(unsigned l=0;l<hosts;++l){
        const auto n=4u<<l;
        const auto origin=starts(l);
        grids.push_back({"public adjacent stack","one physical cut",{base+l,0},radial?split:whole,radial?whole:split,
            v::FullTurnUniformSectors{n},origin});
        if(l==0)continue;
        for(unsigned j=0;j<n;++j){
            auto index=origin;
            index[axis]+=fine_high;
            index[1]+=j;
            original_inventory[l-1].push_back({index,true});
        }
        coverage.push_back({{1,2,1},original_inventory[l-1]});
    }
    const auto build=[&](const auto& options){return v::build_ml_material_topology(definition,grids,coverage,options);};
    const auto hierarchy=take(build(run));
    const auto atom_count=4u<<(hosts-1);
    expect(hierarchy.interface_pieces().size()==atom_count,"a public coincident stack publishes the full actual end exactly once");
    const v::ExactPhysicalPoint point{v::Coordinates::RPhiZ,{radial?"1/2":"1/4","1/67",radial?"1/4":"1/2"}};
    std::size_t hit_count=0;
    for(std::size_t row=0;row<atom_count;++row){
        const auto& piece=hierarchy.interface_pieces()[row];
        const auto trace=take(hierarchy.intermediate_sources(row));
        expect(trace.size()==hosts-2&&piece.intermediate&&piece.intermediate->donor.same_object(trace.front().donor),
            "the public ordered trace also preserves the first legacy intermediate");
        expect(piece.role==(material?g::FaceRole::MaterialInterface:g::FaceRole::OrdinaryChannel)&&
            piece.sides[0].active.layer.ml==base&&piece.sides[1].active.layer.ml==base+hosts-1&&
            take(hierarchy.opposite(row,piece.sides[0].active.fragment)).fragment==piece.sides[1].active.fragment&&
            take(hierarchy.opposite(row,piece.sides[1].active.fragment)).fragment==piece.sides[0].active.fragment,
            "every public end piece has its actual oriented role and both active endpoint addresses");
        if(take(piece.geometry.query(point)).location!=v::FacePointState::Interior)continue;
        ++hit_count;
        for(unsigned j=0;j<trace.size();++j){
            const auto& step=trace[j];
            const auto* layer=take(hierarchy.level(base+j+1));
            const auto* a=take(step.proof.incidence(step.occurrences[0]));
            const auto* b=take(step.proof.incidence(step.occurrences[1]));
            const auto donor=take(step.donor.face().query(point));
            expect(step.inherited.layer.ml==base+j+1&&a->face==b->face&&a->sigma==-b->sigma&&
                !take(layer->fragment(step.inherited.fragment))->children.empty()&&
                std::any_of(donor.pieces.begin(),donor.pieces.end(),[&](const auto& hit){return hit.piece.same_object(step.donor);}),
                "the actual original support and formal intermediate remain reachable at every rank");
        }
    }
    expect(hit_count==1&&!hierarchy.intermediate_sources(atom_count),"a strict end point belongs to exactly one active atom");
    std::vector<std::size_t> rows;
    for(unsigned l=0;l<hosts;++l){
        const auto& level=*take(hierarchy.level(base+l));
        expect(take(hierarchy.active_sources(base+l)).size()==std::size_t(l==0||l+1==hosts)&&
            level.fragments().size()==(l==0?8u:4u<<l),"only actual original windows publish, while every true formal layer has bodies");
        const auto count=rows.size();
        for(std::size_t i=0;i<level.faces().size();++i)
            if(level.faces()[i].ml_interface&&take(level.faces()[i].geometry.query(point)).location==v::FacePointState::Interior)
                rows.push_back(i);
        expect(rows.size()==count+1,"one formal opening is accessible at each rank of the chain");
    }
    for(unsigned l=0;l+1<hosts;++l){
        const auto& level=*take(hierarchy.level(base+l));
        std::size_t hit=0;
        for(const auto& part:take(level.immediate_face_sources(rows[l]))){
            const auto& bounded=std::get<v::GeometricFaceRef>(part.geometry);
            if(take(bounded.query(point)).location!=v::FacePointState::Interior)continue;
            expect(part.face_row==rows[l+1]&&std::abs(part.source_to_face_sign)==1,
                "immediate finite coverage points to the true row on the next layer");
            ++hit;
        }
        expect(hit==1,"immediate finite support covers the selected strict point exactly once");
    }
    auto zero=run.budget;zero.maximum_evaluations=0;
    const auto active=take(v::build_active_material_interface_index(hierarchy,zero));
    expect(active.faces().size()==(material?atom_count:0),"actual EB index does not also enumerate intermediate witnesses");
    const v::CylindricalGridView target{"solver","one cell",{base,1},whole,whole,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*take(hierarchy.level(base)),target,
        {{radial?2u:1u,4u,radial?1u:2u},"one cell",zero,{}}));
    std::size_t roots=0;
    for(const auto& body:mg.fragments())roots+=body.roots.size();
    expect(roots==atom_count+4&&mg.fragments().size()==(material?2u:1u)&&mg.consumption().evaluations==0,
        "whole-host MG consumes true topology with all original roots and no expression evaluations");
    if(hosts==5&&!radial&&material){
        auto tight=run;
        tight.budget.maximum_records=hierarchy.consumption().records-1;
        const auto stopped=build(tight);
        expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","one short record aborts a public stack");
        ++tight.budget.maximum_records;
        expect(take(build(tight)).interface_pieces().size()==atom_count,"exact record budget reliably rebuilds the whole stack");
        coverage.back().refinement_ratio[1]=3;
        const auto wrong=build(run);
        expect(!wrong&&wrong.diagnostics.front().code=="CYLINDRICAL_ML_RATIO","wrong ratio is rejected by the actual adjacent host");
    }
}

void public_distinct_stack(bool reverse_end,bool alternating=false){
    constexpr unsigned base=101,hosts=5;
    v::Input input;input.coordinates=v::Coordinates::RPhiZ;
    input.functions={{{"side"},alternating?".4-r":".5-r"}};
    input.materials={{"inside"},{"outside"}};
    input.rules={{{"lower"},{"inside"},"side>0"},{{"upper"},{"outside"},"side<0"}};
    const auto definition=take(v::check(std::move(input)));
    const auto run=options();
    const std::vector<std::string> radius=alternating?std::vector<std::string>{"0",".2",".4",".6",".8","1"}:
        std::vector<std::string>{"0",".25",".5",".75","1"};
    const std::vector<std::string> whole{"0","1"};
    const std::array<std::array<unsigned,2>,hosts-1> upper{{{1,4},{2,4},{2,4},{3,4}}};
    const std::array<std::array<unsigned,2>,hosts-1> folded{{{1,4},{1,3},{2,3},{2,3}}};
    const std::array<std::array<unsigned,2>,hosts-1> switches{{{1,5},{1,4},{2,4},{2,3}}};
    const auto& ranges=alternating?switches:reverse_end?folded:upper;
    std::vector<v::CylindricalGridView> grids;
    std::array<std::vector<v::FineCellPresence>,hosts-1> inventory;
    std::vector<v::CylindricalMLCoverageView> coverage;
    for(std::int64_t l=0;l<hosts;++l){
        const auto sectors=4u<<l;
        const Index first{-63+5*l,89-7*l,-17+13*l};
        grids.push_back({"different physical ends","radial material cut",{base+static_cast<unsigned>(l),0},radius,whole,
            v::FullTurnUniformSectors{sectors},first});
        if(!l)continue;
        auto& effective=inventory[l-1];
        for(unsigned i=ranges[l-1][0];i<ranges[l-1][1];++i)
            for(unsigned j=0;j<sectors;++j)effective.push_back({{first[0]+i,first[1]+j,first[2]},true});
        coverage.push_back({{1,2,1},effective});
    }
    const auto graph=take(v::build_ml_material_topology(definition,grids,coverage,run));
    using Pair=std::array<unsigned,2>;
    const auto pairs=alternating?std::vector<Pair>{{0,2},{2,4},{3,4},{1,3}}:
        reverse_end?std::vector<Pair>{{0,2},{2,4},{1,4}}:std::vector<Pair>{{0,1},{1,3},{3,4}};
    std::vector<std::size_t> counts(pairs.size());
    for(std::size_t row=0;row<graph.interface_pieces().size();++row){
        const auto& patch=graph.interface_pieces()[row];
        const auto left=patch.sides[0].active,right=patch.sides[1].active;
        for(std::size_t k=0;k<pairs.size();++k)if(left.layer.ml==base+pairs[k][0]&&right.layer.ml==base+pairs[k][1]){
            ++counts[k];
            const auto sources=take(graph.intermediate_sources(row));
            expect(sources.size()==pairs[k][1]-pairs[k][0]-1&&
                patch.role==(k==1?g::FaceRole::MaterialInterface:g::FaceRole::OrdinaryChannel),
                "the actual shared plane determines role and crossed hosts, even when windows reverse physical order");
            for(std::size_t j=0;j<sources.size();++j)
                expect(sources[j].inherited.layer.ml==left.layer.ml+j+1&&
                    take(take(graph.level(sources[j].inherited.layer.ml))->fragment(sources[j].inherited.fragment)),
                    "each crossed host owns the actual inherited formal body");
        }
    }
    const auto expected=alternating?std::vector<std::size_t>{16,64,64,32}:
        reverse_end?std::vector<std::size_t>{16,64,64}:std::vector<std::size_t>{8,32,64};
    expect(counts==expected&&graph.interface_pieces().size()==(alternating?176u:reverse_end?144u:104u),
        "all actual cuts cover precisely their physical range");

    std::array<std::size_t,hosts> roots{};
    for(unsigned l=0;l<hosts;++l){
        const auto windows=take(graph.active_sources(base+l));
        if(!windows.empty())roots[l]=windows.front().fragments().size();
    }
    const auto expected_roots=alternating?std::array<std::size_t,hosts>{4,8,16,32,64}:
        reverse_end?std::array<std::size_t,hosts>{4,8,16,0,64}:std::array<std::size_t,hosts>{4,8,0,32,64};
    expect(roots==expected_roots,
        "only actual windows own original fragments in a mixed-position stack");
    auto zero=run.budget;zero.maximum_evaluations=0;
    const v::CylindricalGridView target{"whole domain","one physical cell",{base,1},whole,whole,v::FullTurnUniformSectors{1}};
    const auto mg=take(v::coarsen_material_topology(*take(graph.level(base)),target,{{radius.size()-1,4,1},"whole topology",zero,{}}));
    const auto selected=take(v::build_active_material_interface_index(graph,zero));
    expect(selected.faces().size()==counts[1]&&mg.consumption().evaluations==0&&mg.fragments().size()==2,
        "only active physical EB is indexed, and the complete coarsest layer coarse-grains without re-evaluation");
    const auto inside=alternating||reverse_end?20u:12u;
    const auto outside=alternating?104u:reverse_end?72u:96u;
    for(const auto& body:mg.fragments())
        expect(body.roots.size()==(body.material.value=="inside"?inside:outside),
            "MG preserves the separately connected lower and upper physical material roots");
}
}

int main()try{
    windows(v::Coordinates::RPhiZ,0,false,false,true);
    windows(v::Coordinates::XYZ,3,true,false,false);
    windows(v::Coordinates::RPhiZ,3,false,true,true);
    binary();
    two_walls_in_one_cell(false);
    two_walls_in_one_cell(true);
    source_identity();
    public_hierarchy(false,false);
    const auto detached=public_hierarchy(true,false);
    expect(detached.size()==1&&take(detached[0].proof.incidence(detached[0].occurrences[0]))->face==
        take(detached[0].proof.incidence(detached[0].occurrences[1]))->face,
        "the independently returned intermediate record owns both original occurrences after releasing the hierarchy");
    public_hierarchy(false,true);
    public_two_layers();
    upper_ordinary_cut(v::Coordinates::RPhiZ,false);
    upper_ordinary_cut(v::Coordinates::XYZ,true);
    outer_ordinary_parity();
    active_material_faces();
    active_material_face_handles();
    public_separate_bands();
    three_separated_bands(false);
    three_separated_bands(true);
    coincident_split_proofs();
    full_middle_windows();
    multiple_middle_windows();
    partial_window_contacts(false,true);
    partial_window_contacts(false,false);
    partial_window_contacts(true,true);
    mixed_axes_hierarchy();
    fold_window_proofs(false,false,true,false);
    fold_window_proofs(true,false,false,false);
    fold_window_proofs(true,true,true,true);
    public_coincident_stack(4,false,false,false,false);
    public_coincident_stack(5,false,true,true,true);
    public_coincident_stack(5,true,false,true,false);
    public_distinct_stack(false);
    public_distinct_stack(true);
    public_distinct_stack(false,true);
    errors();
    std::cout<<checks<<" cylindrical active window checks\n";
    return 0;
}catch(const std::exception& e){
    std::cerr<<"after "<<checks<<" checks: "<<e.what()<<'\n';
    return 1;
}

// 2026-12-03 14:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 15:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 13:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
