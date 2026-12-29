// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_atlas_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
class BoundaryEndCertificateRef;
struct StarIssue {std::string code;std::optional<std::size_t> item;};
enum class LocalPointKind {AtlasEvent,ArcInterior};
enum class PointDomain {Interior,BoundaryHandoff};
struct LocalPointAddress {LocalPointKind kind;std::optional<std::size_t> event,point_stratum,arc;};
struct RawFanBranch {std::size_t arc;int direction;};
struct RawFanSector {std::optional<std::size_t> face;bool selected=false;std::optional<std::size_t> fan;};
struct RawFanOccurrence {
    /// isolated=true: walk/direction are inapplicable (stored as zero only);
    /// use indexes ancestor.isolated_points. Otherwise it indexes walk.uses.
    std::size_t ancestor,walk,use,source_face,stratum;int direction;
    bool isolated,interior_backing;
};
/// left/right are sector occurrence slots; occurrences index occurrences().
struct RawFanBridge {std::size_t branch,left,right;std::array<std::size_t,2> occurrences;};
struct RawFanData;struct StarGeometryData;struct UseTransportData;struct SeamData;struct FaceStarsData;struct StarsAccess;
class RawSelectedFanRef {
public:
    const AlgebraicPartition& partition()const noexcept;
    const OriginalBoundaryRef* original()const noexcept;
    const StratifiedSelection* selection()const noexcept;
    const PlanarAreaSupport* area()const noexcept;
    std::size_t component()const noexcept;
    const AlgebraicPointSupport& point()const noexcept;
    const LocalPointAddress& location()const noexcept;
    bool request_interior()const noexcept;
    bool selected_point()const noexcept;
    const std::optional<std::size_t>& isolated_face()const noexcept;
    const std::vector<RawFanBranch>& branches()const noexcept;
    const std::vector<RawFanSector>& sectors()const noexcept;
    const std::vector<RawFanOccurrence>& occurrences()const noexcept;
    const std::vector<RawFanBridge>& bridges()const noexcept;
    const std::vector<std::size_t>& isolated_occurrences()const noexcept;
    std::size_t fan_count()const noexcept;
private:
    explicit RawSelectedFanRef(std::shared_ptr<const RawFanData> p):data_(std::move(p)){}
    std::shared_ptr<const RawFanData> data_;friend struct StarsAccess;
};
struct RawFanOutcome {std::optional<RawSelectedFanRef> fan;std::vector<StarIssue> issues;};
/// Pure local point encoding is validated against the actual raw partition.
/// These independent raw entries own genuine selection/area or OriginalBoundary
/// data; neither confers a physical target-plane claim.
JointOperation<RawFanOutcome> analyze_selected_fan_with_work(const AlgebraicPartition&,
    const StratifiedSelection&,const PlanarAreaSupport&,const AlgebraicPointSupport&,
    const JointLimits&,RefinementExecution&);
JointOperation<RawFanOutcome> analyze_selected_fan_with_work(const OriginalBoundaryRef&,
    const AlgebraicPointSupport&,const JointLimits&,RefinementExecution&);
struct GeometricGerm {std::size_t micro;JointArcEnd end;bool active;};
struct StarSector {std::size_t cyclic_slot;std::optional<std::size_t> face;};
class PointStarRef {
public:
    const FaceRefinementRef& refinement()const noexcept;
    std::size_t point_index()const noexcept;
    const JointPointRef& point()const noexcept;
    const LocalPointAddress& location()const noexcept;
    const std::vector<GeometricGerm>& germs()const noexcept;
    const std::vector<StarSector>& sectors()const noexcept;
    const std::optional<std::size_t>& isolated_face()const noexcept;
    std::size_t active_germs()const noexcept;
private:
    explicit PointStarRef(std::shared_ptr<const StarGeometryData> p):data_(std::move(p)){}
    std::shared_ptr<const StarGeometryData> data_;friend struct StarsAccess;
};
struct UseEndOccurrence {
    std::size_t germ,source,occurrence,raw_fan,raw_branch,raw_occurrence,raw_sector;
    std::size_t fan;
    /// p: increasing current atlas parameter relative to increasing original
    /// source parameter; q=outgoing=w*p*g. chart_parity is det(e_u,e_v,e_n)
    /// in physical xyz for source.chart(), not a source-to-atlas 2D permutation.
    /// embedding_direction is the actual original owner orientation, distinct
    /// from both parameter transport and physical chart parity.
    int w,p,g,outgoing,chart_parity,embedding_direction;
    bool auxiliary;
};
struct UsePair {std::size_t first,second;};
enum class UseContinuationState {NotApplicable,Certified,Unresolved};
/// point is the original P2a point-class index; port indexes that point's
/// UseTransportProofRef.ports(), never a global or source occurrence ID.
struct StarPortAddress {std::size_t point,port;};
struct SourceOccurrenceAudit {
    std::size_t inventory;
    std::vector<StarPortAddress> ports;
    std::string disposition;
};
class UseTransportProofRef {
public:
    const PointStarRef& star()const noexcept;
    const std::vector<RawSelectedFanRef>& raw_fans()const noexcept;
    const std::vector<UseEndOccurrence>& ports()const noexcept;
    const std::vector<UsePair>& pairs()const noexcept;
    const std::vector<SourceOccurrenceAudit>& audit()const noexcept;
    /// Target-end inventory, bidirectional association and required raw fan
    /// mapping only. Continuation requires the separate Certified state.
    bool complete()const noexcept;
    UseContinuationState continuation_state()const noexcept;
    const std::vector<StarIssue>& issues()const noexcept;
private:
    explicit UseTransportProofRef(std::shared_ptr<const UseTransportData> p):data_(std::move(p)){}
    std::shared_ptr<const UseTransportData> data_;friend struct StarsAccess;
};
/// Internal plain worker: caller binds execution.work() via AnalysisScope
/// (the entry star_operation does this); no separate budget or numeric scope.
/// Pure matching on already-qualified target-port values. raw_fan is the
/// caller-qualified (input occurrence, original owner/component) slot, not a
/// newly asserted physical provenance. Non-target raw IB never enters this list.
struct TargetPortPairing {
    UseContinuationState state=UseContinuationState::Unresolved;
    std::vector<UsePair> pairs;
    std::vector<StarIssue> issues;
};
TargetPortPairing pair_target_ports_with_work(const std::vector<UseEndOccurrence>&,
    RefinementExecution&);
/// Internal plain worker under the caller's bound AnalysisScope.
/// Merge proved occurrence facts; a local nonincident observation is neutral.
/// Both records index the same prior inventory row. Conflicting proved scopes
/// or roles fail, rather than choosing a precedence that hides the conflict.
void merge_star_audit_with_work(SourceOccurrenceAudit&,const SourceOccurrenceAudit&,
    RefinementExecution&);
enum class JunctionDecision {Mandatory,CertifiedSeam,Unresolved};
class SeamCertificateRef {
public:
    const PointStarRef& star()const noexcept;
    const UseTransportProofRef& transport()const noexcept;
    const JointRegularityProof& regularity()const noexcept;
    const std::array<std::size_t,2>& germs()const noexcept;
private:
    explicit SeamCertificateRef(std::shared_ptr<const SeamData> p):data_(std::move(p)){}
    std::shared_ptr<const SeamData> data_;friend struct StarsAccess;
};
struct PointRoles {bool active_germs=false,active_zero_dimensional=false,auxiliary_isolated=false;};
struct PointStarAnalysis {
    FaceRefinementRef refinement;std::size_t point_index;
    PointDomain domain;PointRoles roles;
    std::optional<LocalPointAddress> location;
    std::optional<PointStarRef> geometry;
    std::optional<UseTransportProofRef> transport;
    std::optional<JunctionDecision> decision;
    std::optional<SeamCertificateRef> seam;
    std::vector<StarIssue> issues;
    std::shared_ptr<const BoundaryEndCertificateRef> handoff;
};
struct BoundaryStarObligation {std::size_t inventory;std::optional<std::size_t> point;};
class FaceStarsRef {
public:
    const FaceRefinementRef& refinement()const noexcept;
    const std::vector<PointStarAnalysis>& points()const noexcept;
    const std::vector<BoundaryStarObligation>& boundary_obligations()const noexcept;
    const std::vector<SourceOccurrenceAudit>& inventory()const noexcept;
private:
    explicit FaceStarsRef(std::shared_ptr<const FaceStarsData> p):data_(std::move(p)){}
    std::shared_ptr<const FaceStarsData> data_;friend struct StarsAccess;
};
/// Geometry and complete local transport only. This distinct handle grants no
/// boundary-stop or maximal-plan permission and never converts to FaceStarsRef.
class FaceStarGeometryRef {
public:
    const FaceRefinementRef& refinement()const noexcept;
    const std::vector<PointStarAnalysis>& points()const noexcept;
    const std::vector<SourceOccurrenceAudit>& inventory()const noexcept;
private:
    explicit FaceStarGeometryRef(std::shared_ptr<const FaceStarsData> p):data_(std::move(p)){}
    std::shared_ptr<const FaceStarsData> data_;friend struct StarsAccess;
};
struct FaceStarGeometryOutcome {
    std::optional<FaceStarGeometryRef> geometry;
    bool interior_geometry_complete=false,all_interior_decisions_resolved=false;
    std::vector<StarIssue> issues;
};
struct FaceStarsOutcome {
    std::optional<FaceStarsRef> stars;
    bool interior_geometry_complete=false,all_interior_decisions_resolved=false;
    std::vector<StarIssue> issues;
};
JointOperation<FaceStarsOutcome> analyze_face_stars_with_work(
    const FaceRefinementRef&,const JointLimits&,RefinementExecution&,HandoffBuildContext* =nullptr);
JointOperation<FaceStarGeometryOutcome> prepare_face_star_geometry_with_work(
    const FaceRefinementRef&,const JointLimits&,RefinementExecution&,HandoffBuildContext&);
/// Requires the complete construction-wide neighbour registry. Only this
/// transition may turn the staged geometry into certified boundary stars.
JointOperation<FaceStarsOutcome> certify_face_star_boundaries_with_work(
    const FaceStarGeometryRef&,RefinementExecution&,HandoffBuildContext&);

// G.T workers return plain owning results. Only actual opaque G.B results pass
// through execution.invoke; their already-aggregated deltas are never re-added.
template<class T,class F,class Prelaunch>JointOperation<T> star_operation_checked(RefinementExecution& execution,F function,Prelaunch prelaunch){
    auto& work=execution.work();const auto before=work.used;const auto metrics=execution.metrics();JointOperation<T> out;
    try{execution.check();prelaunch();AnalysisScope scope(work);out.value=function();}
    catch(const Failure& e){out.diagnostics.push_back(execution.retain_failure(e.diagnostic));}
    catch(const std::exception& e){out.diagnostics.push_back(execution.retain_failure({"STAR_EXCEPTION",e.what(),"face stars"}));}
    out.consumption=difference(work.used,before);out.native_calls=execution.metrics().native-metrics.native;out.reconstructions=execution.metrics().reconstructions-metrics.reconstructions;return out;
}
template<class T,class F>JointOperation<T> star_operation(RefinementExecution& execution,F function){
    return star_operation_checked<T>(execution,function,[]{});
}
struct RawFanInput {
    AlgebraicPartition partition;std::optional<OriginalBoundaryRef> original;
    std::optional<StratifiedSelection> selection;std::optional<PlanarAreaSupport> area;
    std::size_t component;std::vector<RawFanOccurrence> occurrences;
};
struct RawFanData {
    std::shared_ptr<const RawFanInput> input;AlgebraicPointSupport point;LocalPointAddress location;
    bool interior=false,selected_point=false;
    std::optional<std::size_t> isolated_face;
    std::vector<RawFanBranch> branches;std::vector<RawFanSector> sectors;
    std::vector<RawFanBridge> bridges;std::vector<std::size_t> isolated;
    std::size_t fans=0;
};
struct StarGeometryData {
    FaceRefinementRef refinement;std::size_t point_index;LocalPointAddress location;
    std::vector<GeometricGerm> germs;std::vector<StarSector> sectors;
    std::optional<std::size_t> isolated_face;std::size_t active=0;
};
struct UseTransportData {
    PointStarRef star;std::vector<RawSelectedFanRef> fans;std::vector<UseEndOccurrence> ports;
    std::vector<UsePair> pairs;std::vector<SourceOccurrenceAudit> audit;
    bool complete=true;UseContinuationState continuation=UseContinuationState::NotApplicable;
    std::vector<StarIssue> issues;
};
struct SeamData {PointStarRef star;UseTransportProofRef transport;JointRegularityProof regularity;std::array<std::size_t,2> germs;};
struct FaceStarsData {FaceRefinementRef refinement;std::vector<PointStarAnalysis> points;std::vector<BoundaryStarObligation> boundary;std::vector<SourceOccurrenceAudit> inventory;};
struct StarsAccess {
    static RawSelectedFanRef fan(std::shared_ptr<const RawFanData> p){return RawSelectedFanRef(std::move(p));}
    static PointStarRef star(std::shared_ptr<const StarGeometryData> p){return PointStarRef(std::move(p));}
    static UseTransportProofRef transport(std::shared_ptr<const UseTransportData> p){return UseTransportProofRef(std::move(p));}
    static SeamCertificateRef seam(std::shared_ptr<const SeamData> p){return SeamCertificateRef(std::move(p));}
    static FaceStarsRef face(std::shared_ptr<const FaceStarsData> p){return FaceStarsRef(std::move(p));}
    static FaceStarGeometryRef geometry(std::shared_ptr<const FaceStarsData> p){return FaceStarGeometryRef(std::move(p));}
    static const FaceStarsData& get(const FaceStarGeometryRef& p){return *p.data_;}
    static const RawFanData& get(const RawSelectedFanRef& p){return *p.data_;}
};
RawFanOutcome selected_fan_worker(const OriginalBoundaryRef&,const AlgebraicPointSupport&,const JointLimits&,RefinementExecution&);
RawFanOutcome selected_fan_worker(const AlgebraicPartition&,const StratifiedSelection&,const PlanarAreaSupport&,const AlgebraicPointSupport&,const JointLimits&,RefinementExecution&);
UseTransportProofRef transport_star_uses(const PointStarRef&,const JointLimits&,RefinementExecution&);
void decide_star(PointStarAnalysis&,const JointLimits&,RefinementExecution&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
