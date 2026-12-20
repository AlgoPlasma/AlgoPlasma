// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/physical_geometry.hpp>
#include <algoplasma/geometry/material_logic.hpp>
#include <algoplasma/geometry/cartesian_faces.hpp>
namespace algoplasma::geometry::implicit {
namespace detail {
struct PiecewiseGeometryContext;struct PiecewiseFaceData;struct PiecewisePieceData;
struct PiecewiseVolumeData;struct PiecewiseGeometryAccess;
}
class AssembledFeatureSupportRef;
using ExactVector3=std::array<std::string,3>;
using ExactAffine3=std::array<std::string,4>;
struct PiecewiseChartAddress {std::size_t chart=0,ordinal=0;};
struct PiecewiseComponentAddress {std::size_t owner_slot=0,component=0;};
struct PiecewiseNativeAddress {std::size_t owner_slot=0;std::optional<std::size_t> native_ordinal;int dimension=-1;};
struct PiecewiseNativeFact {
    PiecewiseNativeAddress atom;bool own_mark=false,outside_box=false;
    std::vector<std::size_t> incident_volumes;
};
struct PiecewiseFiniteDomain {
    // Native open-set marks are independent of this finite relative-domain/closure relation.
    std::vector<std::size_t> relative_interior_uses,closure_uses;
    std::vector<PiecewiseNativeFact> native;
};
struct PiecewiseProofCycle {std::vector<std::size_t> halfedges,vertices;};
struct PiecewiseProofDomain {
    std::size_t surface_cell=0,chart=0,chart_face=0;
    unsigned drop_axis=0;std::array<unsigned,2> kept_axes{};
    ExactAffine3 canonical_plane;
    ExactPhysicalPoint seed;
    // Vertex/halfedge ordinals retain the ORIGINAL C4 chart domain, even after a piece merge.
    std::vector<PiecewiseProofCycle> outer_cycles,inner_cycles;
    std::vector<std::size_t> isolated_vertices;
    std::vector<std::pair<std::size_t,ExactPhysicalPoint>> boundary_vertices;
    PiecewiseFiniteDomain domain;
};
enum class PiecewiseRestrictionKind {WholeZero,ConstantNonzero,StrictNegative,StrictPositive};
enum class PiecewiseGuardRelation {LessEqualZero,GreaterEqualZero};
struct PiecewiseRootGuardOccurrence {
    std::size_t support_ordinal=0,c1_source_index=0,candidate=0;
    std::optional<std::size_t> guard,plane;
    ExactAffine3 original_coefficients;
    std::optional<PiecewiseGuardRelation> relation; ///< Absent for a root occurrence.
    std::string canonical_multiplier;
};
struct PiecewiseAffineRestriction {
    std::size_t support_ordinal=0,surface_cell=0;
    PiecewiseRootGuardOccurrence occurrence;
    std::array<std::string,3> coefficients;
    PiecewiseRestrictionKind kind=PiecewiseRestrictionKind::WholeZero;
    std::string seed_value;std::optional<std::string> constant_value;
    std::vector<std::pair<std::size_t,std::string>> boundary_vertex_values;
};
enum class PiecewiseExposure {Inactive,FaceOnlyTie,ExposedMinus,ExposedPlus,ExposedBoth,NotProven};
enum class PiecewiseGradientState {NotApplicable,Undefined,Nonzero};
struct PiecewiseBranchFact {
    std::size_t candidate=0;
    // These are indices into THIS fact's restrictions, not chart or merged-piece vertex indices.
    std::vector<std::size_t> restrictions;
    bool face_active=false,minus_active=false,plus_active=false,minus_observed=false,plus_observed=false;
    PiecewiseExposure exposure=PiecewiseExposure::Inactive;
    ExactVector3 original_gradient;
    PiecewiseGradientState direction_state=PiecewiseGradientState::NotApplicable;
    std::optional<std::string> root_to_chart_plane;
};
struct PiecewiseOriginalConstraint {
    ExactAffine3 coefficients;PiecewiseGuardRelation relation=PiecewiseGuardRelation::LessEqualZero;
    std::size_t node=0;std::vector<unsigned> occurrence;
};
struct PiecewiseOriginalChoice {
    std::size_t node=0,operand=0;std::string operation,location;
    int factor=1;unsigned alternative=0;std::vector<unsigned> occurrence;
};
struct PiecewiseOriginalCandidate {
    std::size_t candidate=0;ExactAffine3 coefficients;
    std::vector<PiecewiseOriginalConstraint> constraints;
    std::vector<PiecewiseOriginalChoice> choices;
};
enum class PiecewiseDifferentiability {Differentiable,NotDifferentiable,NotProven,NotApplicable};
enum class PiecewiseSourceGeometry {NonzeroOnFace,BothSidesZeroPlatform,OneSidedZeroPlatform,SameSignTouch,
    NoExposedNonzeroPlaneRoot,RegularGeometryCandidate,MissingBoxSide};
enum class PiecewiseLogicalDisposition {NotCandidate,Supported,Unsupported};
enum class PiecewiseSourceExclusion {NonzeroFace,ZeroPlatform,SameSignTouch,NoBodyPlaneRoot,LogicalUnsupported,MissingBoxSide};
enum class PiecewiseRuleTruth {False,True,Unknown};
struct PiecewiseRuleWitness {
    std::vector<std::pair<SourceId,Sign>> other_signs;
    unsigned adjacent_region=0;
    PiecewiseRuleTruth negative_truth=PiecewiseRuleTruth::Unknown,positive_truth=PiecewiseRuleTruth::Unknown;
};
struct PiecewiseRuleSourceSlot {SourceId source;std::size_t declaration_index=0;};
struct PiecewiseRuleRegion {RegionTag region;MaterialId material;std::size_t rule_index=0;};
struct PiecewiseRuleTruthEntry {RegionTag region;MaterialId material;PiecewiseRuleTruth truth=PiecewiseRuleTruth::Unknown;};
struct PiecewiseRuleSupportFact {
    std::size_t universe_index=0,assignments_examined=0;
    bool supported=false,exhaustive=false;
    std::optional<PiecewiseRuleWitness> witness;
    // All indices here resolve within these actual original C3 tables. Adjacent
    // Regions are chart Minus/Plus; the witness selects one of those Regions.
    std::vector<PiecewiseRuleSourceSlot> universe;
    std::array<std::vector<Sign>,3> signs;
    std::vector<std::vector<Sign>> alphabets;
    std::array<PiecewiseRuleRegion,2> adjacent_regions;
    std::array<std::vector<PiecewiseRuleTruthEntry>,3> actual_rule_truths;
};
struct PiecewiseSourceFact {
    SourceId source;
    // Distinct domains: original declaration, C1 inventory, C4 evidence, and original surface cell.
    std::size_t declaration_index=0,c1_source_index=0,source_evidence=0,surface_cell=0,chart=0;
    std::array<Sign,3> actual_signs{};std::array<std::string,3> whole_face_value;
    PiecewiseSourceGeometry geometry=PiecewiseSourceGeometry::NonzeroOnFace;
    std::vector<PiecewiseBranchFact> branches;
    std::size_t original_root_node=0;
    std::vector<PiecewiseOriginalCandidate> original_candidates;
    std::vector<PiecewiseAffineRestriction> restrictions;
    std::vector<ExactVector3> distinct_body_gradients,positive_ray_keys;
    // Equal rays do not make unequal gradients differentiable. These are original source facts.
    PiecewiseDifferentiability differentiability=PiecewiseDifferentiability::NotProven;
    std::optional<std::array<unsigned,2>> original_sides; ///< Source negative/positive -> chart Minus/Plus.
    PiecewiseLogicalDisposition logic=PiecewiseLogicalDisposition::NotCandidate;
    std::optional<PiecewiseRuleSupportFact> rule_support;
    bool effective=false;std::vector<PiecewiseSourceExclusion> exclusions;
};
class PieceSourceFactRef {
public:
    const PiecewiseSourceFact& record()const noexcept;
    const PiecewiseProofDomain& proof_domain()const noexcept;
    const CheckedDefinition& definition()const noexcept;
    const CellKey& cell()const noexcept;
    std::size_t ordinal()const noexcept{return ordinal_;}
    std::weak_ptr<const void> lifetime()const noexcept;
    bool same_owner(const PieceSourceFactRef&)const noexcept;
private:
    std::shared_ptr<const detail::PiecewiseGeometryContext> owner_;std::size_t ordinal_=0;
    PieceSourceFactRef(std::shared_ptr<const detail::PiecewiseGeometryContext>,std::size_t);
    friend struct detail::PiecewiseGeometryAccess;
};
struct PiecewiseSegment {ExactPhysicalPoint source,target;std::vector<std::size_t> backing_edges;};
struct PiecewiseFeatureRecord {
    std::string key;int dimension=0;bool closed=false;
    std::vector<PiecewiseSegment> segments;
    std::vector<ExactPhysicalPoint> points; ///< Dimension zero, or genuine endpoint occurrences for a curve.
    std::vector<std::size_t> backing_vertices;
    std::vector<PiecewiseComponentAddress> closure_components;
    std::vector<std::pair<PiecewiseComponentAddress,PiecewiseComponentAddress>> independent_contact_pairs;
};
struct PiecewiseFeatureQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    bool hit=false,boundary=false;GeometryPosition position;
    std::vector<std::size_t> segments,point_occurrences;
    AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;
    std::vector<std::size_t> assembled_segments,assembled_points;
    std::shared_ptr<const AssembledFeatureSupportRef> assembled_owner;
};
class PiecewiseFeatureRef {
public:
    const PiecewiseFeatureRecord& record()const noexcept;
    const std::string& key()const noexcept;int dimension()const noexcept;
    std::size_t ordinal()const noexcept{return ordinal_;}
    std::weak_ptr<const void> lifetime()const noexcept;
    bool same_owner(const PiecewiseFeatureRef&)const noexcept;
    Result<PiecewiseFeatureQuery> query(const PhysicalPoint&,const AnalysisBudget& = {})const;
    Result<PiecewiseFeatureQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
    Result<GeometryPosition> position(std::size_t segment,const std::string& exact_parameter,const AnalysisBudget& = {})const;
private:
    std::shared_ptr<const detail::PiecewiseGeometryContext> owner_;std::size_t ordinal_=0;
    PiecewiseFeatureRef(std::shared_ptr<const detail::PiecewiseGeometryContext>,std::size_t);
    friend struct detail::PiecewiseGeometryAccess;
};
struct PiecewiseBoundaryOccurrence {
    // Complete original chart occurrence; repeated slit banks have different halfedge/sector identities.
    std::size_t surface_cell=0,chart=0,cycle=0,cycle_occurrence=0,halfedge=0,sector=0,feature=0;
    int direction=1;bool isolated=false,reversed_in_chart=false;
    // A composite boundary use retains every original directed occurrence.
    // Its scalar chart/cycle fields identify the first constituent only.
    std::vector<std::size_t> backing_occurrences;
    // A junction point can become isolated only AFTER auxiliary seams are
    // removed. These are actual C4 vertex and incident surface-cell ordinals
    // in this owning context, not invented original DCEL isolated cycles.
    std::optional<std::size_t> junction_vertex;
    std::vector<std::size_t> incident_surface_cells;
    std::vector<std::size_t> incident_occurrences; ///< Actual corner/outgoing edge occurrence per local 2D sector.
    ExactPhysicalPoint source,target;
    std::array<std::size_t,2> endpoint_occurrences{};
};
class PiecewiseBoundaryOccurrenceRef {
public:
    const PiecewiseBoundaryOccurrence& record()const noexcept;
    const CellKey& cell()const noexcept;
    PiecewiseFeatureRef feature()const;
    std::optional<std::array<PiecewiseBoundaryOccurrenceRef,2>> endpoints()const;
    /// Atomic edge/point: count 1 and index 0 returns this actual occurrence.
    /// Composite: all original directed edge occurrences in traversal order.
    /// Out-of-range access throws std::out_of_range. Complete provenance and
    /// coverage require this chain; scalar chart fields are only a first-atom shortcut.
    std::size_t atomic_occurrence_count()const noexcept;
    PiecewiseBoundaryOccurrenceRef atomic_occurrence(std::size_t)const;
    /// Junction-only original sector inventory. Access is owning and throws
    /// std::out_of_range outside [0,incident_occurrence_count()).
    std::size_t incident_occurrence_count()const noexcept;
    PiecewiseBoundaryOccurrenceRef incident_occurrence(std::size_t)const;
    std::size_t ordinal()const noexcept{return ordinal_;}
    std::weak_ptr<const void> lifetime()const noexcept;
    bool same_owner(const PiecewiseBoundaryOccurrenceRef&)const noexcept;
private:
    std::shared_ptr<const detail::PiecewiseGeometryContext> owner_;std::size_t ordinal_=0;
    PiecewiseBoundaryOccurrenceRef(std::shared_ptr<const detail::PiecewiseGeometryContext>,std::size_t);
    friend struct detail::PiecewiseGeometryAccess;
};
struct PiecewiseBoundaryCycle {std::vector<PiecewiseBoundaryOccurrenceRef> uses;bool inner=false;};
struct PiecewisePointOccurrence {PiecewiseBoundaryOccurrenceRef occurrence;};
struct PiecewisePlanarView {ExactAffine3 canonical_plane;unsigned drop_axis=0;std::array<unsigned,2> kept_axes{};};
class PiecewiseFacePieceRef {
public:
    const std::string& key()const noexcept;
    std::size_t ordinal()const noexcept;
    const std::vector<PiecewiseBoundaryCycle>& boundary_cycles()const noexcept;
    const std::vector<PiecewisePointOccurrence>& isolated_boundary_points()const noexcept;
    const std::optional<PiecewisePlanarView>& planar_view()const noexcept;
    const std::vector<PiecewiseProofDomain>& proof_domains()const noexcept;
    const std::vector<PieceSourceFactRef>& source_facts()const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    std::shared_ptr<const detail::PiecewisePieceData> data_;
    explicit PiecewiseFacePieceRef(std::shared_ptr<const detail::PiecewisePieceData>);
    friend struct detail::PiecewiseGeometryAccess;
};
class PiecewiseFaceSupportRef;
struct PiecewisePieceHit {
    std::size_t piece=0; ///< Geometry-context piece ordinal(), not face.pieces() position.
    SupportRelation relation=SupportRelation::ClosureOnly;
    std::vector<std::size_t> source_facts; ///< Positions in this piece's source_facts().
};
struct PiecewiseFaceQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    std::optional<FacePointState> location;
    std::shared_ptr<const PiecewiseFaceSupportRef> owner;
    std::vector<PiecewisePieceHit> pieces;std::vector<PiecewiseFeatureRef> features;
    int lowest_atom_dimension=-1; ///< Selected face's finite atoms; -1 Outside. Artificial seams may be 0/1.
    bool outside_box=false,boundary=false,crease=false,artificial_seam=false;
    AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;
};
enum class CertifiedNormalState {Certified,Undefined,NotApplicable,Unresolved,Stopped};
struct CertifiedNormal {
    CertifiedNormalState state=CertifiedNormalState::NotApplicable;
    ExactVector3 exact_ray;
    std::optional<std::array<RationalInterval,3>> unit_components;
    std::optional<Box> binary64_enclosure;
    bool target_reached=false;
};
struct OriginalPieceNormal {
    std::size_t piece=0,source=0; ///< Context piece ordinal / piece-local source_facts() position.
    SourceId original_source;PiecewiseDifferentiability differentiability;std::vector<CertifiedNormal> normals;
};
struct OriginalNormalQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    std::shared_ptr<const PiecewiseFaceSupportRef> owner;
    std::vector<OriginalPieceNormal> pieces;
    AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;
};
class PiecewiseFaceSupportRef {
public:
    const std::string& key()const noexcept;
    const CheckedDefinition& definition()const noexcept;
    std::size_t ordinal()const noexcept;
    const std::vector<PiecewiseFacePieceRef>& pieces()const noexcept;
    const std::vector<PiecewiseFeatureRef>& internal_features()const noexcept;
    const std::vector<PiecewiseBoundaryCycle>& boundary_cycles()const noexcept;
    const std::vector<PiecewisePointOccurrence>& isolated_boundary_points()const noexcept;
    bool same_owner(const PiecewiseFaceSupportRef&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    Result<PiecewiseFaceQuery> query(const PhysicalPoint&,const AnalysisBudget& = {})const;
    Result<PiecewiseFaceQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
    Result<OriginalNormalQuery> effective_normals(const ExactPhysicalPoint&,NormalQueryRequest={})const;
private:
    std::shared_ptr<const detail::PiecewiseFaceData> data_;
    explicit PiecewiseFaceSupportRef(std::shared_ptr<const detail::PiecewiseFaceData>);
    friend struct detail::PiecewiseGeometryAccess;
};
enum class PiecewiseVolumePointState {Interior,Boundary,Outside,Unresolved};
struct PiecewiseVolumeQuery {PiecewiseVolumePointState state=PiecewiseVolumePointState::Unresolved;bool outside_box=false;AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;};
class PiecewiseVolumeSupportRef {
public:
    const std::string& key()const noexcept;const MaterialId& material()const noexcept;
    const CellKey& cell()const noexcept;
    const CheckedDefinition& definition()const noexcept;
    const std::array<std::string,3>& lower()const noexcept;
    const std::array<std::string,3>& upper()const noexcept;
    PiecewiseComponentAddress component_address()const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    Result<PiecewiseVolumeQuery> query(const PhysicalPoint&,const AnalysisBudget& = {})const;
    Result<PiecewiseVolumeQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
private:
    std::shared_ptr<const detail::PiecewiseVolumeData> data_;
    explicit PiecewiseVolumeSupportRef(std::shared_ptr<const detail::PiecewiseVolumeData>);
    friend struct detail::PiecewiseGeometryAccess;
};
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
