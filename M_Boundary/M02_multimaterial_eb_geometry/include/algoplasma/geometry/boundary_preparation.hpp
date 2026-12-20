// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/cartesian_faces.hpp>
#include <algoplasma/geometry/piecewise_geometry.hpp>
#include <algoplasma/geometry/shared_geometry.hpp>
#include <variant>
#include <algoplasma/geometry/finite_geometry_fwd.hpp>
namespace algoplasma::geometry::implicit {
struct PreparationFaceTag;struct PreparationPointTag;struct PreparationAtomTag;struct PreparationEventTag;
template<class Tag> struct PreparationId {std::size_t value=0;friend bool operator==(PreparationId a,PreparationId b){return a.value==b.value;}friend bool operator!=(PreparationId a,PreparationId b){return !(a==b);}};
using PreparationFaceId=PreparationId<PreparationFaceTag>;using PreparationPointId=PreparationId<PreparationPointTag>;using PreparationAtomId=PreparationId<PreparationAtomTag>;using PreparationEventId=PreparationId<PreparationEventTag>;
struct GridVertexKey {std::string grid,version;LayerKey layer;std::array<std::int64_t,3> index{};};
using BoundaryCarrier=std::variant<GridFaceKey,GridEdgeKey,GridVertexKey>;
/// Persistent identity is the values of all three fields, never a pointer.
/// The complete definition encoding is shared once by all analysis addresses.
struct ScalarAnalysisKey {std::shared_ptr<const std::string> definition;std::string geometry_version,address;};
namespace detail {struct ScalarAnalysisData;struct PreparationFaceData;struct PreparationPointData;struct PreparationAtomData;struct PreparationData;struct JointPointData;struct OriginalBoundaryData;struct BoundaryAccess;}
struct ScalarRootLocation {std::optional<RootLocation> location;AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;};
class ScalarAnalysisRef {
public:
    const ScalarAnalysisKey& key()const noexcept;
    const LinePartition& partition()const noexcept;
    const LineBinding& binding()const noexcept;
    const std::vector<SourceId>& sources()const noexcept;
    const std::array<std::string,3>& exact_fixed()const noexcept; ///< Active entry is empty/ignored.
    const std::string& exact_lower()const noexcept;const std::string& exact_upper()const noexcept;
private:
    explicit ScalarAnalysisRef(std::shared_ptr<const detail::ScalarAnalysisData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::ScalarAnalysisData> data_;friend struct detail::BoundaryAccess;
};
class ScalarRootRef {
public:
    ScalarAnalysisRef analysis()const;
    std::size_t ordinal()const noexcept; ///< Actual LinePartition root ordinal, not overlay event id.
    const RootSupport& support()const noexcept;
    const std::vector<RootContribution>& sources()const noexcept;
    Result<ScalarRootLocation> locate(const std::string& maximum_width,const AnalysisBudget& = {})const;
private:
    ScalarRootRef(std::shared_ptr<const detail::ScalarAnalysisData> p,std::size_t ordinal):data_(std::move(p)),ordinal_(ordinal){}
    std::shared_ptr<const detail::ScalarAnalysisData> data_;std::size_t ordinal_=0;friend struct detail::BoundaryAccess;
};
struct JointPointBounds {std::array<std::string,3> lower,upper;};
struct JointPointLocation {
    bool target_reached=false;
    /// All three physical axes have reliable exact bounds, or no position.
    std::optional<JointPointBounds> bounds;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
/// This is optional provenance, not a restriction on every future joint point.
struct AlgebraicPlanarJointView {
    AlgebraicPartition partition;
    std::size_t point_stratum;
    AreaBoundaryRef origin;
    FaceChart chart;
    std::optional<TraceKey> endpoint_trace;
};
class JointPointRef {
public:
    /// Read-only view valid while this owning handle lives; may be absent for
    /// future backends. Point carriers encode geometry, not physical source sign.
    const AlgebraicPlanarJointView* algebraic_planar()const noexcept;
    Result<JointPointLocation> locate(const std::string& maximum_width,const AnalysisBudget& = {})const;
private:
    explicit JointPointRef(std::shared_ptr<const detail::JointPointData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::JointPointData> data_;friend struct detail::BoundaryAccess;
};
struct JointCoordinateView {JointPointRef point;int physical_axis;};
class BoundaryCoordinate {
public:
    BoundaryCoordinate():value_(std::string("0")){}
    const std::string* rational()const noexcept{return std::get_if<std::string>(&value_);}
    const ScalarRootRef* root()const noexcept{return std::get_if<ScalarRootRef>(&value_);}
    const JointCoordinateView* joint()const noexcept{return std::get_if<JointCoordinateView>(&value_);}
private:
    explicit BoundaryCoordinate(std::string p):value_(std::move(p)){}explicit BoundaryCoordinate(ScalarRootRef p):value_(std::move(p)){}
    explicit BoundaryCoordinate(JointCoordinateView p):value_(std::move(p)){}
    std::variant<std::string,ScalarRootRef,JointCoordinateView> value_;friend struct detail::BoundaryAccess;
};
enum class GeometricFaceKind {GridPatch,WholeZero,CellRoot,Piecewise,Shared,FiniteSupport,Cylindrical};
class GeometricFaceRef {
public:
    FiniteFaceSupportRef finite_support()const;
    Result<FiniteFaceQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
    PreparationFaceId id()const noexcept;GeometricFaceKind kind()const noexcept;
    std::optional<PreparationFaceId> preparation_id()const noexcept;
    const PiecewiseFaceSupportRef* piecewise_support()const noexcept;
    const SharedFaceSupportRef* shared_support()const noexcept;
    /// Local key is namespaced by definition_key(); includes geometry version.
    const std::string& key()const noexcept;
    const std::string& definition_key()const noexcept;
    const GridFaceKey* grid_face()const noexcept;const CellKey* cell()const noexcept;
    std::optional<std::size_t> local_surface()const noexcept;
    const FacePatchSupport* grid_patch()const noexcept;
    const WholeZeroFaceSupport* whole_zero()const noexcept;
    const RootSurfaceSupport* cell_root()const noexcept;
    const CellPartition* owning_cell()const noexcept;
private:
    explicit GeometricFaceRef(std::shared_ptr<const detail::PreparationFaceData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::PreparationFaceData> data_;friend struct detail::BoundaryAccess;
};
struct ProductCoordinateTransport {
    ProductPartition owner;std::size_t plane=0,analysis=0;int axis=0; ///< Request-local axis; fiber binding has the global axis.
    ProductWitness nonzero_witness;TraceKey fiber_trace;std::size_t fiber_analysis=0;LineBinding original_fiber;
    std::array<std::string,2> lower,upper;
};
enum class BoundaryOriginKind {OrdinaryPoint,IntervalEndpoint,ProductStratum,AffineStratum,WholeZeroBoundary,EndpointLift,FiberCornerLift,AlgebraicStratum};
/// Joint geometric evidence, not merely three independently valid numbers.
/// All handles point down to original geometry; none points back to an atom.
struct BoundaryPointEvidence {
    BoundaryOriginKind kind=BoundaryOriginKind::OrdinaryPoint;
    std::optional<AreaBoundaryRef> area_boundary;
    std::optional<PlanarPartition> ordinary;
    std::optional<std::size_t> ordinary_point;
    std::optional<LinePartition> line;
    std::optional<EndpointRef> line_endpoint;
    std::optional<ProductPartition> product;
    std::optional<AffinePartition> affine;
    std::optional<AlgebraicPartition> algebraic;
    std::optional<JointPointRef> joint;
    std::optional<std::size_t> stratum;
    std::optional<RootSurfaceSupport> lifted_surface;
    std::optional<TraceKey> endpoint_trace;
    std::optional<WholeZeroFaceSupport> whole_zero;
    std::optional<FaceRectangleBoundary> rectangle;
    std::optional<std::size_t> rectangle_vertex;
    std::vector<ScalarRootRef> roots;
    std::vector<CurveEndpointBranch> branches;
    std::vector<ProductCoordinateTransport> transports;
};
class BoundaryPointRef {
public:
    PreparationPointId id()const noexcept;
    const GeometricFaceRef& face()const noexcept;
    const std::array<BoundaryCoordinate,3>& coordinates()const noexcept;
    const BoundaryCarrier& carrier()const noexcept;
    const BoundaryPointEvidence& evidence()const noexcept;
private:
    explicit BoundaryPointRef(std::shared_ptr<const detail::PreparationPointData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::PreparationPointData> data_;friend struct detail::BoundaryAccess;
};
struct SideLiftEvidence {
    AreaBoundaryRef projection_boundary;
    RootSurfaceSupport surface;
    FaceAnalysis canonical_face; ///< Owns the complete actual B1 curve/trace/point inventory.
    CellMonotonicity fiber;
    int parameter_axis=-1;
    /// Original D parameter mapped to its physical coordinate, not a canonical
    /// B1 reparameterization. Cross-owner correspondence belongs to stage II.
    int parameter_direction=1;
    std::array<BoundaryCoordinate,2> parameter_domain;
};
enum class BoundaryLiftKind {Embedded,WholeZeroRectangle,MinimumEndpoint,MaximumEndpoint,SideRoot,CornerRoot};
class BoundaryAtomRef {
public:
    PreparationAtomId id()const noexcept;const GeometricFaceRef& face()const noexcept;
    int dimension()const noexcept;std::size_t original_boundary()const noexcept;const BoundaryCarrier& carrier()const noexcept;
    const AreaBoundaryRef* area_boundary()const noexcept;const FaceRectangleBoundary* rectangle_boundary()const noexcept;
    const RootSurfaceSupport* lifted_surface()const noexcept;
    const SideLiftEvidence* side_lift()const noexcept;
    BoundaryLiftKind lift()const noexcept;const std::optional<TraceKey>& endpoint_trace()const noexcept;
    std::optional<int> parameter_axis()const noexcept;
    /// Original 1D atoms are open; their two endpoint points are zero-dimensional.
    /// Present only for 1D: [0] is parameter lower, [1] parameter upper.
    /// Zero-dimensional atoms use point(); original point/branches remain owned.
    const std::optional<std::array<BoundaryPointRef,2>>& endpoints()const noexcept;
    const BoundaryPointRef* point()const noexcept;
private:
    explicit BoundaryAtomRef(std::shared_ptr<const detail::PreparationAtomData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::PreparationAtomData> data_;friend struct detail::BoundaryAccess;
};
enum class OriginalUseRole {BoundaryAtom,InteriorBacking};
struct OriginalWalkUse {std::size_t source_stratum;int direction;OriginalUseRole role;std::optional<BoundaryAtomRef> atom;};
struct OriginalWalk {std::size_t ordinal;std::vector<OriginalWalkUse> uses;};
struct OriginalIsolatedUse {std::size_t source_point;OriginalUseRole role;std::optional<BoundaryAtomRef> atom;};
struct OriginalAncestorBoundary {std::size_t source_face;std::vector<OriginalWalk> walks;std::vector<OriginalIsolatedUse> isolated_points;};
/// One record per geometric face whose original area backend is Algebraic.
/// Raw source walks retain occurrences; these are not stage-II physical walks.
class OriginalBoundaryRef {
public:
    const GeometricFaceRef& face()const noexcept;
    std::size_t component()const noexcept;
    const std::vector<std::size_t>& selected_strata()const noexcept;
    const AlgebraicPartition* algebraic_partition()const noexcept;
    const std::vector<OriginalAncestorBoundary>& ancestors()const noexcept;
    /// Converts original uv orientation to +grid-normal, or to the original
    /// negative-to-positive root-surface normal. grid_sigma remains separate.
    int embedding_direction()const noexcept;
private:
    explicit OriginalBoundaryRef(std::shared_ptr<const detail::OriginalBoundaryData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::OriginalBoundaryData> data_;friend struct detail::BoundaryAccess;
};
struct CanonicalEdgeAnalysis {std::size_t id=0;GridEdgeKey key;ScalarAnalysisRef analysis;};
enum class EdgeEventKind {RequestEndpoint,OriginalRoot,ImportedTrim};
struct ImportedEdgeEvent {
    PreparationEventId id;GridEdgeKey edge;EdgeEventKind kind=EdgeEventKind::RequestEndpoint;
    BoundaryCoordinate coordinate;
    std::optional<ScalarRootRef> original_root;
    std::optional<BoundaryAtomRef> atom;
    std::optional<BoundaryPointRef> point;
    std::optional<ScalarAnalysisRef> edge_analysis=std::nullopt; ///< Owns the actual canonical edge, including whole-zero evidence.
};
struct BoundaryPreparationRequest {
    FaceAssemblyRequest faces;
    std::size_t maximum_edges=65536,maximum_analyses=65536,maximum_faces=65536;
    std::size_t maximum_atoms=262144,maximum_points=524288,maximum_events=524288;
    std::size_t maximum_identity_characters=2097152,maximum_address_characters=8192,maximum_coordinate_bits=4096;
    std::size_t maximum_walks=65536,maximum_walk_uses=524288;
};
struct BoundaryPreparationFailure {std::string stage;std::optional<CellKey> cell;std::optional<GridFaceKey> face;std::optional<GridEdgeKey> edge;std::optional<PreparationFaceId> geometric_face;std::optional<std::size_t> original_boundary;std::vector<Diagnostic> diagnostics;};
class BoundaryPreparation {
public:
    const BoundaryPreparationRequest& request()const noexcept;
    const CartesianFaceAssembly& assembly()const noexcept;
    const std::string& definition_key()const noexcept;
    const std::vector<ScalarAnalysisRef>& analyses()const noexcept;
    const std::vector<CanonicalEdgeAnalysis>& edges()const noexcept;
    const std::vector<GeometricFaceRef>& faces()const noexcept;
    const std::vector<BoundaryAtomRef>& atoms()const noexcept;
    const std::vector<BoundaryPointRef>& points()const noexcept;
    const std::vector<ImportedEdgeEvent>& edge_events()const noexcept;
    const std::vector<OriginalBoundaryRef>& original_boundaries()const noexcept;
    const AnalysisConsumption& consumption()const noexcept;
private:
    explicit BoundaryPreparation(std::shared_ptr<const detail::PreparationData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::PreparationData> data_;friend struct detail::BoundaryAccess;
};
struct BoundaryPreparationOutcome {std::optional<BoundaryPreparation> preparation;std::vector<BoundaryPreparationFailure> failures;std::vector<FaceAssemblyFailure> face_failures;AnalysisConsumption consumption;std::optional<FaceExecutionReport> execution_report;};
/// Complete original boundary enumeration/carriers only. No cross-owner common
/// refinement, formal features, material graph or implicit conversion is provided.
Result<BoundaryPreparationOutcome> prepare_cartesian_boundaries(const CheckedDefinition&,BoundaryPreparationRequest);
} // namespace algoplasma::geometry::implicit

#include <algoplasma/geometry/finite_geometry.hpp>

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
