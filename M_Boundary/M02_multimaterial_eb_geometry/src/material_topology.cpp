// SPDX-License-Identifier: GPL-3.0-only
#include "material_topology_detail.hpp"
#include "material_topology_multicell_detail.hpp"
#include "backend_failure_detail.hpp"
#include "independent_section_proof.hpp"
#include "ordered_root_support_detail.hpp"
#include "transverse_detail.hpp"
#include "single_source_material_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
using geometry_internal::Work;
void MaterialGraphBuilder::limit(std::size_t n,std::size_t maximum,const char* code)const{
    if(n>=maximum){support_internal::latch(work,{code,"material topology scale limit before expansion","material topology"});fail(work.failure->code,work.failure->message,work.failure->location);}
}
void MaterialGraphBuilder::relation(std::size_t n){
    if(n>request.limits.maximum_relations-relations){support_internal::latch(work,{"TOPOLOGY_RELATION_BUDGET","material topology relation quota before append","material topology"});fail(work.failure->code,work.failure->message,work.failure->location);}
    w().record(n);relations+=n;
}
ExactGridDescriptor material_grid(const CheckedDefinition& d,const MaterialTopologyRequest& r,Work& w){
    auto input=[](bool b,const char* c,const char* m){if(!b)support_internal::reject(c,m);};
    input(!r.version.empty()&&!r.geometry_version.empty()&&!r.grid.id.empty()&&!r.grid.version.empty(),"TOPOLOGY_INPUT_VERSION","nonempty graph, geometry and grid versions required");
    input(r.grid.id.size()<=256&&r.grid.version.size()<=256&&r.geometry_version.size()<=256,"TOPOLOGY_INPUT_VERSION","grid and geometry identifiers are bounded to 256 bytes");
    input(r.worker_count>0,"TOPOLOGY_INPUT_WORKERS","positive total worker count required");
    if(d.input().coordinates!=Coordinates::XYZ||r.grid.periodic||r.grid.halo||r.grid.layer.ml!=0||r.grid.layer.mg!=0)fail("MATERIAL_TOPOLOGY_SCOPE_UNSUPPORTED","single physical nonperiodic XYZ cell required","material grid");
    std::size_t copied=1;
    for(unsigned a=0;a<3;++a){input(r.grid.edges[a].size()>=2,"TOPOLOGY_INPUT_GRID","at least two edges on each axis required");if(r.grid.edges[a].size()!=2)fail("MATERIAL_TOPOLOGY_CELLS_UNSUPPORTED","this backend currently constructs one actual Cartesian cell","material grid");for(const auto& edge:r.grid.edges[a])copied=w.sum(copied,w.sum(edge.size(),1));}
    copied=w.sum(copied,w.sum(r.grid.id.size(),r.grid.version.size()));w.record(copied);ExactGridDescriptor g;g.original=r.grid;g.cell_count=1;g.face_count=6;
    for(unsigned a=0;a<3;++a){w.node();input(r.grid.edges[a].size()>=2,"TOPOLOGY_INPUT_GRID","at least two edges on each axis required");
        w.record(r.grid.edges[a].size());std::optional<SupportQ> previous;
        for(const auto& text:r.grid.edges[a]){w.node();auto q=geometry_internal::decimal_number(text,w);if(previous)input(*previous<q,"TOPOLOGY_INPUT_GRID","edges must be strictly increasing");g.exact_edges[a].push_back(w.text(q));previous=std::move(q);}
        g.cell_shape[a]=r.grid.edges[a].size()-1;
        if(g.cell_shape[a]!=1)fail("MATERIAL_TOPOLOGY_CELLS_UNSUPPORTED","this backend currently constructs one actual Cartesian cell","material grid");
        input(r.grid.first_cell[a]<std::numeric_limits<std::int64_t>::max(),"TOPOLOGY_INPUT_GRID","cell upper index overflows");
        if(r.roi&&(r.roi->lower[a]!=r.grid.first_cell[a]||r.roi->upper[a]!=r.grid.first_cell[a]+1))fail("MATERIAL_TOPOLOGY_ROI_UNSUPPORTED","only absent or complete physical ROI supported","material grid");
    }
    return g;
}
std::shared_ptr<const std::string> material_identity(const CheckedDefinition& d,const MaterialTopologyRequest& r,const ExactGridDescriptor& g,Work& w,std::shared_ptr<const std::string>& definition_identity){
    std::size_t bound=1024;
    auto size=[&](const std::string& s){bound=w.sum(bound,w.sum(s.size(),64));};
    const auto& in=d.input();for(const auto& a:in.parameters){size(a.name);size(a.value);}for(const auto& a:in.functions){size(a.id.value);size(a.expression);}for(const auto& a:in.materials)size(a.value);for(const auto& a:in.rules){size(a.region.value);size(a.material.value);size(a.expression);}for(const auto& a:in.surfaces){size(a.tag.value);size(a.source.value);if(a.negative_material)size(a.negative_material->value);if(a.positive_material)size(a.positive_material->value);}
    w.record(bound);auto original=source_identity(d,r.limits.maximum_identity_characters);definition_identity=original;std::string key;
    auto add=[&](const std::string& s){auto n=w.sum(s.size(),w.sum(std::to_string(s.size()).size(),1));support_internal::require(n<=r.limits.maximum_identity_characters-key.size(),"TOPOLOGY_IDENTITY_BUDGET","identity character limit before append");w.record(n);key+=std::to_string(s.size());key+=':';key+=s;};
    add("implicit-piecewise-material-topology-v1");add(*original);add(r.geometry_version);add(r.version);add(g.original.id);add(g.original.version);add(std::to_string(g.original.layer.ml));add(std::to_string(g.original.layer.mg));
    for(unsigned a=0;a<3;++a){add(std::to_string(g.original.first_cell[a]));for(const auto& e:g.exact_edges[a])add(e);}w.record();return std::make_shared<const std::string>(std::move(key));
}
std::string material_entity_key(const MaterialGraphBuilder& b,const std::string& local,Work& w){
    auto first=w.sum(b.identity->size(),w.sum(std::to_string(b.identity->size()).size(),1));
    auto second=w.sum(local.size(),w.sum(std::to_string(local.size()).size(),1));auto size=w.sum(first,second);
    support_internal::require(size<=b.request.limits.maximum_identity_characters,"TOPOLOGY_KEY_BUDGET","complete geometry key exceeds limit before copying namespace");
    // Emit the same length-prefixed key in one prepaid allocation. The
    // namespace and local descriptor are already owned by the builder.
    w.record(w.sum(size,1));
    std::string result;
    result.reserve(size);
    const auto append=[&](const std::string& part){
        result+=std::to_string(part.size());
        result+=':';
        result+=part;
    };
    append(*b.identity);
    append(local);
    return result;
}
Result<ImplicitTopologyOutcome> material_topology_with_work(const CheckedDefinition& definition,const MaterialTopologyRequest& request,AnalysisWork& work){
    return material_topology_with_work(definition,request,work,MaterialGridUse::Standalone);
}
Result<ImplicitTopologyOutcome> material_topology_with_work(const CheckedDefinition& definition,
    const MaterialTopologyRequest& request,AnalysisWork& work,MaterialGridUse use){
    for(const auto& axis:request.grid.edges)if(axis.size()>2)return material_topology_multicell_with_work(definition,request,work,use);
    const auto before=work.used;ImplicitTopologyOutcome out;ImplicitTopologyFailure failure;failure.stage="material grid";
    if(geometry_internal::stopped(work)){failure.kind=ImplicitTopologyFailureKind::BudgetExhausted;if(work.failure)failure.diagnostics.push_back(*work.failure);out.failures.push_back(std::move(failure));return success(std::move(out));}
    try{
        AnalysisScope scope(work);MaterialGraphBuilder b(definition,request,work);
        b.grid=material_grid(definition,request,b.w());b.limit(0,request.limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");
        b.cell={request.grid.id,request.grid.version,request.grid.layer,request.grid.first_cell};failure.cell=b.cell;
        b.identity=material_identity(definition,request,b.grid,b.w(),b.definition_identity);
        PiecewiseMaterialRequest mr;for(unsigned a=0;a<3;++a){mr.lower[a]=request.grid.edges[a][0];mr.upper[a]=request.grid.edges[a][1];}
        const auto serial_end=work.used;failure.stage="original bounded material partition";b.phase_start();auto material=piecewise_material_with_work(definition,mr,work);b.phase_finish(0);
        if(!material.partition&&material.state==PiecewiseMaterialState::NotApplicable&&!geometry_internal::stopped(work)){
            if(auto single=single_source_material_try_with_work(definition,request,work,before))return std::move(*single);
            if(auto transverse=transverse_try_with_work(definition,request,work,before))return std::move(*transverse);
            if(auto independent=independent_section_try_with_work(definition,request,work,before))return std::move(*independent);
            return ordered_topology_with_work(definition,request,work,before);
        }
        if(!material.partition){failure.diagnostics=material.diagnostics;fail(material.state==PiecewiseMaterialState::NotApplicable?"MATERIAL_TOPOLOGY_PWA_UNSUPPORTED":"TOPOLOGY_MATERIAL_INCOMPLETE","original material partition is incomplete","material topology");}
        failure.stage="complete finite support";b.phase_start();auto support=piecewise_support_with_work(*material.partition,{},work);b.phase_finish(1);
        if(!support){rethrow_numeric_environment_failure(support.diagnostics);failure.diagnostics=support.diagnostics;fail("TOPOLOGY_SUPPORT_INCOMPLETE","finite support construction failed","material topology");}
        if(!support.value->support){failure.diagnostics=support.value->diagnostics;fail("TOPOLOGY_SUPPORT_INCOMPLETE","finite support construction stopped","material topology");}
        b.w().record();b.geometry=std::make_shared<PiecewiseGeometryContext>(std::move(*support.value->support),b.cell,b.identity,b.definition_identity);
        failure.stage="geometry evidence import";b.phase_start();geometry_internal::import_facts(*b.geometry,b.w());b.phase_finish(2);
        failure.stage="finite occurrence grouping";b.phase_start();material_groups(b);b.phase_finish(3);
        failure.stage="formal publication";b.w().record();auto data=std::make_shared<ImplicitTopologyData>();
        b.phase_start();material_publish(b,*data);b.phase_finish(4);
        b.w().record();data->input=std::make_shared<const ImplicitTopologyInput>(b.definition,MaterialTopologyBackend{b.request,b.grid,b.geometry,b.profile},b.identity);
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        const auto cell_used=difference(work.used,serial_end);b.w().record(4);auto execution=std::make_shared<FaceExecutionData>();execution->cells.requested_workers=request.worker_count;execution->cells.effective_workers=1;execution->cells.actual_workers=1;execution->cells.total_tasks=1;execution->cells.started_tasks=1;execution->cells.succeeded_tasks=1;execution->cells.worker_tasks={1};execution->cells.states={{0,1,FaceTaskState::Succeeded}};execution->cells.consumption=cell_used;execution->total=difference(work.used,before);execution->serial=difference(execution->total,cell_used);out.execution_report=FacesAccess::report(execution);
        data->used=difference(work.used,before);out.snapshot=ImplicitTopologyAccess::snapshot(std::move(data));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        rethrow_numeric_environment_failure({e.diagnostic});failure.diagnostics.push_back(e.diagnostic);
        if(work.failure&&work.failure->code!=e.diagnostic.code)failure.diagnostics.push_back(*work.failure);
        failure.kind=topology_failure_kind(failure.diagnostics);
        if(e.diagnostic.code.find("SUPPORT_")==0&&(e.diagnostic.code.find("_LIMIT")!=std::string::npos||e.diagnostic.code=="SUPPORT_BITS"||e.diagnostic.code=="SUPPORT_SIZE"))failure.kind=ImplicitTopologyFailureKind::BudgetExhausted;
        if(failure.kind!=ImplicitTopologyFailureKind::Input&&failure.kind!=ImplicitTopologyFailureKind::Unsupported)support_internal::latch(work,e.diagnostic);
        out.failures.push_back(std::move(failure));
    }
    out.consumption=difference(work.used,before);return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
Result<ImplicitTopologyOutcome> build_material_topology(const CheckedDefinition& d,MaterialTopologyRequest r){detail::AnalysisWork work{r.budget,{}};try{return detail::material_topology_with_work(d,r,work);}catch(const detail::Failure& e){return detail::failure<ImplicitTopologyOutcome>(e);}}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 19:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)
