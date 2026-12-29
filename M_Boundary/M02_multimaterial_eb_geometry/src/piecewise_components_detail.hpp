// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "piecewise_material_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct PiecewiseComponentLimits {
    BoundedNefLimits native;
    BoundedNefExportLimits output;
};
struct PiecewiseComponentRecord {
    std::vector<std::size_t> volumes,shells,boundary_patches;
};
struct PiecewiseComponentsData;
class PiecewiseComponentsAccess;
class PiecewiseComponentSupportRef;
class PiecewiseComponentsRef {
public:
    const PiecewiseMaterialRef& material_owner()const noexcept;
    std::size_t material_index()const noexcept;
    const BoundedNefStructureRef& structure()const noexcept;
    const std::vector<PiecewiseComponentRecord>& components()const noexcept;
    const std::vector<std::optional<std::size_t>>& volume_components()const noexcept;
    const BoundedNefExportStatistics& statistics()const noexcept;
    std::size_t internal_selected_facets()const noexcept;
    PiecewiseComponentSupportRef component(std::size_t)const;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    explicit PiecewiseComponentsRef(std::shared_ptr<const PiecewiseComponentsData> p):data_(std::move(p)){}
    std::shared_ptr<const PiecewiseComponentsData> data_;
    friend class PiecewiseComponentsAccess;
    friend class PiecewiseComponentSupportRef;
};
class PiecewiseComponentSupportRef {
public:
    std::size_t ordinal()const noexcept{return index_;}
    PiecewiseComponentsRef owner()const;
    const PiecewiseComponentRecord& record()const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    PiecewiseComponentSupportRef(std::shared_ptr<const PiecewiseComponentsData> p,std::size_t i):data_(std::move(p)),index_(i){}
    std::shared_ptr<const PiecewiseComponentsData> data_;std::size_t index_;
    friend class PiecewiseComponentsRef;
    friend class PiecewiseComponentsAccess;
};
enum class PiecewiseComponentState {Complete,Stopped};
struct PiecewiseComponentsOutcome {
    PiecewiseComponentState state=PiecewiseComponentState::Stopped;
    std::optional<PiecewiseComponentsRef> components;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
    BoundedNefStatistics native_statistics;
};
/// Optional structure must retain this exact actual O_m data, not its closure,
/// an alias, an equal set, another source-sign set or merely the same BoxProof.
PiecewiseComponentsOutcome piecewise_components_with_work(const PiecewiseMaterialRef&,
    std::size_t material_index,const PiecewiseComponentLimits&,AnalysisWork&,
    const BoundedNefStructureRef* supplied_structure=nullptr);
enum class PiecewiseComponentPointState {Outside,Interior,Boundary,Unresolved};
struct PiecewiseComponentPointOutcome {
    PiecewiseComponentPointState state=PiecewiseComponentPointState::Unresolved;
    bool outside_box=false;
    int native_dimension=-1;
    // The actual material-wide interior component remains available even when
    // a selected-support overload classifies a different component as Outside.
    std::optional<std::size_t> native_ordinal,interior_component;
    std::vector<std::size_t> closure_components;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
    BoundedNefStatistics native_statistics;
};
PiecewiseComponentPointOutcome piecewise_component_query_with_work(const PiecewiseComponentsRef&,
    const std::array<std::string,3>&,AnalysisWork&,
    const PiecewiseMaterialRef* expected_owner=nullptr);
PiecewiseComponentPointOutcome piecewise_component_query_with_work(const PiecewiseComponentSupportRef&,
    const std::array<std::string,3>&,AnalysisWork&,
    const PiecewiseMaterialRef* expected_owner=nullptr);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
