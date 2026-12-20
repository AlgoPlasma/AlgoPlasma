// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/boundary_complex.hpp>
#include <algoplasma/geometry/material_logic.hpp>
#include <algoplasma/geometry/assembled_geometry.hpp>
#include <type_traits>
namespace algoplasma::geometry::implicit {
namespace detail {
struct ImplicitTopologyAccess;
struct ImplicitTopologyData;
struct FragmentVolumeData;
struct FeatureGeometryData;
}
struct ImplicitCellTag;
struct ImplicitFragmentTag;
struct ImplicitFaceTag;
struct ImplicitFeatureTag;
struct ImplicitIncidenceTag;
struct ImplicitEdgeUseTag;
struct ImplicitPointUseTag;
/// A typed persistent namespace and local ordinal. Default construction is invalid.
/// Namespace equality uses bytes; identical repeated snapshots have identical IDs.
template<class Tag> class ImplicitId {
public:
    ImplicitId()=default;
    std::size_t ordinal() const noexcept{return ordinal_;}
    const std::string* namespace_key() const noexcept{return owner_.get();}
    bool valid() const noexcept{return static_cast<bool>(owner_);}
    friend bool operator==(const ImplicitId& a,const ImplicitId& b) {
        if(a.ordinal_!=b.ordinal_) return false;
        if(a.owner_==b.owner_) return true;
        return a.owner_ && b.owner_ && *a.owner_==*b.owner_;
    }
    friend bool operator!=(const ImplicitId& a,const ImplicitId& b){return !(a==b);}
private:
    ImplicitId(std::shared_ptr<const std::string> owner,std::size_t ordinal):owner_(std::move(owner)),ordinal_(ordinal){}
    std::shared_ptr<const std::string> owner_;
    std::size_t ordinal_=0;
    friend struct detail::ImplicitTopologyAccess;
};
using ImplicitCellId=ImplicitId<ImplicitCellTag>;
using ImplicitFragmentId=ImplicitId<ImplicitFragmentTag>;
using ImplicitFaceId=ImplicitId<ImplicitFaceTag>;
using ImplicitFeatureId=ImplicitId<ImplicitFeatureTag>;
using ImplicitIncidenceId=ImplicitId<ImplicitIncidenceTag>;
using ImplicitEdgeUseId=ImplicitId<ImplicitEdgeUseTag>;
using ImplicitPointUseId=ImplicitId<ImplicitPointUseTag>;
struct FragmentCellScope {
    Coordinates coordinates=Coordinates::XYZ;
    CellKey cell;
    /// Target background scope. RPhiZ angular edges are exact fractions times `2*pi`.
    std::array<std::string,3> lower,upper;
};
enum class FragmentPointState { Interior, Boundary, Outside, Unresolved };
struct FragmentPointQuery {
    FragmentPointState state=FragmentPointState::Unresolved;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
class FragmentVolumeRef {
public:
    const std::string& key() const noexcept;
    const FragmentCellScope& scope() const noexcept;
    /// Non-null only when the optional backend represents the complete support.
    const VolumeSupport* single_cell_support() const noexcept;
    const PiecewiseVolumeSupportRef* piecewise_support() const noexcept;
    // Untyped braced legacy calls keep selecting PhysicalPoint. Only an
    // explicitly typed ExactPhysicalPoint can select the rational overload.
    template<class Point,std::enable_if_t<std::is_same_v<std::decay_t<Point>,ExactPhysicalPoint>,int> =0>
    Result<FragmentPointQuery> query(Point&& point,const AnalysisBudget& budget={})const{return query_exact(point,budget);}
    Result<FragmentPointQuery> query(const PhysicalPoint&,const AnalysisBudget& = {}) const;
private:
    Result<FragmentPointQuery> query_exact(const ExactPhysicalPoint&,const AnalysisBudget&)const;
    explicit FragmentVolumeRef(std::shared_ptr<const detail::FragmentVolumeData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::FragmentVolumeData> data_;
    friend struct detail::ImplicitTopologyAccess;
};
class FeatureGeometryRef {
public:
    /// Include curve_view.hpp; zero-dimensional features report Unavailable.
    Result<CurveView> curve_view(const AnalysisBudget& = {})const;
    const std::string& key() const noexcept;
    int dimension() const noexcept;
    const PiecewiseFeatureRef* piecewise_support() const noexcept;
    const AssembledFeatureSupportRef* assembled_support()const noexcept;
    Result<PiecewiseFeatureQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {}) const;
    /// Optional current complete backend; a future multi-piece backend must not return its first piece.
    const BoundaryVertexRef* boundary_vertex() const noexcept;
    const BoundaryCurveRef* boundary_curve() const noexcept;
    Result<BoundaryPosition> locate_vertex(const std::string& maximum_width,const AnalysisBudget& = {}) const;
    /// Explicit chart of the available complete curve backend, including a
    /// complete multi-chart curve. An unavailable backend reports unsupported.
    Result<BoundaryCurveLocation> locate_curve(std::size_t chart,const std::string& parameter_decimal,
        const std::string& maximum_width,const AnalysisBudget& = {}) const;
    /// Requires the available complete single-chart adapter; never selects the
    /// first piece of a multi-chart support implicitly.
    Result<BoundaryCurveLocation> locate_curve(const std::string& canonical_parameter_decimal,
        const std::string& maximum_width,const AnalysisBudget& = {}) const;
private:
    explicit FeatureGeometryRef(std::shared_ptr<const detail::FeatureGeometryData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::FeatureGeometryData> data_;
    friend struct detail::ImplicitTopologyAccess;
};
struct ImplicitCellRecord {
    ImplicitCellId id;
    std::string key;
    CellKey cell;
    std::vector<ImplicitFragmentId> fragments;
};
struct ImplicitFragmentRecord {
    ImplicitFragmentId id;
    std::string key;
    ImplicitCellId cell;
    MaterialId material;
    std::vector<RegionTag> region_tags;
    FragmentVolumeRef volume;
    std::optional<std::size_t> original_local_region;
    std::vector<ImplicitIncidenceId> incidences;
};
enum class ImplicitSideKind { Fragment, Exterior };
struct ImplicitFaceSide {
    ImplicitSideKind kind=ImplicitSideKind::Exterior;
    std::optional<ImplicitFragmentId> fragment;
    int sigma=0; ///< Outward incidence against this face's explicit direction.
};
enum class ImplicitDirectionKind { GridAxis, SourceGradient, Piecewise };
struct PieceSourceDirectionBinding {
    std::size_t piece=0,source=0; // Context piece ordinal() and piece-local source_facts() position.
    SourceId original_source;int source_to_face_sign=1;
    std::array<unsigned,2> source_sides{};
};
struct SharedSourceDirectionBinding {
    std::size_t piece=0,source=0; // Shared context piece / piece-local source_facts() position.
    SourceId original_source;int source_to_face_sign=1;
    std::array<unsigned,2> source_sides{}; // Original source negative/positive -> formal face side.
};
namespace detail {struct PiecewiseDirectionData;struct SharedDirectionData;}
struct FaceNormalQuery;struct OutwardNormalQuery;
class PiecewiseFaceDirectionRef {
public:
    const PiecewiseFaceSupportRef& geometry()const noexcept;
    const std::vector<PieceSourceDirectionBinding>& bindings()const noexcept;
    Result<FaceNormalQuery> reference_normals(const ExactPhysicalPoint&,NormalQueryRequest={})const;
private:
    std::shared_ptr<const detail::PiecewiseDirectionData> data_;
    explicit PiecewiseFaceDirectionRef(std::shared_ptr<const detail::PiecewiseDirectionData> p):data_(std::move(p)){}
    friend struct detail::ImplicitTopologyAccess;
};
class SharedFaceDirectionRef {
public:
    const SharedFaceSupportRef& geometry()const noexcept;
    const std::vector<SharedSourceDirectionBinding>& bindings()const noexcept;
    Result<FaceNormalQuery> reference_normals(const ExactPhysicalPoint&,NormalQueryRequest={})const;
private:
    std::shared_ptr<const detail::SharedDirectionData> data_;
    explicit SharedFaceDirectionRef(std::shared_ptr<const detail::SharedDirectionData> p):data_(std::move(p)){}
    friend struct detail::ImplicitTopologyAccess;
};
namespace detail {struct FiniteDirectionData;struct FiniteDirectionAccess;}
struct FiniteDirectionBindings;
/// Owns G.B geometry and immutable direction annotations, never a Snapshot.
class FiniteFaceDirectionRef {
public:
    FiniteFaceSupportRef geometry()const noexcept;
    ImplicitDirectionKind kind()const noexcept;
    FaceRole role()const noexcept;
    bool same_owner(const FiniteFaceDirectionRef&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    Result<FiniteDirectionBindings> bindings(const AnalysisBudget& = {})const;
    Result<FaceNormalQuery> reference_normals(const ExactPhysicalPoint&,NormalQueryRequest={})const;
private:
    std::shared_ptr<const detail::FiniteDirectionData> data_;
    explicit FiniteFaceDirectionRef(std::shared_ptr<const detail::FiniteDirectionData> p):data_(std::move(p)){}
    friend struct detail::FiniteDirectionAccess;
};
struct FiniteSourceDirectionBinding {
    FiniteFacePieceRef piece;SourceSupportRef source;
    int source_to_face_sign=1;
    std::array<unsigned,2> source_sides{};
};
struct FiniteDirectionBindings {
    GeometryQueryState state=GeometryQueryState::Stopped;
    std::optional<FiniteFaceDirectionRef> owner;
    // GridAxis has no source/tau bindings. Its independent G.B source facts remain.
    std::vector<FiniteSourceDirectionBinding> sources;
    AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;
};
struct FiniteNormalUse {
    FiniteFacePieceRef piece;
    std::optional<SourceSupportRef> source;
    std::optional<int> source_to_face_sign; // Inapplicable for GridAxis.
    FiniteNormalValue normal;
};
struct FacePieceNormal {
    std::vector<std::size_t> pieces; ///< Geometry-context piece ordinal() values.
    std::vector<PieceSourceDirectionBinding> bindings;CertifiedNormal normal;
    std::vector<std::size_t> shared_pieces={};std::vector<SharedSourceDirectionBinding> shared_bindings={};
};
struct FaceNormalQuery {GeometryQueryState state=GeometryQueryState::Stopped;std::optional<PiecewiseFaceDirectionRef> owner;std::vector<FacePieceNormal> normals;AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;std::optional<SharedFaceDirectionRef> shared_owner=std::nullopt;
    std::optional<FiniteFaceDirectionRef> finite_owner=std::nullopt;
    std::vector<FiniteNormalUse> finite_normals;
    AnalysisConsumption finite_consumption; // Unified facade work: total minus reused raw-backend helper work, including failed adapter work.
};
struct OutwardNormalQuery : FaceNormalQuery {int sigma=0;};
struct ImplicitFaceDirection {
    ImplicitDirectionKind kind=ImplicitDirectionKind::GridAxis;
    std::optional<int> axis;
    std::optional<SourceId> source; ///< Actual original 3D source, evidence owned by geometry.
    std::optional<PiecewiseFaceDirectionRef> piecewise=std::nullopt;
    std::optional<SharedFaceDirectionRef> shared=std::nullopt;
};
struct ImplicitFaceRecord {
    ImplicitFaceId id;
    std::string key;
    GeometricFaceRef geometry;
    FaceRole role=FaceRole::OrdinaryChannel;
    ImplicitFaceDirection direction;
    std::array<ImplicitFaceSide,2> sides; ///< Explicit sigma fields define meaning, not array position.
    std::vector<SurfaceTag> surface_tags;
    std::vector<ImplicitEdgeUseId> edge_uses;
    std::vector<ImplicitPointUseId> point_uses;
    std::vector<ImplicitFeatureId> internal_features={};
};
struct ImplicitFeatureRecord {
    ImplicitFeatureId id;
    std::string key;
    int dimension=0;
    FeatureGeometryRef geometry;
    std::vector<ImplicitFeatureId> boundary_features; ///< Actual lower-dimensional boundary, with no fixed cardinality contract.
    std::vector<ImplicitEdgeUseId> edge_uses;
    std::vector<ImplicitPointUseId> point_uses;
    std::vector<ImplicitFaceId> faces; ///< Derived unique closure; occurrences remain above.
    std::vector<ImplicitFragmentId> fragments; ///< Real side fragments plus independently certified contacts.
    std::vector<std::pair<ImplicitFragmentId,ImplicitFragmentId>> contact_pairs={};
};
struct ImplicitIncidenceRecord {
    ImplicitIncidenceId id;
    ImplicitFragmentId fragment;
    ImplicitFaceId face;
    std::size_t side=0;
    int sigma=0;
};
struct ImplicitEdgeUseRecord {
    ImplicitEdgeUseId id;
    ImplicitFaceId face;
    ImplicitFeatureId feature;
    std::optional<BoundaryUseId> original_use; ///< Resolve only with the optional owning BoundaryComplex backend.
    std::optional<PiecewiseBoundaryOccurrenceRef> piecewise_occurrence=std::nullopt;
    std::optional<AssembledOccurrenceRef> assembled_occurrence=std::nullopt;
    /// Actual owning common finite boundary use; old backend domains remain separate.
    std::optional<FiniteBoundaryOccurrenceRef> finite_occurrence=std::nullopt;
};
struct ImplicitPointBranch { ImplicitEdgeUseId use; std::size_t end_occurrence; };
struct ImplicitPointUseRecord {
    ImplicitPointUseId id;
    ImplicitFaceId face;
    ImplicitFeatureId feature;
    std::optional<BoundaryPointUseId> original_use;
    bool isolated=false;
    std::vector<ImplicitPointBranch> branches; ///< Real local sector branches, all on this use's face and point.
    std::optional<PiecewiseBoundaryOccurrenceRef> piecewise_occurrence=std::nullopt;
    std::optional<AssembledOccurrenceRef> assembled_occurrence=std::nullopt;
    /// Actual owning common finite boundary use; old backend domains remain separate.
    std::optional<FiniteBoundaryOccurrenceRef> finite_occurrence=std::nullopt;
};
struct ImplicitTopologyRequest {
    BoundaryComplexRequest boundary;
    std::string version;
    std::size_t maximum_fragments=65536,maximum_faces=65536,maximum_features=131072;
    std::size_t maximum_incidences=131072,maximum_relations=1048576;
    std::size_t maximum_identity_characters=4194304,maximum_signature_characters=16777216;
    /// Maximum local depth in an original physical cell (octant or transverse splits).
    /// Zero disables local refinement. Scalar root refinement has its own budget.
    std::size_t maximum_local_depth=8;
};
struct MaterialTopologyLimits {
    std::size_t maximum_cells=4096,maximum_fragments=65536,maximum_faces=65536;
    std::size_t maximum_features=131072,maximum_incidences=131072,maximum_relations=1048576;
    std::size_t maximum_pieces=262144,maximum_source_bindings=524288;
    std::size_t maximum_identity_characters=4194304,maximum_signature_characters=16777216;
};
struct MaterialTopologyRequest {
    CartesianGrid3 grid;std::optional<GridCellRange> roi;
    std::string geometry_version,version;AnalysisBudget budget;
    std::size_t worker_count=1;MaterialTopologyLimits limits;
    /// Local octant or transverse depth. Zero disables it. Scalar roots use their own budget.
    std::size_t maximum_local_depth=8;
};
/// Exact full turn from angle zero, with a single periodic seam.
struct FullTurnUniformSectors { std::size_t sectors=0; };
/// Explicit external angular layout in SI radians. Presently diagnosed as unsupported.
struct CylindricalAngularEdges {
    const std::vector<std::string>& radians;
    bool periodic=false;
};
/// Borrowed physical grid at one layer. Edge arrays are needed only during the build.
struct CylindricalGridView {
    std::string id,version;
    LayerKey layer;
    const std::vector<std::string>& radial_edges;
    const std::vector<std::string>& axial_edges;
    std::variant<FullTurnUniformSectors,CylindricalAngularEdges> angular;
    std::array<std::int64_t,3> first_cell{}; ///< Global (r, phi, z) cell indices.
    bool halo=false;
};
struct MaterialTopologyOptions {
    std::optional<GridCellRange> roi;
    std::string geometry_version,version;
    AnalysisBudget budget;
    std::size_t worker_count=1;
    MaterialTopologyLimits limits;
    std::size_t maximum_local_depth=8;
};
enum class ImplicitTopologyBackend {LegacyBoundaryComplex,PiecewiseMaterial,MaterialSupport};
enum class ImplicitTopologyFailureKind { Input, MaterialEvidence, Unsupported, GeometryInvariant, BudgetExhausted };
struct ImplicitTopologyFailure {
    ImplicitTopologyFailureKind kind=ImplicitTopologyFailureKind::GeometryInvariant;
    std::string stage;
    std::optional<CellKey> cell;
    std::optional<std::size_t> region;
    std::optional<PreparationFaceId> face;
    std::optional<SourceId> source;
    std::vector<Diagnostic> diagnostics;
};
struct MaterialComponentsRequest {
    MaterialId material;
    std::optional<std::vector<ImplicitCellId>> cells; ///< Absent: all; present empty: no cells.
    AnalysisBudget budget;
    std::size_t maximum_components=65536,maximum_members=65536,maximum_queue=65536;
};
struct MaterialComponents {
    std::vector<std::optional<std::size_t>> labels; ///< Full fragment table, null outside the induced material subgraph.
    std::vector<std::vector<ImplicitFragmentId>> components;
};
struct MaterialComponentsOutcome {
    std::optional<MaterialComponents> result;
    std::vector<ImplicitTopologyFailure> failures;
    AnalysisConsumption consumption;
};
class ImplicitTopologySnapshot {
public:
    const std::string& identity_key() const noexcept;
    const std::string& version() const noexcept;
    const std::string& signature() const noexcept;
    const AnalysisConsumption& consumption() const noexcept;
    const std::vector<ImplicitCellRecord>& cells() const noexcept;
    const std::vector<ImplicitFragmentRecord>& fragments() const noexcept;
    const std::vector<ImplicitFaceRecord>& faces() const noexcept;
    const std::vector<ImplicitFeatureRecord>& features() const noexcept;
    const std::vector<ImplicitIncidenceRecord>& incidences() const noexcept;
    const std::vector<ImplicitEdgeUseRecord>& edge_uses() const noexcept;
    const std::vector<ImplicitPointUseRecord>& point_uses() const noexcept;
    const BoundaryComplex* boundary_complex() const noexcept; ///< Optional complete current backend.
    const ImplicitTopologyRequest* current_build_request() const noexcept;
    const MaterialTopologyRequest* material_build_request()const noexcept;
    ImplicitTopologyBackend backend()const noexcept;
    Result<FiniteFaceDirectionRef> finite_direction(ImplicitFaceId)const;
    Result<FaceNormalQuery> reference_normals(ImplicitFaceId,const ExactPhysicalPoint&,NormalQueryRequest={})const;
    Result<OutwardNormalQuery> outward_normals(ImplicitIncidenceId,const ExactPhysicalPoint&,NormalQueryRequest={})const;
    /// Returned pointers remain valid while an owning snapshot copy lives.
    Result<const ImplicitCellRecord*> cell(ImplicitCellId) const;
    Result<const ImplicitFragmentRecord*> fragment(ImplicitFragmentId) const;
    Result<const ImplicitFaceRecord*> face(ImplicitFaceId) const;
    Result<const ImplicitFeatureRecord*> feature(ImplicitFeatureId) const;
    Result<const ImplicitIncidenceRecord*> incidence(ImplicitIncidenceId) const;
    Result<const ImplicitEdgeUseRecord*> edge_use(ImplicitEdgeUseId) const;
    Result<const ImplicitPointUseRecord*> point_use(ImplicitPointUseId) const;
    Result<MaterialComponentsOutcome> material_components(const MaterialComponentsRequest&) const;
private:
    explicit ImplicitTopologySnapshot(std::shared_ptr<const detail::ImplicitTopologyData> p):data_(std::move(p)){}
    std::shared_ptr<const detail::ImplicitTopologyData> data_;
    friend struct detail::ImplicitTopologyAccess;
};
struct ImplicitTopologyOutcome {
    std::optional<ImplicitTopologySnapshot> snapshot;
    std::vector<ImplicitTopologyFailure> failures;
    std::optional<BoundaryComplexOutcome> boundary_failure;
    AnalysisConsumption consumption;
    std::optional<FaceExecutionReport> execution_report;
};
Result<ImplicitTopologyOutcome> build_material_topology(const CheckedDefinition&,MaterialTopologyRequest);
Result<ImplicitTopologyOutcome> build_material_topology(
    const CheckedDefinition&,const CartesianGrid3&,const MaterialTopologyOptions&);
Result<ImplicitTopologyOutcome> build_material_topology(
    const CheckedDefinition&,const CylindricalGridView&,const MaterialTopologyOptions&);
Result<ImplicitTopologyOutcome> build_implicit_topology(const CheckedDefinition&,ImplicitTopologyRequest);
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
