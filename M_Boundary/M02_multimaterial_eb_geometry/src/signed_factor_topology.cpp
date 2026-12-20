// SPDX-License-Identifier: GPL-3.0-only
#include "signed_factor_plane.hpp"
#include "mother_topology_detail.hpp"
#include "regular_double_cap_mother.hpp"
#include "single_source_material_quota.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
template<class T>T take(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){const auto& e=result.diagnostics.front();fail(e.code,e.message,e.location);}
    return std::move(*result.value);
}

CheckedDefinition carrier_definition(const SignedFactorPlane& proof,AnalysisWork& work){
    auto input=proof.definition.input();
    const auto& actual=SupportAccess::definition(proof.definition);
    auto& expression=input.functions.at(actual.functions.at(proof.source.value)).expression;
    expression="("+proof.plane[3]+")";
    constexpr std::array axes{'x','y','z'};
    for(std::size_t i=0;i<axes.size();++i)if(proof.plane[i]!="0")expression+="+("+proof.plane[i]+")*"+axes[i];
    mother_string(work,expression);
    return take(check(std::move(input)));
}

void report(ImplicitTopologyOutcome& out,const FaceExecutionReport& initial,AnalysisWork& work,const AnalysisConsumption& before){
    auto copy=std::make_shared<FaceExecutionData>();
    copy->cells=initial.cell_stage();copy->faces=initial.face_stage();copy->failures=initial.failures();
    copy->total=difference(work.used,before);
    copy->serial=difference(difference(copy->total,copy->cells.consumption),copy->faces.consumption);
    out.consumption=copy->total;
    out.execution_report=FacesAccess::report(std::move(copy));
}
}

std::optional<Result<ImplicitTopologyOutcome>> try_signed_factor_topology_with_work(const CheckedDefinition& original,
    const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,BoundaryComplexOutcome& initial,
    AnalysisWork& work,const AnalysisConsumption& before,SingleSourceMaterialQuota* quota){
    if(geometry_internal::stopped(work)||!initial.execution_report||initial.complex||initial.face_failures.size()!=1)return std::nullopt;
    const auto& failed=initial.face_failures.front();
    if(failed.stage!="cell"||!failed.cell||failed.diagnostics.empty()||failed.diagnostics.front().code!="CELL_SMOOTHNESS")return std::nullopt;
    const auto& physical=policy.boundary.preparation.faces;
    for(const auto& axis:physical.grid.edges)if(axis.size()!=2)return std::nullopt;
    const auto& original_execution=*initial.execution_report;
    if(original_execution.cell_stage().failed_tasks!=1||original_execution.face_stage().started_tasks)return std::nullopt;

    ImplicitTopologyOutcome out;
    std::string stage="signed factor proof";
    try{
        AnalysisScope scope(work);
        std::array<std::string,3> lower,upper;
        for(int axis=0;axis<3;++axis){lower[axis]=physical.grid.edges[axis].front();upper[axis]=physical.grid.edges[axis].back();}
        auto proof=prove_signed_factor_plane(original,physical.source,lower,upper,work);
        if(!proof)return std::nullopt;
        mother_record(work,1);auto geometry=std::make_shared<const SignedFactorPlane>(std::move(*proof));
        stage="signed factor finite carrier";
        auto donor=take(signed_factor_carrier_topology_with_work(carrier_definition(*geometry,work),policy,work,quota));
        if(!donor.snapshot){
            out.failures=std::move(donor.failures);
            if(out.failures.empty())fail("SIGNED_FACTOR_TOPOLOGY_UNRESOLVED","complete finite clipping of the proved plane is unavailable","signed factor plane");
        }else{
            stage="signed factor physical publication";
            SubblockRequest block;block.purpose=SubblockPurpose::MotherCellAnalysis;
            mother_string(work,donor.snapshot->identity_key());mother_string(work,donor.snapshot->signature());
            block.source_identity=donor.snapshot->identity_key();block.source_signature=donor.snapshot->signature();
            block.root={Coordinates::XYZ,*failed.cell,std::move(lower),std::move(upper)};
            block.mother.lower=physical.grid.first_cell;
            for(int axis=0;axis<3;++axis)block.mother.upper[axis]=block.mother.lower[axis]+1;
            auto partition=take(aggregate_subblock_with_work(*donor.snapshot,block,work));
            if(!partition.result){const auto& e=partition.diagnostics.front();fail(e.code,e.message,e.location);}
            MotherTopologyRequest request;
            request.purpose=MotherPurpose::CompleteSourceRoot;request.version="signed factor finite plane";
            request.limits.fragments=policy.maximum_fragments;
            request.limits.faces=policy.maximum_faces;
            request.limits.incidences=policy.maximum_incidences;
            request.limits.proofs=std::min(request.limits.proofs,policy.boundary.maximum_proofs);
            auto built=take(build_public_tensor_mother_with_work(*partition.result,request,work,
                {policy,material,before,quota,&original_execution,nullptr,nullptr,std::move(geometry)}));
            if(built.snapshot&&quota)mother_require(quota->pieces()==quota->pieces_materialized()&&
                quota->pieces()==quota->piece_factory_entries()&&quota->bindings()==quota->bindings_materialized()&&
                quota->bindings()==quota->binding_factory_entries(),"TOPOLOGY_QUOTA_COVERAGE",
                "signed plane pieces and original direction bindings match their actual factory reservations");
            if(built.snapshot){
                report(built,original_execution,work,before);
                return success(std::move(built));
            }
            out.failures=std::move(built.failures);
        }
    }catch(const support_internal::InputError& e){return Result<ImplicitTopologyOutcome>{std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
        const auto& first=work.failure?*work.failure:e.diagnostic;
        out.failures.push_back({topology_failure_kind({first}),stage,failed.cell,{},{},physical.source,{first}});
    }
    for(auto& issue:out.failures){issue.cell=failed.cell;issue.source=physical.source;}
    report(out,original_execution,work,before);
    out.boundary_failure=std::move(initial);
    return success(std::move(out));
}
}
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
