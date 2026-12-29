// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/piecewise_geometry.hpp>
namespace algoplasma::geometry::implicit {
namespace detail {struct SharedGeometryContext;struct SharedSupportData;struct SharedPieceData;struct SharedGeometryAccess;}
struct SharedPlaneCrossing {
    std::size_t original_plane=0;std::string value,derivative;
    unsigned kind=0;std::optional<std::string> parameter;
};
struct SharedGermSide {
    bool exterior=true;std::optional<PiecewiseComponentAddress> component;
    std::optional<std::size_t> native_volume;ExactPhysicalPoint germ;
};
struct SharedGermCertificate {
    ExactPhysicalPoint seed;std::string step;
    std::vector<SharedPlaneCrossing> all_plane_crossings;
    std::array<SharedGermSide,2> sides;
};
struct SharedRestrictionFact {
    unsigned cell_side=0;std::size_t original_root_guard=0,overlay_face=0;
    std::array<std::string,3> coefficients;PiecewiseRestrictionKind kind;
    std::string seed_value;
    std::vector<std::pair<std::size_t,std::string>> boundary_vertex_values; // Overlay vertices.
};
struct SharedCandidateFact {
    unsigned cell_side=0;std::size_t original_candidate=0;
    bool face_active=false,body_active=false;
    std::vector<std::size_t> restrictions; // This paired proof-domain table.
    ExactVector3 original_gradient;std::optional<std::string> root_to_shared_plane;
};
struct SharedFaceProofDomain {
    std::size_t overlay_face=0,certificate=0;
    PiecewisePlanarView planar;
    std::vector<PiecewiseProofCycle> outer_cycles,inner_cycles; // Overlay indices only.
    std::vector<std::size_t> isolated_vertices;
    std::vector<std::pair<std::size_t,ExactPhysicalPoint>> boundary_vertices;
    std::array<std::size_t,2> original_surface_cells{};
    std::array<SharedGermCertificate,2> donor_germs;
    std::vector<PiecewiseVolumeSupportRef> components; // Spatial negative, positive; actual owners.
    std::array<MaterialQuery,2> original_face_contexts,original_body_contexts;
    std::vector<SharedRestrictionFact> restrictions;
};
struct SharedSourceFact {
    SourceId source;std::size_t declaration_index=0,certificate=0,certificate_source=0;
    std::array<std::size_t,2> original_c1_sources{},original_c4_evidence{};
    std::array<Sign,3> actual_signs{}; // Face, spatial negative cell, spatial positive cell.
    std::array<std::string,3> whole_face_value;
    std::vector<SharedCandidateFact> candidates;
    std::vector<ExactVector3> distinct_body_gradients,positive_ray_keys;
    PiecewiseSourceGeometry geometry=PiecewiseSourceGeometry::NonzeroOnFace;
    PiecewiseDifferentiability differentiability=PiecewiseDifferentiability::NotProven;
    std::optional<std::array<unsigned,2>> spatial_source_sides; // Original source negative/positive -> cell side.
    bool effective=false;std::optional<PiecewiseRuleSupportFact> rule_support;
    std::vector<PiecewiseSourceExclusion> exclusions;
};
class SharedSourceFactRef {
public:
    const SharedSourceFact& record()const noexcept;
    const SharedFaceProofDomain& proof_domain()const noexcept;
    PieceSourceFactRef original_source(unsigned spatial_cell_side)const;
    std::size_t certificate_ordinal()const noexcept{return certificate_;}
    std::size_t certificate_source_ordinal()const noexcept{return source_;}
    std::weak_ptr<const void> lifetime()const noexcept;
    bool same_owner(const SharedSourceFactRef&)const noexcept;
private:
    std::shared_ptr<const detail::SharedGeometryContext> owner_;std::size_t certificate_,source_;
    SharedSourceFactRef(std::shared_ptr<const detail::SharedGeometryContext>,std::size_t,std::size_t);
    friend struct detail::SharedGeometryAccess;
};
struct SharedBoundaryOccurrence {
    std::size_t piece=0,overlay_face=0;
    std::optional<std::size_t> halfedge,vertex,cycle,sector_halfedge;
    bool isolated=false;
    ExactPhysicalPoint source,target;
    std::array<std::size_t,2> endpoint_occurrences{};
};
class SharedBoundaryOccurrenceRef {
public:
    const SharedBoundaryOccurrence& record()const noexcept;
    std::size_t ordinal()const noexcept{return ordinal_;}
    std::optional<std::array<SharedBoundaryOccurrenceRef,2>> endpoints()const;
    std::weak_ptr<const void> lifetime()const noexcept;
    bool same_owner(const SharedBoundaryOccurrenceRef&)const noexcept;
private:
    std::shared_ptr<const detail::SharedGeometryContext> owner_;std::size_t ordinal_;
    SharedBoundaryOccurrenceRef(std::shared_ptr<const detail::SharedGeometryContext>,std::size_t);
    friend struct detail::SharedGeometryAccess;
};
struct SharedBoundaryCycle {std::vector<SharedBoundaryOccurrenceRef> uses;bool inner=false;};
struct SharedPointOccurrence {SharedBoundaryOccurrenceRef occurrence;};
class SharedFacePieceRef {
public:
    std::size_t ordinal()const noexcept;const std::string& key()const noexcept;
    const PiecewisePlanarView& planar_view()const noexcept;
    const SharedFaceProofDomain& proof_domain()const noexcept;
    const std::vector<SharedSourceFactRef>& source_facts()const noexcept;
    const std::vector<SharedBoundaryCycle>& boundary_cycles()const noexcept;
    const std::vector<SharedPointOccurrence>& isolated_boundary_points()const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    std::shared_ptr<const detail::SharedPieceData> data_;
    explicit SharedFacePieceRef(std::shared_ptr<const detail::SharedPieceData>);
    friend struct detail::SharedGeometryAccess;
};
class SharedFaceSupportRef;
struct SharedPieceHit {std::size_t piece=0;std::vector<std::size_t> source_facts;};
struct SharedFaceQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    std::optional<FacePointState> location;
    std::shared_ptr<const SharedFaceSupportRef> owner;
    std::vector<SharedPieceHit> pieces;
    std::vector<std::size_t> overlay_halfedges,overlay_vertices;
    int lowest_atom_dimension=-1;bool outside_rectangle=false,boundary=false,artificial_seam=false;
    AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;
};
struct SharedOriginalNormal {
    std::size_t piece=0,source=0;SourceId original_source;
    PiecewiseDifferentiability differentiability;std::vector<CertifiedNormal> normals;
};
struct SharedOriginalNormalQuery {
    GeometryQueryState state=GeometryQueryState::Stopped;
    std::shared_ptr<const SharedFaceSupportRef> owner;
    std::vector<SharedOriginalNormal> pieces;
    AnalysisConsumption consumption;std::vector<Diagnostic> diagnostics;
};
class SharedFaceSupportRef {
public:
    const std::string& key()const noexcept;const CheckedDefinition& definition()const noexcept;
    const GridFaceKey& grid_face()const noexcept;const CellKey& cell(unsigned spatial_side)const;
    const std::vector<SharedFacePieceRef>& pieces()const noexcept;
    const std::vector<SharedBoundaryCycle>& boundary_cycles()const noexcept;
    const std::vector<SharedPointOccurrence>& isolated_boundary_points()const noexcept;
    Result<SharedFaceQuery> query(const PhysicalPoint&,const AnalysisBudget& = {})const;
    Result<SharedFaceQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
    Result<SharedOriginalNormalQuery> effective_normals(const ExactPhysicalPoint&,NormalQueryRequest={})const;
    std::weak_ptr<const void> lifetime()const noexcept;bool same_owner(const SharedFaceSupportRef&)const noexcept;
private:
    std::shared_ptr<const detail::SharedSupportData> data_;
    explicit SharedFaceSupportRef(std::shared_ptr<const detail::SharedSupportData>);
    friend struct detail::SharedGeometryAccess;
};
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
