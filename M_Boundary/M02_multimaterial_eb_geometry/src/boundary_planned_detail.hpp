// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_maximal_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
/// Private construction capacities are independent of final public quotas.
inline RefinementLimits planned_capacities(){return {262144,262144,262144,524288,524288,262144};}
enum class PlannedRoute {Legacy,Planned,RequiredPoint,Outside};
struct PlannedComplexInput {
    MaximalPlanRef plan;
    std::vector<PlannedRoute> atoms,points;
};
struct PlannedChartQuery {
    FragmentQuerySupportRef support;
    std::size_t curve,visit;
    /// Actual backing indices in input.plan[curve].visits[visit].micro.
    /// The owning chart input retains that full plan; no overlap is copied.
    std::vector<std::size_t> evidence;
};
struct PlannedLogicalUse {
    std::size_t public_use,plan_curve,start_slot;
    /// One global claim index for each visit, transported by actual Seam maps.
    std::vector<std::size_t> claims;
    int walk_direction;
};
struct PlannedWalkSpan {
    std::size_t original,ancestor,walk,use,stratum;
    int direction;
    /// Auxiliary raw IB remains an original-partition span, never a fake atom.
    bool auxiliary;
    std::vector<std::size_t> restrictions,logical_uses;
    bool isolated=false; ///< walk/direction are inapplicable for isolated occurrences.
};
struct PlannedPointUseProof {
    std::size_t public_use;PlanPointAddress point;
    std::optional<std::pair<std::size_t,std::size_t>> raw_fan;
    std::vector<std::size_t> ports; ///< Actual transport ports, never rematched branches.
    std::optional<PlanOriginalAddress> isolated;
};
struct HandoffFanCertificateData;
struct NeighborPublicationData;
struct PlannedRelations {
    std::vector<std::shared_ptr<const HandoffFanCertificateData>> handoff_fans;
    std::vector<std::shared_ptr<const NeighborPublicationData>> neighbor_publications;
    std::vector<PlannedLogicalUse> uses;std::vector<PlannedWalkSpan> walks;
    std::vector<PlannedPointUseProof> point_uses;
    std::size_t legacy_vertices=0;
    RefinementCapacityUsed temporary;
    JointMetrics metrics; ///< Opaque operations tracked by the shared execution; legacy RootEquivalence reports its work separately.
    std::size_t public_candidates=0,public_proofs=0;
};
/// No public object is created until the complete original scope has a plan.
/// Supplied stars are actual owning factory results (also used for true cuts).
std::shared_ptr<const PlannedComplexInput> prepare_planned_input(
    const BoundaryPreparation&,const std::vector<FaceStarsRef>&,RefinementExecution&,
    std::vector<BoundaryComplexFailure>&,HandoffBuildContext* =nullptr);
void publish_planned_curves(ComplexBuilder&);
void collect_planned_coverage(ComplexBuilder&,std::size_t& restriction_count);
void publish_planned_point_uses(ComplexBuilder&);
void validate_planned_complex(ComplexBuilder&);
void serialize_planned_complex(ComplexBuilder&);
/// Same publication core as the public constructor, without a second prepare.
/// Optional geometry_begin is an earlier prefix of this same work. Only the
/// immutable complex uses that full geometry delta; this helper's Outcome
/// remains publication-local. The caller keeps the prefix alive for the call.
Result<BoundaryComplexOutcome> planned_from_preparation_with_work(
    BoundaryComplexRequest,const BoundaryPreparation&,const std::vector<FaceStarsRef>&,
    AnalysisWork&,const RefinementLimits&,const AnalysisConsumption* geometry_begin=nullptr,bool resolve_handoffs=false);
std::array<BoundaryCoordinate,3> planned_coordinates(const CurvePointGeometry&);
BoundaryPointTarget planned_target(ComplexBuilder&,const CurvePointGeometry&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
