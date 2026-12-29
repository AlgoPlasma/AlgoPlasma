// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <memory>
#include <cstddef>
namespace algoplasma::geometry::implicit::detail {
struct TransverseContext;
struct TransverseFaceAddress {std::shared_ptr<const TransverseContext> owner;std::size_t face=0;};
struct TransverseVolumeAddress {std::shared_ptr<const TransverseContext> owner;std::size_t component=0;};
struct TransverseFeatureAddress {std::shared_ptr<const TransverseContext> owner;std::size_t feature=0;};
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
