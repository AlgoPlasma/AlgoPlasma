// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "curved_rim_signs.hpp"
#include "finite_geometry_detail.hpp"
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit::detail {
std::optional<Result<ImplicitTopologyOutcome>> try_curved_rim_with_work(const CheckedDefinition&,
    const ImplicitTopologyRequest&,const MaterialTopologyRequest*,BoundaryComplexOutcome&,AnalysisWork&,
    const AnalysisConsumption&,SingleSourceMaterialQuota*);
namespace finite_internal {
std::vector<std::optional<Q>> original_exact_node_values(const CheckedDefinition&,
    const std::vector<std::size_t>&,const P3&,Work&);
}
std::optional<Sign> strict_section_sign(const SeparableSectionProof&,const finite_internal::P3&,finite_internal::Work&);
Result<FiniteSourceQuery> section_source_with_work(const SeparableSectionProof&,const finite_internal::P3&,AnalysisWork&);
Result<FiniteSourceQuery> curved_rim_source_with_work(const RimSignProof&,const finite_internal::P3&,AnalysisWork&);
Result<FiniteOriginalNormalQuery> curved_rim_normals_with_work(const FiniteFaceSupportRef&,const MotherFaceAddress&,
    const finite_internal::P3&,const NormalQueryRequest&,AnalysisWork&);
Result<FiniteFaceQuery> curved_rim_face_with_work(const FiniteFaceSupportRef&,const MotherFaceAddress&,
    const finite_internal::P3&,AnalysisWork&);
Result<FragmentPointQuery> curved_rim_volume_with_work(const MotherVolumeAddress&,const finite_internal::P3&,AnalysisWork&);
}

// 2026-12-01 21:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
