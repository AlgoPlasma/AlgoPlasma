// SPDX-License-Identifier: GPL-3.0-only
#include "cartesian_faces_detail.hpp"
#include "grid_storage.hpp"
#include "shared_analysis_budget.hpp"
#include "regular_cell_section.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
struct CellSlot {AnalysisWork work;std::optional<FaceAssemblyCell> output;FaceAssemblyFailure failure;};
struct FaceOutput {CanonicalGridFace face;std::vector<CartesianFacePatch> patches;std::optional<CartesianWholeZeroFace> zero;};
struct FaceSlot {AnalysisWork work;std::optional<FaceOutput> output;FaceAssemblyFailure failure;};
void count_add(std::size_t& count,std::size_t more) {
    if(more>std::numeric_limits<std::size_t>::max()-count)fail("PARALLEL_COUNT_OVERFLOW","execution count overflows size_t","parallel execution");
    count+=more;
}
void append_exception(FaceAssemblyFailure& failure,const std::exception_ptr& error,const char* code) {
    if(!error)return;
    try{std::rethrow_exception(error);}
    catch(const Failure& e){
        if(std::none_of(failure.diagnostics.begin(),failure.diagnostics.end(),[&](const auto& d){return d.code==e.diagnostic.code&&d.message==e.diagnostic.message&&d.location==e.diagnostic.location;}))
            failure.diagnostics.push_back(e.diagnostic);
    }catch(const std::exception& e){failure.diagnostics.push_back({code,e.what(),failure.stage});}
    catch(...){failure.diagnostics.push_back({code,"unknown task execution exception",failure.stage});}
}
void set_states(FaceStageExecution& stage,const ParallelTaskResult& run) {
    stage.effective_workers=run.effective_workers;stage.actual_workers=run.actual_workers;stage.worker_tasks=run.worker_tasks;
    stage.states.clear();stage.started_tasks=stage.succeeded_tasks=stage.failed_tasks=0;
    for(auto count:run.worker_tasks)count_add(stage.started_tasks,count);
    for(std::size_t index=0;index<run.states.size();++index) {
        auto state=run.states[index];
        if(state==FaceTaskState::Succeeded)++stage.succeeded_tasks;
        if(state==FaceTaskState::Failed)++stage.failed_tasks;
        if(!stage.states.empty()&&stage.states.back().state==state)++stage.states.back().count;
        else stage.states.push_back({index,1,state});
    }
}
template<class Slot,class Task>bool execute_stage(std::vector<Slot>& slots,FaceStageExecution& stage,
    FaceExecutionData& report,AnalysisWork& parent,const ParallelTaskOptions& options,
    decltype(run_parallel_tasks)& dispatch,const char* name,std::size_t maximum_patches,Task&& task) {
    auto gate=std::make_shared<SharedAnalysisBudget>(parent,maximum_patches);
    for(auto& slot:slots){slot.work.budget=parent.budget;slot.work.shared=gate;}
    AnalysisWork coordinator{parent.budget,{},std::nullopt,gate};
    ParallelTaskResult run;std::exception_ptr execution_error;
    try {
        // Until join, the caller also binds a local ledger. The parent is never
        // passed to callbacks and remains frozen for the entire shared phase.
        AnalysisScope scope(coordinator);
        run=dispatch(slots.size(),stage.requested_workers,
            [&](std::size_t index,std::size_t worker){return task(index,worker,slots[index],*gate);},gate->stop_signal(),options);
    }catch(...){execution_error=std::current_exception();}
    // The executor has joined on every path. Merge before allocating failure
    // strings or compressed metadata, including startup and task exceptions.
    AnalysisConsumption total=coordinator.used;
    for(const auto& slot:slots)add_consumption(total,slot.work.used);
    gate->merge(parent,total);stage.consumption=total;stage.patches_reserved=gate->patches_reserved();
    if(execution_error) {
        FaceAssemblyFailure failure;failure.stage=std::string(name)+" execution";
        append_exception(failure,execution_error,"PARALLEL_EXECUTION_EXCEPTION");report.failures.push_back(std::move(failure));return false;
    }
    set_states(stage,run);
    for(std::size_t index=0;index<slots.size();++index)if(run.states[index]==FaceTaskState::Failed) {
        auto failure=std::move(slots[index].failure);
        append_exception(failure,run.errors[index],"PARALLEL_TASK_EXCEPTION");
        if(failure.diagnostics.empty())failure.diagnostics.push_back({"PARALLEL_TASK_FAILURE","task returned failure",failure.stage});
        report.failures.push_back(std::move(failure));
    }
    if(run.launch_error) {
        FaceAssemblyFailure failure;failure.stage=std::string(name)+" thread startup";
        append_exception(failure,run.launch_error,"PARALLEL_THREAD_START");report.failures.push_back(std::move(failure));
    }
    if(auto code=gate->failure_code()) {
        const auto reason=analysis_failure_diagnostic(code);
        if(std::none_of(report.failures.begin(),report.failures.end(),[&](const auto& failure){return std::any_of(failure.diagnostics.begin(),failure.diagnostics.end(),[&](const auto& d){return d.code==reason.code&&d.message==reason.message&&d.location==reason.location;});})) {
            FaceAssemblyFailure failure;failure.stage=std::string(name)+" shared budget";
            failure.diagnostics.push_back(reason);report.failures.push_back(std::move(failure));
        }
    }
    return !run.launch_error&&!gate->failure_code()&&stage.succeeded_tasks==stage.total_tasks;
}
}
void initialize_execution(FaceExecutionData& data,std::size_t cells,std::size_t faces,std::size_t workers) {
    require_grid_storage<CellSlot>(cells,"Cartesian cell tasks");
    require_grid_storage<FaceSeed>(faces,"Cartesian face seeds");
    require_grid_storage<FaceSlot>(faces,"Cartesian face tasks");
    auto stage=[&](FaceStageExecution& out,std::size_t count,FaceTaskState state) {
        out.requested_workers=workers;out.effective_workers=std::min(workers,count);out.total_tasks=count;
        out.worker_tasks.assign(out.effective_workers,0);if(count)out.states.push_back({0,count,state});
    };
    stage(data.cells,cells,FaceTaskState::NotStarted);
    stage(data.faces,faces,FaceTaskState::DependencyBlocked);
}
bool construct_cells(FaceAssemblyData& data,FaceExecutionData& report,AnalysisWork& parent,const ParallelTaskOptions& options,SingleSourceMaterialQuota* quota) {
    const auto count=data.input->cell_tasks();
    const auto& layer=data.input->request.grid.layer;
    const bool dense=!data.input->active;
    const bool retain_grid=dense&&(count==2||(count>2&&!layer.ml&&!layer.mg));
    // The optional slots hold the actual output records, later moved into the
    // canonical vector. This reuses the original one charge per cell record.
    charge_record(count);std::vector<CellSlot> slots(count);
    RegularCellCapCache paid_caps;
    auto* serial_caps=dense&&count>1&&report.cells.requested_workers==1?&paid_caps:nullptr;
    // The physical evidence copied into a later retry is budgeted. Keep its
    // extent independent of which worker first encountered a partial cell.
    bool complete=execute_stage(slots,report.cells,report,parent,options,run_cell_batches,"cell",std::numeric_limits<std::size_t>::max(),
        [&](std::size_t index,std::size_t,CellSlot& slot,SharedAnalysisBudget&) {
            slot.failure.stage="cell";slot.failure.cell=grid_cell_key(*data.input,index);
            AnalysisScope scope(slot.work);
            slot.output=grid_cell_with_regular_caps(*data.input,index,slot.work,slot.failure,quota,
                (dense&&count==1)||retain_grid?&slot.output:nullptr,serial_caps);return true;
        });
    if(!complete){
        if(count==1&&report.cells.failed_tasks==1&&!parent.failure)
            report.unresolved_root=std::move(slots.front().output);
        if(retain_grid&&!parent.failure){
            // A retained partial output is installed only for a recoverable
            // original cell. Terminal worker failures do not need a donor table.
            const auto partials=static_cast<std::size_t>(std::count_if(slots.begin(),slots.end(),[](const auto& slot){
                return slot.output&&slot.output->partition.completeness()!=LineCompleteness::Complete;
            }));
            if(partials&&partials==report.cells.failed_tasks&&partials==report.failures.size()){
                try{charge_record(count);}
                catch(const Failure& e){
                    FaceAssemblyFailure stopped;stopped.stage="cell evidence retention";stopped.diagnostics.push_back(e.diagnostic);
                    report.failures.push_back(std::move(stopped));return false;
                }
                report.joined_roots.reserve(count);
                for(auto& slot:slots)report.joined_roots.push_back(std::move(slot.output));
            }
        }
        return false;
    }
    data.cells.reserve(count);
    for(auto& slot:slots){if(!slot.output)fail("FACE_CELL_OUTPUT","successful task has no cell output","cell publication");data.cells.push_back(std::move(*slot.output));}
    return true;
}
bool construct_faces(FaceAssemblyData& data,FaceExecutionData& report,AnalysisWork& parent,const ParallelTaskOptions& options,SingleSourceMaterialQuota* quota) {
    report.faces.states={{0,report.faces.total_tasks,FaceTaskState::NotStarted}};
    auto seeds=grid_faces(*data.input);const auto count=seeds.size();
    // Canonical face records are prepaid before their task slots. Local patch
    // and zero records retain their original charges and are moved at publish.
    charge_record(count);std::vector<FaceSlot> slots(count);
    bool complete=execute_stage(slots,report.faces,report,parent,options,run_parallel_tasks,"face",data.input->request.maximum_patches,
        [&](std::size_t index,std::size_t,FaceSlot& slot,SharedAnalysisBudget& gate) {
            slot.failure.stage="face analysis";slot.failure.face=seeds[index].key;
            AnalysisScope scope(slot.work);charge_record();auto context=std::make_shared<FaceContext>();context->input=data.input;context->seed=std::move(seeds[index]);
            for(int side=0;side<2;++side)if(context->seed.cells[side]){charge_record();context->neighbors[side]=data.cells.at(*context->seed.cells[side]);}
            try {
                analyze_face(*context,slot.work,quota);
                slot.output.emplace(FaceOutput{{index,context->seed.key,context->seed.chart,context->seed.cells,FacesAccess::analysis(context),{},std::nullopt},{},{}});
                auto& output=*slot.output;slot.failure.stage="face association";
                if(context->zero) {
                    associate_whole_zero(*context,slot.work);charge_record();output.face.whole_zero=0;
                    output.zero=CartesianWholeZeroFace{0,index,FacesAccess::zero(context)};
                } else for(const auto& area:context->areas) {
                    if(auto code=gate.reserve_patch())fail_analysis_budget(code);
                    auto support=associate_patch(context,area.first,area.second,slot.work);charge_record(2);
                    output.face.patches.push_back(output.patches.size());
                    output.patches.push_back({output.patches.size(),index,area.first,(!output.face.cells[0]||!output.face.cells[1])?FaceRole::PhysicalExterior:FaceRole::OrdinaryChannel,FacesAccess::patch(std::move(support))});
                }
            }catch(...){slot.failure.face_attempts=context->attempts;throw;}
            return true;
        });
    if(!complete)return false;
    std::size_t patches=0,zero=0;
    for(const auto& slot:slots){if(!slot.output)fail("FACE_TASK_OUTPUT","successful task has no face output","face publication");count_add(patches,slot.output->patches.size());if(slot.output->zero)count_add(zero,1);}
    if(patches>data.input->request.maximum_patches||patches!=report.faces.patches_reserved)fail("FACE_PATCH_BUDGET","canonical patch prefix disagrees with its shared reservations","face publication");
    data.faces.reserve(count);data.patches.reserve(patches);data.zero.reserve(zero);
    for(auto& slot:slots) {
        auto& output=*slot.output;auto base=data.patches.size();
        for(auto& reference:output.face.patches){if(reference>std::numeric_limits<std::size_t>::max()-base)fail("FACE_PATCH_OVERFLOW","patch reference overflows size_t","face publication");reference+=base;}
        for(auto& patch:output.patches){patch.id=data.patches.size();data.patches.push_back(std::move(patch));}
        if(output.zero){output.zero->id=data.zero.size();output.face.whole_zero=output.zero->id;data.zero.push_back(std::move(*output.zero));}
        data.faces.push_back(std::move(output.face));
    }
    return true;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 22:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)
