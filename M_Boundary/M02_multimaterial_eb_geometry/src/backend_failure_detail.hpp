// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit.hpp>
namespace algoplasma::geometry::implicit::detail {
/// Shared read-only classification; no backend may renew an exhausted ledger.
bool backend_resource_failure(const std::vector<Diagnostic>&);
bool backend_capability_failure(const std::vector<Diagnostic>&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
