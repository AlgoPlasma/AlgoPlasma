// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cfenv>
#include <cstdint>
#include <vector>

namespace algoplasma::geometry { struct Diagnostic; }

namespace algoplasma::geometry::implicit::detail {
/// Environment failures must not become ordinary capability/precision fallback.
bool is_numeric_environment_failure(const Diagnostic&) noexcept;
void rethrow_numeric_environment_failure(const std::vector<Diagnostic>&);

/// Per-call, per-thread environment for the verified GAOL backend. No ledger,
/// global library initialization or shared numerical state is created here.
/// Nested scopes save the immediate caller, including its exception flags.
class NumericExecutionScope {
public:
    /// Throws Failure after restoring any changed state if setup cannot succeed.
    NumericExecutionScope();
    ~NumericExecutionScope() noexcept;
    NumericExecutionScope(const NumericExecutionScope&)=delete;
    NumericExecutionScope& operator=(const NumericExecutionScope&)=delete;
private:
    void restore() noexcept;
    std::fenv_t environment_{};
    std::uint16_t control_=0;
    std::uint32_t mxcsr_=0;
    bool saved_=false;
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
