// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <memory>

namespace algoplasma::geometry::implicit::detail {
struct QuadraticDomain;
namespace height {struct Snapshot;}
// The same preparation owns the native topology and its optional finite
// parametrization. It has no additional cells, faces or material labels.
struct SnapshotCharts {
    std::shared_ptr<const QuadraticDomain> quadratic;
    std::shared_ptr<const height::Snapshot> profile;
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 18:29 +0800 | Kunpeng Zhong | create (Codex-assisted)
