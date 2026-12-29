// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/boundary_preparation.hpp>
#include <algoplasma/geometry/curve_view_fwd.hpp>
namespace algoplasma::geometry::implicit {
struct BoundaryVertexTag;
struct BoundaryCurveTag;
struct BoundaryRestrictionTag;
struct BoundaryUseTag;
struct BoundaryPointUseTag;
template<class Tag> struct ComplexId {
    std::size_t value=0;
    friend bool operator==(ComplexId a,ComplexId b){return a.value==b.value;}
    friend bool operator!=(ComplexId a,ComplexId b){return !(a==b);}
};
using BoundaryVertexId=ComplexId<BoundaryVertexTag>;
using BoundaryCurveId=ComplexId<BoundaryCurveTag>;
using BoundaryRestrictionId=ComplexId<BoundaryRestrictionTag>;
using BoundaryUseId=ComplexId<BoundaryUseTag>;
using BoundaryPointUseId=ComplexId<BoundaryPointUseTag>;

enum class ZeroSetBasis { SameAnalysis, SamePlaneFibers, PlaneFiberEdge, AffineUniqueRoot };
struct ZeroSetCertificate {
    ZeroSetBasis basis=ZeroSetBasis::SameAnalysis;
    std::optional<ScalarAnalysisRef> first,second;
    std::optional<ProductPartition> first_plane_owner,second_plane_owner;
    std::optional<std::size_t> first_plane,second_plane;
    std::optional<CanonicalEdgeAnalysis> edge;
    std::optional<std::size_t> nonzero_edge_interval;
    std::vector<std::pair<std::size_t,std::size_t>> ordinal_map;
    std::string exact_lower,exact_upper;
};
enum class CoordinateProofKind { Rational, OriginalOrdinal, ExactAlgebraic, EquivalentZeroSets, ExactPoint, SeparatedEnclosures };
struct CoordinateProof {
    CoordinateProofKind kind=CoordinateProofKind::Rational;
    BoundaryCoordinate first,second;
    RootOrder order=RootOrder::Unresolved;
    std::vector<ZeroSetCertificate> zero_sets;
    std::vector<RestrictedSource> point_values; ///< Exact original value at the stated rational input, never a global zero-set claim.
};
struct EventEquality {
    BoundaryPointRef first,second;
    std::vector<CoordinateProof> coordinates; ///< Exactly global axes 0/1/2, first-to-second as above.
};
/// MonotoneChartChange includes a restored whole same-source zero arc whose
/// canonical-parameter projection is injective by strict canonical fiber
/// uniqueness; a second strict tangential derivative is not required.
enum class SupportMatchKind { GridEdge, SameRootGraph, MonotoneChartChange, SeparatedRootLine, AffineLine, AlgebraicTrim };
struct SupportMatchCertificate {
    SupportMatchKind kind;
    BoundaryAtomRef atom;
    FaceAnalysis canonical_face;
    int canonical_parameter_axis=0;
    int parameter_direction=1; ///< Native parameter to canonical parameter, independent of face normal.
    std::array<BoundaryCoordinate,2> canonical_domain;
    /// Explicit comparison pairs: constant-axis endpoint equality and/or
    /// canonical endpoint containment in the accepted full arc domain.
    std::vector<CoordinateProof> endpoint_proofs;
    std::vector<ZeroSetCertificate> zero_sets;
};
using CurvePointGeometry=std::variant<BoundaryPointRef,JointPointRef>;
enum class ChartEnd { Lower, Upper };
enum class CurveTopology { Open, Closed };
enum class ChartMembership { Interior, LowerLimit, UpperLimit, Outside, Unresolved };
enum class CurveMembership { Interior, Endpoint, Outside, Unresolved };
struct CurveBackingPiece {
    BoundaryAtomRef atom;
    std::array<BoundaryCoordinate,2> chart_domain; ///< Ascending local chart lower/upper.
    std::array<BoundaryCoordinate,2> original_domain; ///< Ascending native lower/upper; direction -1 reverses their pairing.
    int parameter_direction=1;
    std::optional<SupportMatchCertificate> correspondence;
    std::array<CurvePointGeometry,2> endpoint_geometry; ///< Actual geometry at chart lower/upper.
};

/// A numerical observation of existing geometry, never a new persistent event.
/// Dynamic B1 roots have their actual binding/scope but no fabricated ordinal.
/// Every returned position has a reliable bound on all three axes. A query
/// unable to prove all axes returns no position; a default Box is never evidence.
struct BoundaryJointPosition { JointPointRef point; JointPointBounds bounds; };
struct BoundaryPosition {
    /// If present, source and all three exact bounds describe the same point.
    std::optional<BoundaryJointPosition> joint;
    Box enclosure{};
    std::array<std::optional<std::string>,3> exact;
    std::array<std::optional<ScalarRootRef>,3> original_roots;
    std::array<std::optional<RootSupport>,3> dynamic_roots;
    std::array<std::optional<RootLocation>,3> locations;
    std::array<std::optional<LineBinding>,3> bindings;
    bool target_reached=false;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
    /// Optional backend-independent reliable bounds of this same physical
    /// point. The complete curve-view adapter fills all three axes together.
    /// Original legacy positioning APIs retain their existing field behavior.
    std::optional<std::array<RationalInterval,3>> exact_bounds;
};
namespace detail {
struct ComplexVertexData;
struct ComplexCurveData;
struct ComplexChartData;
struct ComplexRestrictionData;
struct ComplexData;
struct ComplexAccess;
}
class BoundaryVertexRef {
public:
    BoundaryVertexId id() const noexcept;
    const std::string& key() const noexcept;
    const BoundaryCarrier& carrier() const noexcept;
    const std::array<BoundaryCoordinate,3>& coordinates() const noexcept;
    const std::vector<BoundaryPointRef>& origins() const noexcept;
    const std::vector<EventEquality>& equalities() const noexcept;
    Result<BoundaryPosition> locate(const std::string& maximum_width,const AnalysisBudget& = {}) const;
private:
    explicit BoundaryVertexRef(std::shared_ptr<const detail::ComplexVertexData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::ComplexVertexData> data_;
    friend struct detail::ComplexAccess;
};
enum class BoundaryCurveState { Interior, Endpoint, Outside, Unresolved };
struct CurveChartLocation {
    ChartMembership membership=ChartMembership::Unresolved;
    std::optional<BoundaryPosition> position;
    std::optional<std::size_t> backing_piece; ///< Index local to this chart.
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
struct BoundaryCurveLocation {
    BoundaryCurveState state=BoundaryCurveState::Unresolved; ///< Legacy positioning-dependent status.
    std::optional<BoundaryPosition> position;
    std::optional<std::size_t> endpoint; ///< Proved complete-curve end occurrence, even if positioning fails.
    std::optional<std::size_t> backing_piece; ///< Index local to the selected chart.
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
    CurveMembership membership=CurveMembership::Unresolved; ///< Established geometry, independent of width success.
    std::optional<std::size_t> chart; ///< Local to this owning complete curve.
};
class CurveChartRef {
public:
    int parameter_axis() const noexcept;
    const std::array<BoundaryCoordinate,2>& domain() const noexcept;
    const std::array<CurvePointGeometry,2>& endpoints() const noexcept;
    int direction() const noexcept; ///< Increasing chart parameter relative to complete-curve traversal.
    const std::vector<CurveBackingPiece>& backing_pieces() const noexcept;
    Result<CurveChartLocation> query(const std::string& parameter_decimal,const std::string& maximum_width,const AnalysisBudget& = {}) const;
    /// Uses the actual endpoint geometry; no decimal approximation is required.
    Result<CurveChartLocation> locate_end(ChartEnd,const std::string& maximum_width,const AnalysisBudget& = {}) const;
private:
    explicit CurveChartRef(std::shared_ptr<const detail::ComplexChartData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::ComplexChartData> data_;
    friend struct detail::ComplexAccess;
};
struct CurveEndOccurrence { BoundaryVertexRef vertex; std::size_t chart; ChartEnd end; };
class BoundaryCurveRef {
public:
    /// Include curve_view.hpp for the complete owning result type.
    Result<CurveView> curve_view(const AnalysisBudget& = {})const;
    BoundaryCurveId id() const noexcept;
    const std::string& key() const noexcept;
    const BoundaryCarrier& carrier() const noexcept;
    const std::string& branch_key() const noexcept;
    CurveTopology topology() const noexcept;
    const std::vector<CurveChartRef>& charts() const noexcept;
    /// Borrowed while this curve handle lives; copy the ChartRef for independent ownership.
    const CurveChartRef* single_chart() const noexcept;
    /// Open start/end occurrences; Closed has none. Equal vertex IDs are allowed.
    const std::optional<std::array<CurveEndOccurrence,2>>& end_occurrences() const noexcept;
    Result<BoundaryCurveLocation> query(std::size_t chart,const std::string& parameter_decimal,const std::string& maximum_width,const AnalysisBudget& = {}) const;
    /// Complete single-chart adapter; never silently chooses a first chart.
    Result<BoundaryCurveLocation> query(const std::string& parameter_decimal,const std::string& maximum_width,const AnalysisBudget& = {}) const;
    Result<BoundaryCurveLocation> locate_chart_end(std::size_t chart,ChartEnd,const std::string& maximum_width,const AnalysisBudget& = {}) const;
private:
    explicit BoundaryCurveRef(std::shared_ptr<const detail::ComplexCurveData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::ComplexCurveData> data_;
    friend struct detail::ComplexAccess;
};
class BoundaryRestriction {
public:
    BoundaryRestrictionId id() const noexcept;
    const BoundaryAtomRef& atom() const noexcept;
    const BoundaryCurveRef& curve() const noexcept;
    std::size_t chart_index() const noexcept;
    const CurveChartRef& chart() const noexcept;
    const std::array<BoundaryCoordinate,2>& chart_domain() const noexcept;
    const std::array<BoundaryCoordinate,2>& original_domain() const noexcept;
    int parameter_direction() const noexcept;
    const std::array<CurvePointGeometry,2>& endpoint_geometry() const noexcept; ///< Actual local lower/upper geometry.
    const std::optional<SupportMatchCertificate>& correspondence() const noexcept;
    /// Query uses its curve canonical chart, never the native atom axis.
    /// This restriction is open; original ends are excluded. BoundaryCoverage
    /// separately includes each new interior cut point in the original atom.
    Result<BoundaryCurveLocation> query(const std::string& canonical_parameter_decimal,
                                      const std::string& maximum_width,
                                      const AnalysisBudget& = {}) const;
private:
    explicit BoundaryRestriction(std::shared_ptr<const detail::ComplexRestrictionData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::ComplexRestrictionData> data_;
    friend struct detail::ComplexAccess;
};
struct FaceBoundaryUse {
    BoundaryUseId id;
    GeometricFaceRef face;
    BoundaryCurveRef curve;
    std::string occurrence;
    /// Uniform native-to-canonical direction, or 0 for mixed native charts.
    /// Each restriction always has its own exact +/-1 mapping.
    int parameter_direction=1;
    std::vector<BoundaryRestriction> pieces;
};
struct FacePointBranch { BoundaryUseId use; std::size_t end_occurrence; };
struct FacePointUse {
    BoundaryPointUseId id;
    GeometricFaceRef face;
    BoundaryVertexRef vertex;
    std::string occurrence;
    bool isolated=false;
    std::vector<FacePointBranch> branches;
    std::vector<BoundaryPointRef> origins;
    std::vector<BoundaryAtomRef> interior_cut_origins;
};
struct CurveInteriorAddress { BoundaryCurveRef curve; std::size_t chart; BoundaryCoordinate parameter; };
using BoundaryPointTarget=std::variant<BoundaryVertexRef,CurveInteriorAddress>;
struct BoundaryPointMapping { BoundaryAtomRef atom; CurvePointGeometry geometry; BoundaryPointTarget target; };
struct BoundaryCutPoint { CurvePointGeometry geometry; BoundaryCoordinate original_parameter; BoundaryPointTarget target; };
struct BoundaryCoverage {
    BoundaryAtomRef atom;
    std::vector<BoundaryRestriction> open_intervals;
    std::vector<BoundaryCutPoint> interior_cuts;
    std::optional<BoundaryPointMapping> point;
};
struct BoundaryComplexRequest {
    BoundaryPreparationRequest preparation;
    std::size_t maximum_vertices=65536,maximum_curves=65536,maximum_charts=262144;
    std::size_t maximum_restrictions=262144,maximum_uses=262144,maximum_point_uses=262144;
    std::size_t maximum_proofs=262144,maximum_candidates=1048576;
    std::size_t maximum_signature_characters=4194304;
    bool reverse_internal_traversal=false; ///< Testable enumeration policy, excluded from identity.
};
enum class ComplexFailureKind { UnsupportedCorrespondence, UnresolvedComparison, BudgetExhausted, InvariantFailure };
struct BoundaryComplexFailure {
    ComplexFailureKind kind=ComplexFailureKind::InvariantFailure;
    std::string stage;
    std::optional<BoundaryCarrier> carrier;
    std::optional<PreparationFaceId> face;
    std::optional<PreparationAtomId> atom;
    std::optional<PreparationPointId> point,other_point;
    std::vector<Diagnostic> diagnostics;
};
class BoundaryComplex {
public:
    const BoundaryComplexRequest& request() const noexcept;
    const BoundaryPreparation& preparation() const noexcept;
    const std::vector<BoundaryVertexRef>& vertices() const noexcept;
    const std::vector<BoundaryCurveRef>& curves() const noexcept;
    const std::vector<FaceBoundaryUse>& face_uses() const noexcept;
    const std::vector<FacePointUse>& point_uses() const noexcept;
    const std::vector<BoundaryCoverage>& coverage() const noexcept;
    const std::vector<ZeroSetCertificate>& zero_set_certificates() const noexcept;
    const std::string& signature() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
private:
    explicit BoundaryComplex(std::shared_ptr<const detail::ComplexData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::ComplexData> data_;
    friend struct detail::ComplexAccess;
};
struct BoundaryComplexOutcome {
    std::optional<BoundaryComplex> complex;
    std::vector<BoundaryComplexFailure> failures;
    std::vector<BoundaryPreparationFailure> preparation_failures;
    std::vector<FaceAssemblyFailure> face_failures; ///< Complete original prerequisite diagnostics/attempts, including resource causes.
    AnalysisConsumption consumption;
    std::optional<FaceExecutionReport> execution_report;
};
Result<BoundaryComplexOutcome> build_boundary_complex(const CheckedDefinition&,BoundaryComplexRequest);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
