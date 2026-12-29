// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_topology_detail.hpp"
#include "cartesian_cell_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct OrderedSource {
    SourceId id;
    CellPartition cell;
    RootSurfaceSupport root;
    int increasing=1;
    FunctionRange closed_range;
};
struct FiberEndpointProof {
    FunctionRange original_range;
    Sign strict_sign=Sign::Unresolved;
    std::optional<AlgebraicPartition> exact_plane;
};
/// Neutral original-source evidence: no root ordering, material layer or graph ID.
struct FiberRootProofContext {
    explicit FiberRootProofContext(CheckedDefinition d):definition(std::move(d)){}
    CheckedDefinition definition;
    std::array<std::string,3> lower,upper;
    int axis=2;
    std::array<int,2> axes{0,1};
    std::vector<OrderedSource> sources;
    std::vector<std::array<FiberEndpointProof,2>> endpoints;
};
/// The ordered caller retains its necessary center gate before its count2
/// joint endpoint proofs. A transverse caller requests the strict count1
/// endpoint certificates here, before using a full-projection root graph.
void prove_fiber_root_sources(FiberRootProofContext&,const MaterialTopologyRequest&,
    AnalysisWork&,std::optional<int>,const std::function<void()>&,bool);
AlgebraicPartition fiber_endpoint_plane(const FiberRootProofContext&,const SourceId&,
    const std::string&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
