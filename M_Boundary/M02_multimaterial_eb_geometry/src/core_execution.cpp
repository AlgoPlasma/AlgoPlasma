// SPDX-License-Identifier: GPL-3.0-only
#include "core_execution.hpp"
#include <type_traits>
namespace algoplasma::geometry::implicit::detail {
static_assert(std::is_nothrow_copy_constructible_v<CORE::extLong>);
static_assert(std::is_nothrow_copy_assignable_v<CORE::extLong>);
std::recursive_mutex& core_kernel_mutex(){static std::recursive_mutex mutex;return mutex;}
CoreKernelScope::CoreKernelScope(bool active):lock_(core_kernel_mutex(),std::defer_lock) {
    if(active){lock_.lock();relative_.emplace(CORE::get_static_defRelPrec());division_.emplace(CORE::get_static_defBFdivRelPrec());}
}
CoreKernelScope::~CoreKernelScope() noexcept {
    if(lock_.owns_lock()){
        CORE::get_static_defRelPrec()=*relative_;
        CORE::get_static_defBFdivRelPrec()=*division_;
    }
    // The lock is the first member, so it unlocks after precision restoration.
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
