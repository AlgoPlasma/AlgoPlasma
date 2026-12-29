// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/boundary_preparation.hpp>
#include <algoplasma/geometry/curve_view_fwd.hpp>
namespace algoplasma::geometry::implicit {
namespace detail {struct FeatureGeometryData;struct OrderedFeatureRef;struct CylindricalFeatureRef;}
/// Capability describes a provenance view, independently of query membership.
enum class FiniteCapability { Complete, Partial, Unavailable };
struct FiniteSourceQuery;
struct FiniteNormalValue {
    CertifiedNormalState state=CertifiedNormalState::NotApplicable;
    /// Present only when this actual original gradient has a proved rational ray.
    std::optional<ExactVector3> exact_ray;
    std::optional<std::array<RationalInterval,3>> unit_components;
    std::optional<Box> binary64_enclosure;
    bool target_reached=false;
};
struct FiniteFeatureQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    bool hit=false,boundary=false;GeometryPosition position;
    AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;
};
/// Backend-independent owning internal feature. The present private branch is
/// PWA; later curve branches do not change this public query/result contract.
class FiniteFeatureRef {
public:
    /// Complete owning curve view, or an explicit capability result.
    Result<CurveView> curve_view(const AnalysisBudget& = {})const;
    const std::string& key()const noexcept;
    int dimension()const noexcept;
    bool closed()const noexcept;
    const PiecewiseFeatureRef* piecewise_support()const noexcept;
    FiniteCapability provenance_capability()const noexcept{return FiniteCapability::Complete;}
    bool same_owner(const FiniteFeatureRef&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    Result<FiniteFeatureQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
private:
    std::variant<PiecewiseFeatureRef,std::shared_ptr<const detail::OrderedFeatureRef>,
        std::shared_ptr<const detail::CylindricalFeatureRef>,std::shared_ptr<const detail::FeatureGeometryData>> support_;
    explicit FiniteFeatureRef(std::shared_ptr<const detail::FeatureGeometryData> p):support_(std::move(p)){}
    explicit FiniteFeatureRef(PiecewiseFeatureRef p):support_(std::move(p)){}
    explicit FiniteFeatureRef(std::shared_ptr<const detail::OrderedFeatureRef> p):support_(std::move(p)){}
    explicit FiniteFeatureRef(std::shared_ptr<const detail::CylindricalFeatureRef> p):support_(std::move(p)){}
    friend class FiniteFaceSupportRef;friend struct detail::FiniteAccess;
};
/// A constant-size owning view. It owns original geometry, never a Snapshot or a
/// cache that points back to this view. Local indices are not global identities.
class FiniteFaceSupportRef {
public:
    const std::string& key()const noexcept;
    /// Null on a sampled field. Use query() for both source kinds.
    const CheckedDefinition* analytic_definition()const noexcept;
    /// Throws std::logic_error on a sampled field.
    const CheckedDefinition& definition()const;
    const GridFaceKey* grid_face()const noexcept;
    const CellKey* cell()const noexcept;
    std::size_t piece_count()const noexcept;
    FiniteFacePieceRef piece(std::size_t)const;
    bool same_owner(const FiniteFaceSupportRef&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    GeometricFaceRef original_geometry()const noexcept{return geometry_;}
    /// PWA/shared cycles preserve ordered occurrences, including slit banks.
    /// Partial counts describe only exposed inventory, not all physical uses.
    /// Certified oblique affine patches add a physical cycle to the original
    /// flat boundary inventory. An unlifted legacy inventory remains Partial.
    FiniteCapability boundary_capability()const noexcept;
    std::size_t cycle_count()const noexcept;
    bool cycle_inner(std::size_t)const;
    std::size_t cycle_use_count(std::size_t)const;
    FiniteBoundaryOccurrenceRef cycle_use(std::size_t,std::size_t)const;
    std::size_t isolated_count()const noexcept;
    FiniteBoundaryOccurrenceRef isolated(std::size_t)const;
    std::size_t original_boundary_count()const noexcept;
    FiniteBoundaryOccurrenceRef original_boundary(std::size_t)const;
    std::size_t internal_feature_count()const noexcept;
    FiniteFeatureRef internal_feature(std::size_t)const;
    Result<FiniteFaceQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
    Result<FiniteOriginalNormalQuery> effective_normals(const ExactPhysicalPoint&,NormalQueryRequest={})const;
private:
    GeometricFaceRef geometry_;
    explicit FiniteFaceSupportRef(GeometricFaceRef g):geometry_(std::move(g)){}
    friend class GeometricFaceRef;
    friend struct detail::FiniteAccess;
};
class FiniteFacePieceRef {
public:
    FiniteFaceSupportRef face()const noexcept{return face_;}
    /// Position in this face's complete piece view, not an old C4 ordinal.
    std::size_t index()const noexcept{return index_;}
    /// Slots retain original fact multiplicity; repeated SourceId values are legal.
    std::size_t source_count()const noexcept;
    SourceSupportRef source(std::size_t)const;
    std::optional<PiecewiseFacePieceRef> piecewise_piece()const;
    std::optional<SharedFacePieceRef> shared_piece()const;
    const RootSurfaceSupport* root_surface()const noexcept;
    const PlanarAreaSupport* planar_area()const noexcept;
    bool same_object(const FiniteFacePieceRef&)const noexcept;
private:
    FiniteFaceSupportRef face_;std::size_t index_;
    FiniteFacePieceRef(FiniteFaceSupportRef f,std::size_t i):face_(std::move(f)),index_(i){}
    friend class FiniteFaceSupportRef;
    friend struct detail::FiniteAccess;
};
class SourceSupportRef {
public:
    FiniteFacePieceRef piece()const noexcept{return piece_;}
    /// Position in this piece's actual source view; no cross-owner equality.
    std::size_t index()const noexcept{return index_;}
    const SourceId& source()const noexcept;
    std::size_t declaration_index()const noexcept;
    /// The original analytic input, if any. A nodal field has no AST.
    const CheckedDefinition* analytic_definition()const noexcept;
    /// Throws std::logic_error on a sampled field.
    const CheckedDefinition& definition()const;
    bool effective()const noexcept;
    FiniteCapability provenance_capability()const noexcept;
    std::optional<PieceSourceFactRef> piecewise_fact()const;
    std::optional<SharedSourceFactRef> shared_fact()const;
    const RootSurfaceSupport* root_surface()const noexcept;
    std::optional<FaceAnalysis> face_analysis()const;
    bool same_object(const SourceSupportRef&)const noexcept;
    /// Evaluates the original analytic or sampled field at this exact point. This proves
    /// neither finite-face membership nor effective exposure there; those have
    /// their own finite-domain query. Original proof scopes remain readable.
    Result<FiniteSourceQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
private:
    FiniteFacePieceRef piece_;std::size_t index_;
    SourceSupportRef(FiniteFacePieceRef p,std::size_t i):piece_(std::move(p)),index_(i){}
    friend class FiniteFacePieceRef;
    friend struct detail::FiniteAccess;
};
class FiniteBoundaryOccurrenceRef {
public:
    FiniteFaceSupportRef face()const noexcept{return face_;}
    int dimension()const noexcept;
    /// Relative to the actual complete feature's canonical parameter, not a
    /// surface normal. Unavailable legacy projections remain explicitly empty.
    std::optional<FiniteFeatureRef> feature()const;
    std::optional<int> parameter_direction()const;
    FiniteCapability provenance_capability()const noexcept;
    std::optional<PiecewiseBoundaryOccurrenceRef> piecewise_occurrence()const;
    std::optional<SharedBoundaryOccurrenceRef> shared_occurrence()const;
    const AreaBoundaryRef* legacy_area_boundary()const noexcept;
    const FaceRectangleBoundary* legacy_rectangle()const noexcept;
    bool same_object(const FiniteBoundaryOccurrenceRef&)const noexcept;
private:
    // kind 0=cycle use, 1=isolated occurrence, 2=legacy original boundary.
    FiniteFaceSupportRef face_;unsigned kind_;std::size_t cycle_,use_;
    FiniteBoundaryOccurrenceRef(FiniteFaceSupportRef f,unsigned k,std::size_t c,std::size_t u)
        :face_(std::move(f)),kind_(k),cycle_(c),use_(u){}
    friend class FiniteFaceSupportRef;
    friend struct detail::FiniteAccess;
};
struct FinitePieceHit {
    FiniteFacePieceRef piece;
    SupportRelation relation=SupportRelation::ClosureOnly;
    std::vector<SourceSupportRef> sources;
};
struct FiniteFaceQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    std::optional<FacePointState> location;
    std::optional<FiniteFaceSupportRef> owner;
    std::vector<FinitePieceHit> pieces;
    std::vector<FiniteBoundaryOccurrenceRef> boundary_occurrences;
    std::vector<FiniteFeatureRef> internal_features;
    FiniteCapability boundary_provenance=FiniteCapability::Unavailable;
    int lowest_atom_dimension=-1;
    bool outside_scope=false,boundary=false,crease=false,artificial_seam=false;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
struct FiniteSourceQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    std::optional<SourceSupportRef> owner;
    Domain domain=Domain::Unresolved;
    Smoothness smoothness=Smoothness::DerivativeUnavailable;
    std::optional<std::string> exact_value;
    std::optional<ExactVector3> exact_gradient;
    std::optional<Bounds> value;
    std::optional<std::array<Bounds,3>> gradient;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
struct FiniteOriginalNormalUse {
    FiniteFacePieceRef piece;SourceSupportRef source;FiniteNormalValue normal;
    PiecewiseDifferentiability differentiability=PiecewiseDifferentiability::NotProven;
};
struct FiniteOriginalNormalQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    std::optional<FiniteFaceSupportRef> owner;
    std::vector<FiniteOriginalNormalUse> uses;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
