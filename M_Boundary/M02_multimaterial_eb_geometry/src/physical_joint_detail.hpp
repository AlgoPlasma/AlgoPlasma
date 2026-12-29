// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_complex_detail.hpp"
#include "algebraic_joint.hpp"
namespace algoplasma::geometry::implicit::detail {
struct JointMetrics {std::size_t native=0,reconstructions=0;};
template<class T>T require_joint(JointOperation<T> result,JointMetrics& metrics){
    metrics.native+=result.native_calls;metrics.reconstructions+=result.reconstructions;
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result.value){if(result.diagnostics.empty())fail("PHYSICAL_JOINT_UNRESOLVED","operation has no certified value","physical joint");
        const auto& first=result.diagnostics.front();fail(first.code,first.message,first.location);}
    return std::move(*result.value);
}
template<class T,class F>JointOperation<T> physical_operation(AnalysisWork& work,F function){
    const auto before=work.used;JointOperation<T> result;JointMetrics metrics;
    try{if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
        AnalysisScope scope(work);result.value=function(metrics);
    }catch(const Failure& e){result.diagnostics.push_back(e.diagnostic);}
    catch(const std::exception& e){result.diagnostics.push_back({"PHYSICAL_JOINT_EXCEPTION",e.what(),"physical joint"});}
    result.consumption=difference(work.used,before);result.native_calls=metrics.native;result.reconstructions=metrics.reconstructions;return result;
}
struct JointDerivationData;
/// Immutable leaves own original input/analysis, never PreparationData or a
/// common result's point table. The carrier is the actual physical grid face.
struct JointSourceContext {
    std::shared_ptr<const PreparationInput> input;
    GridFaceKey carrier;
    JointLimits limits;
};
struct JointGeometryView {
    const AlgebraicPointSupport* point;
    const FaceChart* chart;
    std::shared_ptr<const JointSourceContext> context;
};
JointLimits joint_limits(const AlgebraicRequest&);
JointLimits intersect_limits(JointLimits,const JointLimits&);
std::shared_ptr<const JointSourceContext> original_joint_context(
    std::shared_ptr<const PreparationInput>,const FaceChart&,const JointLimits&);
/// View pointers remain valid while the supplied owning point remains alive.
JointGeometryView joint_geometry(const JointPointRef&);
std::string joint_origin_description(const JointPointRef&,int physical_axis);
/// Owning view of the same provenance and geometry, with intersected limits.
/// No topology identity, old-point back-link, or native state is created.
JointOperation<JointPointRef> restrict_joint_with_work(
    const JointPointRef&,const JointLimits&,AnalysisWork&);
JointPointRef derived_joint(std::shared_ptr<const JointDerivationData>,AnalysisWork&);
JointOperation<AlgebraicRootAddress> scalar_address_with_work(
    const ScalarRootRef&,const JointLimits&,AnalysisWork&);
/// Called before RootEquivalence's legacy comparison fee. Every branch owns
/// exactly one logical comparison; proofs retain the original coordinates.
RootOrder compare_joint_coordinates(const BoundaryCoordinate&,const BoundaryCoordinate&,
    const ComparisonGeometry&,RootEquivalence&,AnalysisWork&,CoordinateProof*);
/// Reuses the same caller work; no public query or replacement budget.
Result<BoundaryPosition> joint_boundary_position_with_work(
    const JointPointRef&,const std::string&,AnalysisWork&,JointMetrics* =nullptr);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
