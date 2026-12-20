// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_clip_detail.hpp"
#include "grid_storage.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
    ClipBuilder::ClipBuilder(const CheckedDefinition& d,const MaterialTopologyRequest& r,AnalysisWork& w):request(r),work(w),ledger(w),context(std::make_shared<OrderedClipContext>(d)){
        ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    }
    void ClipBuilder::limit(std::size_t n,std::size_t maximum,const char* code){
        if(n>=maximum){
            support_internal::latch(work,{
                code,"clipped topology quota before allocation","ordered clip"
            });
            fail(work.failure->code,work.failure->message,work.failure->location);
        }
    }
    void ClipBuilder::relation(std::size_t n){
        if(n>request.limits.maximum_relations-relations){
            support_internal::latch(work,{
                "TOPOLOGY_RELATION_BUDGET","clipped relation quota before append","ordered clip"
            });
            fail(work.failure->code,work.failure->message,work.failure->location);
        }
        w().record(n);
        relations+=n;
    }
    void ClipBuilder::reserve(AnalysisWork& task){
        if(geometry_internal::stopped(task))fail(task.failure->code,task.failure->message,task.failure->location);
        AnalysisScope scope(task);
        auto n=pieces.load(std::memory_order_relaxed);
        for(;;){
            charge_node();
            if(n>=request.limits.maximum_pieces){
                support_internal::latch(task,{
                    "TOPOLOGY_PIECE_BUDGET","all owning clipped pieces share one request quota","ordered clip"
                });
                fail(task.failure->code,task.failure->message,task.failure->location);
            }
            if(pieces.compare_exchange_weak(n,n+1,std::memory_order_relaxed))return;
        }
    }
    std::string ClipBuilder::key(const std::string& local){
        auto bytes=w().sum(context->identity->size(),w().sum(local.size(),128));
        support_internal::require(bytes<=request.limits.maximum_identity_characters,"TOPOLOGY_KEY_BUDGET","bounded complete clipped identity required");
        w().record(w().product(2,bytes));
        return checked_key({
            *context->identity,local
        },request.limits.maximum_identity_characters);
    }
    void clip_stage(ClipBuilder& b,std::size_t count,FaceStageExecution& report,const std::function<void(std::size_t,AnalysisWork&)>& function){
        if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
        b.w().record(b.w().sum(b.w().product(8,count),32));
        auto gate=std::make_shared<SharedAnalysisBudget>(b.work);
        std::vector<AnalysisWork> slots(count);
        for(auto& work:slots){
            work.budget=b.work.budget;
            work.shared=gate;
        }
        AnalysisWork coordinator{
            b.work.budget,{
            },std::nullopt,gate
        };
        ParallelTaskResult run;
        std::exception_ptr launched;
        report.requested_workers=b.request.worker_count;
        report.total_tasks=count;
        try{
            AnalysisScope scope(coordinator);
            run=run_parallel_tasks(count,b.request.worker_count,[&](std::size_t i,std::size_t){
                auto& work=slots[i];if(geometry_internal::stopped(work))return false;AnalysisScope task_scope(work);if(geometry_internal::stopped(work))return false;function(i,work);return true;
            },gate->stop_signal());
        }
        catch(...){
            launched=std::current_exception();
        }
        AnalysisConsumption total=coordinator.used;
        for(const auto& work:slots)add_consumption(total,work.used);
        gate->merge(b.work,total);
        report.consumption=total;
        for(const auto& error:run.errors)if(error)try{
            std::rethrow_exception(error);
        }
        catch(const Failure& e){
            rethrow_numeric_environment_failure({
                e.diagnostic
            });
        }
        catch(...){
        }
        if(launched)std::rethrow_exception(launched);
        report.effective_workers=run.effective_workers;
        report.actual_workers=run.actual_workers;
        report.worker_tasks=run.worker_tasks;
        for(auto n:run.worker_tasks)report.started_tasks+=n;
        for(std::size_t i=0;i<run.states.size();++i){
            auto state=run.states[i];
            report.succeeded_tasks+=state==FaceTaskState::Succeeded;
            report.failed_tasks+=state==FaceTaskState::Failed;
            if(!report.states.empty()&&report.states.back().state==state)++report.states.back().count;
            else report.states.push_back({
                i,1,state
            });
        }
        if(run.launch_error)std::rethrow_exception(run.launch_error);
        for(const auto& error:run.errors)if(error)std::rethrow_exception(error);
        for(const auto& work:slots)if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        if(b.work.failure)fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
        support_internal::require(report.succeeded_tasks==count,"TOPOLOGY_TASK_INCOMPLETE","every physical clipped task must finish before publication");
    }
    void clipped_sources(ClipBuilder& b,std::vector<Diagnostic>& diagnostics){
        auto& c=*b.context;
        auto& w=b.w();
        c.grid=clip_accept(shared_face_grid_with_work(b.request.grid,b.work));
        b.limit(c.grid.cell_count-1,b.request.limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");
        if(b.request.roi)for(unsigned a=0;a<3;++a)support_internal::require(b.request.roi->lower[a]==b.request.grid.first_cell[a]&&b.request.roi->upper[a]==b.request.grid.first_cell[a]+static_cast<std::int64_t>(c.grid.cell_shape[a]),"MATERIAL_TOPOLOGY_ROI_UNSUPPORTED","only complete physical ROI is supported");
        auto base=material_identity(c.definition,b.request,c.grid,w,c.definition_identity);
        w.record(w.sum(base->size(),128));
        c.identity=std::make_shared<const std::string>(checked_key({
            *base,"ordered-clipped-v1"
        },b.request.limits.maximum_identity_characters));
        w.record(32);
        auto proof=std::make_shared<OrderedRootProofContext>(c.definition);
        for(unsigned a=0;a<3;++a){
            proof->lower[a]=b.request.grid.edges[a].front();
            proof->upper[a]=b.request.grid.edges[a].back();
        }
        const auto axis=choose_ordered_axis(*proof,b.request,b.work,c.grid.cell_shape,false);
        prove_ordered_root_sources(*proof,b.request,b.work,axis,[&]{
            b.reserve(b.work);
        },diagnostics);
        c.proof=std::move(proof);
        require_grid_storage<decltype(c.cells)::value_type>(c.grid.cell_count,"clipped cells");
        w.record(w.product(c.grid.cell_count,128));
        c.cells.resize(c.grid.cell_count);
        std::size_t ci=0;
        for(std::size_t x=0;x<c.grid.cell_shape[0];++x)for(std::size_t y=0;y<c.grid.cell_shape[1];++y)for(std::size_t z=0;z<c.grid.cell_shape[2];++z){
            auto& cell=c.cells[ci++];
            std::array<std::size_t,3> index{
                x,y,z
            };
            cell.key={
                b.request.grid.id,b.request.grid.version,b.request.grid.layer,{
                }
            };
            for(unsigned a=0;a<3;++a){
                cell.key.index[a]=b.request.grid.first_cell[a]+static_cast<std::int64_t>(index[a]);
                cell.lower[a]=b.request.grid.edges[a][index[a]];
                cell.upper[a]=b.request.grid.edges[a][index[a]+1];
            }
        }
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)
