// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <memory>
#include <cstddef>
namespace algoplasma::geometry::implicit::detail {
struct OrderedClipContext;
struct ClipFaceAddress {std::shared_ptr<const OrderedClipContext> owner;std::size_t piece=0;};
struct ClipVolumeAddress {std::shared_ptr<const OrderedClipContext> owner;std::size_t component=0;};
struct ClipFeatureAddress {std::shared_ptr<const OrderedClipContext> owner;std::size_t feature=0;};
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
