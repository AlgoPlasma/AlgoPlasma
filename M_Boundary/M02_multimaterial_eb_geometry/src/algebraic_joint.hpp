// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "analysis_budget_detail.hpp"
#include <algoplasma/geometry/planar_algebraic.hpp>
#include <variant>
namespace algoplasma::geometry::implicit::detail {
/// Private value geometry in one local u,v chart, without physical/source IDs.
/// Point carriers are encoding witnesses, not original function sign evidence.
struct JointArcSupport {
    AlgebraicPolynomial carrier;
    /// Increasing u, or increasing v for a vertical arc; the arc itself is open.
    /// Each endpoint has its own nonzero-fiber point carrier.
    std::array<AlgebraicPointSupport,2> endpoints;
    bool vertical=false;
    int interior_branch=-1;
    std::array<int,2> endpoint_branches{-1,-1};
};
template<class T> struct JointOperation {
    std::optional<T> value;
    AnalysisConsumption consumption;
    std::size_t native_calls=0,reconstructions=0;
    std::vector<Diagnostic> diagnostics;
    explicit operator bool() const noexcept{return value.has_value();}
};
enum class JointContainment { Outside, LowerEndpoint, Interior, UpperEndpoint };
struct JointPointContact {
    AlgebraicPointSupport point;
    unsigned multiplicity=0; ///< Native zero means unknown, not disjoint/tangent.
};
enum class JointArcEnd { Lower, Upper };
enum class JointGermSide { Left, Right };
enum class JointRegularityState { ProvenRegular, NotProved };
enum class JointRegularityReason {
    None, NoCommonCarrier, TrimCoverageUnproved, NonzeroPartialUnproved
};
/// A sufficient local geometric-carrier certificate, never a continuation or
/// distinct/opposite-germ assertion. Point carriers remain encoding witnesses.
struct JointRegularityProof {
    JointRegularityState state=JointRegularityState::NotProved;
    /// All three evidence fields are empty for NotProved. ProvenRegular has
    /// a reduced common carrier, two actual native overlaps covering the full
    /// positive-length input trims, and a nonzero partial axis (0=u, 1=v).
    std::optional<AlgebraicPolynomial> common_carrier;
    std::array<std::optional<JointArcSupport>,2> covering_overlaps;
    std::optional<int> nonzero_partial_axis;
    JointRegularityReason reason=JointRegularityReason::None;
};
using JointIntersection=std::variant<JointPointContact,JointArcSupport>;
enum class JointSplitKind { Outside, Endpoint, Interior };
struct JointSplit { JointSplitKind kind=JointSplitKind::Outside; std::vector<JointArcSupport> pieces; };
enum class JointPointWitness { SwappedCarrier, CoordinatePolynomial };
struct JointPointTransport {
    AlgebraicPointSupport original,swapped;
    JointPointWitness witness=JointPointWitness::SwappedCarrier;
};
struct JointArcTransport {
    JointArcSupport original,swapped;
    /// Increasing swapped parameter relative to increasing original parameter.
    int direction=1;
    /// Original lower/upper endpoint order; direction -1 reverses swapped order.
    std::array<JointPointTransport,2> endpoints;
};
enum class JointCriticalEvidence { OriginalArcInterior, CarrierCoordinateOnly };
struct JointCriticalEvent {
    /// Coordinate in the swapped chart. Isolation is not an identity key.
    AlgebraicRootAddress swapped_u;
    /// In the original chart, present only after exact original-arc association.
    std::optional<AlgebraicPointSupport> original_point;
    JointCriticalEvidence evidence=JointCriticalEvidence::CarrierCoordinateOnly;
};
struct JointNeedsSubdivision { std::vector<JointCriticalEvent> events; };
using JointSwapArc=std::variant<JointArcTransport,JointNeedsSubdivision>;
struct JointLimits {
    std::size_t degree=8,terms=128,degree_sum=32,entities=65536;
    std::size_t input_bits=512,coefficient_bits=512,derived_bits=8192;
};
/// Contains only a caller-owned ledger reference and plain limit values.
/// Every operation enters AnalysisScope. Only a cache miss requires its own
/// AlgebraicContext. Interleaved workspaces never retain native bindings.
/// Failures after metering return actual deltas and the original diagnostic.
class AlgebraicJointWorkspace {
public:
    AlgebraicJointWorkspace(AnalysisWork&,const AlgebraicRequest&);
    /// Explicit structural limits only; all resource counters remain in work.
    AlgebraicJointWorkspace(AnalysisWork&,const JointLimits&);
    AlgebraicJointWorkspace(const AlgebraicJointWorkspace&)=delete;
    AlgebraicJointWorkspace& operator=(const AlgebraicJointWorkspace&)=delete;
    AlgebraicJointWorkspace(AlgebraicJointWorkspace&&)=delete;
    AlgebraicJointWorkspace& operator=(AlgebraicJointWorkspace&&)=delete;
    JointOperation<AlgebraicPointSupport> restore_point(const AlgebraicPointSupport&);
    JointOperation<JointArcSupport> restore_arc(const JointArcSupport&);
    JointOperation<int> compare_points(const AlgebraicPointSupport&,const AlgebraicPointSupport&);
    /// Local axes are 0 (u) and 1 (v), independently for each input point.
    /// Restore and validate the complete joint point before reading a coordinate.
    /// Addresses are pure recoverable evidence, never joint/physical identities.
    JointOperation<AlgebraicRootAddress> coordinate_address(
        const AlgebraicPointSupport& point,int local_axis);
    /// Exact coordinate order (-1/0/+1), not lexicographic joint point order.
    /// Direct native comparison within one session; no intermediate addresses.
    JointOperation<int> compare_coordinates(
        const AlgebraicPointSupport& first,int first_axis,
        const AlgebraicPointSupport& second,int second_axis);
    /// The independent closed root address must contain exactly one distinct
    /// real root; rational singleton/linear addresses are valid. Equality here
    /// certifies only a coordinate value, without scalar/geometric ownership.
    /// Reconstruction counts: export 1, two points 2, point plus address 2.
    JointOperation<int> compare_coordinate_to_root(
        const AlgebraicPointSupport& point,int local_axis,
        const AlgebraicRootAddress& independent_root);
    JointOperation<JointContainment> classify_point(const JointArcSupport&,const AlgebraicPointSupport&);
    /// Exact vertical order (-1/0/+1) of two actual nonvertical endpoint germs.
    /// Right requires two Lower occurrences, Left two Upper occurrences, both
    /// equal to the complete common_point. Zero is only local order equality,
    /// never a whole-trim, continuation or feature-identity certificate.
    JointOperation<int> compare_same_side_germs(
        const JointArcSupport& first,JointArcEnd first_end,
        const JointArcSupport& second,JointArcEnd second_end,
        const AlgebraicPointSupport& common_point,JointGermSide side);
    /// Exact parameter is u for nonvertical trims and v for vertical trims.
    /// Only the strict open domain is accepted; endpoints/outside are errors.
    /// The returned point is independently restorable, without a location-width
    /// promise or physical/source ownership. Its carrier is an encoding witness.
    JointOperation<AlgebraicPointSupport> point_on_arc_at_parameter(
        const JointArcSupport&,const std::string& exact_parameter);
    JointOperation<std::vector<JointIntersection>> intersect(const JointArcSupport&,const JointArcSupport&);
    JointOperation<JointSplit> split(const JointArcSupport&,const AlgebraicPointSupport&);
    JointOperation<JointPointTransport> swap_point(const AlgebraicPointSupport&);
    JointOperation<JointSwapArc> swap_arc(const JointArcSupport&);
    /// Inputs share one local chart. Fully validate both declared endpoint
    /// occurrences against the joint point before inspecting arc carriers.
    /// Repeated same-side inputs may be regular; topology must independently
    /// certify distinct germs, complete sectors and use-preserving continuation.
    /// Invalid inputs and resource/environment failures have no outer value;
    /// NotProved is a successful, evidence-free mathematical non-certificate.
    JointOperation<JointRegularityProof> certify_common_regular_carrier(
        const JointArcSupport& first,JointArcEnd first_end,
        const JointArcSupport& second,JointArcEnd second_end,
        const AlgebraicPointSupport& joint_point);
    /// Reliable bounds on both local axes, including when width is not reached.
    JointOperation<AlgebraicPosition> locate_point(const AlgebraicPointSupport&,const std::string& width);
private:
    AnalysisWork& work_;
    JointLimits limits_;
};
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
