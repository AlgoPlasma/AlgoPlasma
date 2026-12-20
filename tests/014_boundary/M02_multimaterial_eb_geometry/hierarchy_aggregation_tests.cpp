// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_aggregation_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include <algoplasma/geometry/finite_geometry.hpp>
#include <algorithm>
#include <chrono>
#include <cfenv>
#include <iostream>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
namespace {
std::size_t assertions=0;
void check(bool ok,const char* message){++assertions;if(!ok)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result){
    if(!result){
        const auto& issue=result.diagnostics.front();
        throw std::runtime_error(issue.code+" "+issue.message+" at "+issue.location);
    }
    return std::move(*result.value);
}
v::AnalysisBudget budget(){
    v::AnalysisBudget b;
    b.maximum_records=32'000'000;b.maximum_nodes=8'000'000;b.maximum_comparisons=5'000'000;
    b.maximum_evaluations=1'000'000;b.maximum_traces=65536;b.maximum_location_calls=65536;
    return b;
}
v::Input input(bool enclosed){
    v::Input in;in.materials={{"lower"},{"upper"}};
    if(enclosed){
        in.functions={{{"a"},"x-.2"},{{"b"},"y-.2"},{{"c"},"z-.2"},{{"d"},"1.15-x-y-z"}};
        in.rules={{{"negative"},{"lower"},"a>0 && b>0 && c>0 && d>0"},
                  {{"positive"},{"upper"},"a<0 || b<0 || c<0 || d<0"}};
    }else {
        in.functions={{{"f"},"y-.375"}};
        in.rules={{{"negative"},{"lower"},"f<0"},{{"positive"},{"upper"},"f>0"}};
    }
    return in;
}
v::ImplicitTopologySnapshot fine(bool enclosed,bool two_coarse=false){
    const auto def=take(v::check(input(enclosed)));v::MaterialTopologyRequest request;
    request.grid.id=enclosed?"fine tetrahedron":two_coarse?"joined plane":"fine plane";
    request.grid.version=request.geometry_version=request.version="floor 1";
    request.grid.first_cell={-3,8,13};request.worker_count=1;
    for(auto& axis:request.grid.edges)axis=two_coarse?std::vector<std::string>{"0","1"}:std::vector<std::string>{"0",".5","1"};
    if(two_coarse)request.grid.edges[0]={"0","1","2"};
    request.budget=budget();
    request.budget.maximum_nodes=134'217'728;request.budget.maximum_records=536'870'912;
    request.budget.maximum_comparisons=67'108'864;request.budget.maximum_evaluations=33'554'432;
    request.budget.maximum_traces=262144;request.budget.maximum_location_calls=16'777'216;
    request.budget.line.maximum_refinement_steps=256;
    if(enclosed){
        request.budget.maximum_nodes=1'073'741'824;request.budget.maximum_records=2'147'483'648ULL;
        request.budget.maximum_comparisons=536'870'912;request.budget.maximum_evaluations=33'554'432;
        request.budget.maximum_traces=262144;request.budget.maximum_location_calls=16'777'216;
        request.budget.line.maximum_refinement_steps=256;
    }
    auto built=take(v::build_material_topology(def,request));
    if(!built.snapshot){
        for(const auto& attempt:built.failures)for(const auto& issue:attempt.diagnostics)
            std::cerr<<attempt.stage<<' '<<issue.code<<' '<<issue.message<<' '<<issue.location<<'\n';
        throw std::runtime_error("actual native fine topology unavailable");
    }
    return std::move(*built.snapshot);
}
d::HierarchyAggregationRequest request_for(const v::ImplicitTopologySnapshot& source,bool enclosed,bool mg=false){
    d::HierarchyAggregationRequest request{};
    request.purpose=enclosed||mg?d::HierarchyPurpose::MGCoarsening:d::HierarchyPurpose::MLInheritance;
    request.source_identity=source.identity_key();request.source_signature=source.signature();request.geometry_version="floor 1";
    request.source_layer=enclosed||mg?g::LayerKey{0,0}:g::LayerKey{1,0};
    request.standalone_source=!enclosed&&!mg;
    request.parent_grid.id="coarse physical lattice";request.parent_grid.version="floor 2";
    request.parent_grid.layer=enclosed||mg?g::LayerKey{0,1}:g::LayerKey{};
    request.parent_grid.first_cell=request.parent_index={9,-5,4};
    request.first_fine={-3,8,13};request.ratio=mg?std::array<std::size_t,3>{2,1,1}:std::array<std::size_t,3>{2,2,2};
    for(auto& axis:request.parent_grid.edges)axis={"0","1"};
    if(mg)request.parent_grid.edges[0]={"0","2"};
    else if(!enclosed)request.parent_grid.edges[0]={"0","1","2"};
    for(const auto& cell:source.cells())request.effective_cells.push_back(cell.id);
    return request;
}
d::AnalysisWork inheritance_ledger(){
    auto b=budget();b.maximum_evaluations=0;return {b,{}};
}
std::size_t body(const d::HierarchyAggregation& graph,const char* material){
    for(std::size_t i=0;i<graph.fragments.size();++i)if(graph.fragments[i].material.value==material)return i;
    throw std::runtime_error("missing actual parent material component");
}
v::FragmentPointState test_point(const d::HierarchyAggregation& graph,std::size_t id,const std::array<std::string,3>& p){
    d::AnalysisWork work{budget(),{}};
    const auto hit=take(d::hierarchy_volume_query_with_work(graph,id,{v::Coordinates::XYZ,p},work));
    if(hit.state==v::FragmentPointState::Unresolved)
        for(const auto& d:hit.diagnostics)std::cerr<<d.code<<' '<<d.location<<'\n';
    return hit.state;
}
void provenance(const d::HierarchyAggregation& graph,std::size_t outer,std::size_t eb,std::size_t canceled){
    std::size_t inherited=0,interior=0,retained_shell=0,retained_eb=0;
    check(graph.fragments.size()==2&&graph.consumption.evaluations==0,"aggregation publishes the two real materials and performs no original evaluations");
    for(std::size_t from=0;from<graph.fragments.size();++from){
        const auto& parent=graph.fragments[from];
        for(const auto& p:parent.pieces){
            const auto* original=take(graph.source.fragment(p.source));++inherited;
            check(original->cell==p.cell&&p.volume.key()==original->volume.key()&&
                original->material==parent.material&&graph.source_to_parent.at(p.source.ordinal())==from,
                "parent component retains all actual fine fragment owners");
        }
    }
    check(inherited==graph.source_to_parent.size(),"source-to-parent maps each actual child exactly once");
    for(const auto& row:graph.faces){
        const auto* source=take(graph.source.face(row.source));
        check(source->geometry.finite_support().same_owner(row.geometry.finite_support())&&
            row.original_role==source->role,
            "retained piece preserves the exact original finite face owner and role");
        for(std::size_t side=0;side<2;++side)
            check(row.sides[side].original.fragment==source->sides[side].fragment&&
                row.sides[side].original.sigma==source->sides[side].sigma,
                "both source occurrences preserve original direction and ownership");
        if(row.disposition==d::HierarchyFaceDisposition::Internalized){
            ++interior;
            check(!row.shell&&row.original_role==g::FaceRole::OrdinaryChannel&&row.sides[0].parent_fragment&&
                row.sides[0].parent_fragment==row.sides[1].parent_fragment,
                "only true internal ordinary openings are removed into their single parent component");
        }else if(row.shell)++retained_shell;
        else if(row.original_role==g::FaceRole::MaterialInterface)++retained_eb;
    }
    check(interior==canceled&&retained_shell==outer&&retained_eb==eb,"exact inherited shell, interface and internalized inventories");
}
void numeric_environment(const d::HierarchyAggregation& baseline){
    const auto request=request_for(baseline.source,false);
    auto invalid=request;invalid.parent_grid.edges[0][1]="invalid original decimal";
    const auto which=body(baseline,"lower");
    struct Restore {
        d::MpfrSavedState mpfr;
        std::fenv_t floating;
        Restore(){std::fegetenv(&floating);}
        ~Restore(){mpfr.restore();std::fesetenv(&floating);}
    };
    for(const auto mode:{FE_TONEAREST,FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO})for(const bool low_max:{false,true}){
        const Restore restore;
        const auto min=low_max?MPFR_EMIN_DEFAULT:10,max=low_max?-10:MPFR_EMAX_DEFAULT;
        const auto ready=mpfr_set_emin(min)==0&&mpfr_set_emax(max)==0&&std::fesetround(mode)==0&&
            std::feclearexcept(FE_ALL_EXCEPT)==0&&std::feraiseexcept(FE_DIVBYZERO)==0;
        mpfr_clear_flags();mpfr_set_underflow();mpfr_set_erangeflag();
        const d::MpfrSavedState expected;
        const auto retained=[&]{
            const d::MpfrSavedState actual;
            return ready&&actual.emin==min&&actual.emax==max&&actual.flags==expected.flags&&
                std::fegetround()==mode&&std::fetestexcept(FE_ALL_EXCEPT)==FE_DIVBYZERO;
        };
        auto work=inheritance_ledger();
        const auto correct=d::aggregate_hierarchy_parent_with_work(baseline.source,request,work);
        check(correct&&(*correct.value)->same_identity(baseline)&&work.used.evaluations==0&&retained(),
            "actual hierarchy construction isolates both numeric environments without original evaluations");
        auto malformed=inheritance_ledger();
        const auto rejected=d::aggregate_hierarchy_parent_with_work(baseline.source,invalid,malformed);
        check(!rejected&&rejected.diagnostics.front().code=="LINE_NUMBER"&&retained(),
            "failed exact grid parsing retains original cause and both caller states");
        d::AnalysisWork locate{budget(),{}};
        const auto hit=d::hierarchy_volume_query_with_work(baseline,which,{v::Coordinates::XYZ,{".5",".2",".5"}},locate);
        check(hit&&hit.value->state==v::FragmentPointState::Interior&&retained(),
            "actual inherited glue query preserves original geometry and both numeric states");
        d::AnalysisWork bad_query{budget(),{}};
        const auto missed=d::hierarchy_volume_query_with_work(baseline,which,{v::Coordinates::XYZ,{"broken",".2",".5"}},bad_query);
        check(!missed&&missed.diagnostics.front().code=="LINE_NUMBER"&&retained(),
            "actual numeric failure in a volume query restores the caller's ranges and flags");
    }
}
void plane(){
    const auto graph=[&]{
        const auto source=fine(false);const auto request=request_for(source,false);
        auto work=inheritance_ledger();
        const auto start=std::chrono::steady_clock::now();
        auto result=take(d::aggregate_hierarchy_parent_with_work(source,request,work));
        std::cout<<"fine plane inheritance nodes="<<work.used.nodes<<" records="<<work.used.records
            <<" evaluations="<<work.used.evaluations<<" ms="
            <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<'\n';
        return result;
    }();
    provenance(*graph,32,4,16);numeric_environment(*graph);
    const auto lower=body(*graph,"lower"),upper=body(*graph,"upper");
    check(graph->fragments[lower].pieces.size()==4&&graph->fragments[upper].pieces.size()==8&&
        graph->source_layer.ml==1&&graph->actual_source_layer.ml==0&&graph->parent.cell.layer.ml==0,
        "logical ML inheritance preserves standalone source lineage and real components");
    std::array<std::size_t,2> matching{};std::size_t linked=0;
    for(const auto& face:graph->faces)if(face.shell&&face.shell->axis==0&&face.shell->side==1){
        check(!face.shell->physical_exterior,"fine truncation at x=1 is an interior parent shell");
        const auto& own=face.sides[0].parent_fragment?face.sides[0]:face.sides[1];
        const auto& other=face.sides[0].parent_fragment?face.sides[1]:face.sides[0];
        check(other.kind==d::HierarchySideKind::NeedsNeighbor,"unmatched coarse neighbor needs the later common-face patch");
        ++matching[*own.parent_fragment==lower?0:1];
        const auto* key=face.geometry.grid_face();
        const auto y=*own.parent_fragment==lower?"1/5":key->tangent_index[0]==8?"9/20":"3/4";
        const auto z=key->tangent_index[1]==13?"1/4":"3/4";
        const auto support=take(face.geometry.query(v::ExactPhysicalPoint{v::Coordinates::XYZ,{"1",y,z}},budget()));
        check(support.location==v::FacePointState::Interior,"each retained finite x=1 shell piece can still locate its own actual witness");
        ++linked;
    }
    check(matching==std::array<std::size_t,2>{2,4}&&linked==6,"six independent positive-area subfaces stay unmerged");
    check(test_point(*graph,lower,{".5",".2",".5"})==v::FragmentPointState::Interior&&
        test_point(*graph,upper,{".5",".8",".5"})==v::FragmentPointState::Interior,
        "eliminated fine planes become actual interior of the respective parents");
    check(test_point(*graph,lower,{"1",".2",".25"})==v::FragmentPointState::Boundary&&
        test_point(*graph,lower,{".25",".375",".25"})==v::FragmentPointState::Boundary&&
        test_point(*graph,lower,{".25",".8",".25"})==v::FragmentPointState::Outside,
        "owned parent distinguishes physical shell, original EB and exterior to the selected material");
    auto reordered=request_for(graph->source,false);
    std::reverse(reordered.effective_cells.begin(),reordered.effective_cells.end());
    auto replay=inheritance_ledger();
    check(take(d::aggregate_hierarchy_parent_with_work(graph->source,reordered,replay))->same_identity(*graph),
        "effective cell order does not change the exact parent identity");
    const auto reject=[&](const auto& request,const std::string& code){
        auto work=inheritance_ledger();const auto outcome=d::aggregate_hierarchy_parent_with_work(graph->source,request,work);
        check(!outcome&&outcome.diagnostics.front().code==code&&work.used.evaluations==0,
            "invalid layout or resource exhaustion stays explicitly bounded with no graph");
        return outcome.diagnostics.front().location;
    };
    auto broken=reordered;broken.effective_cells.pop_back();
    check(reject(broken,"HIERARCHY_CHILD_MISSING").find("/-3/8/13")!=std::string::npos,"missing child diagnostic names actual source location");
    broken=reordered;broken.effective_cells[0]=broken.effective_cells[1];reject(broken,"HIERARCHY_CHILD_DUPLICATE");
    broken=reordered;broken.parent_grid.edges[0][1]=".99";reject(broken,"HIERARCHY_CELL_ALIGNMENT");
    broken=reordered;broken.standalone_source=false;reject(broken,"HIERARCHY_SOURCE_LAYER");
    broken=reordered;broken.source_layer={2,0};reject(broken,"HIERARCHY_LAYER_TRANSITION");
    broken=reordered;broken.geometry_version="other original version";reject(broken,"HIERARCHY_SOURCE_IDENTITY");
    broken=reordered;broken.limits.faces=51;reject(broken,"HIERARCHY_FACE_BUDGET");
    broken=reordered;broken.limits.identity_bytes=0;reject(broken,"HIERARCHY_IDENTITY_BUDGET");
    auto exterior_layout=reordered;exterior_layout.parent_grid.edges[0]={"0","1"};
    auto exterior_work=inheritance_ledger();
    const auto real_exterior=take(d::aggregate_hierarchy_parent_with_work(graph->source,exterior_layout,exterior_work));
    check(!real_exterior->same_identity(*graph)&&std::none_of(real_exterior->faces.begin(),real_exterior->faces.end(),[](const auto& f){
        return f.shell&&!f.shell->physical_exterior;
    }),"actual parent scope and patch truncation do not share a layer identity");
    auto one_short=inheritance_ledger();one_short.budget.maximum_records=replay.used.records-1;
    const auto limited=d::aggregate_hierarchy_parent_with_work(graph->source,reordered,one_short);
    check(!limited&&limited.diagnostics.front().code=="ANALYSIS_RECORD_BUDGET","one short exact records has no half-published geometry");

    const auto source=fine(false,true);const auto mg=request_for(source,false,true);auto work=inheritance_ledger();
    const auto parent=take(d::aggregate_hierarchy_parent_with_work(source,mg,work));
    provenance(*parent,16,2,2);
    check(parent->parent.cell.layer.mg==1&&parent->source_layer.mg==0&&
        test_point(*parent,body(*parent,"lower"),{"1",".2",".5"})==v::FragmentPointState::Interior,
        "fixed-ML MG reuses actual two-cell opening and preserves its distinct level");
}

}
int main() try {
    plane();
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-12-02 18:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
