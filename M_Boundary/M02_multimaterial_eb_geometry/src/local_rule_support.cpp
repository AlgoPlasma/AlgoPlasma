// SPDX-License-Identifier: GPL-3.0-only
#include "local_rule_support_detail.hpp"
#include "shared_analysis_budget.hpp"
#include <limits>

namespace algoplasma::geometry::implicit::detail {
struct LocalRuleSupportData {
    CheckedDefinition definition;
    std::vector<LocalRuleSourceSlot> universe;
    std::array<std::vector<Sign>,3> signs;
    std::array<RuleTruthTrace,3> actual;
    std::array<LocalRuleRegion,2> adjacent;
    std::vector<std::vector<Sign>> alphabets;
    std::vector<LocalRuleSupportRecord> decisions;
    LocalRuleSupportData(const CheckedDefinition& d,std::vector<LocalRuleSourceSlot> u,
        std::array<std::vector<Sign>,3> s,std::array<RuleTruthTrace,3> a,
        std::array<LocalRuleRegion,2> r,std::vector<std::vector<Sign>> letters,
        std::vector<LocalRuleSupportRecord> out)
        :definition(d),universe(std::move(u)),signs(std::move(s)),actual(std::move(a)),
         adjacent(std::move(r)),alphabets(std::move(letters)),decisions(std::move(out)){}
};
const CheckedDefinition& LocalRuleSupportRef::definition()const noexcept{return data_->definition;}
bool LocalRuleSupportRef::matches_definition(const CheckedDefinition& d)const noexcept {
    return &SupportAccess::definition(d)==&SupportAccess::definition(data_->definition);
}
const std::vector<LocalRuleSourceSlot>& LocalRuleSupportRef::universe()const noexcept{return data_->universe;}
const std::array<std::vector<Sign>,3>& LocalRuleSupportRef::signs()const noexcept{return data_->signs;}
const std::array<RuleTruthTrace,3>& LocalRuleSupportRef::actual_contexts()const noexcept{return data_->actual;}
const std::array<LocalRuleRegion,2>& LocalRuleSupportRef::adjacent_regions()const noexcept{return data_->adjacent;}
const std::vector<std::vector<Sign>>& LocalRuleSupportRef::alphabets()const noexcept{return data_->alphabets;}
const std::vector<LocalRuleSupportRecord>& LocalRuleSupportRef::decisions()const noexcept{return data_->decisions;}
std::weak_ptr<const void> LocalRuleSupportRef::lifetime()const noexcept{return data_;}

namespace {
struct InputError { Diagnostic diagnostic; };
[[noreturn]] void reject(const char* code,const char* message) {
    throw InputError{{code,message,"local rule support"}};
}
void increment(std::size_t& n) {
    if(n==std::numeric_limits<std::size_t>::max())
        fail("LOCAL_RULE_SUPPORT_COUNT","completed-assignment counter overflow","local rule support");
    ++n;
}
bool opposite(Sign a,Sign b) {
    return (a==Sign::Negative&&b==Sign::Positive)||(a==Sign::Positive&&b==Sign::Negative);
}
bool strict_symbol(Sign s){return s==Sign::Negative||s==Sign::Zero||s==Sign::Positive;}
void latch(AnalysisWork& work,const Diagnostic& diagnostic) {
    if(work.failure)return;
    if(work.shared&&work.shared->stopped())work.failure=analysis_failure_diagnostic(work.shared->failure_code());
    else work.failure=diagnostic;
}
bool already_stopped(AnalysisWork& work) {
    if(work.failure)return true;
    if(work.shared&&work.shared->stopped()) {
        work.failure=analysis_failure_diagnostic(work.shared->failure_code());return true;
    }
    return false;
}
LocalRuleSupportOutcome stopped(AnalysisWork& work,const AnalysisConsumption& before,
    const LocalRuleSupportProgress& progress,const Diagnostic& diagnostic) {
    latch(work,diagnostic);LocalRuleSupportOutcome out;out.diagnostics.push_back(*work.failure);
    out.consumption=difference(work.used,before);out.progress=progress;return out;
}
[[noreturn]] void incomplete(const std::vector<Diagnostic>& diagnostics) {
    if(diagnostics.empty())fail("LOCAL_RULE_SUPPORT_INVARIANT","incomplete original observation has no diagnostic","local rule support");
    const auto& d=diagnostics.front();fail(d.code,d.message,d.location);
}
}

class LocalRuleSupportBuilder {
public:
    LocalRuleSupportBuilder(const CheckedDefinition& definition,const LocalRuleSupportRequest& request,
        AnalysisWork& work,LocalRuleSupportProgress& progress)
        :definition_(definition),request_(request),work_(work),progress_(progress),original_(SupportAccess::definition(definition)){}
    LocalRuleSupportRef run() {
        discover();validate();observe_actual();make_alphabets();
        charge_record(request_.regular_geometry_candidates.size());decisions_.reserve(request_.regular_geometry_candidates.size());
        for(std::size_t i=0;i<universe_.size();++i) {
            charge_node();if(!candidate_[i])continue;
            decisions_.push_back(compare_candidate(i));increment(progress_.completed_candidates);
            progress_.observations_in_current_pair=0;
        }
        // Only this last owning allocation publishes a result. All temporary
        // decisions are discarded if any prior observation or allocation stops.
        charge_record();return LocalRuleSupportRef(std::make_shared<const LocalRuleSupportData>(definition_,
            std::move(universe_),std::move(signs_),std::move(actual_),std::move(adjacent_),
            std::move(alphabets_),std::move(decisions_)));
    }
private:
    static constexpr std::size_t missing=std::numeric_limits<std::size_t>::max();
    const CheckedDefinition& definition_;
    const LocalRuleSupportRequest& request_;
    AnalysisWork& work_;
    LocalRuleSupportProgress& progress_;
    const Definition& original_;
    std::vector<LocalRuleSourceSlot> universe_;
    std::vector<std::size_t> declaration_to_universe_;
    std::vector<bool> candidate_;
    std::array<std::vector<Sign>,3> signs_;
    std::array<RuleTruthTrace,3> actual_;
    std::array<LocalRuleRegion,2> adjacent_;
    std::vector<std::vector<Sign>> alphabets_;
    std::vector<LocalRuleSupportRecord> decisions_;

    void discover() {
        auto found=rule_sources_with_work(definition_,work_);
        if(!found)incomplete(found.diagnostics);
        if(!found.value->complete)incomplete(found.value->diagnostics);
        const auto n=original_.input.functions.size();charge_record(n);std::vector<bool> referenced(n,false);
        for(const auto& source:found.value->sources) {
            charge_node();charge_comparison();auto i=original_.functions.find(source.value);
            if(i==original_.functions.end()||i->second>=n||referenced[i->second])
                fail("LOCAL_RULE_SUPPORT_UNIVERSE","original syntax-source inventory is inconsistent","local rule support");
            referenced[i->second]=true;
        }
        charge_record(n);declaration_to_universe_.resize(n,missing);
        charge_record(found.value->sources.size());universe_.reserve(found.value->sources.size());
        // First syntax occurrence is deliberately not used as an output ordinal.
        for(std::size_t i=0;i<n;++i) {
            charge_node();if(!referenced[i])continue;
            declaration_to_universe_[i]=universe_.size();universe_.push_back({original_.input.functions[i].id,i});
        }
    }
    std::size_t source_index(const SourceId& id,const char* code) {
        charge_comparison();auto found=original_.functions.find(id.value);
        if(found==original_.functions.end()||declaration_to_universe_[found->second]==missing)
            reject(code,"source is not in the complete original syntactic universe");
        return declaration_to_universe_[found->second];
    }
    void validate() {
        const std::array<const std::vector<SourceEvidence>*,3> tables={&request_.face,&request_.minus,&request_.plus};
        for(std::size_t k=0;k<3;++k) {
            charge_node();const auto& table=*tables[k];
            if(table.size()!=universe_.size())reject("LOCAL_RULE_SUPPORT_CONTEXT","each actual context must cover U exactly once");
            charge_record(universe_.size());signs_[k].resize(universe_.size());
            charge_record(universe_.size());std::vector<bool> seen(universe_.size(),false);
            for(const auto& evidence:table) {
                charge_node();auto i=source_index(evidence.source,"LOCAL_RULE_SUPPORT_CONTEXT");
                if(seen[i]||evidence.domain!=Domain::Valid||!strict_symbol(evidence.sign)||evidence.diagnostics.size()>Limits::declarations)
                    reject("LOCAL_RULE_SUPPORT_CONTEXT","duplicate, invalid-domain, unresolved or malformed source evidence");
                seen[i]=true;signs_[k][i]=evidence.sign;
            }
        }
        if(request_.regular_geometry_candidates.size()>universe_.size())reject("LOCAL_RULE_SUPPORT_CANDIDATE","candidate count exceeds U");
        charge_record(universe_.size());candidate_.resize(universe_.size(),false);
        for(const auto& source:request_.regular_geometry_candidates) {
            charge_node();auto i=source_index(source,"LOCAL_RULE_SUPPORT_CANDIDATE");
            if(candidate_[i])reject("LOCAL_RULE_SUPPORT_CANDIDATE","duplicate geometric candidate");
            candidate_[i]=true;
        }
        for(std::size_t i=0;i<universe_.size();++i) {
            charge_node();const auto f=signs_[0][i],m=signs_[1][i],p=signs_[2][i];
            if(f!=Sign::Zero&&(m!=f||p!=f))reject("LOCAL_RULE_SUPPORT_CONTEXT","nonzero face symbol must retain its sign on both sides");
            if(candidate_[i]&&(f!=Sign::Zero||!opposite(m,p)))reject("LOCAL_RULE_SUPPORT_CANDIDATE","candidate needs a zero face and strictly opposite actual sides");
        }
    }
    RuleTruthTrace observe(const std::vector<SourceEvidence>& evidence) {
        auto out=observe_rules_with_work(definition_,evidence,work_);
        if(!out)incomplete(out.diagnostics);
        if(!out.value->interpretation.complete)incomplete(out.value->interpretation.query.diagnostics);
        if(out.value->rules.size()!=original_.input.rules.size())
            fail("LOCAL_RULE_SUPPORT_INVARIANT","original observer did not return every Region","local rule support");
        return std::move(*out.value);
    }
    LocalRuleRegion actual_region(const RuleTruthTrace& trace) {
        charge_node();const auto& q=trace.interpretation.query;
        if(q.state!=MaterialState::Interior||!q.material||q.confirmed_regions.size()!=1)
            reject("LOCAL_RULE_SUPPORT_SIDES","each actual side must be a complete unique Interior");
        for(std::size_t i=0;i<original_.input.rules.size();++i) {
            charge_node();charge_comparison();const auto& rule=original_.input.rules[i];
            if(rule.region!=q.confirmed_regions[0])continue;
            const auto& observed=trace.rules[i];
            if(rule.material!=*q.material||observed.region!=rule.region||observed.material!=rule.material||observed.truth!=RuleTruth::True)
                reject("LOCAL_RULE_SUPPORT_SIDES","actual confirmed Region differs from its original rule");
            return {rule.region,rule.material,i};
        }
        reject("LOCAL_RULE_SUPPORT_SIDES","actual side has no matching original Region");
    }
    void observe_actual() {
        actual_[0]=observe(request_.face);actual_[1]=observe(request_.minus);actual_[2]=observe(request_.plus);
        adjacent_[0]=actual_region(actual_[1]);adjacent_[1]=actual_region(actual_[2]);
        charge_comparison();
        if(adjacent_[0].material==adjacent_[1].material)
            reject("LOCAL_RULE_SUPPORT_SIDES","actual side materials must differ");
    }
    void make_alphabets() {
        charge_record(universe_.size());alphabets_.resize(universe_.size());
        constexpr Sign order[]={Sign::Negative,Sign::Zero,Sign::Positive};
        for(std::size_t i=0;i<universe_.size();++i) {
            charge_node();auto& letters=alphabets_[i];charge_record(3);letters.reserve(3);
            for(auto s:order) {
                charge_node();bool include=signs_[0][i]==s;
                if(signs_[0][i]==Sign::Zero)include|=signs_[1][i]==s||signs_[2][i]==s;
                if(include)letters.push_back(s);
            }
        }
    }
    LocalRuleSupportRecord compare_candidate(std::size_t source) {
        const auto n=universe_.size();charge_record(n);std::vector<SourceEvidence> evidence;evidence.reserve(n);
        charge_record(n);std::vector<std::size_t> digit(n,0);
        for(std::size_t i=0;i<n;++i){charge_node();evidence.push_back({universe_[i].source,alphabets_[i].front(),Domain::Valid,{}});}
        LocalRuleSupportRecord result{source,LocalRuleSupportKind::Unsupported,0,false,std::nullopt};
        for(;;) {
            charge_node();progress_.observations_in_current_pair=0;evidence[source].sign=Sign::Negative;
            auto negative=observe(evidence);progress_.observations_in_current_pair=1;
            evidence[source].sign=Sign::Positive;auto positive=observe(evidence);progress_.observations_in_current_pair=2;
            increment(result.assignments_examined);increment(progress_.completed_pairs);
            // Hypothetical material states are deliberately not used here.
            // Unknown remains a third truth value, and the minus Region wins ties.
            for(unsigned side=0;side<2;++side) {
                charge_node();charge_comparison();auto i=adjacent_[side].rule_index;
                auto a=negative.rules[i].truth,b=positive.rules[i].truth;if(a==b)continue;
                charge_record();charge_record(n-1);std::vector<LocalRuleSymbolBinding> assignment;assignment.reserve(n-1);
                for(std::size_t j=0;j<n;++j){charge_node();if(j!=source)assignment.push_back({j,evidence[j].sign});}
                result.kind=LocalRuleSupportKind::Supported;result.witness=LocalRuleSupportWitness{std::move(assignment),side,a,b};
                return result;
            }
            // A bounded mixed-radix counter avoids allocating or multiplying the
            // Cartesian product. Even no other variable has one empty assignment.
            bool carry=true;
            for(std::size_t j=n;j>0&&carry;) {
                --j;charge_node();if(j==source)continue;
                if(digit[j]+1<alphabets_[j].size()){++digit[j];carry=false;}
                else digit[j]=0;
                evidence[j].sign=alphabets_[j][digit[j]];
            }
            if(carry){result.exhaustive=true;return result;}
        }
    }
};

Result<LocalRuleSupportOutcome> local_rule_support_with_work(const CheckedDefinition& definition,
    const LocalRuleSupportRequest& request,AnalysisWork& work) {
    const auto before=work.used;LocalRuleSupportProgress progress;
    if(already_stopped(work))return success(stopped(work,before,progress,*work.failure));
    try {
        AnalysisScope scope(work); // Fresh setup errors retain the original outer boundary.
        try {
            LocalRuleSupportBuilder builder(definition,request,work,progress);
            auto ref=builder.run();LocalRuleSupportOutcome out;out.complete=true;out.support=std::move(ref);
            out.consumption=difference(work.used,before);out.progress=progress;return success(std::move(out));
        }catch(const InputError& e){return {std::nullopt,{e.diagnostic}};}
        catch(const Failure& e){return success(stopped(work,before,progress,e.diagnostic));}
    }catch(const Failure& e) {
        if(already_stopped(work))return success(stopped(work,before,progress,*work.failure));
        return failure<LocalRuleSupportOutcome>(e);
    }
    // bad_alloc and unexpected implementation/system exceptions propagate. They
    // are neither an Unsupported proof nor a fabricated budget diagnostic.
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
