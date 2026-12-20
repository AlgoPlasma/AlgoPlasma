// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_mother_skeleton.hpp"
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveMotherRequest {
    AdaptiveLeafCoverRequest cover;
    AdaptiveLeafFaceLimits faces;
    AdaptiveRegionLimits regions;
    AdaptiveCurveLimits curves;
    MotherTopologyRequest topology;
};

struct AdaptiveMotherOutcome {
    ImplicitTopologyOutcome topology;
    std::optional<AdaptiveLeafCoverRef> cover;
    std::optional<AdaptiveLeafCoverFailure> leaf_failure;
    std::optional<std::size_t> finite_face,mother_face,curve;
    std::optional<FaceChart> finite_chart;
    std::array<std::optional<std::vector<std::size_t>>,2> leaf_paths;
    std::optional<AdaptiveCurveRootAddress> curve_root;
    std::optional<std::vector<std::size_t>> curve_path;
    std::optional<LineBinding> edge;
    std::optional<AdaptiveMotherEdgeAddress> edge_star;
    std::shared_ptr<MotherGeometryContext> join_context; // Only the unpublished two-cell donor uses this handle.
};

/// One physical input, with bounded analysis depth in the original root request.
Result<AdaptiveMotherOutcome> build_adaptive_mother_with_work(
    const CheckedDefinition&,const AdaptiveMotherRequest&,AnalysisWork&);
Result<AdaptiveMotherOutcome> build_adaptive_join_donor_with_work(
    const CheckedDefinition&,const AdaptiveMotherRequest&,const FaceAssemblyCell&,SingleSourceMaterialQuota*,
    const std::shared_ptr<const std::string>& definition_key,AdaptiveMotherEdgeInventory&,AnalysisWork&);
/// Complete already-owned real leaf geometry is accepted without reanalyzing it.
Result<AdaptiveMotherOutcome> build_adaptive_mother_topology_with_work(
    const AdaptiveLeafFacesOutcome&,const AdaptiveRegionPartitionRef&,AdaptiveCurveOutcome&&,
    const MotherTopologyRequest&,AnalysisWork&);

struct AdaptiveMotherGeometry;
const AdaptiveMotherGeometry* adaptive_mother_geometry(const ImplicitTopologySnapshot&) noexcept;
std::optional<Result<ImplicitTopologyOutcome>> try_public_adaptive_mother_with_work(
    const CheckedDefinition&,const ImplicitTopologyRequest&,const MaterialTopologyRequest*,
    BoundaryComplexOutcome&,AnalysisWork&,const AnalysisConsumption&,SingleSourceMaterialQuota* =nullptr);
std::optional<Result<ImplicitTopologyOutcome>> try_section_product_mother_with_work(
    const CheckedDefinition&,const ImplicitTopologyRequest&,const MaterialTopologyRequest*,
    BoundaryComplexOutcome&,AnalysisWork&,const AnalysisConsumption&,SingleSourceMaterialQuota*);
const ImplicitTopologyRequest* adaptive_implicit_request(const ImplicitTopologySnapshot&) noexcept;
const MaterialTopologyRequest* adaptive_material_request(const ImplicitTopologySnapshot&) noexcept;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
