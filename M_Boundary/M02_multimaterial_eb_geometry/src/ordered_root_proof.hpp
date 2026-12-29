// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_topology_detail.hpp"
#include "fiber_root_proof.hpp"
#include "ordered_root_relation.hpp"
namespace algoplasma::geometry::implicit::detail {
struct OrderedLayer {
    std::array<Sign,2> signs;
    MaterialInterpretation interpretation;
};
/// Original evidence on a declared box, with no physical-cell or graph IDs.
struct OrderedRootProofContext : FiberRootProofContext {
    explicit OrderedRootProofContext(CheckedDefinition d):FiberRootProofContext(std::move(d)){}
    std::array<std::size_t,2> height_order{};
    std::optional<RootOrderProof> order_proof;
    std::vector<OrderedLayer> layers;
};
int choose_ordered_axis(OrderedRootProofContext&,const MaterialTopologyRequest&,AnalysisWork&,const std::array<std::size_t,3>&,bool);
void prove_ordered_root_sources(OrderedRootProofContext&,const MaterialTopologyRequest&,AnalysisWork&,std::optional<int>,const std::function<void()>&,std::vector<Diagnostic>&);
AlgebraicPartition root_plane_proof(const OrderedRootProofContext&,AnalysisWork&,int,const std::array<const SourceId*,2>&,std::size_t,const std::string&);
Sign ordered_plane_sign(const AlgebraicPartition&,std::size_t,geometry_internal::Work&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
