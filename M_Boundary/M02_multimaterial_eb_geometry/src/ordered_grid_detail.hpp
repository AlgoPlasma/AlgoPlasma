// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ordered_root_support_detail.hpp"
#include "parallel_tasks.hpp"
#include "shared_analysis_budget.hpp"
#include <atomic>
namespace algoplasma::geometry::implicit::detail {
struct OrderedGridCell {
    CellKey cell;MaterialTopologyRequest request;
    std::shared_ptr<const OrderedRootContext> geometry;
    MaterialTopologyProfile profile;
    std::size_t reserved_pieces=0;
};
struct OrderedGridShared {
    GridFaceKey face;std::array<std::size_t,2> cells{};
    std::array<std::array<std::size_t,3>,2> donor_faces{};
    bool equal_complete_domain=false;
    // Actual directed donor occurrence IDs. The second pair stores the two
    // physical outward directions; it does not negate an original source.
    std::vector<std::array<std::size_t,2>> occurrence_pairs;
    std::vector<std::array<int,2>> outward_directions;
};
struct OrderedGridFace {
    std::size_t geometry=0;std::optional<std::size_t> cell,shared;
    FaceRole role=FaceRole::PhysicalExterior;
};
struct OrderedGridData {
    std::vector<OrderedGridCell> cells;
    std::vector<OrderedGridShared> shared;
    std::vector<OrderedGridFace> published;
    std::vector<std::vector<std::pair<std::size_t,std::size_t>>> feature_donors;
    std::vector<std::vector<std::size_t>> feature_faces,feature_fragments;
    std::vector<std::vector<std::pair<std::size_t,std::size_t>>> contacts;
};
struct OrderedGridBuilder {
    const CheckedDefinition& definition;const MaterialTopologyRequest& request;
    AnalysisWork& work;geometry_internal::Ledger ledger;ExactGridDescriptor grid;
    std::shared_ptr<OrderedRootContext> context;std::shared_ptr<OrderedGridData> data;
    std::shared_ptr<FaceExecutionData> execution;
    std::vector<std::vector<std::size_t>> features,faces,occurrences;
    std::vector<std::size_t> plane_offsets;
    std::size_t relations=0,source_bindings=0;
    std::atomic<std::size_t> pieces{0};MaterialTopologyProfile profile;
    OrderedGridBuilder(const CheckedDefinition& d,const MaterialTopologyRequest& r,AnalysisWork& w):definition(d),request(r),work(w),ledger(w),context(std::make_shared<OrderedRootContext>(d)),data(std::make_shared<OrderedGridData>()),execution(std::make_shared<FaceExecutionData>()){ledger.limits.proof_records=w.budget.maximum_records;}
    geometry_internal::Work& w(){return ledger.w;}
    void limit(std::size_t,std::size_t,const char*);
    void relation(std::size_t=1);
    void reserve_piece(AnalysisWork&);
    std::string key(const std::string&);
};
void ordered_grid_cells(OrderedGridBuilder&);
void ordered_grid_shared(OrderedGridBuilder&);
void ordered_grid_features(OrderedGridBuilder&);
void ordered_grid_faces(OrderedGridBuilder&);
void ordered_grid_stars(OrderedGridBuilder&);
void ordered_grid_publish(OrderedGridBuilder&,ImplicitTopologyData&);
void ordered_grid_stage(OrderedGridBuilder&,std::size_t,FaceStageExecution&,const std::function<bool(std::size_t,AnalysisWork&)>&,const ParallelTaskOptions& ={});
OrderedGridCell ordered_grid_prepare_cell(const CheckedDefinition&,const MaterialTopologyRequest&,const std::array<std::size_t,3>&,AnalysisWork&,const std::function<void()>&,std::vector<Diagnostic>&);
Result<ImplicitTopologyOutcome> ordered_grid_with_work(const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&,const AnalysisConsumption&,std::vector<OrderedGridCell>,const FaceStageExecution&,const MaterialTopologyProfile&,std::size_t);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
