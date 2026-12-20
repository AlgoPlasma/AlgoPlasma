// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_leaf_cover.hpp"

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveRegionLimits {
    std::size_t maximum_regions=131072;
    std::size_t maximum_channels=524288;
};

struct AdaptiveRegion {
    std::size_t leaf,region,component;
    MaterialId material;
    VolumeSupport support;
};

struct AdaptiveRegionChannel {
    std::size_t face,patch;
    std::array<std::size_t,2> regions; // Low and high coordinate regions.
    FacePatchSupport support;
};

struct AdaptiveRegionComponent {
    MaterialId material;
    std::vector<std::size_t> regions;
};

struct AdaptiveRegionPartitionData;
class AdaptiveRegionPartitionRef {
public:
    const AdaptiveLeafCoverRef& cover() const noexcept;
    const std::shared_ptr<const AdaptiveLeafFaceInventory>& finite_inventory() const noexcept;
    const std::vector<AdaptiveRegion>& regions() const noexcept;
    const std::vector<AdaptiveRegionChannel>& channels() const noexcept;
    const std::vector<AdaptiveRegionComponent>& components() const noexcept;
    std::size_t region_at(std::size_t leaf,std::size_t region) const;
private:
    explicit AdaptiveRegionPartitionRef(std::shared_ptr<const AdaptiveRegionPartitionData> data):data_(std::move(data)){}
    std::shared_ptr<const AdaptiveRegionPartitionData> data_;
    friend struct AdaptiveRegionAccess;
};

struct AdaptiveRegionOutcome {
    AdaptiveLeafCoverRef cover;
    std::optional<AdaptiveRegionPartitionRef> partition;
    std::optional<std::size_t> face;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
};

Result<AdaptiveRegionOutcome> build_adaptive_region_components_with_work(
    const AdaptiveLeafFacesOutcome&,const AdaptiveRegionLimits&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
