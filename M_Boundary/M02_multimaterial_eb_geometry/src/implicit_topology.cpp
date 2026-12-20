// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_topology_detail.hpp"
#include "implicit_feature_contacts.hpp"
#include "backend_failure_detail.hpp"
#include "adaptive_mother_topology.hpp"
#include "regular_double_cap_mother.hpp"
#include "signed_factor_plane.hpp"
#include "curved_rim_topology.hpp"
namespace algoplasma::geometry::implicit::detail {
void TopologyBuilder::limit(std::size_t used,std::size_t maximum,const char* code) const {
    if(used>=maximum) {
        if(single_source()&&!work.failure)work.failure=Diagnostic{code,"formal graph scale quota exhausted before expansion","topology"};
        fail(code,"formal graph scale quota exhausted before expansion","topology");
    }
}
void TopologyBuilder::relation() {
    limit(relations,request().maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    charge_record();++relations;
}
void TopologyBuilder::require(bool value,const char* code,const char* message) const {
    if(!value) fail(code,message,"topology");
}
ImplicitTopologyFailureKind topology_failure_kind(const std::vector<Diagnostic>& diagnostics) {
    if(backend_resource_failure(diagnostics)) return ImplicitTopologyFailureKind::BudgetExhausted;
    // Inspect the whole diagnostic chain: a material-selector cause may carry
    // a lower-level UNRESOLVED diagnostic before the material stage context.
    for(const auto& e:diagnostics)
        if(e.code.find("TOPOLOGY_MATERIAL")!=std::string::npos) return ImplicitTopologyFailureKind::MaterialEvidence;
    for(const auto& e:diagnostics) {
        if(e.code.find("_UNSUPPORTED")!=std::string::npos || e.code.find("_UNRESOLVED")!=std::string::npos)
            return ImplicitTopologyFailureKind::Unsupported;
        if(e.code.find("TOPOLOGY_INPUT")!=std::string::npos || e.code.find("TOPOLOGY_ID")!=std::string::npos)
            return ImplicitTopologyFailureKind::Input;
    }
    return ImplicitTopologyFailureKind::GeometryInvariant;
}
namespace {
void finish_failure(ImplicitTopologyFailure& failure,const AnalysisWork& work) {
    if(work.failure) {
        bool present=false;
        for(const auto& e:failure.diagnostics)
            present|=e.code==work.failure->code && e.location==work.failure->location && e.message==work.failure->message;
        if(!present) failure.diagnostics.push_back(*work.failure);
    }
    failure.kind=topology_failure_kind(failure.diagnostics);
}
}
// Caching changes how cells are obtained, not what a formal graph publishes.
enum class GraphUse { Formal, InternalCarrier };

static Result<ImplicitTopologyOutcome> build_with_work(const CheckedDefinition& definition,ImplicitTopologyRequest request,
    AnalysisWork& work,const CartesianLeafSourceRef* leaf_source,SingleSourceMaterialQuota* quota,const AdaptiveMotherEdgeInventory* physical,
    GraphUse use) {
    const auto before=work.used;
    ImplicitTopologyOutcome out;
    ImplicitTopologyFailure failure;
    failure.stage="rule scope";failure.source=request.boundary.preparation.faces.source;
    try {
        if(leaf_source)check_leaf_source_work(work);
        AnalysisScope scope(work);
        if(request.version.empty()) fail("TOPOLOGY_INPUT_VERSION","formal graph requires a nonempty explicit version","request");
        if(definition.input().coordinates!=Coordinates::XYZ)
            fail("TOPOLOGY_COORDINATES_UNSUPPORTED","this constructor accepts physical Cartesian3 geometry only","request");
        auto rules=rule_sources_with_work(definition,work);
        if(!rules){rethrow_numeric_environment_failure(rules.diagnostics);fail(rules.diagnostics.front().code,rules.diagnostics.front().message,"rule scope");}
        if(!rules.value->complete) {
            failure.diagnostics=rules.value->diagnostics;
            fail("TOPOLOGY_MATERIAL_RULE_SCOPE","material rule source inspection is incomplete","rule scope");
        }
        for(const auto& source:rules.value->sources)
            if(source!=*failure.source) fail("TOPOLOGY_RULE_SOURCE_UNSUPPORTED","material rules require a source beyond this accepted single-active-source geometry","rule scope");
        failure.stage="common boundary";
        auto boundary=complex_with_physical_edges(definition,request.boundary,work,leaf_source,quota,physical);
        if(boundary)out.execution_report=boundary.value->execution_report;
        if(!boundary){rethrow_numeric_environment_failure(boundary.diagnostics);fail(boundary.diagnostics.front().code,boundary.diagnostics.front().message,"common boundary");}
        if(!boundary.value->complex) {
            if(use==GraphUse::Formal&&!leaf_source&&rules.value->sources.size()==1){
                if(auto signed_factor=try_signed_factor_topology_with_work(definition,request,nullptr,*boundary.value,work,before,quota))
                    return std::move(*signed_factor);
                if(auto rim=try_curved_rim_with_work(definition,request,nullptr,*boundary.value,work,before,quota))return std::move(*rim);
                if(auto section=try_section_product_mother_with_work(definition,request,nullptr,*boundary.value,work,before,quota))return std::move(*section);
                if(auto adaptive=try_public_adaptive_mother_with_work(definition,request,nullptr,*boundary.value,work,before,quota))
                    return std::move(*adaptive);
            }
            for(const auto& f:boundary.value->failures)
                failure.diagnostics.insert(failure.diagnostics.end(),f.diagnostics.begin(),f.diagnostics.end());
            out.boundary_failure=std::move(*boundary.value);
            fail("TOPOLOGY_BOUNDARY_INCOMPLETE","formal topology requires the complete accepted original common boundary","common boundary");
        }
        failure.stage="formal namespace";
        auto identity=topology_identity(definition,request,*boundary.value->complex);
        charge_record(2);
        auto input=std::make_shared<const ImplicitTopologyInput>(ImplicitTopologyInput{
            definition,std::move(request),std::move(*boundary.value->complex),std::move(identity)});
        auto data=std::make_shared<ImplicitTopologyData>();data->input=std::move(input);
        TopologyBuilder builder{*data,work};
        builder.location.source=failure.source;
        try {
            builder.location.stage="actual volume materials";topology_materials(builder);
            builder.location.cell.reset();builder.location.region.reset();
            builder.location.stage="unique physical face sides";topology_faces(builder);
            builder.location.cell.reset();builder.location.region.reset();builder.location.face.reset();
            builder.location.stage="formal uses and closure";topology_publish(builder);
            // Internal leaf graphs and signed-factor carriers are provenance
            // inputs to a different publisher. Preserve their original bytes.
            if(use==GraphUse::Formal)publish_formal_contacts(builder);
            builder.location.stage="publication checks";topology_validate(builder);
            builder.location.stage="signature";topology_signature(builder);
            if(work.failure) fail(work.failure->code,work.failure->message,"topology");
            data->used=difference(work.used,before);
            out.snapshot=ImplicitTopologyAccess::snapshot(std::move(data));
        } catch(const Failure& e) {
            failure=std::move(builder.location);failure.diagnostics.push_back(e.diagnostic);
            finish_failure(failure,work);out.failures.push_back(std::move(failure));
        }
    } catch(const Failure& e) {
        failure.diagnostics.push_back(e.diagnostic);finish_failure(failure,work);
        out.failures.push_back(std::move(failure));
    }
    out.consumption=difference(work.used,before);
    if(!out.snapshot&&out.execution_report){
        // As in the material bridge, stopped-report metadata retains the
        // actual worker work and includes the outer topology work in serial.
        const auto& original=*out.execution_report;
        auto report=std::make_shared<FaceExecutionData>();
        report->cells=original.cell_stage();report->faces=original.face_stage();report->failures=original.failures();
        report->total=out.consumption;
        report->serial=difference(difference(report->total,report->cells.consumption),report->faces.consumption);
        out.execution_report=FacesAccess::report(std::move(report));
    }
    return success(std::move(out));
}
Result<ImplicitTopologyOutcome> topology_with_work(const CheckedDefinition& definition,ImplicitTopologyRequest request,
    AnalysisWork& work,const CartesianLeafSourceRef* leaf_source){
    return build_with_work(definition,std::move(request),work,leaf_source,nullptr,nullptr,GraphUse::Formal);
}
Result<ImplicitTopologyOutcome> cached_donor_topology_with_work(const CheckedDefinition& definition,
    ImplicitTopologyRequest request,AnalysisWork& work,const CartesianLeafSourceRef& source,SingleSourceMaterialQuota* quota,
    const AdaptiveMotherEdgeInventory* physical){
    return build_with_work(definition,std::move(request),work,&source,quota,physical,GraphUse::InternalCarrier);
}
Result<ImplicitTopologyOutcome> signed_factor_carrier_topology_with_work(const CheckedDefinition& definition,
    ImplicitTopologyRequest policy,AnalysisWork& work,SingleSourceMaterialQuota* quota){
    return build_with_work(definition,std::move(policy),work,nullptr,quota,nullptr,GraphUse::InternalCarrier);
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
Result<ImplicitTopologyOutcome> build_implicit_topology(const CheckedDefinition& definition,ImplicitTopologyRequest request) {
    detail::AnalysisWork work{request.boundary.preparation.faces.budget,{}};
    return detail::topology_with_work(definition,std::move(request),work);
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)
