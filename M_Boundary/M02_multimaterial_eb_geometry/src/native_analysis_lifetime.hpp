// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
namespace algoplasma::geometry::implicit::detail {
struct NativeLifetimeCounts {std::size_t curves=0,pairs=0;};
struct NativeLifetimeProfile {
    std::size_t scopes=0,registered_curves=0,registered_pairs=0,comparisons=0;
    std::size_t maximum_curves_per_scope=0,maximum_pairs_per_scope=0;
};
/// A workspace epoch. Owners belong to the matching kernel, whereas all
/// registration costs belong to the currently active AnalysisScope.
class NativeAnalysisLifetime {
public:
    explicit NativeAnalysisLifetime(const void* kernel) noexcept;
    ~NativeAnalysisLifetime() noexcept;
    NativeAnalysisLifetime(const NativeAnalysisLifetime&)=delete;
    NativeAnalysisLifetime& operator=(const NativeAnalysisLifetime&)=delete;
    static NativeLifetimeCounts live_keepers() noexcept;
    static NativeLifetimeProfile profile() noexcept;
private:
    struct State;
    const void* kernel_;
    NativeAnalysisLifetime* previous_;
    State* state_=nullptr;
    template<class Owner> friend void retain_native_analysis(const Owner&);
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
