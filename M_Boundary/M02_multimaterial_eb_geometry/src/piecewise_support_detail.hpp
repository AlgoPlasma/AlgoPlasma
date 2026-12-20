// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "piecewise_components_detail.hpp"
#include "local_rule_support_detail.hpp"
#include <CGAL/Gmpq.h>

namespace algoplasma::geometry::implicit::detail {
using SupportQ=CGAL::Gmpq;
using SupportPoint2=std::array<SupportQ,2>;
using SupportPoint3=std::array<SupportQ,3>;
using SupportAffine2=std::array<SupportQ,3>;
using SupportAffine3=std::array<SupportQ,4>;
struct PiecewiseSupportLimits {
    // Occurrences/points are per chart. All other construction caps accumulate
    // over this construction; query_hits counts all output hit records per query.
    std::size_t planes=64,input_occurrences=4096,input_points=4096;
    std::size_t pair_forecast=64000000,propagation=16384,dcel_records=1000000,proof_records=2000000;
    std::size_t input_bits=4096,derived_bits=65536,arrangement_calls=32768,native_locations=100000;
    std::size_t query_hits=16384;
};
struct PiecewiseSupportRequest {
    std::vector<PiecewiseComponentsRef> supplied_components;
    PiecewiseSupportLimits limits;
};
struct ChartAddress {std::size_t chart=0,ordinal=0;}; // Local to this support/chart.
struct ComponentAddress {std::size_t owner_slot=0,component=0;}; // Actual C2a owner.
enum class NativeAtomKind {Vertex,Edge,Patch};
struct NativeAtomAddress {std::size_t owner_slot=0;NativeAtomKind kind=NativeAtomKind::Vertex;std::size_t native_ordinal=0;};
struct NativePatchUse {
    std::size_t owner_slot=0,patch=0,use=0,plane=0;
    SupportAffine3 raw_oriented_plane;
    SupportQ raw_to_canonical;
};
enum class PatchOccurrenceKind {DirectedEdge,IsolatedPoint};
struct NativeOccurrence {
    std::size_t use=0,cycle=0,occurrence=0,native_edge_or_vertex=0;
    PatchOccurrenceKind kind=PatchOccurrenceKind::DirectedEdge;
    bool native_own_mark=false;
    SupportPoint3 source,target;
};
struct SegmentChild {ChartAddress halfedge;SupportQ t0,t1;};
struct OccurrenceCoverage {std::size_t occurrence=0;std::vector<SegmentChild> segments;std::vector<ChartAddress> points;};
struct PlaneRecord {
    SupportAffine3 canonical;
    unsigned drop_axis=0;
    std::array<unsigned,2> kept_axes{};
    std::vector<std::size_t> native_uses,root_guard_occurrences,box_faces;
};
enum class SplitOriginKind {NativeEdge,NativePoint,NativeEdgeIntersection,NativeVertexIntersection,
                            PlaneCut,BoxEdge,PropagatedPoint};
struct SplitOrigin {
    SplitOriginKind kind=SplitOriginKind::PlaneCut;
    std::size_t chart=0;
    bool point=false;
    SupportPoint3 source,target;
    std::vector<NativeAtomAddress> native_atoms;
    std::vector<std::size_t> native_occurrences;
    std::optional<std::size_t> other_plane,donor_event;
};
struct SupportEventRecord {SupportPoint3 point;std::vector<ChartAddress> donor_vertices;std::vector<NativeAtomAddress> native_atoms;};
struct NativeCellFact {
    std::size_t owner_slot=0;
    int dimension=-1;
    std::optional<std::size_t> native_ordinal;
    bool own_mark=false,outside_box=false;
    std::vector<std::size_t> incident_volumes;
};
struct PatchMembership {
    std::vector<std::size_t> relative_interior_uses,closure_uses;
    std::vector<NativeCellFact> native;
};
struct DcelVertexRecord {
    SupportPoint2 point2;SupportPoint3 point3;
    std::vector<std::size_t> outgoing_halfedges,isolated_in_faces,origins;
    PatchMembership domain;
};
struct DcelHalfedgeRecord {
    std::size_t source=0,target=0,twin=0,next=0,prev=0,face=0;
    std::vector<std::size_t> origins;
    std::vector<std::pair<SupportQ,SupportQ>> origin_parameters;
    PatchMembership domain;
};
struct DcelCycleRecord {std::vector<std::size_t> halfedges;};
struct DcelFaceRecord {
    bool unbounded=true;
    std::vector<std::size_t> outer_cycles,inner_cycles,isolated_vertices;
    std::optional<std::size_t> surface_cell;
};
struct ChartRecord {
    std::size_t plane=0;
    std::vector<DcelVertexRecord> vertices;
    std::vector<DcelHalfedgeRecord> halfedges;
    std::vector<DcelCycleRecord> cycles;
    std::vector<DcelFaceRecord> faces;
};
enum class LocalChartSide {Minus,Plus};
enum class SideKind {MaterialComponent,Exterior};
struct SideFact {SideKind kind=SideKind::Exterior;std::optional<ComponentAddress> component;std::optional<std::size_t> native_volume;SupportPoint3 germ;};
enum class CrossingKind {AtOrigin,Parallel,NegativeHit,PositiveHit};
struct PlaneCrossing {
    std::size_t plane=0;SupportQ value_at_seed,derivative_along_drop_axis;
    CrossingKind kind=CrossingKind::Parallel;std::optional<SupportQ> parameter;
};
struct TwoSidedCertificate {SupportPoint3 seed;SupportQ step;std::vector<PlaneCrossing> all_plane_crossings;std::array<SideFact,2> sides;};
enum class SurfaceCellKind {InternalInterface,BoxBoundary,AuxiliaryOnly,OutsideFiniteSupport};
enum class InterfaceReadiness {ReadyForLaterBinding,NoEffectiveDirection,MissingBoxSide,NotInterface};
struct SurfaceCellRecord {
    ChartAddress face;SurfaceCellKind kind=SurfaceCellKind::OutsideFiniteSupport;
    PatchMembership domain;SupportPoint3 seed;
    std::optional<TwoSidedCertificate> two_sided;
    std::vector<std::size_t> source_evidence;
    std::optional<LocalRuleSupportRef> rule_support;
    InterfaceReadiness readiness=InterfaceReadiness::NotInterface;
};
struct SourceAddress {std::size_t c1_source_index=0,declaration_index=0;SourceId source;};
struct RootGuardOccurrence {
    std::size_t c1_source_index=0,candidate=0;
    std::optional<std::size_t> guard,plane;
    SupportAffine3 original_coefficients;
    std::optional<PiecewiseRelation> original_relation;
    SupportQ canonical_multiplier;
};
enum class RestrictionKind {WholeZero,ConstantNonzero,StrictNegative,StrictPositive};
struct AffineRestrictionProof {
    std::size_t surface_cell=0,root_guard_occurrence=0;
    SupportAffine2 coefficients;RestrictionKind kind=RestrictionKind::WholeZero;
    SupportQ seed_value;std::optional<SupportQ> constant_value;
    // Vertex ordinals belong to surface_cell's chart, including all CCBs/points.
    std::vector<std::pair<std::size_t,SupportQ>> boundary_vertex_values;
};
enum class Exposure {Inactive,FaceOnlyTie,ExposedMinus,ExposedPlus,ExposedBoth,NotProven};
enum class DirectionState {NotApplicable,Undefined,Nonzero};
struct BranchFaceFact {
    std::size_t candidate=0;
    std::vector<std::size_t> restrictions; // Support-global restriction table.
    bool face_active=false,minus_active=false,plus_active=false;
    bool minus_observed=false,plus_observed=false; // No invented box-exterior activation.
    Exposure exposure=Exposure::Inactive;SupportPoint3 original_gradient;
    DirectionState direction_state=DirectionState::NotApplicable;
    std::optional<SupportQ> root_to_chart_plane;
};
enum class SourceGeometryClass {NonzeroOnFace,BothSidesZeroPlatform,OneSidedZeroPlatform,
    SameSignTouch,NoExposedNonzeroPlaneRoot,RegularGeometryCandidate,MissingBoxSide};
enum class SourceDifferentiability {Differentiable,NotDifferentiable,NotProven,NotApplicable};
struct SourceSideMap {LocalChartSide negative=LocalChartSide::Minus,positive=LocalChartSide::Plus;};
enum class LogicalDisposition {NotCandidate,Supported,Unsupported};
enum class SourceExclusion {NonzeroFace,ZeroPlatform,SameSignTouch,NoBodyPlaneRoot,LogicalUnsupported,MissingBoxSide};
struct SourceFaceEvidence {
    std::size_t surface_cell=0,c1_source_index=0;
    std::array<Sign,3> actual_signs{Sign::Unresolved,Sign::Unresolved,Sign::Unresolved};SupportAffine2 whole_face_value;
    SourceGeometryClass geometry=SourceGeometryClass::NonzeroOnFace;
    std::vector<BranchFaceFact> branches;
    // Rays are exact positive-collinearity keys, not unit normals. Equal rays
    // with unequal original gradients do not establish differentiability.
    std::vector<SupportPoint3> distinct_body_gradients,positive_ray_keys;
    SourceDifferentiability differentiability=SourceDifferentiability::NotProven;
    std::optional<SourceSideMap> original_sides;
    LogicalDisposition logic=LogicalDisposition::NotCandidate;
    std::optional<std::size_t> rule_decision;
    bool effective=false;std::vector<SourceExclusion> exclusions;
};
struct SupportSourceSamples {
    std::size_t surface_cell=0;
    // Actual C1 outcomes at face/Minus/Plus. Exterior box-side entries stay empty.
    std::array<std::optional<PiecewiseMaterialPointOutcome>,3> contexts;
};
enum class PairGeometry {CoplanarContinuation,Crease};
struct IncidentCellPair {
    std::size_t first_cell=0,second_cell=0;std::array<unsigned,2> side_permutation{};
    PairGeometry geometry=PairGeometry::CoplanarContinuation;bool auxiliary_seam=false;
};
struct SupportEdgeRecord {
    SupportPoint3 source,target;std::vector<ChartAddress> chart_halfedges;
    PatchMembership finite_membership;std::vector<ComponentAddress> actual_closure_components;
    std::vector<std::size_t> incident_surface_cells;std::vector<IncidentCellPair> continuations;
    bool independent_contact=false;
    std::vector<std::pair<ComponentAddress,ComponentAddress>> independent_contact_pairs;
};
struct SupportVertexRecord {
    SupportPoint3 point;std::vector<ChartAddress> chart_vertices;
    PatchMembership finite_membership;std::vector<ComponentAddress> actual_closure_components;
    std::vector<std::size_t> incident_surface_cells,incident_edges;
    bool independent_contact=false;
    std::vector<std::pair<ComponentAddress,ComponentAddress>> independent_contact_pairs;
};
struct PiecewiseSupportStatistics {
    std::size_t planes=0,occurrences=0,input_points=0,pair_forecast=0;
    std::size_t propagated_points=0,dcel_reserved=0,dcel_actual=0,proof_records=0;
    std::size_t arrangement_calls=0,native_locations=0,point_locations=0;
    std::size_t input_bits=0,maximum_derived_bits=0;
    std::size_t first_initial_dcel_prefix=0,first_initial_dcel_reservation=0;
    std::size_t first_sync_dcel_prefix=0,first_sync_dcel_reservation=0;
};
enum class PiecewiseSupportStage {Owners,Import,Subdivision,Labels,Sources,RuleSupport,Freeze,Query};
struct PiecewiseSupportProgress {PiecewiseSupportStage stage=PiecewiseSupportStage::Owners;std::size_t completed_charts=0,completed_cells=0;};
struct PiecewiseSupportData;
class PiecewiseSupportBuilder;
class PiecewiseSurfaceCellRef;
struct PiecewiseSupportAccess;
class PiecewiseSupportRef {
public:
    const PiecewiseMaterialRef& material_owner()const noexcept;
    const std::vector<PiecewiseComponentsRef>& component_owners()const noexcept;
    bool matches_material_owner(const PiecewiseMaterialRef&)const noexcept;
    bool matches_component_owner(const PiecewiseComponentsRef&)const noexcept;
    bool same_owner(const PiecewiseSupportRef&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    const std::vector<SourceAddress>& sources()const noexcept;
    const std::vector<NativePatchUse>& native_uses()const noexcept;
    const std::vector<NativeOccurrence>& native_occurrences()const noexcept;
    const std::vector<OccurrenceCoverage>& occurrence_coverage()const noexcept;
    const std::vector<SplitOrigin>& split_origins()const noexcept;
    const std::vector<SupportEventRecord>& events()const noexcept;
    const std::vector<PlaneRecord>& planes()const noexcept;
    const std::vector<ChartRecord>& charts()const noexcept;
    const std::vector<SurfaceCellRecord>& cells()const noexcept;
    const std::vector<RootGuardOccurrence>& root_guard_occurrences()const noexcept;
    const std::vector<AffineRestrictionProof>& restrictions()const noexcept;
    const std::vector<SourceFaceEvidence>& source_evidence()const noexcept;
    const std::vector<SupportSourceSamples>& samples()const noexcept;
    const std::vector<SupportEdgeRecord>& edges()const noexcept;
    const std::vector<SupportVertexRecord>& vertices()const noexcept;
    const PiecewiseSupportStatistics& statistics()const noexcept;
    PiecewiseSurfaceCellRef cell(std::size_t)const;
private:
    std::shared_ptr<const PiecewiseSupportData> data_;
    explicit PiecewiseSupportRef(std::shared_ptr<const PiecewiseSupportData> p):data_(std::move(p)){}
    friend class PiecewiseSupportBuilder;friend class PiecewiseSurfaceCellRef;friend struct PiecewiseSupportAccess;
};
class PiecewiseSurfaceCellRef {
public:
    // A child independently retains the complete immutable support and owners.
    PiecewiseSupportRef owner()const;
    std::size_t ordinal()const noexcept{return index_;}
    const SurfaceCellRecord& record()const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    std::shared_ptr<const PiecewiseSupportData> data_;std::size_t index_;
    PiecewiseSurfaceCellRef(std::shared_ptr<const PiecewiseSupportData> p,std::size_t i):data_(std::move(p)),index_(i){}
    friend class PiecewiseSupportRef;friend struct PiecewiseSupportAccess;
};
enum class PiecewiseSupportState {Complete,Stopped};
struct PiecewiseSupportOutcome {
    PiecewiseSupportState state=PiecewiseSupportState::Stopped;
    std::optional<PiecewiseSupportRef> support;AnalysisConsumption consumption;
    PiecewiseSupportStatistics statistics;PiecewiseSupportProgress progress;
    std::vector<Diagnostic> diagnostics;
};
struct SupportAtlasHit {std::size_t chart=0;int dimension=-1;std::size_t ordinal=0;};
enum class FiniteHitKind {SurfaceCell,Edge,Vertex};
// Finite-domain/closure incidence is independent of the original native own mark.
enum class FiniteRelation {RelativeDomain,ClosureOnly};
struct SupportFiniteHit {FiniteHitKind kind=FiniteHitKind::SurfaceCell;std::size_t ordinal=0;FiniteRelation relation=FiniteRelation::ClosureOnly;};
enum class PiecewiseSupportLocation {OutsideFiniteClosure,InFiniteClosure};
struct PiecewiseSupportPointOutcome {
    bool complete=false,outside_box=false;
    std::optional<PiecewiseSupportRef> owner;std::optional<PiecewiseSupportLocation> location;
    int lowest_finite_dimension=-1;
    std::vector<SupportAtlasHit> atlas_hits;std::vector<SupportFiniteHit> finite_hits;
    std::vector<std::size_t> interface_cells,box_cells,edges,vertices,incident_effective_source_evidence;
    AnalysisConsumption consumption;PiecewiseSupportStatistics statistics;
    std::vector<Diagnostic> diagnostics;
};
Result<PiecewiseSupportOutcome> piecewise_support_with_work(const PiecewiseMaterialRef&,const PiecewiseSupportRequest&,AnalysisWork&);
Result<PiecewiseSupportPointOutcome> piecewise_support_query_with_work(const PiecewiseSupportRef&,
    const SupportPoint3&,AnalysisWork&,const PiecewiseMaterialRef* expected_owner=nullptr);
Result<PiecewiseSupportPointOutcome> piecewise_support_query_with_work(const PiecewiseSurfaceCellRef&,
    const SupportPoint3&,AnalysisWork&,const PiecewiseMaterialRef* expected_owner=nullptr);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
