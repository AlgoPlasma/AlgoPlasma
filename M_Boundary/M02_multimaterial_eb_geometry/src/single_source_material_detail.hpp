// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_topology_detail.hpp"
#include "single_source_material_quota.hpp"
namespace algoplasma::geometry::implicit::detail {
ImplicitTopologyRequest material_mother_policy(const MaterialTopologyRequest&,const SourceId&);
struct ActiveMaterialWindow {
    const ActiveCartesianCells& cells;
    const std::shared_ptr<const std::string>& identity;
};
Result<ImplicitTopologyOutcome> single_source_material_with_work(const CheckedDefinition&,
    const MaterialTopologyRequest&,const SourceId&,AnalysisWork&,const AnalysisConsumption&,const ActiveMaterialWindow* =nullptr,
    const ExactAffine3* oblique=nullptr);
/// Used only after healthy C1 NotApplicable.
std::optional<Result<ImplicitTopologyOutcome>> single_source_material_try_with_work(
    const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&,const AnalysisConsumption&,const ActiveMaterialWindow* =nullptr);
std::string single_source_owned_key(std::initializer_list<std::string_view>,std::size_t maximum);
}

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
