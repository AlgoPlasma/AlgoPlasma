// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_planned_detail.hpp"
#include "backend_failure_detail.hpp"
#include "regular_double_cap_mother.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
void charge_zero_set_copy(const ZeroSetCertificate& proof) {
    charge_record();
    charge_record(proof.ordinal_map.size());
}
namespace {
void charge_coordinate_copy(const CoordinateProof& proof) {
    charge_record();
    charge_record(proof.point_values.size());
    for(const auto& zero:proof.zero_sets) charge_zero_set_copy(zero);
}
}
void charge_match_copy(const SupportMatchCertificate& proof) {
    charge_record();
    for(const auto& coordinate:proof.endpoint_proofs) charge_coordinate_copy(coordinate);
    for(const auto& zero:proof.zero_sets) charge_zero_set_copy(zero);
}
void charge_equality_copy(const EventEquality& proof) {
    charge_record();
    for(const auto& coordinate:proof.coordinates) charge_coordinate_copy(coordinate);
}
ComplexBuilder::ComplexBuilder(ComplexData& data,AnalysisWork& ledger)
    :out(data),work(ledger),roots(data.input->comparisons,ledger,data.input->request.maximum_proofs,&proofs) {}
void ComplexBuilder::candidate() {
    if(candidates>=request().maximum_candidates)
        fail("COMPLEX_CANDIDATE_BUDGET","candidate combination quota exhausted before inspection","complex");
    if(planned_execution)planned_execution->reserve(RefinementCapacity::Candidates);
    ++candidates;
    charge_node();
}
int ComplexBuilder::order(const BoundaryCoordinate& a,const BoundaryCoordinate& c) {
    auto result=roots.compare(a,c);
    if(result==RootOrder::Unresolved)
        fail("COMPLEX_COMPARISON_UNRESOLVED","original coordinate order cannot be proved under the remaining allowances","complex order");
    return result==RootOrder::Less?-1:result==RootOrder::Greater?1:0;
}
void ComplexBuilder::require(bool value,const char* code,const char* message) {
    if(!value) fail(code,message,"complex validation");
}
namespace {
ComplexFailureKind classify(const std::vector<Diagnostic>& diagnostics) {
    if(backend_resource_failure(diagnostics)) return ComplexFailureKind::BudgetExhausted;
    for(const auto& d:diagnostics) {
        if(d.code.find("_UNRESOLVED")!=std::string::npos) return ComplexFailureKind::UnresolvedComparison;
        if(d.code.find("_UNSUPPORTED")!=std::string::npos) return ComplexFailureKind::UnsupportedCorrespondence;
    }
    return ComplexFailureKind::InvariantFailure;
}
void append(std::string& target,const std::string& part,std::size_t maximum) {
    auto prefix=std::to_string(part.size());
    if(target.size()>maximum || prefix.size()+1>maximum-target.size() ||
       part.size()>maximum-target.size()-prefix.size()-1)
        fail("COMPLEX_SIGNATURE_BUDGET","canonical signature limit exceeded before append","signature");
    target+=prefix;target+=':';target+=part;
}
}
void serialize_complex(ComplexBuilder& b) {
    if(b.out.input->planned){serialize_planned_complex(b);return;}
    auto& output=b.out.signature;
    auto add=[&](const std::string& value){append(output,value,b.request().maximum_signature_characters);};
    add("BoundaryComplex-II-v1");
    add(b.preparation().definition_key());
    add(b.request().preparation.faces.geometry_version);
    for(const auto& vertex:b.out.vertices) {
        add("vertex");add(vertex.key());add(carrier_key(vertex.carrier()));
        for(const auto& c:vertex.coordinates()) add(coordinate_key(c));
        for(const auto& origin:vertex.origins()) add(point_origin_key(origin));
    }
    for(const auto& curve:b.out.curves) {
        add("curve");add(curve.key());add(curve.branch_key());add(carrier_key(curve.carrier()));
        add(std::to_string(curve.single_chart()->parameter_axis()));
        for(const auto& endpoint:*curve.end_occurrences()) add(endpoint.vertex.key());
        for(const auto& piece:curve.single_chart()->backing_pieces()) {
            add(atom_origin_key(piece.atom));add(std::to_string(piece.parameter_direction));
            for(const auto& c:piece.chart_domain) add(coordinate_key(c));
            for(const auto& c:piece.original_domain) add(coordinate_key(c));
        }
    }
    for(const auto& use:b.out.uses) {
        add("use");add(use.face.key());add(use.curve.key());add(use.occurrence);
        add(std::to_string(use.parameter_direction));
        for(const auto& piece:use.pieces) add(std::to_string(piece.id().value));
    }
    for(const auto& use:b.out.point_uses) {
        add("point-use");add(use.face.key());add(use.vertex.key());add(use.occurrence);
        add(use.isolated?"isolated":"sector");
        for(auto branch:use.branches) add(std::to_string(branch.use.value));
    }
    for(const auto& coverage:b.out.coverage) {
        add("coverage");add(atom_origin_key(coverage.atom));
        for(const auto& piece:coverage.open_intervals) add(std::to_string(piece.id().value));
        for(const auto& cut:coverage.interior_cuts) {add(std::get<BoundaryVertexRef>(cut.target).key());add(coordinate_key(cut.original_parameter));}
        if(coverage.point) {
            if(auto vertex=std::get_if<BoundaryVertexRef>(&coverage.point->target))add(vertex->key());
            else {const auto& address=std::get<CurveInteriorAddress>(coverage.point->target);add(address.curve.key());add(coordinate_key(address.parameter));}
        }
    }
}
Result<BoundaryComplexOutcome> complex_with_physical_edges(const CheckedDefinition& definition,BoundaryComplexRequest request,AnalysisWork& work,const CartesianLeafSourceRef* leaf_source,SingleSourceMaterialQuota* quota,const AdaptiveMotherEdgeInventory* physical,const ActiveCartesianCells* active) {
    const auto before=work.used;
    BoundaryComplexOutcome outcome;
    BoundaryComplexFailure failed;
    failed.stage="preparation";
    try {
        if(leaf_source)check_leaf_source_work(work);
        AnalysisScope scope(work);
        auto prepared=preparation_with_physical_edges(definition,request.preparation,work,leaf_source,quota,physical,active);
        if(prepared)outcome.execution_report=prepared.value->execution_report;
        if(!prepared) {
            failed.diagnostics=prepared.diagnostics;
            failed.kind=classify(failed.diagnostics);
            outcome.failures.push_back(std::move(failed));
        } else if(!prepared.value->preparation) {
            outcome.preparation_failures=std::move(prepared.value->failures);
            outcome.face_failures=std::move(prepared.value->face_failures);
            for(const auto& p:outcome.preparation_failures)
                failed.diagnostics.insert(failed.diagnostics.end(),p.diagnostics.begin(),p.diagnostics.end());
            for(const auto& f:outcome.face_failures) {
                failed.diagnostics.insert(failed.diagnostics.end(),f.diagnostics.begin(),f.diagnostics.end());
                for(const auto& a:f.cell_attempts) failed.diagnostics.insert(failed.diagnostics.end(),a.diagnostics.begin(),a.diagnostics.end());
                for(const auto& a:f.face_attempts) failed.diagnostics.insert(failed.diagnostics.end(),a.diagnostics.begin(),a.diagnostics.end());
            }
            if(work.failure) failed.diagnostics.push_back(*work.failure);
            failed.kind=classify(failed.diagnostics);
            outcome.failures.push_back(std::move(failed));
        } else {
            bool algebraic=false;
            for(const auto& cell:prepared.value->preparation->assembly().cells())algebraic|=cell.partition.route()==CellRoute::MonotoneAlgebraic;
            for(const auto& face:prepared.value->preparation->assembly().faces())algebraic|=face.analysis.backend()==AreaBackend::Algebraic;
            if(algebraic){
                auto capacities=planned_capacities();
                if(quota){
                    // The new Material policy has one finite parent work
                    // allowance; do not silently import smaller legacy
                    // construction-table defaults into this separate owner.
                    auto n=work.budget.maximum_records;
                    capacities={n,n,n,n,n,n};
                }
                auto planned=planned_from_preparation_with_work(std::move(request),*prepared.value->preparation,{},work,capacities,&before,true);
                if(planned){planned.value->execution_report=std::move(outcome.execution_report);planned.value->consumption=difference(work.used,before);}
                return planned;
            }
            failed.stage="comparison registry";
            auto comparisons=comparison_geometry(*prepared.value->preparation,work);
            charge_record(2);
            auto input=std::make_shared<const ComplexInput>(ComplexInput{std::move(request),
                std::move(*prepared.value->preparation),std::move(comparisons)});
            auto data=std::make_shared<ComplexData>();
            data->input=std::move(input);
            ComplexBuilder builder{*data,work};
            try {
                builder.location.stage="joint point classes";register_point_classes(builder);
                builder.location.stage="physical support correspondence";match_original_atoms(builder);
                builder.location.stage="common refinement";refine_boundaries(builder);
                builder.location.stage="complete original coverage";build_coverage(builder);
                builder.location.stage="validation";validate_complex(builder);
                builder.location.stage="canonical signature";serialize_complex(builder);
                if(work.failure) fail(work.failure->code,work.failure->message,"complex");
                for(const auto& certificate:builder.roots.certificates()) charge_zero_set_copy(certificate);
                data->zero_sets=builder.roots.certificates();
                data->used=difference(work.used,before);
                outcome.complex=ComplexAccess::complex(std::move(data));
            } catch(const Failure& e) {
                failed=std::move(builder.location);
                failed.diagnostics.push_back(e.diagnostic);
                failed.kind=classify(failed.diagnostics);
                outcome.failures.push_back(std::move(failed));
            }
        }
    } catch(const Failure& e) {
        failed.diagnostics.push_back(e.diagnostic);
        failed.kind=classify(failed.diagnostics);
        outcome.failures.push_back(std::move(failed));
    }
    outcome.consumption=difference(work.used,before);
    return success(std::move(outcome));
}
Result<BoundaryComplexOutcome> complex_with_work(const CheckedDefinition& definition,BoundaryComplexRequest request,AnalysisWork& work,const CartesianLeafSourceRef* leaf_source,SingleSourceMaterialQuota* quota,const ActiveCartesianCells* active){
    return complex_with_physical_edges(definition,std::move(request),work,leaf_source,quota,nullptr,active);
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
const BoundaryComplexRequest& BoundaryComplex::request() const noexcept{return data_->input->request;}
const BoundaryPreparation& BoundaryComplex::preparation() const noexcept{return data_->input->preparation;}
const std::vector<BoundaryVertexRef>& BoundaryComplex::vertices() const noexcept{return data_->vertices;}
const std::vector<BoundaryCurveRef>& BoundaryComplex::curves() const noexcept{return data_->curves;}
const std::vector<FaceBoundaryUse>& BoundaryComplex::face_uses() const noexcept{return data_->uses;}
const std::vector<FacePointUse>& BoundaryComplex::point_uses() const noexcept{return data_->point_uses;}
const std::vector<BoundaryCoverage>& BoundaryComplex::coverage() const noexcept{return data_->coverage;}
const std::vector<ZeroSetCertificate>& BoundaryComplex::zero_set_certificates() const noexcept{return data_->zero_sets;}
const std::string& BoundaryComplex::signature() const noexcept{return data_->signature;}
const AnalysisConsumption& BoundaryComplex::consumption() const noexcept{return data_->used;}
Result<BoundaryComplexOutcome> build_boundary_complex(const CheckedDefinition& d,BoundaryComplexRequest r) {
    detail::AnalysisWork work{r.preparation.faces.budget,{}};
    return detail::complex_with_work(d,std::move(r),work);
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
