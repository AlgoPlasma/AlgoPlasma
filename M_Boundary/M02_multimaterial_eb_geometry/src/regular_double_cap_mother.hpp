// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "implicit_topology_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

struct MotherGeometryContext;
struct AdaptiveMotherEdgeInventory;
struct BoundaryBuilder;
struct TensorJoinCapacity {std::size_t proofs,candidates;};
std::optional<int> regular_double_cap_axis(const CellPartition&);

std::optional<Result<ImplicitTopologyOutcome>> try_regular_double_cap_mother_with_work(
    const CheckedDefinition&,const ImplicitTopologyRequest&,const MaterialTopologyRequest*,
    BoundaryComplexOutcome&,const FaceAssemblyCell&,AnalysisWork&,const AnalysisConsumption&,SingleSourceMaterialQuota*);

std::optional<Result<ImplicitTopologyOutcome>> build_regular_double_cap_join_donor_with_work(
    const CheckedDefinition&,const ImplicitTopologyRequest&,const FaceAssemblyRequest&,const FaceAssemblyCell&,
    AnalysisWork&,SingleSourceMaterialQuota*,std::shared_ptr<MotherGeometryContext>&,AdaptiveMotherEdgeInventory&,TensorJoinCapacity&);

Result<ImplicitTopologyOutcome> cached_donor_topology_with_work(const CheckedDefinition&,ImplicitTopologyRequest,
    AnalysisWork&,const CartesianLeafSourceRef&,SingleSourceMaterialQuota*,const AdaptiveMotherEdgeInventory* =nullptr);
Result<BoundaryComplexOutcome> complex_with_physical_edges(const CheckedDefinition&,BoundaryComplexRequest,AnalysisWork&,
    const CartesianLeafSourceRef*,SingleSourceMaterialQuota*,const AdaptiveMotherEdgeInventory*,const ActiveCartesianCells* =nullptr);
Result<BoundaryPreparationOutcome> preparation_with_physical_edges(const CheckedDefinition&,BoundaryPreparationRequest,AnalysisWork&,
    const CartesianLeafSourceRef*,SingleSourceMaterialQuota*,const AdaptiveMotherEdgeInventory*,const ActiveCartesianCells* =nullptr);
void register_edges(BoundaryBuilder&,const AdaptiveMotherEdgeInventory*);
void reserve_tensor_execution_report(const FaceExecutionReport&,AnalysisWork&);

}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
