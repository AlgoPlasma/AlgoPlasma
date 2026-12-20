// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ordered_root_support_detail.hpp"
#include "ordered_clip_fwd.hpp"
#include "parallel_tasks.hpp"
#include "shared_analysis_budget.hpp"
#include <atomic>
#include <map>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
/// All indices below are local to this immutable owner. A projection component
/// and an open three-dimensional fiber component have distinct typed records.
struct ClipTrace {std::size_t source=0;std::string height;unsigned endpoint=0;};
struct ClipSelection {AlgebraicSelection selection;PlanarAreaSupport area;};
struct ClipComponent {std::size_t cell=0,layer=0;ClipSelection projection;};
struct ClipCell {
    CellKey key;
    std::array<std::string,3> lower,upper;
    std::optional<AlgebraicPartition> atlas;
    std::vector<ClipTrace> traces;
    std::array<std::vector<std::size_t>,3> components;
    std::array<std::vector<ClipSelection>,3> pending_components;
    std::vector<std::size_t> faces;
};
struct ClipDonor {std::size_t cell=0;PlanarAreaSupport area;AlgebraicSelection selection;std::array<std::optional<std::size_t>,2> components;};
struct ClipFace {
    OrderedFace finite;
    std::optional<std::size_t> cell;
    std::array<std::optional<std::size_t>,2> components;
    FaceRole role=FaceRole::PhysicalExterior;
    std::optional<ClipSelection> projection;
    std::vector<std::size_t> source_slots;
    std::vector<bool> effective_sources;
    std::vector<ClipDonor> donors;
};
struct ClipPlaneResult {std::optional<OrderedPlane> plane;std::vector<ClipFace> faces;};
struct ClipShared {
    GridFaceKey face;
    std::array<std::size_t,2> cells{};
    std::vector<std::size_t> pieces;
};
struct ClipFeature {
    OrderedFeature finite;
    bool closed=false;
    /// Native chart endpoints remain native points even without formal IDs.
    std::vector<OrderedArcOrigin> ordered_charts;
    std::vector<int> chart_directions;
    std::vector<std::size_t> faces,components;
    std::vector<std::pair<std::size_t,std::size_t>> contacts;
};
struct ClipDonorAddress {std::size_t face=0,donor=0;};
struct OrderedClipContext {
    explicit OrderedClipContext(CheckedDefinition d):definition(std::move(d)){}
    CheckedDefinition definition;
    std::shared_ptr<const OrderedRootProofContext> proof;
    std::shared_ptr<const std::string> identity,definition_identity;
    ExactGridDescriptor grid;
    std::vector<ClipCell> cells;
    std::vector<ClipComponent> components;
    std::vector<OrderedPlane> planes;
    std::vector<ClipFace> faces;
    std::vector<ClipShared> shared;
    std::vector<ClipFeature> features;
    std::vector<OrderedOccurrence> occurrences;
    std::map<std::size_t,ClipDonorAddress> original_donors;
};
struct ClipBuilder {
    const MaterialTopologyRequest& request;
    AnalysisWork& work;
    geometry_internal::Ledger ledger;
    std::shared_ptr<OrderedClipContext> context;
    std::atomic<std::size_t> pieces{0};
    std::size_t relations=0;
    MaterialTopologyProfile profile;
    std::shared_ptr<FaceExecutionData> execution=std::make_shared<FaceExecutionData>();
    ClipBuilder(const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&);
    geometry_internal::Work& w(){return ledger.w;}
    void limit(std::size_t,std::size_t,const char*);
    void relation(std::size_t=1);
    void reserve(AnalysisWork&);
    std::string key(const std::string&);
};
template<class T>T clip_accept(Result<T> r){rethrow_numeric_environment_failure(r.diagnostics);if(!r){if(r.diagnostics.empty())fail("ORDERED_CLIP_RESULT","original operation returned no value","ordered clip");const auto& d=r.diagnostics.front();fail(d.code,d.message,d.location);}return std::move(*r.value);}
template<class T>T clip_accept(JointOperation<T> r){rethrow_numeric_environment_failure(r.diagnostics);if(!r.value){if(r.diagnostics.empty())fail("ORDERED_CLIP_JOINT","joint operation returned no value","ordered clip");const auto& d=r.diagnostics.front();fail(d.code,d.message,d.location);}return std::move(*r.value);}
void clip_stage(ClipBuilder&,std::size_t,FaceStageExecution&,const std::function<void(std::size_t,AnalysisWork&)>&);
void clipped_sources(ClipBuilder&,std::vector<Diagnostic>&);
void clipped_cell_atlas(ClipBuilder&,std::size_t,AnalysisWork&);
void clipped_components(ClipBuilder&);
void clipped_faces(ClipBuilder&);
void clipped_shared(ClipBuilder&);
ClipPlaneResult clipped_physical_plane(ClipBuilder&,const GridFaceKey&,const std::array<std::optional<std::size_t>,2>&,AnalysisWork&);
void clip_append_plane(ClipBuilder&,ClipPlaneResult);
void clipped_skeleton(ClipBuilder&);
void clipped_publish(ClipBuilder&,ImplicitTopologyData&);
StrictSelector clip_selector(std::vector<std::pair<TraceKey,Sign>>);
std::optional<std::size_t> clip_projection_component(const OrderedClipContext&,std::size_t,std::size_t,const std::array<std::string,2>&,AnalysisWork&,bool=false);
std::optional<Result<ImplicitTopologyOutcome>> clipped_try_with_work(const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&,const AnalysisConsumption&,bool standalone);
Result<ImplicitTopologyOutcome> clipped_topology_with_work(const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&,const AnalysisConsumption&);
Result<FragmentPointQuery> clipped_volume_query(const ClipVolumeAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<FiniteFaceQuery> clipped_face_query(const FiniteFaceSupportRef&,const ClipFaceAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<PiecewiseFeatureQuery> clipped_feature_query(const ClipFeatureAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<BoundaryPosition> clipped_point_position(const ClipFeatureAddress&,const std::string&,AnalysisWork&);
Result<BoundaryCurveLocation> clipped_curve_position(const ClipFeatureAddress&,std::size_t,const std::string&,const std::string&,AnalysisWork&);
}

namespace algoplasma::geometry::implicit::detail {
// Exact physical embedding of an actual planar localization. Private so its
// allocation preflight can be exercised without constructing a formal graph.
BoundaryPosition clipped_physical_position(const FaceChart&,AlgebraicPosition,geometry_internal::Work&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)
