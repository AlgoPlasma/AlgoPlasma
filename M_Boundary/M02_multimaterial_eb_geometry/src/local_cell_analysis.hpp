// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "subblock_aggregation_detail.hpp"
#include "mother_geometry_fwd.hpp"
#include "cartesian_faces_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct LocalCellAnalysisRequest {
    ImplicitTopologyRequest topology;
    CellKey root;
    std::size_t maximum_depth=0;
    std::size_t maximum_leaves=8; // Subdivision leaves only. The direct root is never a child.
    SubblockLimits subblock_limits;
    MotherTopologyLimits mother_limits;
};

struct LocalCellAnalysisAddress {
    CellKey root;
    std::vector<std::size_t> path; // One child ordinal at depth one, with x/y/z bits 4/2/1.
    std::size_t depth=0;
    std::array<std::string,3> lower,upper;
};

struct LocalCellAnalysisAttempt : LocalCellAnalysisAddress {
    std::optional<CellPartition> partition;
    AnalysisConsumption consumption;
};

enum class LocalCellAnalysisStage { Validation, Root, Split, Leaf, Cache, Topology, Aggregation, Mother };

struct LocalCellAnalysisFailure : LocalCellAnalysisAddress {
    LocalCellAnalysisStage stage=LocalCellAnalysisStage::Validation;
    std::vector<Diagnostic> diagnostics; // First entry is the actual stopping cause.
};

struct LocalCellAnalysisConsumption {
    AnalysisConsumption validation,root,split,leaves,cache,topology,aggregation,mother;
};

struct LocalCellAnalysisOutcome {
    std::optional<ImplicitTopologySnapshot> snapshot;
    std::optional<ExactGridDescriptor> physical_grid;
    std::optional<LocalCellAnalysisAttempt> root_attempt;
    std::vector<LocalCellAnalysisAttempt> leaves;
    std::optional<CartesianLeafSourceRef> leaf_source;
    std::optional<FaceExecutionReport> execution_report;
    std::optional<LocalCellAnalysisFailure> failure;
    LocalCellAnalysisConsumption phases;
    AnalysisConsumption consumption;
};

Result<LocalCellAnalysisOutcome> build_local_cell_analysis_with_work(
    const CheckedDefinition&,const LocalCellAnalysisRequest&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
