// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_logic_detail.hpp"
#include "shared_analysis_budget.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Truth=RuleTruth;
struct Evidence {
    Truth truth=Truth::Unknown;
    std::set<std::size_t> zero,unresolved,invalid;
};
void merge(Evidence& a,const Evidence& b) {
    auto add=[](auto& target,const auto& source){for(auto item:source)if(!target.count(item)){charge_record();target.insert(item);}};
    add(a.zero,b.zero);add(a.unresolved,b.unresolved);add(a.invalid,b.invalid);
}
MaterialQuery execute_rules_observed(const Definition& definition,const std::vector<SourceEvidence>& values,
    std::vector<RuleTruthEntry>* observations) {
    if(observations) {charge_record(definition.rule_roots.size());observations->reserve(definition.rule_roots.size());}
    charge_record(definition.logic.size());std::vector<Evidence> logic(definition.logic.size());
    for(std::size_t i=0;i<logic.size();++i) {
        charge_node();const auto& node=definition.logic[i];auto& result=logic[i];
        if(node.op==Logic::Negative||node.op==Logic::Positive) {
            const auto& jet=values[node.a];
            if(jet.domain==Domain::Invalid){charge_record();result.invalid.insert(node.a);}
            else if(jet.domain==Domain::Unresolved){charge_record();result.unresolved.insert(node.a);}
            else {
                auto s=jet.sign;
                if(s==Sign::Zero){charge_record();result.zero.insert(node.a);}
                else if(s==Sign::Unresolved){charge_record();result.unresolved.insert(node.a);}
                else result.truth=(s==Sign::Negative)==(node.op==Logic::Negative)?Truth::True:Truth::False;
            }
        } else if(node.op==Logic::Not) {
            charge_record(logic[node.a].zero.size()+logic[node.a].unresolved.size()+logic[node.a].invalid.size());result=logic[node.a];
            if(result.truth!=Truth::Unknown)result.truth=result.truth==Truth::True?Truth::False:Truth::True;
        } else {
            const auto& a=logic[node.a];const auto& b=logic[node.b];bool conjunction=node.op==Logic::And;
            auto decisive=conjunction?Truth::False:Truth::True;
            if(a.truth==decisive||b.truth==decisive)result.truth=decisive;
            else {
                charge_record(a.zero.size()+a.unresolved.size()+a.invalid.size());result=a;merge(result,b);
                result.truth=a.truth==Truth::Unknown||b.truth==Truth::Unknown?Truth::Unknown:(conjunction?Truth::True:Truth::False);
            }
        }
    }
    MaterialQuery result;Evidence unknown;std::size_t confirmed=0;
    for(std::size_t i=0;i<definition.rule_roots.size();++i) {
        const auto& evidence=logic[definition.rule_roots[i]];
        if(observations) {
            charge_node();
            const auto& rule=definition.input.rules[i];
            observations->push_back({rule.region,rule.material,evidence.truth});
        }
        if(evidence.truth==Truth::True) {++confirmed;charge_record();result.confirmed_regions.push_back(definition.input.rules[i].region);result.material=definition.input.rules[i].material;}
        else if(evidence.truth==Truth::Unknown)merge(unknown,evidence);
    }
    for(auto i:unknown.zero){charge_record();result.zero_sources.push_back(definition.input.functions[i].id);}
    for(auto i:unknown.unresolved){charge_record();result.unresolved_sources.push_back(definition.input.functions[i].id);}
    for(auto i:unknown.invalid){charge_record();result.unresolved_sources.push_back(definition.input.functions[i].id);}
    if(confirmed>1) {
        result.state=MaterialState::RuleOverlap;result.material.reset();result.diagnostics.push_back({"RULE_OVERLAP","multiple strict region rules are confirmed on this domain","rules"});
    } else if(!unknown.invalid.empty()) {
        result.state=MaterialState::IllegalQuery;result.material.reset();
        for(auto i:unknown.invalid)for(const auto& diagnostic:values[i].diagnostics)result.diagnostics.push_back(diagnostic);
    } else if(!unknown.unresolved.empty()) {
        result.state=MaterialState::InsufficientEvidence;result.material.reset();
    } else if(!unknown.zero.empty()) {
        result.state=MaterialState::BoundaryCandidate;result.material.reset();
    } else if(confirmed==1)result.state=MaterialState::Interior;
    else {
        result.state=MaterialState::RuleGap;result.material.reset();result.diagnostics.push_back({"RULE_GAP","no strict region rule covers this domain","rules"});
    }
    return result;
}
void validate_evidence(const Definition& d,const std::vector<SourceEvidence>& supplied) {
    std::set<SourceId> seen;
    for(const auto& e:supplied) {
        if(!d.functions.count(e.source.value)||!seen.insert(e.source).second)fail("MATERIAL_EVIDENCE","unknown or duplicate source evidence",e.source.value);
        if(e.diagnostics.size()>Limits::declarations)fail("MATERIAL_EVIDENCE","too many input diagnostic entries",e.source.value);
        if(e.sign!=Sign::Negative&&e.sign!=Sign::Positive&&e.sign!=Sign::Zero&&e.sign!=Sign::Unresolved)fail("MATERIAL_EVIDENCE","invalid source sign",e.source.value);
        if(e.domain!=Domain::Valid&&e.domain!=Domain::Invalid&&e.domain!=Domain::Unresolved)fail("MATERIAL_EVIDENCE","invalid source domain",e.source.value);
    }
}
std::vector<SourceEvidence> ordered_evidence(const Definition& d,const std::vector<SourceEvidence>& supplied) {
    charge_record(d.roots.size());std::vector<SourceEvidence> values;values.reserve(d.roots.size());
    for(const auto& f:d.input.functions)values.push_back({f.id,Sign::Unresolved,Domain::Unresolved,{}});
    for(const auto& e:supplied){charge_record(e.diagnostics.size());values[d.functions.at(e.source.value)]=e;}
    return values;
}
void require_trace_work(AnalysisWork& work) {
    // charge() can accept a different resource after a local stop. The new
    // observation entry explicitly preserves its first cause before any charge.
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(work.shared&&work.shared->stopped()) {
        work.failure=analysis_failure_diagnostic(work.shared->failure_code());
        fail(work.failure->code,work.failure->message,work.failure->location);
    }
}
RuleTruthTrace stopped_trace(const Diagnostic& diagnostic) {
    RuleTruthTrace out;out.interpretation.complete=false;
    out.interpretation.query.diagnostics.push_back(diagnostic);return out;
}
}
MaterialQuery execute_rules(const Definition& definition,const std::vector<SourceEvidence>& values) {
    return execute_rules_observed(definition,values,nullptr);
}
Result<MaterialInterpretation> interpret_with_work(const CheckedDefinition& definition,const std::vector<SourceEvidence>& supplied,AnalysisWork& work) {
    try {
        const auto& d=SupportAccess::definition(definition);validate_evidence(d,supplied);
        auto before=work.used;AnalysisScope scope(work);MaterialInterpretation out;
        try {
            auto values=ordered_evidence(d,supplied);
            out.query=execute_rules(d,values);
        }catch(const Failure& e){out.complete=false;out.query.state=MaterialState::InsufficientEvidence;out.query.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){return failure<MaterialInterpretation>(e);}
}
Result<RuleTruthTrace> observe_rules_with_work(const CheckedDefinition& definition,const std::vector<SourceEvidence>& supplied,AnalysisWork& work) {
    try {
        const auto& d=SupportAccess::definition(definition);validate_evidence(d,supplied);
        // A stopped ledger bypasses even numeric-environment construction: a
        // later setup fault cannot replace an already established first cause.
        try {require_trace_work(work);}
        catch(const Failure& e){return success(stopped_trace(e.diagnostic));}
        const auto before=work.used;AnalysisScope scope(work);RuleTruthTrace out;
        try {
            auto values=ordered_evidence(d,supplied);
            out.interpretation.query=execute_rules_observed(d,values,&out.rules);
        }catch(const Failure& e) {
            out=stopped_trace(e.diagnostic);
        }
        out.interpretation.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){return failure<RuleTruthTrace>(e);}
}
Result<RuleSources> rule_sources_with_work(const CheckedDefinition& definition,AnalysisWork& work) {
    const auto& d=SupportAccess::definition(definition);auto before=work.used;RuleSources out;
    try {
        AnalysisScope scope(work);
        charge_record(d.roots.size());std::vector<bool> seen(d.roots.size(),false);
        for(const auto& n:d.logic){charge_node();if((n.op==Logic::Negative||n.op==Logic::Positive)&&!seen[n.a]){charge_record();out.sources.push_back(d.input.functions[n.a].id);seen[n.a]=true;}}
    }catch(const Failure& e){out.complete=false;out.diagnostics.push_back(e.diagnostic);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<SurfaceInterpretation> surfaces_with_work(const CheckedDefinition& definition,const SourceId& source,
    const SurfaceSideEvidence& negative,const SurfaceSideEvidence& positive,AnalysisWork& work) {
    try {
        const auto& input=definition.input();
        bool declared=false;
        for(const auto& f:input.functions) declared|=f.id==source;
        if(!declared) fail("SURFACE_PAIR","source must be declared","surface");
        for(const auto* side:{&negative,&positive}) {
            if(side->kind!=SurfaceSideKind::KnownMaterial && side->kind!=SurfaceSideKind::Exterior && side->kind!=SurfaceSideKind::Unresolved)
                fail("SURFACE_SIDE","unknown side-evidence kind","surface");
            if((side->kind==SurfaceSideKind::KnownMaterial)!=side->material.has_value())
                fail("SURFACE_SIDE","only KnownMaterial must carry exactly one actual material","surface");
            if(side->material && std::find(input.materials.begin(),input.materials.end(),*side->material)==input.materials.end())
                fail("SURFACE_PAIR","side material must be declared","surface");
        }
        const auto before=work.used;
        AnalysisScope scope(work);
        SurfaceInterpretation out;
        auto condition=[](const std::optional<MaterialId>& selector,const SurfaceSideEvidence& side) {
            if(!selector) return Truth::True;
            if(side.kind!=SurfaceSideKind::KnownMaterial) return Truth::Unknown;
            return *selector==*side.material?Truth::True:Truth::False;
        };
        try {
            for(std::size_t i=0;i<input.surfaces.size();++i) {
                charge_node();
                const auto& s=input.surfaces[i];
                if(s.source!=source) continue;
                auto a=condition(s.negative_material,negative);
                auto b=condition(s.positive_material,positive);
                // A known mismatch decides AND even if the other side is unknown.
                if(a==Truth::False || b==Truth::False) continue;
                if(a==Truth::True && b==Truth::True) {
                    charge_record();out.tags.push_back(s.tag);
                } else {
                    out.complete=false;
                    out.diagnostics.push_back({"SURFACE_SELECTOR_UNRESOLVED","surface selector needs material evidence unavailable on an actual side","surfaces/"+std::to_string(i)});
                }
            }
        } catch(const Failure& e) {out.complete=false;out.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);
        return success(std::move(out));
    }catch(const Failure& e){return failure<SurfaceInterpretation>(e);}
}
Result<SurfaceInterpretation> surfaces_with_work(const CheckedDefinition& definition,const SourceId& source,
    const MaterialId& negative,const MaterialId& positive,AnalysisWork& work) {
    return surfaces_with_work(definition,source,SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,negative},
        SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,positive},work);
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
Result<MaterialInterpretation> interpret_material(const CheckedDefinition& d,const std::vector<SourceEvidence>& e,const AnalysisBudget& b){detail::AnalysisWork work{b,{}};return detail::interpret_with_work(d,e,work);}
Result<RuleSources> rule_sources(const CheckedDefinition& d,const AnalysisBudget& b){detail::AnalysisWork work{b,{}};return detail::rule_sources_with_work(d,work);}
Result<SurfaceInterpretation> matching_surfaces(const CheckedDefinition& d,const SourceId& s,const MaterialId& n,const MaterialId& p,const AnalysisBudget& b){detail::AnalysisWork work{b,{}};return detail::surfaces_with_work(d,s,n,p,work);}
Result<SurfaceInterpretation> matching_surfaces(const CheckedDefinition& d,const SourceId& s,const SurfaceSideEvidence& n,const SurfaceSideEvidence& p,const AnalysisBudget& b){detail::AnalysisWork work{b,{}};return detail::surfaces_with_work(d,s,n,p,work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
