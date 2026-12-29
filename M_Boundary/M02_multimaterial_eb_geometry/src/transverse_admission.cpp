// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_detail.hpp"
#include "transverse_union_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
std::optional<Result<ImplicitTopologyOutcome>> transverse_try_with_work(const CheckedDefinition& definition,const MaterialTopologyRequest& request,AnalysisWork& work,const AnalysisConsumption& before){
    ImplicitTopologyOutcome out;ImplicitTopologyFailure failure;failure.stage="transverse original-source admission";
    if(geometry_internal::stopped(work)){
        if(work.failure)failure.diagnostics.push_back(*work.failure);
        failure.kind=topology_failure_kind(failure.diagnostics);out.failures.push_back(std::move(failure));out.consumption=difference(work.used,before);return success(std::move(out));
    }
    try{
        AnalysisScope scope(work);TransverseBuilder builder(definition,request,work);
        auto phase=[&](std::size_t index,const auto& function){auto start=std::chrono::steady_clock::now();auto used=work.used;function();builder.profile.seconds[index]=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();builder.profile.consumption[index]=difference(work.used,used);};
        bool applicable=false;phase(0,[&]{applicable=transverse_sources(builder,failure.diagnostics);});
        if(!applicable){if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);return std::nullopt;}
        failure.stage="transverse actual physical-cell atlases";
        phase(1,[&]{transverse_stage(builder,builder.context->cells.size(),builder.execution->cells,[&](std::size_t i,AnalysisWork& task){transverse_cell_atlas(builder,i,task);});transverse_components(builder);});
        failure.stage="transverse finite original sheets and physical faces";phase(2,[&]{transverse_faces(builder);transverse_shared(builder);});
        failure.stage="transverse complete spatial skeleton";phase(3,[&]{transverse_skeleton(builder);});
        failure.stage="transverse canonical publication";builder.w().record();auto data=std::make_shared<ImplicitTopologyData>();
        std::shared_ptr<const TransverseUnionContext> united;
        phase(4,[&]{if(builder.context->material_union)united=transverse_union_build(builder,*data);else transverse_publish(builder,*data);});
        builder.w().record(1024);
        if(united)data->input=std::make_shared<const ImplicitTopologyInput>(definition,TransverseUnionTopologyBackend{request,builder.context->grid,united,builder.profile},united->identity);
        else data->input=std::make_shared<const ImplicitTopologyInput>(definition,TransverseTopologyBackend{request,builder.context->grid,builder.context,builder.profile},builder.context->identity);
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        builder.execution->total=difference(work.used,before);builder.execution->serial=difference(difference(builder.execution->total,builder.execution->cells.consumption),builder.execution->faces.consumption);
        data->used=builder.execution->total;out.execution_report=FacesAccess::report(builder.execution);out.snapshot=ImplicitTopologyAccess::snapshot(std::move(data));
    }catch(const support_internal::InputError& e){return Result<ImplicitTopologyOutcome>{std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        rethrow_numeric_environment_failure({e.diagnostic});failure.diagnostics.push_back(e.diagnostic);
        if(work.failure&&work.failure->code!=e.diagnostic.code)failure.diagnostics.push_back(*work.failure);
        failure.kind=topology_failure_kind(failure.diagnostics);out.failures.push_back(std::move(failure));
    }
    out.consumption=difference(work.used,before);return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
