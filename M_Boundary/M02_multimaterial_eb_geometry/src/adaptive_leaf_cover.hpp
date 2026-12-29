// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "local_cell_analysis.hpp"

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveLeafCoverRequest {
    FaceAssemblyRequest faces;
    CellKey root;
    std::size_t maximum_depth=8;
    std::size_t maximum_nodes=65536;
    std::size_t maximum_leaves=32768;
};

struct AdaptiveLeafInput {
    CellKey root;
    std::vector<std::size_t> path;
    CellPartition partition;
};

struct AdaptiveLeafNode {
    LocalCellAnalysisAttempt attempt;
    std::optional<std::size_t> first_child; // Eight consecutive node positions.
    std::optional<std::size_t> leaf;
};

struct AdaptiveLeaf {
    std::size_t node;
    FaceAssemblyCell donor;
    std::vector<MaterialId> materials; // Indexed by the original local region ID.
};

struct AdaptiveLeafCoverStatistics {
    std::size_t partition_calls=0,subdivisions=0,imported_leaves=0;
    AnalysisConsumption leaf_history;
};

struct AdaptiveLeafCoverData;
struct AdaptiveLeafCoverAccess;
class AdaptiveLeafCoverRef {
public:
    const CheckedDefinition& definition() const noexcept;
    const AdaptiveLeafCoverRequest& request() const noexcept;
    const ExactGridDescriptor& physical_grid() const noexcept;
    const std::vector<AdaptiveLeafNode>& nodes() const noexcept;
    const std::vector<AdaptiveLeaf>& leaves() const noexcept;
    const AdaptiveLeafCoverStatistics& statistics() const noexcept;
    bool complete() const noexcept;
private:
    explicit AdaptiveLeafCoverRef(std::shared_ptr<const AdaptiveLeafCoverData> data):data_(std::move(data)){}
    std::shared_ptr<const AdaptiveLeafCoverData> data_;
    friend struct AdaptiveLeafCoverAccess;
};

enum class AdaptiveLeafCoverStage { Validation, Analysis, Subdivision, Coverage, Material };
struct AdaptiveLeafCoverFailure : LocalCellAnalysisAddress {
    AdaptiveLeafCoverStage stage=AdaptiveLeafCoverStage::Validation;
    std::vector<Diagnostic> diagnostics;
};

struct AdaptiveLeafCoverOutcome {
    std::optional<AdaptiveLeafCoverRef> cover;
    std::optional<AdaptiveLeafCoverRef> partial; // Diagnostic access to paid original partitions.
    std::optional<AdaptiveLeafCoverFailure> failure;
    AnalysisConsumption consumption;
};

Result<AdaptiveLeafCoverOutcome> build_adaptive_leaf_cover_with_work(
    const CheckedDefinition&,const AdaptiveLeafCoverRequest&,AnalysisWork&,
    const FaceAssemblyCell* paid_root=nullptr,SingleSourceMaterialQuota* =nullptr);
Result<AdaptiveLeafCoverOutcome> make_adaptive_leaf_cover_with_work(
    const CheckedDefinition&,const AdaptiveLeafCoverRequest&,const std::vector<AdaptiveLeafInput>&,AnalysisWork&);

struct AdaptiveLeafFaceLimits {
    std::size_t maximum_faces=262144;
    std::size_t maximum_patches=524288; // Strict areas and whole-zero rectangles, before factory entry.
};

struct AdaptiveLeafFacePatch {
    MaterialId material;
    FacePatchSupport support;
};

enum class AdaptiveLeafFaceState { Strict, WholeZero, Unresolved };
struct AdaptiveLeafFace {
    std::size_t id=0;
    FaceChart chart;
    // Slots are the low-coordinate and high-coordinate leaf. An empty slot
    // is allowed only at a true physical root plane.
    std::array<std::optional<std::size_t>,2> leaves;
    std::array<std::optional<std::vector<std::size_t>>,2> paths;
    AdaptiveLeafFaceState state=AdaptiveLeafFaceState::Unresolved;
    std::optional<FaceAnalysis> analysis;
    std::vector<AdaptiveLeafFacePatch> patches;
    std::optional<WholeZeroFaceSupport> zero;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
};

struct AdaptiveLeafFaceStatistics {
    std::size_t tree_visits=0,face_analyses=0,interior_faces=0,exterior_faces=0,patches=0;
};

struct AdaptiveLeafFaceInventory;
struct AdaptiveLeafFaceInventoryAccess;
struct AdaptiveLeafFacesOutcome {
    explicit AdaptiveLeafFacesOutcome(AdaptiveLeafCoverRef source):cover(std::move(source)){}
    const std::shared_ptr<const AdaptiveLeafFaceInventory>& finite_inventory() const noexcept{return inventory_;}
    AdaptiveLeafCoverRef cover;
    std::vector<AdaptiveLeafFace> faces;
    AdaptiveLeafFaceStatistics statistics;
    bool complete=false;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
private:
    std::shared_ptr<const AdaptiveLeafFaceInventory> inventory_;
    friend struct AdaptiveLeafFaceInventoryAccess;
};

Result<AdaptiveLeafFacesOutcome> build_adaptive_leaf_faces_with_work(
    const AdaptiveLeafCoverRef&,const AdaptiveLeafFaceLimits&,AnalysisWork&,SingleSourceMaterialQuota* =nullptr,
    bool independent_tile_limits=false);
/// Verify the result still names the producer's complete original finite inventory.
void validate_adaptive_leaf_face_inventory_with_work(const AdaptiveLeafFacesOutcome&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
