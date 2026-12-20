// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_side_binding_detail.hpp"
#include "boundary_star_detail.hpp"
#include <map>
namespace algoplasma::geometry::implicit::detail {
enum class HandoffOriginalKind {Face,Point,Atom,Edge,EdgeEvent,WalkUse,IsolatedUse};
struct HandoffOriginalAddress {
    std::size_t input;HandoffOriginalKind kind;std::size_t entity;
    std::optional<std::size_t> ancestor,walk,use;
};
struct HandoffOriginalRow {HandoffOriginalAddress address;std::optional<BoundaryCarrier> carrier;};
struct HandoffPointOccurrence {std::size_t input,point;};
struct HandoffEdgeOccurrence {std::size_t input,edge;};
struct HandoffAtomEnd {std::size_t input,atom,end;};
struct HandoffPointClass {
    BoundaryCarrier carrier;std::array<BoundaryCoordinate,3> coordinates;
    std::vector<HandoffPointOccurrence> origins;
    std::vector<GridFaceKey> incident_faces;
    std::vector<HandoffEdgeOccurrence> incident_edges;
    std::vector<HandoffAtomEnd> ends;
    std::vector<EventEquality> equalities;
    bool grid_vertex=false,original_edge_root=false;
};
struct HandoffLedgerData;
class HandoffLedgerRef {
public:
    const std::vector<BoundaryPreparation>& inputs()const noexcept;
    const std::vector<HandoffOriginalRow>& original()const noexcept;
    const std::vector<HandoffPointClass>& points()const noexcept;
    const std::vector<SideArcBindingRef>& sides()const noexcept;
private:
    explicit HandoffLedgerRef(std::shared_ptr<const HandoffLedgerData> p):data_(std::move(p)){}
    std::shared_ptr<const HandoffLedgerData> data_;
    friend struct HandoffBuildContext;
    friend struct HandoffAccess;
};
struct HandoffLedgerData {
    std::vector<BoundaryPreparation> inputs;std::vector<HandoffOriginalRow> original;
    std::vector<HandoffPointClass> points;std::vector<SideArcBindingRef> sides;
    std::vector<std::optional<std::size_t>> side_by_atom;
};
struct HandoffAccess {static const HandoffLedgerData& get(const HandoffLedgerRef& p){return *p.data_;}};
struct NeighborPieceAddress {std::size_t micro,backing;};
/// Candidate addresses always refer to factory-produced geometry. Validation
/// checks the whole source and all occurrences before issuing an owning proof.
struct NeighborArcCandidate {
    FaceStarGeometryRef geometry;
    std::size_t source;
    std::vector<NeighborPieceAddress> pieces;
    std::vector<std::size_t> occurrences;
};
struct NeighborArcEnd {
    std::size_t point;
    PointStarRef geometry;
    UseTransportProofRef transport;
    std::vector<std::size_t> ports;
    std::array<CoordinateProof,3> source_to_point;
};
struct NeighborArcData {
    BoundaryPreparation owner;
    FaceStarGeometryRef geometry;
    std::size_t source;
    BoundaryAtomRef atom;
    GridFaceKey face;
    std::array<BoundaryCoordinate,2> domain;
    std::vector<NeighborPieceAddress> pieces;
    std::vector<std::size_t> occurrences;
    std::array<NeighborArcEnd,2> ends;
};
class NeighborArcRef {
public:
    const NeighborArcData& get()const noexcept{return *data_;}
private:
    explicit NeighborArcRef(std::shared_ptr<const NeighborArcData> p):data_(std::move(p)){}
    std::shared_ptr<const NeighborArcData> data_;
    friend NeighborArcRef certify_neighbor_arc_with_work(HandoffBuildContext&,const NeighborArcCandidate&);
};
struct NeighborRegistry {
    std::vector<NeighborArcRef> arcs;
    std::vector<std::optional<std::size_t>> by_atom;
};
struct NeighborEndBinding {
    NeighborArcRef arc;
    std::size_t end;
    std::array<CoordinateProof,3> point_to_neighbor;
};
/// Direct indices into the original preparation. Raw uses retain their
/// occurrence positions in the complete, immutable handoff ledger.
struct FaceSourceRows {
    std::size_t canonical=0;
    std::vector<std::size_t> faces,atoms,points,events,uses;
};
struct FaceSourceLess {
    bool operator()(const GridFaceKey& a,const GridFaceKey& b)const {
        charge_node();
        return a<b;
    }
};
using FaceSourceIndex=std::map<GridFaceKey,FaceSourceRows,FaceSourceLess>;
/// Construction-only references. Neither this context nor a comparator is
/// stored in immutable certificates. All stages use builder.roots/work.
struct HandoffBuildContext {
    ComplexBuilder& builder;RefinementExecution& execution;
    std::optional<HandoffLedgerRef> ledger;
    std::optional<NeighborRegistry> neighbors;
    std::optional<FaceSourceIndex> face_sources;
    void index_face_sources(const std::vector<BoundaryPreparation>&);
    bool mixed_membership_ready=false;std::vector<bool> mixed_membership;
    HandoffBuildContext(ComplexBuilder&,RefinementExecution&);
    ~HandoffBuildContext();
    HandoffBuildContext(const HandoffBuildContext&)=delete;
    HandoffBuildContext& operator=(const HandoffBuildContext&)=delete;
    void collect();
    /// No resource, queue, or native launch precedes this capability check.
    void require_execution(RefinementExecution&,const std::vector<BoundaryPreparation>&)const;
    bool legacy_face_atom(const BoundaryPreparation&,const BoundaryAtomRef&)const;
    std::optional<std::size_t> point_class(const JointPointRef&);
};
/// Workers run under the caller's AnalysisScope and use its exact comparator.
std::vector<NeighborArcCandidate> neighbor_arc_candidates_with_work(
    HandoffBuildContext&,const FaceStarGeometryRef&);
NeighborArcRef certify_neighbor_arc_with_work(HandoffBuildContext&,const NeighborArcCandidate&);
void collect_neighbor_arcs_with_work(HandoffBuildContext&,const std::vector<FaceStarGeometryRef>&);
NeighborEndBinding bind_neighbor_end_with_work(HandoffBuildContext&,const PointStarRef&,
    const BoundaryAtomRef&,std::size_t,const NeighborArcRef&);
struct HandoffBranchAudit {
    HandoffAtomEnd end;
    BoundaryAtomRef atom;
    bool target;
    /// Actual raw walk occurrences for this endpoint. Non-A1 B1 boundaries
    /// retain their actual atom/region support instead of invented A1 walks.
    std::vector<HandoffOriginalAddress> occurrences;
    std::vector<std::size_t> ports;
    std::optional<std::size_t> side_binding;
    std::optional<NeighborEndBinding> neighbor=std::nullopt;
};
struct NeighborPublishedUse {
    std::size_t occurrence,plan_curve,visit,claim;
    FaceBoundaryUse use;
};
struct NeighborPublishedPiece {
    NeighborPieceAddress source;
    std::size_t chart_backing;
    BoundaryRestriction restriction;
    std::vector<NeighborPublishedUse> uses;
};
struct NeighborPublishedEnd {
    std::size_t source_end,curve_end;
    ChartEnd chart_end;
    BoundaryRestriction restriction;
    BoundaryVertexRef vertex;
    std::array<CoordinateProof,3> point_to_vertex;
};
struct NeighborConsumerAddress {GridFaceKey face;std::size_t point,end;};
/// Final actual publication evidence owns restrictions/uses, but the earlier
/// arc proof never points back here or to certified FaceStars. No owner cycle.
struct NeighborPublicationData {
    NeighborArcRef arc;
    std::vector<NeighborConsumerAddress> consumers;
    std::vector<NeighborPublishedPiece> pieces;
    std::vector<NeighborPublishedEnd> ends;
};
void validate_neighbor_publication_with_work(ComplexBuilder&);
struct BoundaryEndCertificateData {
    HandoffLedgerRef ledger;PointStarRef star;UseTransportProofRef transport;
    std::size_t point_class;
    std::array<CoordinateProof,3> coordinates;
    /// Actual target ports retain their full raw owner fans; unqualified raw
    /// request-edge branches are not silently projected into the target plane.
    std::vector<std::size_t> target_ports;
    std::vector<HandoffBranchAudit> branches;
    std::vector<HandoffOriginalAddress> isolated;
    /// This factory proves only genuine stopping points. False is never an
    /// implicit continuation permit; Seam certification remains independent.
    bool semantic_stop=false;
};
class BoundaryEndCertificateRef {
public:
    const BoundaryEndCertificateData& get()const noexcept{return *data_;}
private:
    explicit BoundaryEndCertificateRef(std::shared_ptr<const BoundaryEndCertificateData> p):data_(std::move(p)){}
    std::shared_ptr<const BoundaryEndCertificateData> data_;
    friend BoundaryEndCertificateRef certify_boundary_end_with_work(HandoffBuildContext&,const PointStarRef&,const UseTransportProofRef&);
};
BoundaryEndCertificateRef certify_boundary_end_with_work(HandoffBuildContext&,const PointStarRef&,const UseTransportProofRef&);
/// Actual mixed point/fan ownership, never an ordinal-range test.
bool handoff_point_use_owner(ComplexBuilder&,const BoundaryVertexRef&);
bool mixed_handoff_use_with_work(HandoffBuildContext&,const FaceBoundaryUse&);
struct HandoffFanOccurrence {std::size_t raw_occurrence;FacePointBranch branch;};
struct ProductRootFanData;
struct HandoffFanCertificateData {
    std::size_t public_use;GeometricFaceRef face;BoundaryVertexRef vertex;
    std::optional<RawSelectedFanRef> raw;
    std::optional<PlanarPartition> ordinary;
    std::size_t fan,component;
    std::vector<HandoffFanOccurrence> occurrences;
    std::vector<HandoffAtomEnd> ordinary_ends;
    std::vector<std::size_t> nonincident; ///< Complete raw occurrence rows with no incident native branch.
    std::shared_ptr<const ProductRootFanData> product_root;
};
void certify_handoff_point_use_with_work(ComplexBuilder&,const GeometricFaceRef&,
    const BoundaryVertexRef&,const std::vector<FacePointBranch>&,std::size_t public_use);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
