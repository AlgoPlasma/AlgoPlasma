// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <memory>
#include <string>

namespace algoplasma::geometry::implicit::detail {
struct CylindricalSkeleton;
struct CylindricalFaceRef {
    std::shared_ptr<const CylindricalSkeleton> owner;
    std::shared_ptr<const std::string> key_prefix;
    std::size_t face;
};
struct CylindricalVolumeRef {
    std::shared_ptr<const CylindricalSkeleton> owner;
    std::size_t fragment;
};
struct CylindricalFeatureRef {
    std::shared_ptr<const CylindricalSkeleton> owner;
    std::size_t feature;
    int dimension;
    std::string key;
};
}

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
