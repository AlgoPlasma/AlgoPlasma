// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_topology_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
enum class SubblockPurpose { Unspecified,MotherCellAnalysis };
struct SubblockLimits {
    std::size_t cells=65536,fragments=65536,bodies=65536,faces=131072;
    std::size_t occurrences=2097152,members=1048576,queue=1048576;
    std::size_t identity_bytes=16777216;
};
struct SubblockRequest {
    SubblockPurpose purpose=SubblockPurpose::Unspecified;
    std::string source_identity,source_signature;
    /// Declared root-cell context, not a new formal entity or a volume shape.
    /// Empty path means the mother range must equal these exact root bounds.
    FragmentCellScope root;
    std::vector<std::size_t> analysis_path;
    GridCellRange mother; ///< Half-open source cell-index range.
    /// Optional permutation of exactly the selected real source cells.
    std::optional<std::vector<ImplicitCellId>> cell_order;
    SubblockLimits limits;
};
enum class SubblockFaceDisposition { Retained,Internal,OutsideScope };
enum class SubblockSideKind { ParentBody,ScopeOutside,PhysicalExterior };
struct SubblockFaceSide {
    SubblockSideKind kind;
    ImplicitFaceSide original; ///< Never rewrites a real outside-scope side.
    std::optional<std::size_t> body;
};
struct SubblockFaceRecord {
    ImplicitFaceId source;
    GeometricFaceRef geometry; ///< The complete actual source piece.
    FaceRole role;
    ImplicitFaceDirection direction;
    SubblockFaceDisposition disposition;
    std::array<SubblockFaceSide,2> sides;
};
struct SubblockVolumePiece {
    ImplicitFragmentId source;
    ImplicitCellId cell;
    FragmentVolumeRef support;
    /// Facts of this current single-source backend. MaterialId comes from
    /// the actual source rules; these fields are not a future multi-source
    /// contract or a replacement for material classification.
    Sign sign;
    std::size_t local_region;
};
struct SubblockBodyFace {std::size_t face,side;int sigma;};
struct SubblockBodyRecord {
    std::size_t id;
    std::string key; ///< Local key, consumed with the owning aggregation key.
    MaterialId material;
    std::vector<SubblockVolumePiece> pieces;
    std::vector<SubblockBodyFace> boundary_faces;
    std::vector<std::size_t> internal_faces;
};
enum class SubblockOccurrenceKind { EdgeUse,PointUse,PointBranch,CurveEnd,NativeWalkUse,NativeIsolated };
struct SubblockOccurrence {
    SubblockOccurrenceKind kind;
    /// face always indexes the owning source snapshot's faces vector.
    /// source_index: EdgeUse/CurveEnd -> source.edge_uses position;
    /// PointUse/PointBranch -> source.point_uses position;
    /// native kinds -> actual PlannedRelations.walks vector position.
    std::size_t source_index,face;
    SubblockFaceDisposition disposition;
    std::optional<std::size_t> feature,edge_use,point_use,branch,end;
    /// Native original/ancestor/walk/use are container positions in
    /// preparation.original_boundaries, ancestors, walks and uses (or
    /// isolated_points). They are NOT ancestor.source_face or walk.ordinal.
    /// stratum is the actual raw partition's source_stratum/source_point ID.
    /// branch indexes source.point_uses[point_use].branches. CurveEnd.end
    /// indexes the true complete curve.end_occurrences(), not chart ends.
    std::optional<std::size_t> original,ancestor,walk,use,stratum;
    bool auxiliary=false,isolated=false;
    int direction=0;
    /// Source formal use ordinals, not ordinals in this occurrence vector.
    std::vector<std::size_t> edge_targets,point_targets;
    std::vector<std::size_t> restrictions; ///< Actual source restriction IDs.
};
struct SubblockFeatureMapping {
    ImplicitFeatureId source;
    /// Per-occurrence destinations: one disappearing face use never deletes
    /// the feature's other retained occurrences.
    std::vector<std::size_t> retained,internal,outside;
    std::vector<std::size_t> bodies;
};
struct SubblockCellPiece {
    ImplicitCellId source;
    CellPartition partition;
    bool selected;
    /// Actual local region -> full source fragment table ordinal.
    std::vector<std::size_t> regions;
};
struct SubblockCapacityUsed {
    std::size_t cells=0,fragments=0,bodies=0,faces=0,occurrences=0,members=0,queue=0,identity_bytes=0;
};
struct SubblockInput {
    ImplicitTopologySnapshot source;
    FragmentCellScope root;
    std::vector<std::size_t> analysis_path;
    GridCellRange mother;
    std::array<std::string,3> lower,upper;
    SubblockLimits limits;
    std::vector<SubblockCellPiece> cells; ///< Dense tensor order, not formal IDs.
    std::vector<ImplicitCellId> selected_cells; ///< Canonical actual cell order.
    std::vector<std::optional<std::size_t>> source_to_body;
    std::string identity;
};
struct SubblockData {
    std::shared_ptr<const SubblockInput> input;
    std::vector<SubblockBodyRecord> bodies;
    std::vector<SubblockFaceRecord> faces;
    std::vector<SubblockOccurrence> occurrences;
    std::vector<SubblockFeatureMapping> features;
    SubblockCapacityUsed capacity;
    AnalysisConsumption used;
};
struct SubblockAccess;
class SubblockVolumeRef;
class SubblockAggregationRef {
public:
    const std::string& identity_key()const noexcept;
    const ImplicitTopologySnapshot& source()const noexcept;
    const SubblockInput& input()const noexcept;
    const std::vector<SubblockBodyRecord>& bodies()const noexcept;
    const std::vector<SubblockFaceRecord>& faces()const noexcept;
    const std::vector<SubblockOccurrence>& occurrences()const noexcept;
    const std::vector<SubblockFeatureMapping>& features()const noexcept;
    const SubblockCapacityUsed& capacity()const noexcept;
    const AnalysisConsumption& consumption()const noexcept;
    Result<SubblockVolumeRef> volume(std::size_t body)const;
private:
    explicit SubblockAggregationRef(std::shared_ptr<const SubblockData> p):data_(std::move(p)){}
    std::shared_ptr<const SubblockData> data_;
    friend struct SubblockAccess;
};
class SubblockVolumeRef {
public:
    const std::string& aggregation_key()const noexcept;
    std::size_t body_index()const noexcept{return body_;}
    const SubblockBodyRecord& body()const noexcept;
    const SubblockInput& input()const noexcept;
private:
    SubblockVolumeRef(std::shared_ptr<const SubblockData> p,std::size_t body):data_(std::move(p)),body_(body){}
    std::shared_ptr<const SubblockData> data_;
    std::size_t body_;
    friend struct SubblockAccess;
    friend class SubblockAggregationRef;
};
struct SubblockAggregationOutcome {
    std::optional<SubblockAggregationRef> result;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
};
struct SubblockLeafQuery {ImplicitCellId cell;CellPointQuery query;};
struct SubblockPointQuery {
    FragmentPointState state=FragmentPointState::Unresolved;
    Sign sign=Sign::Unresolved;
    bool mother_boundary=false,complete_neighborhood=false;
    std::vector<std::size_t> interior_bodies,closure_bodies;
    std::vector<SubblockLeafQuery> leaves;
    AnalysisConsumption consumption;
    std::vector<Diagnostic> diagnostics;
};
/// Construction and every leaf query consume this same caller work. Neither
/// source construction's historical work nor a new per-leaf budget is charged.
Result<SubblockAggregationOutcome> aggregate_subblock_with_work(
    const ImplicitTopologySnapshot&,const SubblockRequest&,AnalysisWork&);
Result<SubblockPointQuery> subblock_query_with_work(
    const SubblockAggregationRef&,const PhysicalPoint&,AnalysisWork&);
Result<FragmentPointQuery> subblock_volume_query_with_work(
    const SubblockVolumeRef&,const PhysicalPoint&,AnalysisWork&);
struct SubblockAccess {
    static SubblockAggregationRef result(std::shared_ptr<const SubblockData> p){return SubblockAggregationRef(std::move(p));}
    static const SubblockData& get(const SubblockAggregationRef& p){return *p.data_;}
    static const SubblockData& get(const SubblockVolumeRef& p){return *p.data_;}
};
void subblock_check_work(const AnalysisWork&);
Diagnostic subblock_diagnostic(AnalysisWork&,const Diagnostic&);
/// Borrow the actual accepted complex from the source's private variant.
/// Its lifetime is owned by SubblockInput::source, never by a work/builder.
const BoundaryComplex& subblock_source_complex(const ImplicitTopologySnapshot&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
