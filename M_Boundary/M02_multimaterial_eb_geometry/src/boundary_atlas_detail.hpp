// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_common_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct HandoffBuildContext;
/// Explicit private units. No defaults and no change to public complex quotas.
struct RefinementLimits {
    std::size_t candidates,charts,restrictions,uses,point_uses,proofs;
};
struct RefinementCapacityUsed {
    std::size_t candidates=0,charts=0,restrictions=0,uses=0,point_uses=0,proofs=0;
};
enum class RefinementCapacity {Candidates,Charts,Restrictions,Uses,PointUses,Proofs};
/// One execution for an entire construction, including every face and failed
/// atlas attempt. Neither the execution nor its work escapes into owned results.
class RefinementExecution {
public:
    RefinementExecution(AnalysisWork&,RefinementLimits);
    RefinementExecution(const RefinementExecution&)=delete;
    RefinementExecution& operator=(const RefinementExecution&)=delete;
    RefinementExecution(RefinementExecution&&)=delete;
    RefinementExecution& operator=(RefinementExecution&&)=delete;
    AnalysisWork& work()const noexcept{return work_;}
    const RefinementLimits& limits()const noexcept{return limits_;}
    const RefinementCapacityUsed& used()const noexcept{return used_;}
    const JointMetrics& metrics()const noexcept{return metrics_;}
    void check()const;
    /// Every actual Failure stops this construction, independently of the
    /// parent's optional resource failure. Typed RefinementNeed is not stored.
    const Diagnostic& retain_failure(const Diagnostic&)const;
    /// Internal builders call this under the entry AnalysisScope bound to work().
    void reserve(RefinementCapacity,std::size_t count=1);
    /// Call check BEFORE launching work. A completed result always contributes
    /// its real metrics before any already-triggered parent failure propagates.
    template<class T>T require(JointOperation<T> result){
        try{auto value=require_joint(std::move(result),metrics_);check();return value;}
        catch(const Failure& e){const auto& first=retain_failure(e.diagnostic);fail(first.code,first.message,first.location);}
    }
    template<class F>auto invoke(F function){
        try{check();return require(function());}
        catch(const Failure& e){const auto& first=retain_failure(e.diagnostic);fail(first.code,first.message,first.location);}
    }
private:
    AnalysisWork& work_;
    const RefinementLimits limits_;
    RefinementCapacityUsed used_;
    mutable std::optional<Diagnostic> failure_;
    JointMetrics metrics_;
};
enum class RefinementInventoryKind {Face,Atom,Point,EdgeEvent,WalkUse,IsolatedUse};
enum class RefinementDisposition {
    RequiredArc,RequiredPoint,InteriorBacking,OwnedHandoff,OtherCarrier,UnsupportedRequired,
    /// Face-only: original owner context. Atom/point/use rows carry its actual
    /// spatial obligations; this is neither exclusion nor proved coverage.
    InventoryOnly
};
/// Index records are consumed with their owning RefinementInventoryRef.
/// Input ordinal is a request occurrence, even when the same handle repeats.
struct RefinementInventoryEntry {
    std::size_t input=0;
    RefinementInventoryKind kind=RefinementInventoryKind::Face;
    RefinementDisposition disposition=RefinementDisposition::OtherCarrier;
    std::optional<std::size_t> face,atom,point,edge_event,original,ancestor,walk,use;
    std::string basis;
};
struct RefinementHandoff {
    std::size_t inventory=0;
    BoundaryCarrier carrier;
};
struct RefinementInventoryData;struct PhysicalFaceAtlasData;struct RefinementSourceArcData;
struct QualifiedArcFragmentData;struct GeometricMicroData;struct FaceRefinementData;
struct AtlasEventLeaf;struct FragmentPointLeaf;struct RefinementAccess;
class RefinementInventoryRef {
public:
    const std::vector<BoundaryPreparation>& inputs()const noexcept;
    const GridFaceKey& face()const noexcept;
    const std::vector<RefinementInventoryEntry>& entries()const noexcept;
    const std::vector<RefinementHandoff>& handoffs()const noexcept;
private:
    explicit RefinementInventoryRef(std::shared_ptr<const RefinementInventoryData> p):data_(std::move(p)){}
    std::shared_ptr<const RefinementInventoryData> data_;friend struct RefinementAccess;
};
class PhysicalFaceAtlasRef {
public:
    std::size_t input_ordinal()const noexcept;
    const FaceAnalysis& analysis()const noexcept;
    const AlgebraicPartition& partition()const noexcept;
    const FaceChart& chart()const noexcept;
    const GridFaceKey& key()const noexcept;
    const std::shared_ptr<const JointSourceContext>& context()const noexcept;
private:
    explicit PhysicalFaceAtlasRef(std::shared_ptr<const PhysicalFaceAtlasData> p):data_(std::move(p)){}
    std::shared_ptr<const PhysicalFaceAtlasData> data_;friend struct RefinementAccess;
};
enum class RefinementSourceKind {BoundaryAtom,InteriorBacking,AtlasStratum};
struct RefinementUseOccurrence {
    std::size_t input,original,ancestor,walk,use;
    OriginalBoundaryRef owner;
    int direction;
    /// Isolated: walk is unused (0), use indexes ancestor.isolated_points.
    /// Otherwise walk/use index ancestor.walks[walk].uses[use].
    bool isolated=false;
};
/// Factory-qualified original geometry; contains no newly generated point table.
class RefinementSourceArcRef {
public:
    RefinementSourceKind kind()const noexcept;
    std::size_t input_ordinal()const noexcept;
    const BoundaryAtomRef* atom()const noexcept;
    const OriginalBoundaryRef* original_boundary()const noexcept;
    const AlgebraicPartition& partition()const noexcept;
    std::size_t stratum()const noexcept;
    const FaceChart& chart()const noexcept;
    const JointArcSupport& support()const noexcept;
    int parameter_axis()const noexcept;
    int embedding_direction()const noexcept;
    const std::vector<RefinementUseOccurrence>& occurrences()const noexcept;
    const std::shared_ptr<const JointSourceContext>& context()const noexcept;
private:
    explicit RefinementSourceArcRef(std::shared_ptr<const RefinementSourceArcData> p):data_(std::move(p)){}
    std::shared_ptr<const RefinementSourceArcData> data_;friend struct RefinementAccess;
};
enum class FragmentProofKind {WholeSource,Split,Transport,NativeOverlap};
/// Both domains increase in their own physical parameter; direction -1 pairs
/// chart lower with original upper. Endpoints and encoding use CURRENT chart
/// order. A retained physical JointPointRef may itself use another chart.
class QualifiedArcFragmentRef {
public:
    const RefinementSourceArcRef& source()const noexcept;
    const FaceChart& chart()const noexcept;
    const JointArcSupport& support()const noexcept;
    const std::array<JointPointRef,2>& endpoints()const noexcept;
    const std::array<BoundaryCoordinate,2>& original_domain()const noexcept;
    const std::array<BoundaryCoordinate,2>& chart_domain()const noexcept;
    int parameter_direction()const noexcept;
    FragmentProofKind proof_kind()const noexcept;
    const QualifiedArcFragmentRef* parent()const noexcept;
    const JointArcTransport* transport()const noexcept;
private:
    explicit QualifiedArcFragmentRef(std::shared_ptr<const QualifiedArcFragmentData> p):data_(std::move(p)){}
    std::shared_ptr<const QualifiedArcFragmentData> data_;friend struct RefinementAccess;
};
struct RefinementBacking {
    std::size_t source_ordinal;
    QualifiedArcFragmentRef fragment;
    JointArcSupport overlap; ///< Actual native full overlap, not a copied input.
    /// Increasing atlas parameter relative to increasing ORIGINAL source
    /// parameter; equals fragment.parameter_direction(), not chart-to-chart.
    int parameter_direction;
};
class GeometricMicroRef {
public:
    const QualifiedArcFragmentRef& atlas_fragment()const noexcept;
    const std::vector<RefinementBacking>& backings()const noexcept;
    bool active()const noexcept;
private:
    explicit GeometricMicroRef(std::shared_ptr<const GeometricMicroData> p):data_(std::move(p)){}
    std::shared_ptr<const GeometricMicroData> data_;friend struct RefinementAccess;
};
struct RefinementPointRecord {
    JointPointRef point;
    std::optional<std::size_t> atlas_event; ///< Actual atlas point stratum, if any.
    std::vector<std::size_t> inventory; ///< Every mapped original point occurrence.
};
struct RefinementSourceCoverage {
    RefinementSourceArcRef source;
    std::vector<QualifiedArcFragmentRef> pieces;
    std::vector<std::size_t> micros;
    std::vector<JointPointRef> cuts;
};
class FaceRefinementRef {
public:
    const RefinementInventoryRef& inventory()const noexcept;
    const PhysicalFaceAtlasRef& atlas()const noexcept;
    const std::vector<RefinementSourceArcRef>& sources()const noexcept;
    const std::vector<RefinementPointRecord>& points()const noexcept;
    const std::vector<GeometricMicroRef>& micros()const noexcept;
    const std::vector<RefinementSourceCoverage>& coverage()const noexcept;
private:
    explicit FaceRefinementRef(std::shared_ptr<const FaceRefinementData> p):data_(std::move(p)){}
    std::shared_ptr<const FaceRefinementData> data_;friend struct RefinementAccess;
};
enum class FaceRefinementState {
    CompleteInteriorRefinement,NeedJointAtlas,NeedsSubdivision,UnsupportedCoverage
};
struct FaceRefinementIssue {
    std::string code;
    std::optional<std::size_t> inventory;
    std::vector<Diagnostic> diagnostics;
};
struct FaceRefinementOutcome {
    FaceRefinementState state=FaceRefinementState::NeedJointAtlas;
    std::optional<RefinementInventoryRef> inventory;
    /// Present only for the complete specified relative-interior scope.
    /// Boundary OwnedHandoffs remain explicit obligations, never solved here.
    std::optional<FaceRefinementRef> refinement;
    std::vector<FaceRefinementIssue> issues;
};
JointOperation<FaceRefinementOutcome> refine_face_boundaries_with_work(
    const std::vector<BoundaryPreparation>&,const GridFaceKey&,
    const JointLimits&,RefinementExecution&,HandoffBuildContext* =nullptr);

/// Shared exact point conversion; the existing AtlasBuilder adapter delegates.
AlgebraicPointSupport point_in_chart_with_work(const JointPointRef&,const FaceChart&,
    const JointLimits&,RefinementExecution&);

/// Narrow read-only provenance dispatch used by existing joint geometry APIs.
JointGeometryView atlas_leaf_geometry(const AtlasEventLeaf&);
JointGeometryView fragment_leaf_geometry(const FragmentPointLeaf&);
std::string atlas_leaf_description(const AtlasEventLeaf&);
std::string fragment_leaf_description(const FragmentPointLeaf&);

// Private implementation records. Only the builders below create qualified
// handles. No record contains an execution, native object, or result back-link.
struct RefinementInventoryData {
    std::vector<BoundaryPreparation> inputs;GridFaceKey face;
    std::vector<RefinementInventoryEntry> entries;std::vector<RefinementHandoff> handoffs;
};
struct PhysicalFaceAtlasData {
    std::size_t input;FaceAnalysis analysis;AlgebraicPartition partition;
    FaceChart chart;std::shared_ptr<const JointSourceContext> context;
};
struct RefinementSourceArcData {
    RefinementSourceKind kind;std::size_t input;
    std::optional<BoundaryAtomRef> atom;std::optional<OriginalBoundaryRef> original;
    AlgebraicPartition partition;std::size_t stratum;FaceChart chart;
    std::shared_ptr<const JointArcSupport> support;int axis,embedding;
    std::vector<RefinementUseOccurrence> occurrences;
    std::shared_ptr<const JointSourceContext> context;
    std::optional<PhysicalArcBinding> binding;std::optional<PhysicalFaceAtlasRef> atlas;
};
struct QualifiedArcFragmentData {
    RefinementSourceArcRef source;FaceChart chart;std::shared_ptr<const JointArcSupport> support;
    std::array<JointPointRef,2> endpoints;
    std::array<BoundaryCoordinate,2> original_domain,chart_domain;int direction;
    FragmentProofKind kind;std::optional<QualifiedArcFragmentRef> parent;
    std::shared_ptr<const JointArcTransport> transport;
};
struct GeometricMicroData {QualifiedArcFragmentRef atlas_fragment;std::vector<RefinementBacking> backings;bool active;};
struct FaceRefinementData {
    RefinementInventoryRef inventory;PhysicalFaceAtlasRef atlas;
    std::vector<RefinementSourceArcRef> sources;std::vector<RefinementPointRecord> points;
    std::vector<GeometricMicroRef> micros;std::vector<RefinementSourceCoverage> coverage;
};
class AtlasBuilder;
struct AtlasEventLeaf {
    const PhysicalFaceAtlasRef atlas;const std::size_t stratum;
private:
    AtlasEventLeaf(PhysicalFaceAtlasRef a,std::size_t s):atlas(std::move(a)),stratum(s){}
    friend class AtlasBuilder;
};
struct FragmentPointLeaf {
    const std::variant<RefinementSourceArcRef,QualifiedArcFragmentRef> origin;
    const AlgebraicPointSupport point;const FaceChart chart;
private:
    FragmentPointLeaf(std::variant<RefinementSourceArcRef,QualifiedArcFragmentRef> s,
        AlgebraicPointSupport p,FaceChart c):origin(std::move(s)),point(std::move(p)),chart(std::move(c)){}
    friend class AtlasBuilder;
    friend class FragmentQueryBuilder;
};
struct RefinementAccess {
    static const RefinementInventoryData& get(const RefinementInventoryRef& p){return *p.data_;}
    static const PhysicalFaceAtlasData& get(const PhysicalFaceAtlasRef& p){return *p.data_;}
    static const RefinementSourceArcData& get(const RefinementSourceArcRef& p){return *p.data_;}
    static const QualifiedArcFragmentData& get(const QualifiedArcFragmentRef& p){return *p.data_;}
    static const GeometricMicroData& get(const GeometricMicroRef& p){return *p.data_;}
private:
    static RefinementInventoryRef inventory(std::shared_ptr<const RefinementInventoryData> p){return RefinementInventoryRef(std::move(p));}
    static PhysicalFaceAtlasRef atlas(std::shared_ptr<const PhysicalFaceAtlasData> p){return PhysicalFaceAtlasRef(std::move(p));}
    static RefinementSourceArcRef source(std::shared_ptr<const RefinementSourceArcData> p){return RefinementSourceArcRef(std::move(p));}
    static QualifiedArcFragmentRef fragment(std::shared_ptr<const QualifiedArcFragmentData> p){return QualifiedArcFragmentRef(std::move(p));}
    static GeometricMicroRef micro(std::shared_ptr<const GeometricMicroData> p){return GeometricMicroRef(std::move(p));}
    static FaceRefinementRef face(std::shared_ptr<const FaceRefinementData> p){return FaceRefinementRef(std::move(p));}
    friend class AtlasBuilder;
};
struct RefinementNeed {FaceRefinementState state;std::string code;std::optional<std::size_t> inventory;};
/// Every ordinal refers to the same supplied immutable snapshot, not to an
/// intermediate result. Parameter is original finite decimal in current chart
/// u (nonvertical) or v (vertical). Only strict active-micro interiors qualify.
struct ActualMicroCut {std::size_t micro;std::string parameter;};
/// Production refinement, not an arbitrary Data factory. Splits all backing
/// geometry and rebuilds strict original-source coverage under the same ledger.
/// Empty requests return the same ref after the execution gate, with no work.
/// Failure publishes no ref; old inventory/0D roles are never manufactured.
JointOperation<FaceRefinementRef> refine_auxiliary_cuts_with_work(
    const FaceRefinementRef&,const std::vector<ActualMicroCut>&,
    const JointLimits&,RefinementExecution&);
class AtlasBuilder {
public:
    AtlasBuilder(const std::vector<BoundaryPreparation>&,const GridFaceKey&,JointLimits,RefinementExecution&,HandoffBuildContext* =nullptr);
    FaceRefinementOutcome run();
    FaceRefinementRef auxiliary(const FaceRefinementRef&,const std::vector<ActualMicroCut>&);
private:
    const std::vector<BoundaryPreparation>& inputs_;GridFaceKey face_;JointLimits operation_,active_;
    RefinementExecution& execution_;HandoffBuildContext* handoff_;std::optional<RefinementInventoryRef> inventory_;
    std::vector<std::size_t> required_arcs_,required_points_,required_backings_;
    std::vector<FaceRefinementIssue> issues_;
    std::vector<RefinementPointRecord> points_;
    void inspect();
    std::vector<PhysicalFaceAtlasRef> candidates();
    FaceRefinementRef attempt(const PhysicalFaceAtlasRef&);
    RefinementSourceArcRef original_source(std::size_t,const PhysicalFaceAtlasRef&);
    RefinementSourceArcRef backing_source(std::size_t,const PhysicalFaceAtlasRef&);
    RefinementSourceArcRef atlas_source(const PhysicalFaceAtlasRef&,std::size_t);
    JointPointRef atlas_point(const PhysicalFaceAtlasRef&,std::size_t);
    JointPointRef associated_point(std::variant<RefinementSourceArcRef,QualifiedArcFragmentRef>,
        const AlgebraicPointSupport&,const FaceChart&);
    AlgebraicPointSupport encoding(const JointPointRef&,const FaceChart&);
    std::size_t point_class(const JointPointRef&,const FaceChart&,std::optional<std::size_t> =std::nullopt);
    void point_origin(std::size_t,std::size_t);
    QualifiedArcFragmentRef whole(const RefinementSourceArcRef&);
    QualifiedArcFragmentRef fragment(const RefinementSourceArcRef&,const FaceChart&,
        std::shared_ptr<const JointArcSupport>,std::array<JointPointRef,2>,int,
        FragmentProofKind,std::optional<QualifiedArcFragmentRef> =std::nullopt,
        std::shared_ptr<const JointArcTransport> =nullptr);
    std::vector<QualifiedArcFragmentRef> split(const QualifiedArcFragmentRef&,const JointPointRef&);
    std::vector<QualifiedArcFragmentRef> canonical(const QualifiedArcFragmentRef&,const FaceChart&);
    JointLimits limits(const RefinementSourceArcRef&)const;
    void proof();void candidate();
    void copy_point(const AlgebraicPointSupport&);void copy_arc(const JointArcSupport&);
    [[noreturn]] void need(const char*,FaceRefinementState,std::optional<std::size_t> =std::nullopt);
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
