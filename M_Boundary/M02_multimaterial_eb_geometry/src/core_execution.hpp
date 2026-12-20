// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <CGAL/CORE/CoreDefs.h>
#include <mutex>
#include <optional>
namespace algoplasma::geometry::implicit::detail {
/// One process-wide gateway for the original 1D and private 2D CORE kernels.
std::recursive_mutex& core_kernel_mutex();
class CoreKernelScope {
public:
    /// Inactive rational-only scopes never read or restore CORE precision.
    explicit CoreKernelScope(bool active=true);
    ~CoreKernelScope() noexcept;
    CoreKernelScope(const CoreKernelScope&)=delete;
    CoreKernelScope& operator=(const CoreKernelScope&)=delete;
    CoreKernelScope(CoreKernelScope&&)=delete;
    CoreKernelScope& operator=(CoreKernelScope&&)=delete;
    bool owns_lock() const noexcept{return lock_.owns_lock();}
private:
    std::unique_lock<std::recursive_mutex> lock_;
    std::optional<CORE::extLong> relative_,division_;
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
