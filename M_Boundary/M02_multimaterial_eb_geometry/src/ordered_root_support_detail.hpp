// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ordered_root_fwd.hpp"
#include "ordered_root_proof.hpp"
#include "material_topology_detail.hpp"
#include "finite_geometry_detail.hpp"
#include "cartesian_cell_detail.hpp"
#include "algebraic_joint.hpp"
#include "ordered_root_relation.hpp"
namespace algoplasma::geometry::implicit::detail {
struct OrderedPlane {
    FaceChart chart;
    GridFaceKey grid_face;
    AlgebraicPartition partition;
};
struct OrderedPointUse {std::size_t occurrence=0,incoming=0,outgoing=0;};
struct OrderedFace {
    std::string key;
    std::optional<std::size_t> plane,source;
    std::optional<PlanarAreaSupport> area;
    std::optional<AlgebraicSelection> selection;
    std::array<std::optional<std::size_t>,2> layers;
    std::vector<SurfaceTag> tags;
    std::vector<std::vector<std::size_t>> cycles;
    std::vector<bool> inner;
    std::vector<std::size_t> isolated;
    std::vector<OrderedPointUse> point_uses;
    // Aggregate-only metadata. Empty fields preserve the single-cell backend.
    std::vector<std::size_t> source_indices,original_occurrences;
    std::array<std::string,3> lower,upper;
};
struct OrderedPointOrigin {std::size_t plane=0,stratum=0;};
struct OrderedArcOrigin {
    std::size_t plane=0,stratum=0;
    std::array<std::size_t,2> endpoints{};
    int parameter_direction=1;
};
struct OrderedFeature {
    std::string key;
    int dimension=0;
    bool physical=true;
    int parameter_axis=-1;
    std::vector<OrderedPointOrigin> points;
    std::vector<OrderedArcOrigin> arcs;
    std::vector<std::size_t> endpoints;
};
/// One actual directed use of a finite face boundary. Raw area provenance is
/// retained with its owning joint partition, never a copied local stratum ID.
struct OrderedOccurrence {
    std::size_t face=0,feature=0,plane=0,donor_face=0;
    std::size_t ancestor=0,walk=0,ordinal=0;
    int direction=1,parameter_direction=1;
    std::vector<AreaBoundaryRef> original;
    std::vector<std::size_t> strata;
    std::array<std::size_t,2> endpoint_features{};
};
/// Geometry owns no formal graph IDs, Snapshot, builder or mutable work ledger.
struct OrderedRootContext : OrderedRootProofContext {
    explicit OrderedRootContext(CheckedDefinition d):OrderedRootProofContext(std::move(d)){}
    CellKey cell;
    std::shared_ptr<const std::string> identity,definition_identity;
    std::vector<OrderedPlane> planes;
    std::vector<OrderedFace> faces;
    std::vector<OrderedFeature> features;
    std::vector<OrderedOccurrence> occurrences;
    std::shared_ptr<const OrderedGridData> grid;
};
struct OrderedBuilder {
    const MaterialTopologyRequest& request;
    AnalysisWork& work;
    geometry_internal::Ledger ledger;
    std::shared_ptr<OrderedRootContext> context;
    ExactGridDescriptor grid;
    std::size_t relations=0,pieces=0;
    MaterialTopologyProfile profile;
    std::optional<int> preferred_axis;
    std::function<void()> reserve_piece_hook;
    OrderedBuilder(const CheckedDefinition& d,const MaterialTopologyRequest& r,AnalysisWork& w)
        :request(r),work(w),ledger(w),context(std::make_shared<OrderedRootContext>(d)){
        // Assembly copies are globally metered; the per-operation C4 copy cap
        // is not an independent whole-graph allowance. Old backends are unchanged.
        ledger.limits.proof_records=w.budget.maximum_records;
    }
    geometry_internal::Work& w(){return ledger.w;}
    void limit(std::size_t,std::size_t,const char*);
    void relation(std::size_t=1);
    void reserve_piece();
    std::string key(const std::string&);
};
OrderedFaceRef ordered_piece_face(const OrderedFaceRef&,std::size_t);
const OrderedFace& ordered_face_record(const OrderedFaceRef&)noexcept;
const OrderedFeature& ordered_feature_record(const OrderedFeatureRef&)noexcept;
const std::vector<OrderedOccurrence>& ordered_occurrences(const OrderedFaceRef&)noexcept;
const CheckedDefinition& ordered_definition(const OrderedFaceRef&)noexcept;
const OrderedSource& ordered_source(const OrderedFaceRef&,std::size_t)noexcept;
std::shared_ptr<const void> ordered_owner(const OrderedFaceRef&)noexcept;
std::shared_ptr<const void> ordered_owner(const OrderedFeatureRef&)noexcept;
OrderedFeatureRef ordered_feature_ref(const OrderedFaceRef&,std::size_t);
bool ordered_closed(const OrderedFeatureRef&)noexcept;
bool ordered_source_effective(const OrderedFaceRef&,std::size_t)noexcept;
std::size_t ordered_source_index(const OrderedFaceRef&,std::size_t);
const OrderedFaceRef* ordered_face(const GeometricFaceRef&)noexcept;
void ordered_sources(OrderedBuilder&,std::vector<Diagnostic>&);
// Borrowed original sources; count1 is the preselection endpoint proof. The
// existing count2 joint proofs remain after the necessary center-root gate.
AlgebraicPartition ordered_plane_proof(OrderedBuilder&,int,const std::array<const SourceId*,2>&,std::size_t,const std::string&);
Sign ordered_plane_sign(const AlgebraicPartition&,std::size_t,geometry_internal::Work&);
void ordered_faces(OrderedBuilder&);
void ordered_boundaries(OrderedBuilder&);
void ordered_publish(OrderedBuilder&,ImplicitTopologyData&);
Result<ImplicitTopologyOutcome> ordered_topology_with_work(const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&,const AnalysisConsumption&);
Result<FragmentPointQuery> ordered_volume_query(const OrderedVolumeRef&,const geometry_internal::P3&,AnalysisWork&);
Result<FragmentPointQuery> ordered_grid_volume_query(const OrderedVolumeRef&,const geometry_internal::P3&,AnalysisWork&);
Result<FiniteFaceQuery> ordered_face_query(const FiniteFaceSupportRef&,const OrderedFaceRef&,const geometry_internal::P3&,AnalysisWork&);
Result<PiecewiseFeatureQuery> ordered_feature_query(const OrderedFeatureRef&,const geometry_internal::P3&,AnalysisWork&);
Result<BoundaryPosition> ordered_vertex_position(const OrderedFeatureRef&,const std::string&,AnalysisWork&);
Result<BoundaryCurveLocation> ordered_curve_position(const OrderedFeatureRef&,std::size_t,const std::string&,const std::string&,AnalysisWork&);
std::size_t ordered_occurrence_index(const FiniteBoundaryOccurrenceRef&);
bool ordered_points_equal(const OrderedRootContext&,const OrderedPointOrigin&,const OrderedPointOrigin&,AnalysisWork&,geometry_internal::Work&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
