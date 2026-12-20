// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string_view>
#include <tuple>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
using Index=std::array<std::int64_t,3>;
std::size_t checks=0;
void expect(bool yes,const char* message){
    ++checks;
    if(!yes)throw std::runtime_error(message);
}
template<class T>T take(g::Result<T> outcome){
    if(!outcome){
        const auto& d=outcome.diagnostics.front();
        throw std::runtime_error(d.code+" "+d.location+" "+d.message);
    }
    return std::move(*outcome.value);
}
v::AnalysisBudget budget(){
    v::AnalysisBudget out;
    out.maximum_nodes=1<<27;
    out.maximum_records=1<<29;
    out.maximum_comparisons=1<<27;
    out.maximum_evaluations=1<<24;
    out.maximum_traces=1<<18;
    out.maximum_location_calls=1<<23;
    return out;
}
v::MaterialTopologyOptions options(){
    v::MaterialTopologyOptions opts;
    opts.version="externally laid out";
    opts.geometry_version="same checked source";
    opts.budget=budget();
    return opts;
}
v::CheckedDefinition definition(bool split){
    v::Input in;
    in.functions={{{"F"},split?"y-.375":"y-4"}};
    in.materials={{"low"},{"high"}};
    in.rules={{{"minus"},{"low"},"F<0"},{{"plus"},{"high"},"F>0"}};
    return take(v::check(std::move(in)));
}
v::ExactPhysicalPoint point(const std::string& x,const std::string& y,const std::string& z="1/2"){
    return {v::Coordinates::XYZ,{x,y,z}};
}
v::MLMaterialTopology timed(const v::CheckedDefinition& model,const v::StaticMLLayoutView& view,const char* label){
    const auto start=std::chrono::steady_clock::now();
    auto graph=take(v::build_ml_material_topology(model,view,options()));
    const auto seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout<<label<<" fine cells="<<graph.fine().cells().size()
        <<" fine eval="<<graph.fine().consumption().evaluations
        <<" total eval="<<graph.consumption().evaluations
        <<" records="<<graph.consumption().records<<" time="<<seconds<<" s\n";
    return graph;
}
const v::HierarchyFragmentRecord& fragment(const v::HierarchyLevel& level,const v::HierarchyFragmentId& id){
    return *take(level.fragment(id));
}
void absent(const v::HierarchyLevel& level,const v::ExactPhysicalPoint& p){
    for(const auto& f:level.fragments())
        expect(take(level.query(f.id,p,budget())).state==v::FragmentPointState::Outside,
            "a ghost or unlisted fine interior cannot be located in any active fine volume");
}
void membership(const v::HierarchyLevel& level,v::HierarchyFragmentId id,const std::string& x,const std::string& y){
    expect(take(level.query(id,point(x,y),budget())).state==v::FragmentPointState::Interior,
        "actual material volume failed to locate its independent interior witness");
}
void reciprocity(const v::MLMaterialTopology& graph,std::size_t row){
    const auto& piece=graph.interface_pieces()[row];
    expect(piece.role==g::FaceRole::OrdinaryChannel&&piece.sides[0].sigma==-piece.sides[1].sigma&&
        (piece.sides[0].sigma==1||piece.sides[0].sigma==-1),"common piece records both opposing physical outward signs");
    for(unsigned side=0;side<2;++side){
        const auto& owner=piece.sides[side].active;
        const auto incidences=take(graph.interface_pieces(owner));
        expect(std::count(incidences.begin(),incidences.end(),row)==1,"reverse map must include each true common occurrence exactly once");
        const auto opposite=take(graph.opposite(row,owner));
        const auto& expected=piece.sides[1-side].active;
        expect(opposite.fragment==expected.fragment&&opposite.layer.ml==expected.layer.ml,"actual opposite active material body");
        const auto* formal=take(graph.formal_face(row,side));
        expect(formal->ml_interface&&formal->role==g::FaceRole::OrdinaryChannel&&formal->sides[0].fragment&&formal->sides[1].fragment&&
            formal->original_face==piece.sides[side].original_face,"interface edge resolves to its actual finite formal face");
    }
}
struct Split {
    v::CartesianGrid3 coarse{"coarse","global",{},{{{"0","1","2","3"},{"0","1"},{"0","1"}}},{-7,5,-2},false,false};
    v::CartesianGrid3 fine{"fine","global",{1,0},{{{"-.5","0",".5","1","1.5","2","2.5","3","3.5"},{"0","1"},{"0","1"}}},
        {-20,11,42},false,true};
    std::vector<Index> covered{{-7,5,-2},{-5,5,-2}};
    std::vector<v::GridCellRange> direct{{{-6,5,-2},{-5,6,-1}}};
    std::vector<v::FineCellPresence> cells{{{-19,11,42},true},{{-18,11,42},true},{{-15,11,42},true},{{-14,11,42},true},
        {{-20,11,42},false},{{-17,11,42},false}};
    v::StaticMLLayoutView layout()const{
        return {coarse,fine,{{-20,11,42},{-12,12,43}},{2,1,1},covered,direct,&cells};
    }
};

void hole(){
    v::CartesianGrid3 coarse{"coarse ring window","physical",{},
        {{{"0","1","2","3"},{"0","1","2","3"},{"0","1"}}},{-7,5,-2},false,false};
    v::CartesianGrid3 fine{"fine ring window","physical",{1,0},
        {{{"0",".5","1","1.5","2","2.5","3"},{"0","1","2","3"},{"0","1"}}},{-20,11,42},false,false};
    const v::GridCellRange window{{-20,11,42},{-14,14,43}};
    std::vector<Index> covered;
    std::vector<v::FineCellPresence> present;
    for(std::int64_t x=0;x<3;++x)for(std::int64_t y=0;y<3;++y){
        if(x==1&&y==1)continue;
        covered.push_back({-7+x,5+y,-2});
        for(std::int64_t offset=0;offset<2;++offset)present.push_back({{-20+2*x+offset,11+y,42},true});
    }
    const std::vector<v::GridCellRange> direct{{{-6,6,-2},{-5,7,-1}}};
    const auto model=definition(false);
    const auto sparse=timed(model,{coarse,fine,window,{2,1,1},covered,direct,&present},"connected fine ring with one direct coarse hole");
    expect(sparse.fine().cells().size()==16&&sparse.fine().fragments().size()==16&&sparse.coarse().fragments().size()==9&&
        sparse.interface_pieces().size()==6,"only actual fine ring and center direct coarse cell are published");
    std::size_t same=0,cross=0;
    for(const auto& face:sparse.fine().faces()){
        if(face.role!=g::FaceRole::OrdinaryChannel)continue;
        expect(face.sides[0].fragment&&face.sides[1].fragment,"a hole boundary is a real two-sided active coarse/fine interface");
        if(face.ml_interface)++cross;
        else{
            ++same;
            expect(face.sides[0].layer->ml==1&&face.sides[1].layer->ml==1,
                "physically adjacent fine cells share a two-sided same-level opening");
        }
    }
    expect(same==20&&cross==6,"same-level openings are not replaced by interfaces across the connected mask");
    std::map<std::size_t,std::size_t> tile_count;
    for(std::size_t i=0;i<sparse.interface_pieces().size();++i){
        reciprocity(sparse,i);
        ++tile_count[*sparse.interface_pieces()[i].formal_faces[0]];
    }
    expect(tile_count.size()==4&&std::count_if(tile_count.begin(),tile_count.end(),[](const auto& item){return item.second==2;})==2,
        "true hole perimeter has four actual coarse supports and splits the two tangentially refined faces");
    absent(sparse.fine(),point("3/2","3/2"));
    auto inherited=budget();inherited.maximum_evaluations=0;
    const v::CartesianGrid3 last{"MG real","one coarse cell",{0,1},{{{"0","3"},{"0","3"},{"0","1"}}},{},false,false};
    const auto aggregate=take(v::coarsen_material_topology(sparse.coarse(),last,{{3,3,1},"inherit",inherited,{}}));
    expect(aggregate.fragments().size()==1&&aggregate.fragments().front().roots.size()==17&&aggregate.consumption().evaluations==0,
        "ordinary holes compose into a complete physical MG source with 16 effective fine and one direct root");
    membership(aggregate,aggregate.fragments().front().id,"3/2","3/2");
    auto wrong=fine;
    wrong.layer.mg=1;
    const auto unavailable=v::coarsen_material_topology(sparse.fine(),wrong,{{2,1,1},"must have children",inherited,{}});
    expect(!unavailable&&unavailable.diagnostics.front().code=="MG_CHILD_MISSING"&&
        unavailable.diagnostics.front().location.find("/-18/12/42")!=std::string::npos,"whole fine-layer MG rejects a real missing child at the physical hole");
    covered.push_back({-6,6,-2});
    auto contradictory=fine;
    contradictory.halo=true;
    present.push_back({{-18,12,42},true});
    present.push_back({{-17,12,42},true});
    const std::vector<v::GridCellRange> no_direct;
    const auto no_ghost=v::build_ml_material_topology(model,{coarse,contradictory,window,{2,1,1},covered,no_direct,&present},options());
    expect(!no_ghost&&no_ghost.diagnostics.front().code=="ML_FINE_HALO_SCOPE",
        "halo declaration with every actual allocation cell effective retains its prior rejection");
    const auto full=timed(model,{coarse,fine,window,{2,1,1},covered,no_direct},"dense fine reference over the same allocation");
    expect(full.fine().cells().size()==18&&full.interface_pieces().empty()&&
        sparse.fine().consumption().evaluations<full.fine().consumption().evaluations,
        "publication and original source work follow actual effective membership");
}

void curved_window(const v::ImplicitTopologySnapshot& original,std::array<std::size_t,5> counts){
    using Carrier=std::tuple<int,std::int64_t,std::array<std::int64_t,2>>;
    std::set<Carrier> faces,edges,actual_faces,actual_edges;
    for(const auto& cell:original.cells()){
        for(int axis=0;axis<3;++axis){
            const auto& p=cell.cell.index;
            std::array<std::int64_t,2> tangent{};
            for(int a=0,k=0;a<3;++a)if(a!=axis)tangent[k++]=p[a];
            for(int orientation:{0,1})faces.emplace(axis,p[axis]+orientation,tangent);
            for(int u:{0,1})for(int w:{0,1})
                edges.emplace(axis,p[axis],std::array<std::int64_t,2>{tangent[0]+u,tangent[1]+w});
        }
    }
    std::array<std::size_t,3> roles{};
    for(const auto& face:original.faces()){
        if(const auto* grid=face.geometry.grid_face())actual_faces.emplace(grid->axis,grid->fixed_index,grid->tangent_index);
        if(face.role==g::FaceRole::MaterialInterface)++roles[0];
        else if(face.role==g::FaceRole::OrdinaryChannel)++roles[1];
        else if(face.role==g::FaceRole::PhysicalExterior)++roles[2];
    }
    for(const auto& feature:original.features())if(const auto* curve=feature.geometry.boundary_curve()){
        if(const auto* edge=std::get_if<v::GridEdgeKey>(&curve->carrier()))
            actual_edges.emplace(edge->axis,edge->interval_index,edge->fixed_index);
    }
    expect(original.cells().size()==counts[0]&&original.fragments().size()==2*counts[0]&&
        roles==std::array<std::size_t,3>{counts[0],counts[1],counts[2]},
        "only actual source bodies, same-level channels and single-sided exposures are published");
    expect(faces==actual_faces&&edges==actual_edges&&faces.size()==counts[3]&&edges.size()==counts[4],
        "the original face and edge carriers exactly equal the union over actual active cells");
}

v::CheckedDefinition curved_definition(const std::string& expression){
    v::Input input;
    input.functions={{{"curve"},expression}};
    input.materials={{"low"},{"high"}};
    input.rules={{{"minus"},{"low"},"curve<0"},{{"plus"},{"high"},"curve>0"}};
    return take(v::check(std::move(input)));
}
void curved_host_holes(bool wider){
    const auto model=curved_definition("z-.25-.5*y*y");
    const std::vector<std::string> unit{"0","1"},base{"0",".25",".5","1"},middle{".25",".375",".5"};
    const auto coarse_x=wider?std::vector<std::string>{"0",".25",".5",".75","1"}:base;
    const auto fine_x=wider?std::vector<std::string>{".25",".375",".5",".625",".75"}:middle;
    const v::CartesianGrid3 c{"coarse curved","mask",{10,0},{{coarse_x,base,unit}},{-11,21,-7},false,false};
    const v::CartesianGrid3 f{"fine curved","mask",{11,0},{{fine_x,middle,unit}},{51,-38,8},false,false};
    std::vector<v::FineCellPresence> rows;
    for(int x=0;x<(wider?4:2);++x)for(int y=0;y<2;++y)rows.push_back({{51+x,-38+y,8},true});
    auto opt=options();
    const std::array<std::size_t,3> ratio{2,2,1};
    const auto h=take(v::build_ml_material_topology(model,{c,f},{{ratio,rows}},opt));
    const auto coarse=take(h.active_sources(10));
    const auto fine=take(h.active_sources(11));
    const auto* top=take(h.level(10));
    const auto* bottom=take(h.level(11));
    expect(coarse.size()==1&&fine.size()==1,"one connected active original per actual host");
    curved_window(coarse.front(),wider?std::array<std::size_t,5>{10,20,60,50,80}:std::array<std::size_t,5>{8,16,48,40,64});
    curved_window(fine.front(),wider?std::array<std::size_t,5>{8,20,40,38,59}:std::array<std::size_t,5>{4,8,24,20,33});
    for(const auto& cell:coarse.front().cells())
        expect(cell.cell.index!=Index{-10,22,-7}&&(!wider||cell.cell.index!=Index{-9,22,-7}),
            "a covered parent is not present in its active original window");
    std::size_t lower_curved=0,upper_curved=0;
    expect(h.interface_pieces().size()==(wider?24u:16u),"each side of the refined hole carries exactly its two material openings per tile");
    for(std::size_t i=0;i<h.interface_pieces().size();++i){
        const auto& p=h.interface_pieces()[i];
        const auto sources=take(h.interface_sources(i));
        const auto* carrier=sources[1].donor.face().grid_face();
        expect(carrier&&p.formal_faces[0]&&p.formal_faces[1],"both physical endpoints retain their carrier and formal rows");
        const auto axis=carrier->axis;
        const auto& body=fragment(*bottom,p.sides[1].active.fragment);
        const bool low=body.material.value=="low";
        expect(p.role==g::FaceRole::OrdinaryChannel&&fragment(*top,p.sides[0].active.fragment).material==body.material&&
            take(h.opposite(i,p.sides[1].active)).fragment==p.sides[0].active.fragment&&p.sides[0].sigma==-p.sides[1].sigma,
            "cross-level open support joins the actual matching materials and opposing signs");
        if(axis==0){
            expect(!p.geometry.exact_polygon()&&p.geometry.native_support(),"curved x opening retains its true native finite support");
            const auto sample=point("1/4","5/16","307/1024");
            const auto hit=take(p.geometry.query(sample,opt.budget));
            expect(hit.state==v::GeometryQueryState::Complete,"the original non-linear restriction has a complete finite point query");
            if(hit.location==v::FacePointState::Interior){if(low)++lower_curved;else ++upper_curved;}
        }else{
            const bool lower=sources[1].cell.index[1]==-38;
            const auto* area=p.geometry.exact_polygon_area();
            expect(axis==1&&area&&*area==(low?(lower?"9/256":"3/64"):(lower?"23/256":"5/64")),
                "each affine y opening retains the independent exact face area");
        }
        for(unsigned s=0;s<2;++s){
            const auto& source=sources[s];
            const auto* use=take(source.snapshot.incidence(source.occurrence));
            expect(use->face==p.sides[s].original_face&&use->sigma==p.sides[s].donor_grid_sigma&&
                source.cell.layer.ml==10+s&&source.sigma==p.sides[s].sigma,
                "the cross-level binding keeps the actual original occurrence and physical host");
        }
        const auto children=take(top->immediate_face_sources(*p.formal_faces[0]));
        expect(std::count_if(children.begin(),children.end(),[&](const auto& child){
            return child.face_row==*p.formal_faces[1]&&child.source_to_face_sign==1;
        })==1,"every formal coarse face retains its actual finer support");
    }
    expect(lower_curved==0&&upper_curved==1,"the point above the curve and below the chord is in exactly one upper opening");
    auto zero=opt.budget;zero.maximum_evaluations=0;
    const v::CartesianGrid3 target{"coarsened curved","mask",{10,1},{{unit,unit,unit}},{4,-2,17},false,false};
    const auto mg=take(v::coarsen_material_topology(*top,target,{{wider?4u:3u,3,1},"whole original roots",zero,{}}));
    expect(mg.fragments().size()==2&&mg.consumption().evaluations==0&&
        std::all_of(mg.fragments().begin(),mg.fragments().end(),[&](const auto& body){return body.roots.size()==(wider?18u:12u);}),
        "complete MG retains each material's actual roots with no original evaluation");
    if(wider)return;
    opt.budget.maximum_records=h.consumption().records;
    expect(take(v::build_ml_material_topology(model,{c,f},{{ratio,rows}},opt)).consumption().records==opt.budget.maximum_records,
        "selected grid planning, original assembly and interface publication share the actual record bill");
    --opt.budget.maximum_records;
    const auto stopped=v::build_ml_material_topology(model,{c,f},{{ratio,rows}},opt);
    expect(!stopped&&stopped.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","one record below the measured work stops the masked host");
    for(std::size_t cap:{128,5973}){
        auto limited=options();
        limited.budget.maximum_comparisons=cap;
        const auto result=v::build_ml_material_topology(model,{c,f},{{ratio,rows}},limited);
        expect(!result&&result.diagnostics.front().code=="ANALYSIS_COMPARISON_BUDGET"&&
            result.diagnostics.front().location.find("/analysis")!=std::string::npos,
            "the original comparison stop precedes boundary assembly diagnostics");
    }
    const auto singular=curved_definition("z-.25-.5*y*y+0*(1/(x-.125))");
    const auto invalid=v::build_ml_material_topology(singular,{c,f},{{ratio,rows}},options());
    expect(!invalid&&invalid.diagnostics.front().code=="DIVISION_DOMAIN","an actual active cell retains the original domain diagnostic");
    rows.front().effective=false;
    const auto incomplete=v::build_ml_material_topology(model,{c,f},{{ratio,rows}},options());
    expect(!incomplete&&incomplete.diagnostics.front().code=="ML_CHILD_MISSING","a ghost cannot substitute for a required real child");
}
}

int main(int argc,char* argv[])try{
    if(argc!=2||std::string_view(argv[1])!="hole")throw std::runtime_error("expected hole");
    hole();
    curved_host_holes(false);
    curved_host_holes(true);
    std::cout<<checks<<" sparse fine checks passed\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<"sparse fine check "<<checks<<": "<<error.what()<<'\n';
    return 1;
}

// 2026-12-03 00:38 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 00:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:31 +0800 | Kunpeng Zhong | edit (Codex-assisted)
