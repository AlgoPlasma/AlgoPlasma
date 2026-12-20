// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "piecewise_support_detail.hpp"
#include <algoplasma/geometry/cartesian_faces.hpp>
#include <algoplasma/geometry/physical_geometry.hpp>
namespace algoplasma::geometry::implicit::detail {
/// cell_side is spatial: 0 is the negative cell, 1 the positive cell.
/// local.owner_slot/component always belong to that cell's actual C2a owner.
struct SharedFaceCellOwner {CellKey cell;PiecewiseSupportRef support;};
struct SharedComponentAddress {unsigned cell_side=0;ComponentAddress local;};
bool operator==(const SharedComponentAddress&,const SharedComponentAddress&);
bool operator<(const SharedComponentAddress&,const SharedComponentAddress&);
enum class SharedDonorAtomKind {Halfedge,Vertex,NativeOccurrence};
/// original_chart and original_atom are never overlay ordinals. A native
/// occurrence additionally retains its original patch-use and cycle/use entry.
struct SharedC4Origin {
    unsigned cell_side=0;std::size_t original_chart=0,original_atom=0;
    SharedDonorAtomKind atom_kind=SharedDonorAtomKind::Halfedge;
    std::optional<std::size_t> original_use,original_cycle,original_occurrence;
    std::vector<std::size_t> original_surface_cells;
    bool point=false;SupportPoint3 source,target;
};
struct SharedOccurrenceCoverage {
    std::size_t origin=0; // SharedFaceRef::origins() domain, not C4 occurrence.
    std::vector<SegmentChild> segments; // chart=0, ordinal in overlay halfedges.
    std::vector<std::size_t> overlay_vertices;
};
struct SharedDonorParameter {std::size_t origin=0;SupportQ parameter;};
struct SharedVertexOrigins {std::vector<SharedDonorParameter> donors;};
/// All vertex indices below belong to the shared overlay, not the donor chart.
struct SharedRestrictionProof {
    unsigned cell_side=0;std::size_t original_root_guard=0,overlay_face=0;
    SupportAffine2 coefficients;RestrictionKind kind=RestrictionKind::WholeZero;
    SupportQ seed_value;std::vector<std::pair<std::size_t,SupportQ>> boundary_vertex_values;
};
struct SharedCandidateFact {
    unsigned cell_side=0;std::size_t original_candidate=0;
    bool face_active=false,body_active=false;
    std::vector<std::size_t> restrictions; // SharedPairedCertificate restrictions.
    SupportPoint3 original_gradient;std::optional<SupportQ> root_to_shared_plane;
};
struct SharedPairedSourceEvidence {
    SourceId source;std::size_t declaration_index=0;
    std::array<std::size_t,2> original_c1_sources{};
    std::array<std::size_t,2> original_c4_evidence{};
    std::array<Sign,3> actual_signs{Sign::Unresolved,Sign::Unresolved,Sign::Unresolved}; // face,negative cell,positive cell.
    SupportAffine2 whole_face_value;
    std::vector<SharedCandidateFact> candidates;
    std::vector<SupportPoint3> distinct_body_gradients,positive_ray_keys;
    SourceGeometryClass geometry=SourceGeometryClass::NonzeroOnFace;
    SourceDifferentiability differentiability=SourceDifferentiability::NotProven;
    std::optional<std::array<unsigned,2>> source_negative_positive_cell_sides;
    bool effective=false;std::optional<std::size_t> rule_decision;
    std::vector<SourceExclusion> exclusions;
};
struct SharedPairedCertificate {
    std::size_t overlay_face=0;
    std::array<std::size_t,2> original_surface_cells{};
    std::array<TwoSidedCertificate,2> donor_germs;
    std::array<SharedComponentAddress,2> components;
    std::array<PiecewiseMaterialPointOutcome,2> original_face_contexts,original_body_contexts;
    std::vector<SharedRestrictionProof> restrictions;
    std::vector<SharedPairedSourceEvidence> sources;
    std::optional<LocalRuleSupportRef> rule_support; // New paired C3, not donor C4.
};
enum class SharedFaceRole {Opening,MaterialInterface};
struct SharedFaceAtom {
    std::size_t overlay_face=0,certificate=0;SupportPoint3 seed;
    SharedFaceRole role=SharedFaceRole::Opening;
    std::array<SharedComponentAddress,2> components;
    std::vector<SurfaceTag> tags;
};
struct SharedFaceGroup {
    SharedFaceRole role=SharedFaceRole::Opening;
    std::array<SharedComponentAddress,2> components;
    std::vector<SurfaceTag> tags;std::vector<std::size_t> atoms;
    std::vector<std::size_t> boundary_cycles; // SharedFaceRef::group_cycles().
    std::vector<std::size_t> isolated_boundary_vertices; // Actual overlay vertices.
};
struct SharedBoundaryCycle {std::size_t group=0;std::vector<std::size_t> halfedges;bool inner=false;};
struct SharedClosureFact {
    int dimension=-1;std::size_t overlay_ordinal=0;
    std::array<std::vector<SharedComponentAddress>,2> components;
    std::array<std::vector<std::size_t>,2> donor_incident_surface_cells;
    std::vector<std::pair<SharedComponentAddress,SharedComponentAddress>> independent_contacts;
    std::vector<std::size_t> incident_atoms;
};
struct SharedFaceRequest {
    ExactGridDescriptor grid;GridFaceKey face;
    std::string geometry_version,version;PiecewiseSupportLimits limits;
};
struct SharedFaceData;struct SharedFaceAccess;class SharedFaceGroupRef;class SharedCertificateRef;
class SharedFaceRef {
public:
    const GridFaceKey& face()const noexcept;
    const ExactGridDescriptor& grid()const noexcept;
    const std::string& key()const noexcept;
    const std::array<SharedFaceCellOwner,2>& owners()const noexcept;
    const ChartRecord& atlas()const noexcept;
    const std::vector<SharedC4Origin>& origins()const noexcept;
    const std::vector<SharedOccurrenceCoverage>& occurrence_coverage()const noexcept;
    const std::vector<SharedVertexOrigins>& vertex_origins()const noexcept;
    const std::vector<SharedPairedCertificate>& paired_certificates()const noexcept;
    const std::vector<SharedFaceAtom>& atoms()const noexcept;
    const std::vector<SharedFaceGroup>& groups()const noexcept;
    const std::vector<SharedBoundaryCycle>& group_cycles()const noexcept;
    const std::vector<SharedClosureFact>& edges()const noexcept;
    const std::vector<SharedClosureFact>& vertices()const noexcept;
    const PiecewiseSupportStatistics& statistics()const noexcept;
    bool same_owner(const SharedFaceRef&)const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
    SharedFaceGroupRef group(std::size_t)const;
    SharedCertificateRef certificate(std::size_t)const;
private:
    std::shared_ptr<const SharedFaceData> data_;
    explicit SharedFaceRef(std::shared_ptr<const SharedFaceData> p):data_(std::move(p)){}
    friend struct SharedFaceAccess;friend class SharedFaceGroupRef;friend class SharedCertificateRef;
};
class SharedFaceGroupRef {
public:
    SharedFaceRef owner()const;std::size_t ordinal()const noexcept{return ordinal_;}
    const SharedFaceGroup& record()const noexcept;
private:
    std::shared_ptr<const SharedFaceData> data_;std::size_t ordinal_;
    SharedFaceGroupRef(std::shared_ptr<const SharedFaceData> p,std::size_t n):data_(std::move(p)),ordinal_(n){}
    friend class SharedFaceRef;
};
class SharedCertificateRef {
public:
    SharedFaceRef owner()const;const SharedPairedCertificate& record()const noexcept;
private:
    std::shared_ptr<const SharedFaceData> data_;std::size_t ordinal_;
    SharedCertificateRef(std::shared_ptr<const SharedFaceData> p,std::size_t n):data_(std::move(p)),ordinal_(n){}
    friend class SharedFaceRef;
};
enum class SharedFaceState {Complete,Unresolved,Stopped};
struct SharedFaceOutcome {
    SharedFaceState state=SharedFaceState::Unresolved;std::optional<SharedFaceRef> support;
    AnalysisConsumption consumption;PiecewiseSupportStatistics statistics;std::vector<Diagnostic> diagnostics;
    std::array<double,3> seconds{}; // overlay/coverage, donor+paired proof, group/freeze.
    std::array<AnalysisConsumption,3> phase_consumption;
};
struct SharedFaceQuery {
    SharedFaceState state=SharedFaceState::Unresolved;std::optional<SharedFaceRef> owner;
    bool outside_rectangle=false,boundary=false;int atom_dimension=-1;
    std::vector<std::size_t> atoms,groups,certificates,edges,vertices;
    AnalysisConsumption consumption;PiecewiseSupportStatistics statistics;std::vector<Diagnostic> diagnostics;
};
Result<ExactGridDescriptor> shared_face_grid_with_work(const CartesianGrid3&,AnalysisWork&);
Result<SharedFaceOutcome> build_shared_face_with_work(const CheckedDefinition&,
    const std::array<SharedFaceCellOwner,2>&,const SharedFaceRequest&,AnalysisWork&);
Result<SharedFaceQuery> shared_face_query_with_work(const SharedFaceRef&,const ExactPhysicalPoint&,
    AnalysisWork&,const SharedFaceRef* expected_owner=nullptr);
Result<SharedFaceQuery> shared_face_query_with_work(const SharedFaceGroupRef&,const ExactPhysicalPoint&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
