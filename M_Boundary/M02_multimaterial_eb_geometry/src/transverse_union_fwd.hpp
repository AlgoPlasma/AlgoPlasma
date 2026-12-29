// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <memory>
#include <cstddef>
namespace algoplasma::geometry::implicit::detail {
struct TransverseUnionContext;
struct TransverseUnionFaceAddress {std::shared_ptr<const TransverseUnionContext> owner;std::size_t face=0;};
struct TransverseUnionVolumeAddress {std::shared_ptr<const TransverseUnionContext> owner;std::size_t component=0;};
struct TransverseUnionFeatureAddress {std::shared_ptr<const TransverseUnionContext> owner;std::size_t feature=0;};
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
