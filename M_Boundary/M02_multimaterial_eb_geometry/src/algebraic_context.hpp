// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core_execution.hpp"
#include "native_analysis_lifetime.hpp"
#include <CGAL/CORE_arithmetic_kernel.h>
#include <CGAL/Arr_algebraic_segment_traits_2.h>
#include <CGAL/Arrangement_2.h>
#include <CGAL/Random.h>
#if !defined(ALGOPLASMA_CGAL_LOCAL_SHEAR) || !defined(ALGOPLASMA_CGAL_ORDERED_CURVE_PAIR)
#error "Algebraic contexts require the audited local shear and curve pair headers"
#endif
#ifndef CGAL_HAS_THREADS
#error "Algebraic contexts require CGAL thread-local CORE pools"
#endif
namespace algoplasma::geometry::implicit::detail {
/// Private native workspace, never a public persistent geometry object.
/// Construct, use and destroy inside an established NumericExecutionScope or
/// AnalysisScope. Native handles must be declared after this context and die
/// before it; only project value records may leave the enclosing CORE scope.
class AlgebraicContext {
public:
    using Traits=CGAL::Arr_algebraic_segment_traits_2<CORE::BigInt>;
    using Kernel=Traits::Algebraic_kernel_d_2;
    using CKvA=Traits::CKvA_2;
    using Arrangement=CGAL::Arrangement_2<Traits>;
    AlgebraicContext();
    ~AlgebraicContext() noexcept;
    AlgebraicContext(const AlgebraicContext&)=delete;
    AlgebraicContext& operator=(const AlgebraicContext&)=delete;
    AlgebraicContext(AlgebraicContext&&)=delete;
    AlgebraicContext& operator=(AlgebraicContext&&)=delete;
    Kernel& kernel() noexcept{return kernel_;}
    Traits& traits() noexcept{return traits_;}
private:
    class Binding {
    public:
        explicit Binding(const Kernel&);
        ~Binding() noexcept;
        Binding(const Binding&)=delete;
        Binding& operator=(const Binding&)=delete;
        Binding(Binding&&)=delete;
        Binding& operator=(Binding&&)=delete;
    private:
        CKvA exchanged_;
    };
    // Isolate the Descartes root isolator's thread-local generator. Keep the
    // stream alive through native teardown and restore the exact parent state.
    class RandomScope {
    public:
        RandomScope();
        ~RandomScope() noexcept;
        RandomScope(const RandomScope&)=delete;
        RandomScope& operator=(const RandomScope&)=delete;
    private:
        CGAL::Random& stream_;
        CGAL::Random saved_;
    };
    CoreKernelScope scope_;
    RandomScope random_;
    Kernel kernel_; ///< Address-stable until all copies, caches and handles die.
    NativeAnalysisLifetime lifetime_; ///< Ends after Binding, before the kernel.
    Binding binding_; ///< Restores the parent and destroys retired state first.
    Traits traits_;
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 16:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)
