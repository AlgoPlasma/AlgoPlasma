// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_detail.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
    TransverseBuilder::TransverseBuilder(const CheckedDefinition& d,const MaterialTopologyRequest& r,AnalysisWork& w):request(r),work(w),ledger(w),context(std::make_shared<TransverseContext>(d)){
        ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    }
    void TransverseBuilder::limit(std::size_t n,std::size_t maximum,const char* code){
        if(n>=maximum){
            support_internal::latch(work,{
                code,"transverse topology quota before allocation","transverse"
            });
            fail(work.failure->code,work.failure->message,work.failure->location);
        }
    }
    void TransverseBuilder::relation(std::size_t n){
        if(n>request.limits.maximum_relations-relations){
            support_internal::latch(work,{
                "TOPOLOGY_RELATION_BUDGET","transverse relation quota before append","transverse"
            });
            fail(work.failure->code,work.failure->message,work.failure->location);
        }
        w().record(n);
        relations+=n;
    }
    void TransverseBuilder::reserve(AnalysisWork& task){
        if(geometry_internal::stopped(task))fail(task.failure->code,task.failure->message,task.failure->location);
        AnalysisScope scope(task);
        auto n=pieces.load(std::memory_order_relaxed);
        for(;;){
            charge_node();
            if(n>=request.limits.maximum_pieces){
                support_internal::latch(task,{
                    "TOPOLOGY_PIECE_BUDGET","all owning transverse pieces share one request quota","transverse"
                });
                fail(task.failure->code,task.failure->message,task.failure->location);
            }
            if(pieces.compare_exchange_weak(n,n+1,std::memory_order_relaxed))return;
        }
    }
    std::string TransverseBuilder::key(const std::string& local){
        auto bytes=w().sum(context->identity->size(),w().sum(local.size(),128));
        support_internal::require(bytes<=request.limits.maximum_identity_characters,"TOPOLOGY_KEY_BUDGET","bounded complete transverse identity required");
        w().record(w().product(2,bytes));
        return checked_key({
            *context->identity,local
        },request.limits.maximum_identity_characters);
    }
    void transverse_stage(TransverseBuilder& b,std::size_t count,FaceStageExecution& report,const std::function<void(std::size_t,AnalysisWork&)>& function){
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
        support_internal::require(report.succeeded_tasks==count,"TOPOLOGY_TASK_INCOMPLETE","every physical transverse task must finish before publication");
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
