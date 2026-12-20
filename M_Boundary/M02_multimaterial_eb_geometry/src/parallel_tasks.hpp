// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/cartesian_faces.hpp>
#include <exception>
#include <atomic>
#include <functional>
#include <thread>
namespace algoplasma::geometry::implicit::detail {
struct ParallelTaskOptions {
    /// Explicit private dependency, used by startup-failure tests. The default
    /// starts a normal joinable std::thread. No process-wide hook is installed.
    std::function<std::thread(std::function<void()>)> start_thread;
};
struct ParallelTaskResult {
    std::size_t effective_workers=0,actual_workers=0;
    std::vector<FaceTaskState> states;
    std::vector<std::size_t> worker_tasks;
    std::vector<std::exception_ptr> errors;
    std::exception_ptr launch_error;
};
/// Index scheduling only. Each task owns its slot; the callback judges success.
/// All started threads are joined before return or exception. Slot zero is the
/// caller. No numerical environment or geometry workspace is shared here.
ParallelTaskResult run_parallel_tasks(std::size_t tasks,std::size_t workers,
    const std::function<bool(std::size_t,std::size_t)>& task,
    const std::atomic<bool>* external_stop=nullptr,const ParallelTaskOptions& options={});
/// Complete the assigned batch before reacting to an ordinary task failure.
/// External resource stops still take priority over unstarted tasks.
ParallelTaskResult run_cell_batches(std::size_t tasks,std::size_t workers,
    const std::function<bool(std::size_t,std::size_t)>& task,
    const std::atomic<bool>* external_stop=nullptr,const ParallelTaskOptions& options={});
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 22:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)
