// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_shared_face.hpp"

namespace algoplasma::geometry::implicit::detail {
class SingleSourceMaterialQuota;
struct MotherGeometryContext;

struct AdaptiveSharedFeatureMatch {
    std::array<std::size_t,2> features; // Source snapshot feature ordinals.
    int orientation=1; // Bridge between the source curves' canonical traversals.
};

struct AdaptiveSharedFeatureSource {
    std::size_t cell,ordinal;
    bool operator==(const AdaptiveSharedFeatureSource& other)const noexcept{return cell==other.cell&&ordinal==other.ordinal;}
};

struct AdaptiveSharedFeatureOwner {
    AdaptiveSharedFeatureSource source;
    int direction=1;
};

using AdaptiveSharedFeatureConflict=std::array<std::optional<AdaptiveSharedFeatureSource>,2>;

/// The caller supplies source cells in validated physical grid order and owns the work scope.
class AdaptiveSharedFeatureOwners {
public:
    AdaptiveSharedFeatureOwners(const std::vector<std::size_t>& counts,std::optional<std::size_t> paired_owner={});
    void connect(AdaptiveSharedFeatureSource,AdaptiveSharedFeatureSource,int direction,AdaptiveSharedFeatureConflict* =nullptr);
    std::vector<std::vector<AdaptiveSharedFeatureOwner>> finish(AdaptiveSharedFeatureConflict* =nullptr) &&;
private:
    std::vector<std::vector<AdaptiveSharedFeatureOwner>> entries_;
    std::optional<std::size_t> paired_owner_;
    AdaptiveSharedFeatureOwner canonical(AdaptiveSharedFeatureSource);
};

struct AdaptiveSharedFeatureLocation {
    std::optional<std::size_t> side;
    std::array<std::optional<std::size_t>,2> features;
    std::array<std::optional<std::size_t>,2> charts{};
};

std::vector<AdaptiveSharedFeatureMatch> match_adaptive_shared_features(
    const std::array<ImplicitTopologySnapshot,2>&,const AdaptiveSharedFace&,AdaptiveSharedFeatureLocation&,AnalysisWork&);

std::optional<Result<ImplicitTopologyOutcome>> try_adaptive_physical_grid_with_work(
    const CheckedDefinition&,const ImplicitTopologyRequest&,const MaterialTopologyRequest*,
    BoundaryComplexOutcome&,AnalysisWork&,const AnalysisConsumption&,SingleSourceMaterialQuota*);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
