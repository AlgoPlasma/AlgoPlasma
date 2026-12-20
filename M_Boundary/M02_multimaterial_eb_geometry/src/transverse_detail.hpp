// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ordered_root_support_detail.hpp"
#include "ordered_root_relation_algebra.hpp"
#include "parallel_tasks.hpp"
#include "shared_analysis_budget.hpp"
#include <atomic>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
struct TransverseSourceAlgebra {
    SourceId source;
    root_relation::Polynomial numerator,denominator,coefficient,constant;
    int coefficient_sign=1,denominator_sign=1;
};
struct TransverseProof : FiberRootProofContext {
    explicit TransverseProof(CheckedDefinition d):FiberRootProofContext(std::move(d)){}
    std::array<TransverseSourceAlgebra,2> algebra;
    root_relation::Polynomial rho;
    std::vector<RootRelationDivisor> divisors;
    std::optional<CheckedDefinition> analysis;
    SourceId equality_source;
    int equality_axis=-1,equality_increasing=1,root_difference_factor=1;
    std::array<int,2> other_source_factor{};
    RootRelationInterval equality_derivative_range;
    std::array<RootRelationInterval,2> equality_endpoint_ranges;
};
struct TransverseRegion {std::array<Sign,2> signs;MaterialInterpretation interpretation;};
struct TransverseSelection {AlgebraicSelection selection;PlanarAreaSupport area;};
struct TransverseComponent {std::size_t cell=0,region=0;TransverseSelection projection;};
struct TransverseCell {
    CellKey key;std::array<std::string,3> lower,upper;
    std::optional<AlgebraicPartition> atlas;
    std::array<std::vector<TransverseSelection>,4> pending;
    std::array<std::vector<std::size_t>,4> components;
    std::vector<std::size_t> faces;
};
/// A physical embedding has a real grid face. A root lift is genuinely spatial:
/// its two atlas coordinates are parameters and its third coordinate is the
/// globally certified original root. No synthetic physical plane is attached.
struct TransversePhysicalEmbedding {FaceChart chart;GridFaceKey grid_face;};
struct TransverseRootEmbedding {std::size_t cell=0,source=0;};
struct TransverseChart {
    std::variant<TransversePhysicalEmbedding,TransverseRootEmbedding> embedding;
    AlgebraicPartition partition;
};
struct TransverseNativeAddress {std::size_t chart=0,stratum=0;};
struct TransverseArcOrigin {
    TransverseNativeAddress native;
    std::array<std::size_t,2> endpoints{};
    int parameter_direction=1;
    JointArcSupport trim;
};
struct TransverseFeature {
    OrderedFeature finite;
    bool closed=false;
    std::vector<TransverseNativeAddress> points;
    std::vector<TransverseArcOrigin> arcs;
    std::vector<std::vector<TransverseArcOrigin>> backings;
    std::vector<int> chart_directions;
    std::vector<std::size_t> faces,components;
    std::vector<std::pair<std::size_t,std::size_t>> contacts;
};
struct TransverseDonor {std::size_t cell=0;TransverseSelection projection;std::array<std::optional<std::size_t>,2> components;};
struct TransverseFace {
    OrderedFace finite;
    std::optional<std::size_t> cell;
    std::size_t chart=0;
    std::array<std::optional<std::size_t>,2> components;
    FaceRole role=FaceRole::PhysicalExterior;
    std::vector<std::size_t> source_slots;
    std::vector<bool> effective_sources;
    std::vector<TransverseDonor> donors;
};
struct TransversePlaneResult {std::optional<TransverseChart> chart;std::vector<TransverseFace> faces;};
struct TransverseShared {GridFaceKey face;std::array<std::size_t,2> cells;std::vector<std::size_t> pieces;};
/// Geometry tables own values and original support handles, never their own
/// facades, a Snapshot, a live ledger or mutable native/workspace state.
struct TransverseOccurrenceSupport {
    std::vector<TransverseArcOrigin> arcs;
    std::optional<TransverseNativeAddress> point;
};
struct TransverseContext {
    explicit TransverseContext(CheckedDefinition d):definition(std::move(d)){}
    CheckedDefinition definition;
    bool material_union=false;
    std::shared_ptr<const TransverseProof> proof;
    std::shared_ptr<const std::string> identity,definition_identity;
    ExactGridDescriptor grid;
    std::array<TransverseRegion,4> regions;
    std::vector<TransverseCell> cells;
    std::vector<TransverseComponent> components;
    std::vector<TransverseChart> charts;
    std::vector<TransverseFace> faces;
    std::vector<TransverseShared> shared;
    std::vector<TransverseFeature> features;
    std::vector<OrderedOccurrence> occurrences;
    std::vector<TransverseOccurrenceSupport> occurrence_supports;
};
struct TransverseBuilder {
    const MaterialTopologyRequest& request;AnalysisWork& work;
    geometry_internal::Ledger ledger;
    std::shared_ptr<TransverseContext> context;
    std::atomic<std::size_t> pieces{0};std::size_t relations=0;
    MaterialTopologyProfile profile;
    std::shared_ptr<FaceExecutionData> execution=std::make_shared<FaceExecutionData>();
    TransverseBuilder(const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&);
    geometry_internal::Work& w(){return ledger.w;}
    void limit(std::size_t,std::size_t,const char*);
    void relation(std::size_t=1);void reserve(AnalysisWork&);std::string key(const std::string&);
};
template<class T>T transverse_accept(Result<T> r){
    rethrow_numeric_environment_failure(r.diagnostics);
    if(!r){if(r.diagnostics.empty())fail("TRANSVERSE_RESULT","original operation returned no value","transverse");const auto& d=r.diagnostics.front();fail(d.code,d.message,d.location);}
    return std::move(*r.value);
}
template<class T>T transverse_accept(JointOperation<T> r){
    rethrow_numeric_environment_failure(r.diagnostics);
    if(!r.value){if(r.diagnostics.empty())fail("TRANSVERSE_JOINT","joint operation returned no proof","transverse");const auto& d=r.diagnostics.front();fail(d.code,d.message,d.location);}
    return std::move(*r.value);
}
Sign transverse_sign(int);
StrictSelector transverse_selector(const std::vector<std::pair<TraceKey,Sign>>&,geometry_internal::Work&);
void transverse_stage(TransverseBuilder&,std::size_t,FaceStageExecution&,const std::function<void(std::size_t,AnalysisWork&)>&);
bool transverse_sources(TransverseBuilder&,std::vector<Diagnostic>&);
void transverse_cell_atlas(TransverseBuilder&,std::size_t,AnalysisWork&);
void transverse_components(TransverseBuilder&);
void transverse_faces(TransverseBuilder&);
void transverse_shared(TransverseBuilder&);
TransversePlaneResult transverse_physical_plane(TransverseBuilder&,const GridFaceKey&,const std::array<std::optional<std::size_t>,2>&,AnalysisWork&);
void transverse_append_plane(TransverseBuilder&,TransversePlaneResult);
std::optional<std::size_t> transverse_component(const TransverseContext&,std::size_t,std::size_t,const std::array<std::string,2>&,AnalysisWork&,bool=false);
void transverse_skeleton(TransverseBuilder&);
void transverse_publish(TransverseBuilder&,ImplicitTopologyData&);
std::optional<Result<ImplicitTopologyOutcome>> transverse_try_with_work(const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&,const AnalysisConsumption&);
Result<FragmentPointQuery> transverse_volume_query(const TransverseVolumeAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<FiniteFaceQuery> transverse_face_query(const FiniteFaceSupportRef&,const TransverseFaceAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<PiecewiseFeatureQuery> transverse_feature_query(const TransverseFeatureAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<BoundaryPosition> transverse_point_position(const TransverseFeatureAddress&,const std::string&,AnalysisWork&);
Result<BoundaryCurveLocation> transverse_curve_position(const TransverseFeatureAddress&,std::size_t,const std::string&,const std::string&,AnalysisWork&);
BoundaryPosition transverse_position(const TransverseContext&,std::size_t,AlgebraicPosition,const std::string&,AnalysisWork&,geometry_internal::Work&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
