// SPDX-License-Identifier: GPL-3.0-only
#include "exact_quarter_turn.hpp"
#include "finite_geometry_detail.hpp"
#include "coupled_fiber_queries.hpp"
#include "mother_geometry_detail.hpp"
#include "signed_factor_plane.hpp"
#include "curved_rim_topology.hpp"
#include "independent_section_queries.hpp"
#include "section_sweep_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail::finite_internal {
namespace {
struct ExactJet {
    Q value=0;
    P3 gradient{};
    bool exact=false,smooth=false,invalid=false;
    // A pi-scaled jet stores only the rational coefficient and its
    // derivative. Never expose either as the value or gradient of pi*q.
    bool pi_scaled=false,interval_gradient=false;
};
Q power(Q a,unsigned n,Work& w){Q out=1;while(n){w.node();if(n&1)out=w.mul(out,a);n>>=1;if(n)a=w.mul(a,a);}return out;}
/// Point arithmetic on the already checked original DAG, not a new parser,
/// geometry partition, simplification or replacement source. Unsupported nodes
/// retain the original interval evaluator fallback; all operands keep domains.
std::vector<ExactJet> exact_jets(const CheckedDefinition& definition,std::size_t last,const P3& p,Work& w){
    const auto& d=SupportAccess::definition(definition);
    const auto count=w.sum(last,1);
    w.record(w.product(12,count));std::vector<ExactJet> values(count);
    for(std::size_t i=0;i<count;++i){
        w.node();const auto& n=d.nodes[i];auto& out=values[i];
        if(n.op==Op::Number){out.value=native_decimal(n.token,w);out.exact=out.smooth=true;continue;}
        if(n.op==Op::Coordinate){out.value=p[n.coordinate];out.gradient[n.coordinate]=1;out.exact=out.smooth=true;continue;}
        if(n.op==Op::Pi){out.pi_scaled=out.smooth=true;out.value=1;continue;}
        const auto& a=values[n.a];const auto& b=values[n.b];
        bool binary=n.op==Op::Add||n.op==Op::Subtract||n.op==Op::Multiply||n.op==Op::Divide||n.op==Op::Power||n.op==Op::Min||n.op==Op::Max;
        if(a.invalid||(binary&&b.invalid)){out.invalid=true;continue;}
        if((!a.exact&&!a.pi_scaled)||(binary&&!b.exact&&!b.pi_scaled))continue;
        if(n.op==Op::Sin||n.op==Op::Cos){
            const bool sine=n.op==Op::Sin;
            if(a.pi_scaled){
                w.node();
                const auto turn=exact_quarter_turn(a.value.mpq());
                if(!turn)continue;
                out.exact=true;out.smooth=a.smooth;
                out.value=sine?turn->sine:turn->cosine;
                // At a stationary phase the chain rule gives an exact
                // zero. Otherwise a nonconstant phase retains its pi.
                const bool stationary=(sine?turn->cosine:turn->sine)==0;
                out.interval_gradient=!stationary&&(a.interval_gradient||a.gradient!=P3{});
            }else if(a.value==0){
                if(sine)out=a;
                else{out.value=1;out.exact=true;out.smooth=a.smooth;}
            }
            continue;
        }
        if(a.pi_scaled||(binary&&b.pi_scaled)){
            const bool linear=n.op==Op::Negate||n.op==Op::Reference||
                ((n.op==Op::Add||n.op==Op::Subtract)&&a.pi_scaled&&b.pi_scaled)||
                (n.op==Op::Multiply&&a.pi_scaled!=b.pi_scaled)||
                (n.op==Op::Divide&&!b.pi_scaled);
            if(!linear)continue;
            out.pi_scaled=true;
        }else out.exact=true;
        out.smooth=a.smooth&&(!binary||b.smooth);
        out.interval_gradient=a.interval_gradient||(binary&&b.interval_gradient);
        switch(n.op){
        case Op::Reference:out=a;break;
        case Op::Negate:out.value=-a.value;for(unsigned k=0;k<3;++k)out.gradient[k]=-a.gradient[k];break;
        case Op::Exp:
            if(a.value==0){out.value=1;out.gradient=a.gradient;}
            else{out.exact=false;out.smooth=false;}
            break;
        case Op::Add:case Op::Subtract:{int s=n.op==Op::Add?1:-1;out.value=w.add(a.value,s*b.value);for(unsigned k=0;k<3;++k)out.gradient[k]=w.add(a.gradient[k],s*b.gradient[k]);break;}
        case Op::Multiply:out.value=w.mul(a.value,b.value);for(unsigned k=0;k<3;++k)out.gradient[k]=w.add(w.mul(a.gradient[k],b.value),w.mul(a.value,b.gradient[k]));break;
        case Op::Divide:
            if(b.value==0){out.exact=out.pi_scaled=false;out.invalid=true;break;}
            out.value=w.div(a.value,b.value);for(unsigned k=0;k<3;++k)out.gradient[k]=w.div(w.add(w.mul(a.gradient[k],b.value),-w.mul(a.value,b.gradient[k])),w.mul(b.value,b.value));break;
        case Op::Power:{
            if(!d.nodes[n.b].constant||mpz_cmp_ui(mpq_denref(b.value.mpq()),1)!=0||b.value < -1024||b.value > 1024){out.exact=false;break;}
            int exponent=static_cast<int>(mpz_get_si(mpq_numref(b.value.mpq())));
            if(exponent<0&&a.value==0){out.exact=false;out.invalid=true;break;}
            if(exponent==0){out.value=1;out.smooth=true;break;}
            out.value=power(a.value,static_cast<unsigned>(std::abs(exponent)),w);if(exponent<0)out.value=w.div(1,out.value);
            auto factor=exponent>0?w.mul(Q(exponent),power(a.value,static_cast<unsigned>(exponent-1),w)):w.div(w.mul(Q(exponent),out.value),a.value);
            for(unsigned k=0;
            k<3;
            ++k)out.gradient[k]=w.mul(factor,a.gradient[k]);
            break;
        }
        case Op::Sqrt:{
            if(a.value<0){out.exact=false;out.invalid=true;break;}
            auto n=mpq_numref(a.value.mpq()),d=mpq_denref(a.value.mpq());
            w.record(w.sum(w.number_bits(a.value),2));
            if(!mpz_perfect_square_p(n)||!mpz_perfect_square_p(d)){out.exact=false;break;}
            mpz_sqrt(mpq_numref(out.value.mpq()),n);mpz_sqrt(mpq_denref(out.value.mpq()),d);w.number(out.value);
            if(out.value==0)out.smooth=false;
            else for(unsigned k=0;k<3;++k)out.gradient[k]=w.div(a.gradient[k],w.mul(2,out.value));
            break;
        }
        case Op::Abs:out.value=a.value<0?-a.value:a.value;if(a.value==0)out.smooth=false;else for(unsigned k=0;k<3;++k)out.gradient[k]=a.value<0?-a.gradient[k]:a.gradient[k];break;
        case Op::Min:case Op::Max:
            if(a.value==b.value){out.value=a.value;out.smooth=a.smooth&&b.smooth&&a.gradient==b.gradient;out.gradient=a.gradient;}
            else out=(n.op==Op::Min?a.value<b.value:a.value>b.value)?a:b;
            break;
        default:out.exact=false;out.smooth=false;break;
        }
    }
    return values;
}
ExactJet exact_point(const CheckedDefinition& definition,std::size_t root,const P3& p,Work& w){
    return std::move(exact_jets(definition,root,p,w)[root]);
}
Bounds enclosure(const Q& q){Rational r;mpq_set(r.get_mp(),q.mpq());return outward(r,r);}
}
std::optional<Q> original_exact_node_value(const CheckedDefinition& definition,std::size_t node,const P3& p,Work& w){
    const auto exact=exact_point(definition,node,p,w);
    return exact.exact?std::optional<Q>(exact.value):std::nullopt;
}
std::vector<std::optional<Q>> original_exact_node_values(const CheckedDefinition& definition,
    const std::vector<std::size_t>& nodes,const P3& p,Work& w){
    if(nodes.empty())return {};
    std::size_t last=0;
    for(auto node:nodes){w.node();last=std::max(last,node);}
    // One walk in the original checked DAG serves all actual product factors.
    const auto values=exact_jets(definition,last,p,w);
    w.record(nodes.size());std::vector<std::optional<Q>> result;result.reserve(nodes.size());
    for(auto node:nodes){
        w.node();const auto& value=values[node];result.push_back(value.exact?std::optional<Q>(value.value):std::nullopt);
    }
    return result;
}
Result<FiniteSourceQuery> original_point_with_work(const CheckedDefinition& definition,const SourceId& source,const P3& point,AnalysisWork& work){
    const auto before=work.used;if(geometry_internal::stopped(work))return success(stopped<FiniteSourceQuery>(work,before));
    FiniteSourceQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        const auto& ast=SupportAccess::definition(definition);
        auto index=ast.functions.find(source.value);
        support_internal::require(index!=ast.functions.end(),"FINITE_SOURCE_ID","original source missing from its actual definition");
        auto exact=exact_point(definition,ast.roots.at(index->second),point,w);
        if(exact.exact&&!exact.interval_gradient){
            out.domain=Domain::Valid;out.value=enclosure(exact.value);out.exact_value=w.text(exact.value);
            out.smoothness=exact.smooth?Smoothness::Smooth:Smoothness::NonsmoothCandidate;
            if(exact.smooth){out.exact_gradient=w.codec(exact.gradient);std::array<Bounds,3> gradient;for(unsigned k=0;k<3;++k)gradient[k]=enclosure(exact.gradient[k]);out.gradient=gradient;}
            out.state=GeometryQueryState::Complete;
        }else{
            // A binary64 box encloses the exact rational point. It is never
            // reinterpreted as that point, and an uncertain zero is unresolved.
            w.record(w.product(16,SupportAccess::definition(definition).nodes.size()));
            auto prepared=prepare(definition);if(!prepared){rethrow_numeric_environment_failure(prepared.diagnostics);return {std::nullopt,prepared.diagnostics};}
            auto workspace=prepared.value->make_workspace();Box box;for(unsigned k=0;k<3;++k)box[k]=enclosure(point[k]);
            charge_evaluation();auto q=workspace.evaluate(source,box);if(!q){rethrow_numeric_environment_failure(q.diagnostics);return {std::nullopt,q.diagnostics};}
            rethrow_numeric_environment_failure(q.value->diagnostics);out.domain=q.value->domain;out.smoothness=q.value->smoothness;
            out.value=q.value->value;out.gradient=q.value->derivative;out.diagnostics=std::move(q.value->diagnostics);
            if(exact.exact&&out.domain==Domain::Valid){
                out.value=enclosure(exact.value);out.exact_value=w.text(exact.value);
            }else if(out.domain==Domain::Valid&&out.value&&out.value->lower<=0&&out.value->upper>=0){
                std::array<Rational,3> p;
                for(unsigned i=0;i<3;++i)mpq_set(p[i].get_mp(),point[i].mpq());
                if(auto tight=trigonometric_point_bounds(definition,source,p,remaining_line_budget(work))){
                    out.value->lower=std::max(out.value->lower,tight->lower);
                    out.value->upper=std::min(out.value->upper,tight->upper);
                    support_internal::require(out.value->lower<=out.value->upper,"FINITE_SOURCE_INCONSISTENT",
                        "independent enclosures of the same original value must intersect");
                }
            }
            out.state=out.domain==Domain::Unresolved?GeometryQueryState::Unresolved:GeometryQueryState::Complete;
        }
        w.record();
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=stopped<FiniteSourceQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<FiniteSourceQuery> source_with_work(const SourceSupportRef& ref,const P3& point,AnalysisWork& work){
    const auto* ordered=ordered_face(ref.piece().face().original_geometry());
    const auto* mother=ordered?ordered->mother():nullptr;
    if(mother&&mother->owner->coupled_fiber)return fiber_source_query(*mother->owner->coupled_fiber,ref,point,work);
    const auto* sweep=mother?mother->owner->section_sweep.get():nullptr;
    auto result=sweep?(sweep->independent?independent_section_source_with_work(*mother->owner,ref.source(),point,work):
        sweep_source_with_work(*sweep->proof,point,work)):
        mother&&mother->owner->strict_section?section_source_with_work(*mother->owner->strict_section,point,work):
        mother&&mother->owner->curved_rim?curved_rim_source_with_work(*mother->owner->curved_rim,point,work):
        mother&&mother->owner->signed_factor?signed_factor_source_with_work(*mother->owner->signed_factor,point,work):
        original_point_with_work(ref.definition(),ref.source(),point,work);
    if(result&&result.value->state!=GeometryQueryState::Stopped)result.value->owner=ref;
    return result;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:43 +0800 | Kunpeng Zhong | edit (Codex-assisted)
