// SPDX-License-Identifier: GPL-3.0-only
#include "numeric_execution.hpp"
#include "implicit_detail.hpp"
#include <cstring>
#include <exception>
#if defined(__linux__) && defined(__x86_64__) && defined(__SSE2__)
#include <xmmintrin.h>
#include <gaol/gaol_configuration.h>
#endif

namespace algoplasma::geometry::implicit::detail {
bool is_numeric_environment_failure(const Diagnostic& diagnostic) noexcept {
    return diagnostic.code.rfind("NUMERIC_ENVIRONMENT_",0)==0;
}
void rethrow_numeric_environment_failure(const std::vector<Diagnostic>& diagnostics) {
    for(const auto& diagnostic:diagnostics)
        if(is_numeric_environment_failure(diagnostic))
            fail(diagnostic.code,diagnostic.message,diagnostic.location);
}
namespace {
#if defined(__linux__) && defined(__x86_64__) && defined(__SSE2__)
std::uint16_t control_word() noexcept {
    std::uint16_t value;
    asm volatile("fnstcw %0" : "=m"(value));
    return value;
}
void control_word(std::uint16_t value) noexcept {
    asm volatile("fldcw %0" : : "m"(value) : "memory");
}
#endif
}
NumericExecutionScope::NumericExecutionScope() {
#if defined(__linux__) && defined(__x86_64__) && defined(__SSE2__) && !defined(__FAST_MATH__)
    // This adapter is deliberately restricted to the locally verified backend.
    // GAOL_PRESERVE_ROUNDING is disabled in that installation: individual
    // interval operations may assume upward rounding and leave it enabled.
    if(std::strcmp(_IBEX_INTERVAL_LIB_,"gaol")!=0 ||
       std::strcmp(GAOL_VERSION,"4.2.3")!=0 || !USING_SSE2_INSTRUCTIONS)
        fail("NUMERIC_ENVIRONMENT_UNSUPPORTED","unverified interval backend configuration","numeric execution");
    if(std::fegetenv(&environment_)!=0)
        fail("NUMERIC_ENVIRONMENT_SAVE","cannot save caller floating-point environment","numeric execution");
    control_=control_word();mxcsr_=_mm_getcsr();saved_=true;
    std::fenv_t held;
    if(std::feholdexcept(&held)!=0 || std::fesetround(FE_UPWARD)!=0) {
        restore();
        fail("NUMERIC_ENVIRONMENT_SETUP","cannot establish masked upward execution","numeric execution");
    }
    // GAOL's gaol_fpu_fenv.h requires x87 53-bit precision, upward rounding
    // and masked exceptions (0x0a3f, apart from preserved reserved bits).
    const auto wanted_control=static_cast<std::uint16_t>((control_ & ~0x0f00u)|0x0a3fu);
    // MXCSR: mask all traps, round upward, clear flags and disable FTZ/DAZ.
    const auto wanted_mxcsr=(mxcsr_ & ~0xe07fu)|0x5f80u;
    control_word(wanted_control);_mm_setcsr(wanted_mxcsr);
    if(control_word()!=wanted_control || _mm_getcsr()!=wanted_mxcsr || std::fegetround()!=FE_UPWARD) {
        restore();
        fail("NUMERIC_ENVIRONMENT_SETUP","floating-point control readback failed","numeric execution");
    }
#else
    fail("NUMERIC_ENVIRONMENT_UNSUPPORTED","requires verified Linux x86_64/SSE2 dynamic-rounding execution","numeric execution");
#endif
}
void NumericExecutionScope::restore() noexcept {
    if(!saved_) return;
    // fesetenv replaces the saved flags; feupdateenv would leak internal flags.
    // A valid environment captured by fegetenv is supported by this platform.
    // Restoration cannot throw; an unexpected OS/libc failure is fail-closed.
    if(std::fesetenv(&environment_)!=0) std::terminate();
#if defined(__linux__) && defined(__x86_64__) && defined(__SSE2__)
    control_word(control_);_mm_setcsr(mxcsr_);
#endif
    saved_=false;
}
NumericExecutionScope::~NumericExecutionScope() noexcept {restore();}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
