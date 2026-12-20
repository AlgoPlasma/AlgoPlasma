// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_feature_contacts.hpp"
#include "oblique_affine_publish.hpp"
#include "single_source_material_detail.hpp"
#include "signed_factor_plane.hpp"
#include "curved_rim_topology.hpp"
#include "material_topology_detail.hpp"
#include "adaptive_mother_topology.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
std::string TopologyBuilder::key(std::initializer_list<std::string_view> parts)const{
    if(single_source())return single_source_owned_key(parts,request().maximum_identity_characters);
    std::vector<std::string> old;for(auto p:parts)old.emplace_back(p);
    return checked_key(old);
}
void TopologyBuilder::source_binding_materialized(){if(quota)quota->materialize_binding();}
std::string single_source_owned_key(std::initializer_list<std::string_view> parts,std::size_t maximum){
    std::size_t size=0;
    for(auto part:parts){
        const auto prefix=std::to_string(part.size()).size()+1;
        if(size>maximum||prefix>maximum-size||part.size()>maximum-size-prefix)
            fail("TOPOLOGY_KEY_BUDGET","single-source key quota before copying owning text","single-source key");
        size+=prefix+part.size();
    }
    if(size>(std::numeric_limits<std::size_t>::max()-parts.size())/2)
        fail("TOPOLOGY_KEY_BUDGET","single-source key record count overflows","single-source key");
    charge_record(2*size+parts.size());
    std::string key;key.reserve(size);
    for(auto part:parts){key+=std::to_string(part.size());key+=':';key.append(part.data(),part.size());}
    return key;
}
ImplicitTopologyRequest material_mother_policy(const MaterialTopologyRequest& r,const SourceId& source){
    ImplicitTopologyRequest p;p.version=r.version;p.maximum_local_depth=r.maximum_local_depth;
    auto& f=p.boundary.preparation.faces;
    f.source=source;f.geometry_version=r.geometry_version;f.grid=r.grid;f.roi=r.roi;
    f.worker_count=r.worker_count;f.budget=r.budget;f.maximum_cells=r.limits.maximum_cells;
    // Physical grid faces and analysis atoms are NOT formal material faces.
    // Every such table already prepays records, so the finite parent record
    // quota is a safe common upper bound without a smaller hidden default.
    const auto records=r.budget.maximum_records;
    f.maximum_faces=records;f.maximum_patches=records;
    auto& b=p.boundary.preparation;
    b.maximum_edges=b.maximum_analyses=b.maximum_faces=records;
    b.maximum_atoms=b.maximum_points=b.maximum_events=records;
    b.maximum_walks=b.maximum_walk_uses=records;
    b.maximum_identity_characters=r.limits.maximum_identity_characters;
    b.maximum_address_characters=65536;
    auto& c=p.boundary;
    c.maximum_vertices=c.maximum_curves=c.maximum_charts=records;
    c.maximum_restrictions=c.maximum_uses=c.maximum_point_uses=records;
    c.maximum_proofs=c.maximum_candidates=records;
    c.maximum_signature_characters=records; // Analysis signature, not the formal Snapshot signature.
    p.maximum_fragments=r.limits.maximum_fragments;p.maximum_faces=r.limits.maximum_faces;
    p.maximum_features=r.limits.maximum_features;p.maximum_incidences=r.limits.maximum_incidences;
    p.maximum_relations=r.limits.maximum_relations;
    p.maximum_identity_characters=r.limits.maximum_identity_characters;
    p.maximum_signature_characters=r.limits.maximum_signature_characters;
    return p;
}
namespace {
std::size_t request_copy_records(const MaterialTopologyRequest& r,geometry_internal::Work& w){
    auto n=w.sum(32,w.sum(r.version.size(),r.geometry_version.size()));
    n=w.sum(n,w.sum(r.grid.id.size(),r.grid.version.size()));
    for(const auto& axis:r.grid.edges){n=w.sum(n,axis.size());for(const auto& s:axis)n=w.sum(n,w.sum(s.size(),1));}
    return w.product(4,n);
}
void execution(ImplicitTopologyOutcome& out,AnalysisWork& work,const AnalysisConsumption& before,bool failed=false){
    if(!out.execution_report)return;
    const auto& old=*out.execution_report;
    // A real copy, prepaid including the variable worker/state tables. No new
    // task is invented for the request probe or the formal serial publisher.
    auto size=std::size_t(4);
    auto add=[&](std::size_t n){if(n>std::numeric_limits<std::size_t>::max()-size)fail("TOPOLOGY_REPORT_BUDGET","report size overflows","single-source report");size+=n;};
    add(old.cell_stage().worker_tasks.size());add(old.cell_stage().states.size());
    add(old.face_stage().worker_tasks.size());add(old.face_stage().states.size());
    if(failed||work.failure){
        // Fixed stopped-report metadata is exempt. Move no geometry or task
        // output; preserve the real failed stage report for diagnostics.
    }else charge_record(size);
    auto report=std::make_shared<FaceExecutionData>();
    report->cells=old.cell_stage();report->faces=old.face_stage();report->failures=old.failures();
    report->total=difference(work.used,before);
    report->serial=difference(difference(report->total,report->cells.consumption),report->faces.consumption);
    out.execution_report=FacesAccess::report(std::move(report));
}
}
Result<ImplicitTopologyOutcome> single_source_material_with_work(const CheckedDefinition& definition,
    const MaterialTopologyRequest& request,const SourceId& source,AnalysisWork& work,const AnalysisConsumption& before,
    const ActiveMaterialWindow* active,const ExactAffine3* oblique){
    ImplicitTopologyOutcome out;ImplicitTopologyFailure failed;failed.stage="single-source material policy";failed.source=source;
    SingleSourceMaterialQuota quota(request.limits.maximum_pieces,request.limits.maximum_source_bindings);
    try{
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();auto& w=ledger.w;
        // Upstream Material grid validation is deliberately retained. This
        // second validation checks the actual original source and full grid.
        w.record(request_copy_records(request,w));
        auto policy=material_mother_policy(request,source);
        auto grid=validate_grid(definition,policy.boundary.preparation.faces,active!=nullptr);
        failed.stage="single-source complete original boundary";
        auto result=complex_with_work(definition,policy.boundary,work,nullptr,&quota,active?&active->cells:nullptr);
        if(!result){rethrow_numeric_environment_failure(result.diagnostics);failed.diagnostics=result.diagnostics;fail("TOPOLOGY_BOUNDARY_INCOMPLETE","single-source boundary call failed","single-source material");}
        if(!result.value->complex){
            if(!active&&!oblique){
                if(auto signed_factor=try_signed_factor_topology_with_work(definition,policy,&request,*result.value,work,before,&quota))
                    return std::move(*signed_factor);
                if(auto rim=try_curved_rim_with_work(definition,policy,&request,*result.value,work,before,&quota))return std::move(*rim);
                if(auto section=try_section_product_mother_with_work(definition,policy,&request,*result.value,work,before,&quota))
                    return std::move(*section);
                if(auto adaptive=try_public_adaptive_mother_with_work(definition,policy,&request,*result.value,work,before,&quota))
                    return std::move(*adaptive);
            }
            out.execution_report=std::move(result.value->execution_report);
            for(const auto& f:result.value->failures){rethrow_numeric_environment_failure(f.diagnostics);failed.diagnostics.insert(failed.diagnostics.end(),f.diagnostics.begin(),f.diagnostics.end());}
            if(auto stop=quota.failure())support_internal::latch(work,*stop);
            out.boundary_failure=std::move(*result.value);
            fail("TOPOLOGY_BOUNDARY_INCOMPLETE","single-source publication requires the entire accepted boundary","single-source material");
        }
        out.execution_report=std::move(result.value->execution_report);
        std::shared_ptr<const std::string> definition_identity;
        auto base=active?active->identity:material_identity(definition,request,grid,w,definition_identity);
        const char* mode=oblique?"single-source-oblique-affine-v1":"single-source-material-v1";
        auto name=single_source_owned_key({mode,*base},request.limits.maximum_identity_characters);
        w.record();auto identity=std::make_shared<const std::string>(std::move(name));
        std::size_t bindings=0;
        for(const auto& f:result.value->complex->preparation().faces()){charge_node();if(f.cell_root()||f.whole_zero())++bindings;}
        w.record(w.sum(3,request_copy_records(request,w)));
        auto data=std::make_shared<ImplicitTopologyData>();
        data->input=std::make_shared<const ImplicitTopologyInput>(definition,SingleSourceMaterialBackend{
            request,std::move(policy),std::move(*result.value->complex),quota.pieces(),bindings,oblique!=nullptr},identity);
        TopologyBuilder builder(*data,work,&quota);builder.location.source=source;
        try{
            builder.location.stage="single-source actual volume materials";topology_materials(builder);
            builder.location.stage="single-source unique physical face sides";topology_faces(builder);
            builder.location.stage="single-source formal uses and closure";topology_publish(builder);
            publish_formal_contacts(builder);
            if(oblique)oblique_internal::publish(builder,source,*oblique,w);
            builder.location.stage="single-source publication checks";topology_validate(builder);
            builder.require(quota.pieces()==quota.pieces_materialized()&&quota.pieces()==quota.piece_factory_entries()&&
                quota.bindings()==quota.bindings_materialized()&&quota.bindings()==quota.binding_factory_entries()&&quota.bindings()==bindings,
                "TOPOLOGY_QUOTA_COVERAGE","owning pieces and actual direction bindings match their unique reservations");
            builder.location.stage="single-source signature";topology_signature(builder);
        }catch(const Failure& e){failed=std::move(builder.location);throw;}
        execution(out,work,before);
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        data->used=difference(work.used,before);out.snapshot=ImplicitTopologyAccess::snapshot(std::move(data));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        rethrow_numeric_environment_failure({e.diagnostic});failed.diagnostics.push_back(e.diagnostic);
        if(const auto& stop=work.failure){
            // A boundary wrapper can reach this handler after the first
            // failure has already been latched by the shared construction.
            const auto cause=std::find_if(failed.diagnostics.begin(),failed.diagnostics.end(),[&](const auto& d){
                return d.code==stop->code&&d.location==stop->location&&d.message==stop->message;
            });
            if(cause==failed.diagnostics.end())failed.diagnostics.insert(failed.diagnostics.begin(),*stop);
            else std::rotate(failed.diagnostics.begin(),cause,cause+1);
        }
        failed.kind=topology_failure_kind(failed.diagnostics);
        if(failed.kind!=ImplicitTopologyFailureKind::Unsupported&&failed.kind!=ImplicitTopologyFailureKind::Input)support_internal::latch(work,e.diagnostic);
        out.failures.push_back(std::move(failed));
    }
    if(!out.snapshot)execution(out,work,before,true);
    out.consumption=difference(work.used,before);return success(std::move(out));
}
std::optional<Result<ImplicitTopologyOutcome>> single_source_material_try_with_work(
    const CheckedDefinition& definition,const MaterialTopologyRequest& request,AnalysisWork& work,const AnalysisConsumption& before,
    const ActiveMaterialWindow* active){
    // Called only after a real healthy C1 NotApplicable. It is not a fallback
    // for invalid domains, failed interpretations, numeric faults or work stops.
    if(geometry_internal::stopped(work))return single_source_material_with_work(definition,request,SourceId{},work,before,active);
    auto sources=rule_sources_with_work(definition,work);
    if(!sources){rethrow_numeric_environment_failure(sources.diagnostics);const auto& d=sources.diagnostics.front();fail(d.code,d.message,d.location);}
    if(geometry_internal::stopped(work))return single_source_material_with_work(definition,request,SourceId{},work,before,active);
    if(!sources.value->complete||sources.value->sources.size()!=1)return std::nullopt;
    return single_source_material_with_work(definition,request,sources.value->sources.front(),work,before,active);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:10 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
