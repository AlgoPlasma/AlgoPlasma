// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "physical_joint_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct OriginalArcOccurrence {
    OriginalBoundaryRef owner;
    std::size_t ancestor,walk,use; ///< Vector indices, not source_face/stratum IDs.
    int walk_direction;
};
struct PhysicalArcData;
using PhysicalArcBinding=std::shared_ptr<const PhysicalArcData>;
/// Factory-qualified immutable original source. Callers cannot replace a branch
/// or trim while retaining the original atom/use claim.
struct PhysicalArcData {
    const BoundaryAtomRef atom;
    const AreaBoundaryRef boundary;
    const AlgebraicPartition partition;
    const std::shared_ptr<const JointSourceContext> context;
    const FaceChart chart;
    const SourceId source;
    const TraceKey zero_trace;
    const JointArcSupport arc;
    const std::vector<OriginalArcOccurrence> occurrences;
    const int embedding_direction;
private:
    PhysicalArcData(BoundaryAtomRef a,AreaBoundaryRef b,AlgebraicPartition p,
        std::shared_ptr<const JointSourceContext> c,FaceChart chart_,SourceId s,
        TraceKey t,JointArcSupport arc_,std::vector<OriginalArcOccurrence> o,int direction)
      :atom(std::move(a)),boundary(std::move(b)),partition(std::move(p)),context(std::move(c)),
       chart(std::move(chart_)),source(std::move(s)),zero_trace(std::move(t)),arc(std::move(arc_)),
       occurrences(std::move(o)),embedding_direction(direction){}
    friend JointOperation<PhysicalArcBinding> bind_original_arc(const BoundaryPreparation&,
        const BoundaryAtomRef&,const JointLimits&,AnalysisWork&);
};
/// Structural/bit/entity intersection only; resources belong to AnalysisWork.
struct CommonAnalysisRequest {FaceChart chart;JointLimits limits;};
struct CommonAnalysisInput {
    std::array<PhysicalArcBinding,2> bindings;
    FaceChart chart;
    JointLimits limits;
    std::array<std::optional<JointArcSupport>,2> canonical_arcs;
    std::array<std::optional<JointArcTransport>,2> transports;
    /// Canonical increasing parameter relative to native increasing parameter;
    /// zero means conversion is not yet proved (NeedsSubdivision).
    std::array<int,2> parameter_directions{0,0};
};
enum class JointDerivationKind {Contact,OverlapEndpoint,SwapInterior};
/// A leaf evidence object owns inputs, never CommonAnalysisResult/JointPointRef.
struct JointDerivationData {
    std::shared_ptr<const CommonAnalysisInput> input;
    JointDerivationKind kind;
    AlgebraicPointSupport point;
    FaceChart chart;
    std::size_t operand=0;
    std::optional<JointCriticalEvent> critical;
};
enum class CommonAnalysisState {Complete,NeedsSubdivision};
struct CommonPointContact {
    JointPointRef point;
    unsigned multiplicity;
    /// Classification in canonical_arcs[i]. With parameter_directions[i]==-1,
    /// swap Lower/Upper to recover native atom ends; Interior/Outside stay put.
    std::array<JointContainment,2> closure;
};
struct CommonOverlap {
    JointArcSupport support;
    std::array<JointPointRef,2> endpoints; ///< Canonical lower/upper.
    /// Both domains increase in their own native physical parameter; a -1
    /// parameter_direction reverses correspondence with canonical endpoints.
    std::array<std::array<BoundaryCoordinate,2>,2> original_domains;
};
struct CommonSubdivision {
    std::size_t operand;
    JointCriticalEvent event; ///< Preserve the native evidence grade verbatim.
    /// Only OriginalArcInterior with an actual associated original point.
    std::optional<JointPointRef> point;
};
struct WholeArcCoverageProof {
    std::array<bool,2> whole{false,false};
    std::vector<std::size_t> overlaps; ///< Exact union covering the stated opens.
};
struct CommonAnalysisResult {
    CommonAnalysisState state=CommonAnalysisState::Complete;
    std::shared_ptr<const CommonAnalysisInput> input;
    std::vector<CommonPointContact> contacts;
    std::vector<CommonOverlap> overlaps;
    std::vector<CommonSubdivision> subdivision;
    std::optional<WholeArcCoverageProof> coverage;
};
/// Only actual 1D Algebraic Embedded/EndpointLift original-F zero arcs in a
/// GridFace interior. Request/GridEdge/WholeZero/auxiliary and SideRoot inputs
/// are explicitly unsupported, leaving their original inventories untouched.
JointOperation<PhysicalArcBinding> bind_original_arc(const BoundaryPreparation&,
    const BoundaryAtomRef&,const JointLimits& operation_limits,AnalysisWork&);
/// Complete with empty contacts/overlaps proves disjoint closures. NeedsSubdivision
/// is not a resolved pair. Failure: empty outer value, original cause and delta.
JointOperation<CommonAnalysisResult> analyze_common_arcs(const PhysicalArcBinding&,
    const PhysicalArcBinding&,const CommonAnalysisRequest&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
