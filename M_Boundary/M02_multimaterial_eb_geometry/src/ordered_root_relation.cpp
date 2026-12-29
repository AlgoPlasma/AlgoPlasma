// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_relation_algebra.hpp"
#include <limits>
namespace algoplasma::geometry::implicit::detail {
RootRelationOutcome prove_root_order_residual(const RootRelationInput& input,AnalysisWork& work,const RootRelationLimits& limits){
    const auto before=work.used;RootRelationOutcome out;
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);
        // This adapter has one cumulative record quota: the parent Work. A
        // shadow quota must not reject before charge_record latches its cause.
        ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
        auto& w=ledger.w;root_relation::Algebra a(limits,w);
        if(limits.degree>8||limits.terms>128||limits.input_bits>512||limits.coefficient_bits>512||limits.derived_bits>8192||!limits.terms||limits.input_bits<2||limits.coefficient_bits<2||limits.derived_bits<2)a.unavailable("ORDERED_RELATION_LIMITS_UNSUPPORTED","private limits must be positive and within the bounded adapter capability");
        if((input.lower_increasing!=1&&input.lower_increasing!=-1)||(input.upper_increasing!=1&&input.upper_increasing!=-1))fail("ORDERED_RELATION_ORIENTATION","strict original derivative directions required","root relation");
        root_relation::Lowering lowering(input.definition,a);auto f=lowering.source(input.lower_source),g=lowering.source(input.upper_source);
        w.record(6);std::array<root_relation::Interval,3> box;
        for(unsigned i=0;i<3;++i){box[i]={a.original(input.lower[i]),a.original(input.upper[i])};w.comparison();if(box[i].lower>=box[i].upper)fail("ORDERED_RELATION_SCOPE","strict original closed intervals required","root relation");}
        // Original guards survive cancellation, annihilation and exponent zero.
        w.record(lowering.divisors.size());std::vector<RootRelationDivisor> obligations;obligations.reserve(lowering.divisors.size());
        for(const auto& divisor:lowering.divisors){auto range=root_relation::evaluate(divisor.numerator,box,a);w.comparison();if(range.lower<=0&&range.upper>=0)a.unavailable("ORDERED_RELATION_ORIGINAL_DOMAIN_UNRESOLVED","original divisor numerator has no strict whole-domain nonzero interval proof");obligations.push_back({divisor.node,a.save(divisor.numerator),root_relation::save(range,a)});}
        auto p=a.times(g.numerator,f.denominator),q=a.times(f.numerator,g.denominator);
        if(input.upper_increasing<0)p=a.scale(p,root_relation::Q(-1));
        if(input.lower_increasing<0)q=a.scale(q,root_relation::Q(-1));
        auto denominator=a.times(f.denominator,g.denominator);auto denominator_range=root_relation::evaluate(denominator,box,a);
        w.comparison();if(denominator_range.lower<=0&&denominator_range.upper>=0)a.unavailable("ORDERED_RELATION_DENOMINATOR_UNRESOLVED","residual denominator product has no strict whole-domain nonzero proof");
        w.record(2);std::vector<root_relation::Q> candidates;candidates.reserve(2);candidates.push_back(root_relation::Q(1));
        // Lexicographic exponent order is fixed. The highest common nonzero
        // monomial proposes a coefficient ratio, never a proof by itself.
        auto pi=p.rbegin(),qi=q.rbegin();
        while(pi!=p.rend()&&qi!=q.rend()){
            w.comparison();if(pi->first==qi->first){auto ratio=a.divide(pi->second,qi->second);w.comparison();if(ratio>0&&ratio!=1&&a.bits(ratio)<=limits.coefficient_bits){w.record();candidates.push_back(std::move(ratio));}break;}
            if(pi->first>qi->first)++pi;else ++qi;
        }
        for(const auto& lambda:candidates){
            auto residual=a.plus(p,a.scale(q,lambda),-1);auto range=root_relation::evaluate(residual,box,a);auto divided=root_relation::quotient(range,denominator_range,a);
            w.record();out.attempts.push_back({a.text(lambda),divided?std::optional<RootRelationInterval>(root_relation::save(*divided,a)):std::nullopt});
            w.comparison();if(!divided||divided->upper>=0)continue;
            ResidualRootOrderProof proof;w.record(32);
            auto source=[&](const SourceId& id,int increasing,const root_relation::Fraction& value){w.record(w.sum(id.value.size(),1));return RootRelationSource{id,increasing,a.save(value.numerator),a.save(value.denominator)};};
            proof.sources={source(input.lower_source,input.lower_increasing,f),source(input.upper_source,input.upper_increasing,g)};
            for(unsigned axis=0;axis<3;++axis){w.record(w.sum(input.lower[axis].size(),input.upper[axis].size()));proof.lower[axis]=input.lower[axis];proof.upper[axis]=input.upper[axis];}
            proof.positive_lambda=a.text(lambda);proof.p=a.save(p);proof.q=a.save(q);proof.residual=a.save(residual);proof.denominator_product=a.save(denominator);
            proof.denominator_range=root_relation::save(denominator_range,a);proof.residual_numerator_range=root_relation::save(range,a);proof.quotient_range=root_relation::save(*divided,a);proof.original_divisors=std::move(obligations);proof.attempts=std::move(out.attempts);proof.limits=limits;out.proof=std::move(proof);break;
        }
        if(!out.proof)out.diagnostics.push_back({"ORDERED_RELATION_INTERVAL_UNRESOLVED","bounded exact residual intervals did not have a strictly negative upper bound; no intersection claim","root relation"});
    }catch(const root_relation::NonCertificate& unavailable){out.diagnostics.push_back(unavailable.diagnostic);}
    out.consumption=difference(work.used,before);return out;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
