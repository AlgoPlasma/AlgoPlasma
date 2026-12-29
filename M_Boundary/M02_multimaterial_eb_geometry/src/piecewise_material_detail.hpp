// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "bounded_nef_detail.hpp"
#include <algoplasma/geometry/material_logic.hpp>
namespace algoplasma::geometry::implicit::detail {
struct PiecewiseMaterialLimits {
    std::size_t sources=4,sign_combinations=256;
    PiecewiseAffineLimits affine;
    BoundedNefLimits native;
};
struct PiecewiseMaterialRequest {
    std::array<std::string,3> lower,upper; // Original finite SI decimals; positive widths.
    PiecewiseMaterialLimits limits;
};
enum class PiecewiseCandidateState {Complete,NotApplicable,Stopped};
struct PiecewiseSourceCandidates {
    PiecewiseCandidateState state=PiecewiseCandidateState::Stopped;
    std::vector<SourceId> sources;
    std::vector<PiecewiseAffineRef> proofs;
    std::vector<Diagnostic> diagnostics;
};
PiecewiseSourceCandidates piecewise_candidates_with_work(const CheckedDefinition&,const PiecewiseMaterialRequest&,AnalysisWork&);
struct PiecewiseSourceSets {
    SourceId source;
    PiecewiseAffineRef proof;
    std::array<BoundedSet,3> signs; // Negative, Zero, Positive.
};
/// The same source bridge used by material construction. It can certify source
/// sets independently when a later full-dimensional material rule must fail.
PiecewiseSourceSets piecewise_source_sets_with_work(const CheckedDefinition&,
    const SourceId&,const PiecewiseAffineRef&,const BoundedSet&,BoundedNefExecution&);
struct PiecewiseSignCell {
    std::vector<Sign> signs; // Same deterministic order as actual rule_sources.
    BoundedSet set; // Original E_sigma, including all nonempty lower dimensions.
    MaterialInterpretation original_interpretation;
    bool has_three_dimensional_interior=false;
    std::optional<BoundedSet> open_piece; // int_R3(E_sigma), if nonempty.
    std::optional<BoundedSet> closed_piece; // closure(int_R3(E_sigma)), prebuilt.
};
struct PiecewiseMaterialData;
class PiecewiseMaterialBuilder;
class PiecewiseMaterialSupportRef;
class PiecewiseMaterialRef {
public:
    const CheckedDefinition& definition()const noexcept;
    const PiecewiseMaterialRequest& request()const noexcept;
    const BoundedSet& box()const noexcept;
    const std::vector<PiecewiseSourceSets>& sources()const noexcept;
    const std::vector<PiecewiseSignCell>& sign_cells()const noexcept;
    const BoundedNefStatistics& native_statistics()const noexcept;
    std::size_t material_count()const noexcept;
    PiecewiseMaterialSupportRef material(std::size_t)const;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    explicit PiecewiseMaterialRef(std::shared_ptr<const PiecewiseMaterialData> p):data_(std::move(p)){}
    std::shared_ptr<const PiecewiseMaterialData> data_;
    friend class PiecewiseMaterialBuilder;
    friend class PiecewiseMaterialSupportRef;
    friend struct PiecewiseMaterialAccess;
};
/// Holds the full immutable provenance owner, without a builder/work back-reference.
class PiecewiseMaterialSupportRef {
public:
    const MaterialId& id()const noexcept;
    const BoundedSet& open_set()const noexcept; // O_m.
    const BoundedSet& closure_set()const noexcept; // Prebuilt closure(O_m).
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    PiecewiseMaterialSupportRef(std::shared_ptr<const PiecewiseMaterialData> p,std::size_t i):data_(std::move(p)),index_(i){}
    std::shared_ptr<const PiecewiseMaterialData> data_;std::size_t index_;
    friend class PiecewiseMaterialRef;
    friend struct PiecewiseMaterialAccess;
};
enum class PiecewiseMaterialState {Complete,NotApplicable,Stopped};
struct PiecewiseMaterialOutcome {
    PiecewiseMaterialState state=PiecewiseMaterialState::Stopped;
    std::optional<PiecewiseMaterialRef> partition;
    std::vector<Diagnostic> diagnostics;
    std::vector<Sign> failure_signs;
    std::optional<MaterialInterpretation> failure_interpretation;
    AnalysisConsumption consumption;
    BoundedNefStatistics native_statistics;
};
struct PiecewiseMaterialSourceValue {
    SourceId source;Sign sign=Sign::Unresolved;std::string value;
    std::vector<std::size_t> active_candidates;
};
struct PiecewiseIncidentRegion {
    MaterialId material;RegionTag region;
    std::vector<std::size_t> sign_cells; // p belongs to these closure(int(E_sigma)).
};
enum class PiecewiseMaterialPointState {Outside,Interior,Boundary,Unresolved};
struct PiecewiseMaterialPointOutcome {
    PiecewiseMaterialPointState state=PiecewiseMaterialPointState::Unresolved;
    bool outside_box=false,cell_boundary=false;
    std::optional<MaterialId> material; // Unique O_m membership, not raw SNC dimension.
    std::vector<MaterialId> closure_materials;
    std::vector<PiecewiseMaterialSourceValue> sources;
    std::optional<std::size_t> original_sign_cell;
    std::optional<MaterialInterpretation> original_interpretation;
    // Original confirmed_regions stay in original_interpretation. These are
    // separately named local closed-piece associations, never all material regions.
    std::vector<PiecewiseIncidentRegion> incident_regions;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
    BoundedNefStatistics native_statistics;
};
PiecewiseMaterialOutcome piecewise_material_with_work(const CheckedDefinition&,
    const PiecewiseMaterialRequest&,AnalysisWork&);
PiecewiseMaterialPointOutcome piecewise_material_query_with_work(const PiecewiseMaterialRef&,
    const std::array<std::string,3>&,AnalysisWork&,
    const CheckedDefinition* expected_owner=nullptr);
/// Outside here also means outside the selected material's closed support;
/// outside_box retains the distinct cell-scope decision.
PiecewiseMaterialPointOutcome piecewise_material_query_with_work(const PiecewiseMaterialSupportRef&,
    const std::array<std::string,3>&,AnalysisWork&,
    const CheckedDefinition* expected_owner=nullptr);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
