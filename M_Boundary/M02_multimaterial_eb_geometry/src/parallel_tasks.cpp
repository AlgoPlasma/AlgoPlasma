// SPDX-License-Identifier: GPL-3.0-only
#include "parallel_tasks.hpp"
#include "implicit_detail.hpp"
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
namespace algoplasma::geometry::implicit::detail {
namespace {
class JoinThreads {
public:
    JoinThreads(std::vector<std::thread>& threads,std::atomic<bool>& stop):threads_(threads),stop_(stop){}
    ~JoinThreads(){stop_.store(true,std::memory_order_release);join();}
    void join(){for(auto& thread:threads_)if(thread.joinable())thread.join();}
private:
    std::vector<std::thread>& threads_;
    std::atomic<bool>& stop_;
};

// Reuse the same threads. A worker may finish the next batch before its
// peers have left this wait, so distinguish successive generations.
class BatchBarrier {
public:
    explicit BatchBarrier(std::size_t width):width_(width){}
    bool advance(bool failed){
        std::unique_lock lock(mutex_);
        if(closed_)return false;
        const auto generation=generation_;
        if(failed)failed_=true;
        if(++arrived_==width_){
            arrived_=0;++generation_;
            closed_=failed_;
            ready_.notify_all();
        }else ready_.wait(lock,[&]{return closed_||generation!=generation_;});
        return !closed_;
    }
    void cancel(){
        // A launch failure leaves fewer participants than the batch width.
        std::lock_guard lock(mutex_);
        closed_=true;
        ready_.notify_all();
    }
private:
    std::mutex mutex_;
    std::condition_variable ready_;
    const std::size_t width_;
    std::size_t arrived_=0,generation_=0;
    bool failed_=false,closed_=false;
};

enum class Schedule { Queue, Batches };
ParallelTaskResult execute(Schedule schedule,std::size_t tasks,std::size_t workers,
    const std::function<bool(std::size_t,std::size_t)>& task,
    const std::atomic<bool>* external_stop,const ParallelTaskOptions& options) {
    if(!workers)fail("PARALLEL_WORKERS","worker count must be positive","parallel execution");
    ParallelTaskResult result;result.effective_workers=std::min(tasks,workers);
    result.states.assign(tasks,FaceTaskState::NotStarted);result.errors.resize(tasks);
    result.worker_tasks.assign(result.effective_workers,0);
    if(!tasks)return result;
    std::vector<unsigned char> entered(result.effective_workers,0);
    std::atomic<bool> stop{false};
    std::optional<BatchBarrier> barrier;
    if(schedule==Schedule::Batches&&result.effective_workers>1)barrier.emplace(result.effective_workers);
    // The dynamic schedule reserves each worker's first task and shares
    // the remaining indices. Neither schedule divides the resource budget.
    std::atomic<std::size_t> cursor{result.effective_workers};
    auto stopped=[&]{return stop.load(std::memory_order_acquire)||(external_stop&&external_stop->load(std::memory_order_acquire));};
    auto perform=[&](std::size_t index,std::size_t worker) {
        ++result.worker_tasks[worker]; // Bounded by the finite unique task set.
        result.states[index]=FaceTaskState::Failed;
        try {
            if(task(index,worker))result.states[index]=FaceTaskState::Succeeded;
            else stop.store(true,std::memory_order_release);
        }catch(...) {
            result.errors[index]=std::current_exception();stop.store(true,std::memory_order_release);
        }
    };
    auto run=[&](std::size_t worker) {
        entered[worker]=1;
        if(barrier){
            // The caller enters only after every worker has launched.
            // On launch failure cancel() releases the team without work.
            if(!barrier->advance(false))return;
            const auto width=result.effective_workers;
            for(std::size_t first=0;;first+=width){
                const auto remaining=tasks-first;
                // A recoverable cell failure must not suppress a peer's
                // original evidence. The shared hard stop is independent.
                if(worker<remaining&&!(external_stop&&external_stop->load(std::memory_order_acquire)))
                    perform(first+worker,worker);
                if(remaining<=width||!barrier->advance(stopped()))return;
            }
        }
        if(stopped())return;
        perform(worker,worker);
        while(!stopped()) {
            auto index=cursor.load(std::memory_order_relaxed);
            // No fetch_add past the end: even a maximal task count cannot wrap.
            while(index<tasks&&!cursor.compare_exchange_weak(index,index+1,std::memory_order_relaxed)){}
            if(index>=tasks)return;
            // A claimed task finishes even if another worker cancels now.
            perform(index,worker);
        }
    };
    std::vector<std::thread> threads;threads.reserve(result.effective_workers-1);
    JoinThreads joined(threads,stop);
    try {
        for(std::size_t worker=1;worker<result.effective_workers;++worker) {
            std::function<void()> entry=[&,worker]{run(worker);};
            auto thread=options.start_thread?options.start_thread(std::move(entry)):std::thread(std::move(entry));
            if(!thread.joinable())fail("PARALLEL_THREAD_START","thread factory returned no joinable worker","parallel execution");
            threads.push_back(std::move(thread));
        }
    }catch(...) {
        result.launch_error=std::current_exception();stop.store(true,std::memory_order_release);
        if(barrier)barrier->cancel();
    }
    if(!result.launch_error)run(0);
    joined.join();
    for(auto value:entered)result.actual_workers+=value;
    return result;
}
}
ParallelTaskResult run_parallel_tasks(std::size_t tasks,std::size_t workers,
    const std::function<bool(std::size_t,std::size_t)>& task,
    const std::atomic<bool>* external_stop,const ParallelTaskOptions& options){
    return execute(Schedule::Queue,tasks,workers,task,external_stop,options);
}
ParallelTaskResult run_cell_batches(std::size_t tasks,std::size_t workers,
    const std::function<bool(std::size_t,std::size_t)>& task,
    const std::atomic<bool>* external_stop,const ParallelTaskOptions& options){
    return execute(Schedule::Batches,tasks,workers,task,external_stop,options);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 22:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 22:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
