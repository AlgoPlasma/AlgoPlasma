// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_atlas_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct FragmentQueryData;
/// Immutable query support, not a curve, event registry or topology identity.
/// Endpoints preserve their original provenance under the same five-way limit
/// intersection as every interior query point. No work/native state is stored.
class FragmentQuerySupportRef {
public:
    const QualifiedArcFragmentRef& fragment()const noexcept;
    const FaceChart& chart()const noexcept;
    const JointLimits& effective_limits()const noexcept;
    const std::array<JointPointRef,2>& endpoints()const noexcept;
    int parameter_axis()const noexcept;
private:
    explicit FragmentQuerySupportRef(std::shared_ptr<const FragmentQueryData> p):data_(std::move(p)){}
    std::shared_ptr<const FragmentQueryData> data_;
    friend class FragmentQueryBuilder;
};
/// An observation value may contain a failure diagnostic. Membership, owning
/// point and reliable position are separate stages, never a persistent event.
/// position->joint->point is exactly the same owning handle as point. No
/// position means no claimed Box; target_reached is a separate width result.
struct FragmentQueryObservation {
    ChartMembership membership=ChartMembership::Unresolved;
    std::optional<JointPointRef> point;
    std::optional<BoundaryPosition> position;
};
JointOperation<FragmentQuerySupportRef> make_fragment_query_with_work(
    const QualifiedArcFragmentRef&,const PhysicalFaceAtlasRef& expected_face,
    const JointLimits& operation_limits,AnalysisWork&);
/// Original finite decimal parameter in current chart u (nonvertical) or v
/// (vertical); it is not the source/native parameter after a chart transport.
/// Invalid input or unresolved membership has no point/position. Proved facts
/// survive later failures. No public-query budget is created internally.
JointOperation<FragmentQueryObservation> fragment_query_with_work(
    const FragmentQuerySupportRef&,const std::string& parameter_decimal,
    const std::string& maximum_width,AnalysisWork&);
/// Select an actual endpoint, including irrational parameters, without decimal
/// rounding. Lower/Upper are chart limits, never formal curve endpoints.
JointOperation<FragmentQueryObservation> fragment_end_with_work(
    const FragmentQuerySupportRef&,ChartEnd,const std::string& maximum_width,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
