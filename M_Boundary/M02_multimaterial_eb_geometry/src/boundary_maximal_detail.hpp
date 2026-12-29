// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_star_detail.hpp"
#include "boundary_fragment_query_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
enum class MaximalPlanState {CompleteRelativeInterior,MissingFaceCoverage,NeedJointAtlas,
    NeedBoundaryResolution,NeedGermOrder,NeedUseProof,NeedSelectedFiberClosure,UnsupportedInterior};
enum class MaximalFaceState {Analyzed,NoTargetInterior,MissingStars,NeedJointAtlas,UnsupportedInterior};
struct MaximalIssue {MaximalPlanState state;std::string code;std::optional<std::size_t> face,point;};
struct PlanFaceScope {
    GridFaceKey key;RefinementInventoryRef inventory;std::optional<FaceStarsRef> stars;
    MaximalFaceState state;std::vector<FaceRefinementIssue> reasons;
};
enum class PlanOriginalKind {Face,Atom,Point,Edge,EdgeEvent,WalkUse,IsolatedUse};
/// Indices in expected_inputs and its original vectors; repeated handles have
/// distinct input ordinals. walk is absent for isolated uses, use indexes the
/// actual isolated_points vector in that case.
struct PlanOriginalAddress {
    std::size_t input;PlanOriginalKind kind;std::size_t entity;
    std::optional<std::size_t> ancestor,walk,use;
};
struct PlanScopeRow {std::size_t face,row;};
/// A standalone copy owns its actual original preparation. occurrences are
/// scope-local face/inventory addresses and require the owning MaximalScopeRef.
struct PlanLegacyTransfer {PlanOriginalAddress original;BoundaryCarrier carrier;std::vector<PlanScopeRow> occurrences;BoundaryPreparation owner;};
struct MaximalScopeData;struct MaximalPathData;struct MaximalCurveData;struct MaximalPlanData;
class MaximalBuilder;
class MaximalScopeRef {
public:
    const std::vector<BoundaryPreparation>& expected_inputs()const noexcept;
    const std::vector<PlanFaceScope>& faces()const noexcept;
    /// Owned original obligations only, not a claim of legacy reconciliation.
    const std::vector<PlanLegacyTransfer>& legacy()const noexcept;
private:
    explicit MaximalScopeRef(std::shared_ptr<const MaximalScopeData> p):data_(std::move(p)){}
    std::shared_ptr<const MaximalScopeData> data_;friend class MaximalBuilder;
};
/// Interpreted with the owning curve/plan scope. end is an actual outgoing germ,
/// not a formal endpoint or a global topological identity.
struct PlanEndAddress {std::size_t face,micro;JointArcEnd end;};
struct PlanPointAddress {std::size_t face,point;};
struct PlanPortAddress {std::size_t face,point,port;};
struct PlanVisit {
    std::size_t face,micro;int direction;
    QualifiedArcFragmentRef fragment;FragmentQuerySupportRef query;
};
struct PlanStopOccurrence {PlanEndAddress end;std::size_t point;JointPointRef geometry;};
enum class MaximalCurveTopology {Open,Closed};
struct PlanMicroUseClaim {
    std::size_t visit,backing,source,coverage_piece,occurrence;
    /// In traversal order, not chart lower/upper. Each addresses a genuine
    /// endpoint transport in the owning FaceStarsRef.
    std::array<PlanPortAddress,2> ports;
    int w,p,directed,chart_parity,embedding_direction;bool auxiliary;
};
struct PlanSeamUseStep {
    std::size_t after_visit,point;SeamCertificateRef certificate;
    /// Local claim slots in adjacent visit fibers; pair_ids are indices in
    /// certificate.transport().pairs(), never newly rematched pairs.
    std::vector<std::size_t> next,pair_ids;
};
struct MaximalUseProof {
    std::vector<PlanMicroUseClaim> claims;
    std::vector<PlanSeamUseStep> seams;
    std::vector<PlanPortAddress> start_fiber,end_fiber;
    /// Start fiber -> final fiber. Closed requires identity after one round;
    /// Open requires a complete bijection between its two true stopping ends.
    std::vector<std::size_t> permutation;
};
class MaximalCurvePlanRef {
public:
    const MaximalScopeRef& scope()const noexcept;
    MaximalCurveTopology topology()const noexcept;
    const JointPointRef& anchor()const noexcept;
    const PlanEndAddress& start_germ()const noexcept;
    const std::vector<PlanVisit>& visits()const noexcept;
    /// Open has exactly two stopping occurrences, possibly at the same point.
    /// Closed has none; its anchor and chart limits are not formal endpoints.
    const std::optional<std::array<PlanStopOccurrence,2>>& end_occurrences()const noexcept;
    const MaximalUseProof& use_proof()const noexcept;
private:
    explicit MaximalCurvePlanRef(std::shared_ptr<const MaximalCurveData> p):data_(std::move(p)){}
    std::shared_ptr<const MaximalCurveData> data_;friend class MaximalBuilder;
};
enum class PlanOriginalDisposition {OwnerContext,TargetCurve,TargetPoint,LegacyTransfer,ProvenOutside};
struct PlanClaimAddress {std::size_t curve,claim;};
struct PlanOriginalCoverage {
    PlanOriginalAddress original;PlanOriginalDisposition disposition;
    std::vector<PlanScopeRow> scope_rows;std::vector<PlanClaimAddress> claims;
    std::vector<PlanPointAddress> points;
};
class MaximalPlanRef {
public:
    const MaximalScopeRef& scope()const noexcept;
    const std::vector<MaximalCurvePlanRef>& curves()const noexcept;
    const std::vector<PlanPointAddress>& zero_dimensional()const noexcept;
    const std::vector<PlanOriginalCoverage>& original_coverage()const noexcept;
private:
    explicit MaximalPlanRef(std::shared_ptr<const MaximalPlanData> p):data_(std::move(p)){}
    std::shared_ptr<const MaximalPlanData> data_;friend class MaximalBuilder;
};
struct MaximalPlanOutcome {
    MaximalPlanState state=MaximalPlanState::MissingFaceCoverage;
    std::optional<MaximalScopeRef> scope;
    /// Present only after complete geometry, original occurrence coverage and
    /// use closure. CompleteRelativeInterior does not resolve legacy handoffs.
    std::optional<MaximalPlanRef> plan;
    std::vector<MaximalIssue> issues;
};
JointOperation<MaximalPlanOutcome> plan_maximal_curves_with_work(
    const std::vector<BoundaryPreparation>& expected_inputs,
    const std::vector<FaceStarsRef>& supplied_stars,const JointLimits&,RefinementExecution&,HandoffBuildContext* =nullptr);
/// Pure metered workers, not factories of qualified geometry or physical IB.
struct SelectedFiberMap {std::vector<std::size_t> ports,partner,pair_ids;};
std::optional<SelectedFiberMap> selected_fiber_with_work(const std::vector<UseEndOccurrence>&,
    const std::vector<UsePair>&,const std::array<std::size_t,2>&,RefinementExecution&);
bool identity_permutation_with_work(const std::vector<std::size_t>&,RefinementExecution&);

// Implementation records point down to prior geometry. No scope/path contains
// a curve/plan backlink; proofs may share a path, never own the parent curve.
struct MaximalScopeData {std::vector<BoundaryPreparation> inputs;std::vector<PlanFaceScope> faces;std::vector<PlanLegacyTransfer> legacy;};
struct MaximalPathData {
    MaximalScopeRef scope;MaximalCurveTopology topology;JointPointRef anchor;
    PlanEndAddress start;std::vector<PlanVisit> visits;
    std::optional<std::array<PlanStopOccurrence,2>> ends;
};
struct MaximalCurveData {std::shared_ptr<const MaximalPathData> path;MaximalUseProof proof;};
struct MaximalPlanData {MaximalScopeRef scope;std::vector<MaximalCurvePlanRef> curves;std::vector<PlanPointAddress> zero;std::vector<PlanOriginalCoverage> coverage;};
struct MaximalNeed {MaximalPlanState state;std::string code;std::optional<std::size_t> face,point;};
struct MaximalEndRecord {std::optional<std::size_t> point,germ,partner;bool stop=false;};
struct MaximalFaceWork {
    std::vector<MaximalEndRecord> ends;
    std::vector<std::vector<std::size_t>> coverage_piece;
};
class MaximalBuilder {
public:
    MaximalBuilder(const std::vector<BoundaryPreparation>&,const std::vector<FaceStarsRef>&,JointLimits,RefinementExecution&,HandoffBuildContext* =nullptr);
    MaximalPlanOutcome run();
private:
    const std::vector<BoundaryPreparation>& inputs_;const std::vector<FaceStarsRef>& supplied_;
    JointLimits operation_;RefinementExecution& e_;HandoffBuildContext* handoff_;std::optional<MaximalScopeRef> scope_;
    std::vector<MaximalFaceWork> face_work_;std::vector<PlanPointAddress> zero_;
    std::vector<std::shared_ptr<MaximalPathData>> paths_;
    MaximalScopeRef scope();void validate_face(std::size_t);void build_paths(std::size_t);
    void canonicalize(MaximalPathData&);void sort_paths();
    MaximalUseProof prove_uses(const MaximalPathData&);
    std::vector<PlanOriginalCoverage> prove_original(const std::vector<MaximalCurvePlanRef>&);
    JointLimits limits(const PlanEndAddress&,const PlanEndAddress* =nullptr)const;
    int compare_ends(const PlanEndAddress&,const PlanEndAddress&);
    int preferred_germ(const PlanEndAddress&,const PlanEndAddress&);
    const JointPointRef& point(const PlanEndAddress&)const;
    const PointStarAnalysis& analysis(const PlanEndAddress&)const;
    const UseTransportProofRef& transport(const PlanEndAddress&)const;
    PlanPortAddress port(const PlanEndAddress&,std::size_t source,std::size_t occurrence);
    [[noreturn]]void need(MaximalPlanState,const char*,std::optional<std::size_t> ={},std::optional<std::size_t> ={});
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
