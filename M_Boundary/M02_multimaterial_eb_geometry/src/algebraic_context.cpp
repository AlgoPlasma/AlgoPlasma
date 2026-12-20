// SPDX-License-Identifier: GPL-3.0-only
#include "algebraic_context.hpp"
#include <type_traits>
#include <utility>
namespace algoplasma::geometry::implicit::detail {
static_assert(std::is_nothrow_move_constructible_v<AlgebraicContext::CKvA>);
static_assert(std::is_nothrow_move_assignable_v<AlgebraicContext::CKvA>);
static_assert(std::is_nothrow_swappable_v<AlgebraicContext::CKvA>);
static_assert(std::is_nothrow_destructible_v<AlgebraicContext::Kernel>);
static_assert(std::is_nothrow_copy_assignable_v<CGAL::Random>);
AlgebraicContext::RandomScope::RandomScope()
    :stream_(CGAL::get_default_random()),saved_(stream_) {
    stream_=CGAL::Random(1u);
}
AlgebraicContext::RandomScope::~RandomScope() noexcept {
    stream_=saved_;
}
AlgebraicContext::Binding::Binding(const Kernel& kernel):exchanged_(kernel) {
    using std::swap;swap(CKvA::instance(),exchanged_);
}
AlgebraicContext::Binding::~Binding() noexcept {
    using std::swap;swap(CKvA::instance(),exchanged_);
    // exchanged_ now owns this workspace's retired caches; they die while the
    // address-stable local Kernel and the common CORE scope are still alive.
}
AlgebraicContext::AlgebraicContext():lifetime_(&kernel_),binding_(kernel_){}
AlgebraicContext::~AlgebraicContext() noexcept=default;
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 16:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)
