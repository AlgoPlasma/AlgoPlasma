// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_topology_detail.hpp"

#include "single_source_material_quota.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
struct Atlas;
ImplicitTopologySnapshot publish(Atlas,const MaterialTopologyRequest&,SingleSourceMaterialQuota&,AnalysisWork&,const AnalysisConsumption&);
std::optional<ImplicitTopologySnapshot> try_publish(const CheckedDefinition&,const SourceId&,ExactGridDescriptor,
    const MaterialTopologyRequest&,SingleSourceMaterialQuota&,AnalysisWork&,const AnalysisConsumption&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 18:07 +0800 | Kunpeng Zhong | create (Codex-assisted)
