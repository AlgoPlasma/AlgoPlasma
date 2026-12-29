// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_grid_detail.hpp"
#include "backend_failure_detail.hpp"
#include <algorithm>
#include <map>
namespace algoplasma::geometry::implicit::detail {
void OrderedGridBuilder::limit(std::size_t n,std::size_t maximum,const char* code){if(n>=maximum){support_internal::latch(work,{code,"ordered-grid quota before allocation","ordered grid"});fail(work.failure->code,work.failure->message,work.failure->location);}}
void OrderedGridBuilder::relation(std::size_t n){if(n>request.limits.maximum_relations-relations){support_internal::latch(work,{"TOPOLOGY_RELATION_BUDGET","ordered-grid relation limit before append","ordered grid"});fail(work.failure->code,work.failure->message,work.failure->location);}w().record(n);relations+=n;}
void OrderedGridBuilder::reserve_piece(AnalysisWork& task){
    if(geometry_internal::stopped(task))fail(task.failure->code,task.failure->message,task.failure->location);
    AnalysisScope scope(task);auto used=pieces.load(std::memory_order_relaxed);
    for(;;){charge_node();if(used>=request.limits.maximum_pieces){support_internal::latch(task,{"TOPOLOGY_PIECE_BUDGET","all local and shared owning finite pieces are reserved before construction","ordered grid"});fail(task.failure->code,task.failure->message,task.failure->location);}if(pieces.compare_exchange_weak(used,used+1,std::memory_order_relaxed))return;}
}
std::string OrderedGridBuilder::key(const std::string& local){auto bytes=w().sum(context->identity->size(),w().sum(local.size(),128));support_internal::require(bytes<=request.limits.maximum_identity_characters,"TOPOLOGY_KEY_BUDGET","bounded ordered-grid identity required");w().record(w().product(2,bytes));return checked_key({*context->identity,local},request.limits.maximum_identity_characters);}
void ordered_grid_stage(OrderedGridBuilder& b,std::size_t count,FaceStageExecution& report,const std::function<bool(std::size_t,AnalysisWork&)>& function,const ParallelTaskOptions& options){
    if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
    b.w().record(b.w().sum(b.w().product(8,count),32));auto gate=std::make_shared<SharedAnalysisBudget>(b.work);
    std::vector<AnalysisWork> slots(count);for(auto& work:slots){work.budget=b.work.budget;work.shared=gate;}
    AnalysisWork coordinator{b.work.budget,{},std::nullopt,gate};ParallelTaskResult run;std::exception_ptr launched;
    report.requested_workers=b.request.worker_count;report.total_tasks=count;
    try{AnalysisScope scope(coordinator);run=run_parallel_tasks(count,b.request.worker_count,[&](std::size_t i,std::size_t){auto& work=slots[i];if(geometry_internal::stopped(work))return false;AnalysisScope task_scope(work);if(geometry_internal::stopped(work))return false;return function(i,work);},gate->stop_signal(),options);}catch(...){launched=std::current_exception();}
    AnalysisConsumption total=coordinator.used;for(const auto& work:slots)add_consumption(total,work.used);gate->merge(b.work,total);report.consumption=total;
    // Inspect the joined errors before copying variable-size report metadata.
    for(const auto& error:run.errors)if(error)try{std::rethrow_exception(error);}catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});}catch(...){ }
    if(launched)std::rethrow_exception(launched);
    report.effective_workers=run.effective_workers;report.actual_workers=run.actual_workers;report.worker_tasks=run.worker_tasks;
    for(auto n:run.worker_tasks)report.started_tasks+=n;
    for(std::size_t i=0;i<run.states.size();++i){auto state=run.states[i];report.succeeded_tasks+=state==FaceTaskState::Succeeded;report.failed_tasks+=state==FaceTaskState::Failed;if(!report.states.empty()&&report.states.back().state==state)++report.states.back().count;else report.states.push_back({i,1,state});}
    // All callbacks have joined and every charge has merged. A numerical
    // environment error in any slot must not disappear behind a capability miss.
    if(run.launch_error)std::rethrow_exception(run.launch_error);
    for(const auto& error:run.errors)if(error)std::rethrow_exception(error);
    for(const auto& work:slots)if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(b.work.failure)fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
    support_internal::require(report.succeeded_tasks==count,"TOPOLOGY_TASK_INCOMPLETE","all ordered-grid slots must complete before assembly");
}
namespace {
template<class T>T require(Result<T> result){rethrow_numeric_environment_failure(result.diagnostics);if(!result){const auto& e=result.diagnostics.at(0);fail(e.code,e.message,e.location);}return std::move(*result.value);}
int common_axis(OrderedBuilder& b,const std::array<std::size_t,3>& shape){return choose_ordered_axis(*b.context,b.request,b.work,shape,true);}
}
OrderedGridCell ordered_grid_prepare_cell(const CheckedDefinition& definition,const MaterialTopologyRequest& request,const std::array<std::size_t,3>& shape,AnalysisWork& work,const std::function<void()>& reserve,std::vector<Diagnostic>& diagnostics){
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    OrderedBuilder local(definition,request,work);local.reserve_piece_hook=reserve;local.grid=material_grid(definition,request,local.w());auto& c=*local.context;local.w().record(4096);c.cell={request.grid.id,request.grid.version,request.grid.layer,request.grid.first_cell};for(unsigned a=0;a<3;++a){c.lower[a]=request.grid.edges[a][0];c.upper[a]=request.grid.edges[a][1];}
    auto identity=material_identity(definition,request,local.grid,local.w(),c.definition_identity);local.w().record(identity->size()+128);c.identity=std::make_shared<const std::string>(checked_key({*identity,"finite-material-support-v1"},request.limits.maximum_identity_characters));
    auto phase=[&](std::size_t p,auto fn){auto start=std::chrono::steady_clock::now();auto before=work.used;fn();local.profile.seconds[p]=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();local.profile.consumption[p]=difference(work.used,before);};
    phase(0,[&]{local.preferred_axis=common_axis(local,shape);ordered_sources(local,diagnostics);});phase(1,[&]{ordered_faces(local);});phase(2,[&]{ordered_boundaries(local);});local.w().record(4096);return {c.cell,request,std::move(local.context),local.profile,local.pieces};
}
void ordered_grid_cells(OrderedGridBuilder& b){
    auto& w=b.w();auto& c=*b.context;auto& data=*b.data;const auto& r=b.request;
    b.limit(b.grid.cell_count-1,r.limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");support_internal::require(data.cells.size()==b.grid.cell_count&&!data.cells.empty(),"ORDERED_GRID_CELL_COVERAGE","one immutable result for every actual publication-order cell required");c.axis=data.cells[0].geometry->axis;c.axes=data.cells[0].geometry->axes;support_internal::require(b.grid.cell_shape[c.axis]==1,"ORDERED_GRID_AXIS_UNSUPPORTED","root graphs may not span several fiber cells in this slice");std::map<CellKey,std::size_t> index;
    for(std::size_t i=0;i<data.cells.size();++i){w.record(1024);index.emplace(data.cells[i].cell,i);support_internal::require(data.cells[i].geometry->axis==c.axis,"ORDERED_GRID_AXIS_UNRESOLVED","all cells must prove the same original fiber axis");}
    for(std::size_t i=0;i<data.cells.size();++i)for(int axis=0;axis<3;++axis){auto cell=data.cells[i].cell;if(cell.index[axis]+1==r.grid.first_cell[axis]+static_cast<std::int64_t>(b.grid.cell_shape[axis]))continue;auto next=cell;++next.index[axis];OrderedGridShared shared;w.record(1024);shared.cells={i,index.at(next)};shared.face={r.grid.id,r.grid.version,r.grid.layer,axis,next.index[axis],{}};unsigned t=0;for(int a=0;a<3;++a)if(a!=axis)shared.face.tangent_index[t++]=cell.index[a];data.shared.push_back(std::move(shared));}
    std::sort(data.shared.begin(),data.shared.end(),[&](const auto& a,const auto& z){w.comparison();return a.face<z.face;});
    for(std::size_t i=1;i<data.cells.size();++i){const auto& first=*data.cells[0].geometry;const auto& other=*data.cells[i].geometry;support_internal::require(first.height_order==other.height_order,"ORDERED_GRID_ORDER_UNRESOLVED","same original roots must retain one strict global height order");for(unsigned layer=0;layer<3;++layer)support_internal::require(first.layers[layer].signs==other.layers[layer].signs&&first.layers[layer].interpretation.query.material==other.layers[layer].interpretation.query.material,"TOPOLOGY_MATERIAL_EVIDENCE","all actual shared layers need the same original signs and material");}
}
Result<ImplicitTopologyOutcome> ordered_grid_with_work(const CheckedDefinition& definition,const MaterialTopologyRequest& request,AnalysisWork& work,const AnalysisConsumption& before,std::vector<OrderedGridCell> prepared,const FaceStageExecution& cells,const MaterialTopologyProfile& cell_profile,std::size_t reserved){
    ImplicitTopologyOutcome out;ImplicitTopologyFailure failed;failed.stage="ordered grid preparation";
    if(geometry_internal::stopped(work)){failed.kind=ImplicitTopologyFailureKind::BudgetExhausted;if(work.failure)failed.diagnostics.push_back(*work.failure);out.failures.push_back(std::move(failed));out.consumption=difference(work.used,before);return success(std::move(out));}
    try{AnalysisScope scope(work);OrderedGridBuilder b(definition,request,work);b.data->cells=std::move(prepared);b.w().record(cells.states.size()+cells.worker_tasks.size()+8);b.execution->cells=cells;b.pieces.store(reserved,std::memory_order_relaxed);b.profile.seconds[0]=cell_profile.seconds[0];b.profile.consumption[0]=cells.consumption;b.grid=require(shared_face_grid_with_work(request.grid,work));auto& c=*b.context;for(unsigned a=0;a<3;++a){c.lower[a]=request.grid.edges[a].front();c.upper[a]=request.grid.edges[a].back();if(request.roi)support_internal::require(request.roi->lower[a]==request.grid.first_cell[a]&&request.roi->upper[a]==request.grid.first_cell[a]+static_cast<std::int64_t>(b.grid.cell_shape[a]),"MATERIAL_TOPOLOGY_ROI_UNSUPPORTED","only the full physical ROI is supported");}
        auto identity=material_identity(definition,request,b.grid,b.w(),c.definition_identity);b.w().record(identity->size()+128);c.identity=std::make_shared<const std::string>(checked_key({*identity,"ordered-grid-v1"},request.limits.maximum_identity_characters));
        auto phase=[&](std::size_t p,auto fn){auto start=std::chrono::steady_clock::now();auto used=work.used;fn();b.profile.seconds[p]=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();b.profile.consumption[p]=difference(work.used,used);};
        phase(4,[&]{ordered_grid_cells(b);});failed.stage="ordered shared full domains";phase(1,[&]{ordered_grid_shared(b);});failed.stage="ordered common features and closure";phase(2,[&]{ordered_grid_features(b);ordered_grid_faces(b);ordered_grid_stars(b);});failed.stage="ordered grid publication";b.w().record();auto result=std::make_shared<ImplicitTopologyData>();phase(3,[&]{ordered_grid_publish(b,*result);});
        c.grid=b.data;b.w().record(1024);result->input=std::make_shared<const ImplicitTopologyInput>(definition,OrderedTopologyBackend{request,b.grid,b.context,b.profile},c.identity);
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        b.execution->total=difference(work.used,before);b.execution->serial=difference(b.execution->total,b.execution->cells.consumption);b.execution->serial=difference(b.execution->serial,b.execution->faces.consumption);result->used=b.execution->total;out.execution_report=FacesAccess::report(b.execution);out.snapshot=ImplicitTopologyAccess::snapshot(std::move(result));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});failed.diagnostics.push_back(e.diagnostic);if(work.failure&&work.failure->code!=e.diagnostic.code)failed.diagnostics.push_back(*work.failure);failed.kind=topology_failure_kind(failed.diagnostics);out.failures.push_back(std::move(failed));}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<FragmentPointQuery> ordered_grid_volume_query(const OrderedVolumeRef& address,const geometry_internal::P3& point,AnalysisWork& work){const auto& ref=address.full();return ordered_volume_query({ref.owner->grid->cells.at(*ref.cell).geometry,ref.layer},point,work);}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
