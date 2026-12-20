// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_geometry_detail.hpp"
#include "backend_failure_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include "numeric_execution.hpp"
#include <mpfr.h>
namespace algoplasma::geometry::implicit::detail::geometry_internal {
namespace {
struct Number {mpfr_t x;explicit Number(mpfr_prec_t p){mpfr_init2(x,p);}~Number(){mpfr_clear(x);}Number(const Number&)=delete;Number& operator=(const Number&)=delete;};
Q dyadic(mpfr_srcptr x,std::size_t precision,mpfr_rnd_t rounding,Work& w){
    w.record(precision*2+16);Number scaled(static_cast<mpfr_prec_t>(precision+8));mpfr_mul_2ui(scaled.x,x,precision,rounding);Q q;mpfr_get_z(mpq_numref(q.mpq()),scaled.x,rounding);mpz_set_ui(mpq_denref(q.mpq()),1);mpz_mul_2exp(mpq_denref(q.mpq()),mpq_denref(q.mpq()),precision);mpq_canonicalize(q.mpq());w.number(q);return q;
}
void validate_request(const NormalQueryRequest& r,Work& w){
    if(r.maximum_precision_bits<2||r.maximum_precision_bits>4096)support_internal::reject("GEOMETRY_NORMAL_PRECISION","precision cap must be in [2,4096]");
    // Width is an accuracy request, not an exact physical-point coordinate.
    // Validate the original bounded decimal without constructing 10^exponent;
    // a tiny valid target must reach the precision cap, not an input bit gate.
    const auto& s=r.maximum_component_width;
    auto reject=[](){support_internal::reject("GEOMETRY_NORMAL_WIDTH","positive bounded finite decimal width required");};
    if(s.empty()||s.size()>Limits::numeric_bytes)reject();
    auto digit=[](char c){return c>='0'&&c<='9';};std::size_t i=0;bool negative=false,nonzero=false,seen=false;
    if(s[i]=='+'||s[i]=='-'){negative=s[i]=='-';++i;}
    while(i<s.size()&&digit(s[i])){w.node();seen=true;nonzero|=s[i]!='0';++i;}
    if(i<s.size()&&s[i]=='.'){++i;while(i<s.size()&&digit(s[i])){w.node();seen=true;nonzero|=s[i]!='0';++i;}}
    if(!seen)reject();
    if(i<s.size()&&(s[i]=='e'||s[i]=='E')){++i;if(i<s.size()&&(s[i]=='+'||s[i]=='-'))++i;auto first=i;unsigned exponent=0;
        while(i<s.size()&&digit(s[i])){w.node();exponent=exponent*10+static_cast<unsigned>(s[i]-'0');if(exponent>static_cast<unsigned>(Limits::maximum_decimal_exponent))reject();++i;}if(i==first)reject();}
    if(i!=s.size()||negative||!nonzero)reject();
}
}
void validate_normal_request(const NormalQueryRequest& r,Work& w){validate_request(r,w);}
CertifiedNormal normalize(const P3& g,const NormalQueryRequest& request,Work& w){
    validate_request(request,w);Q maximum=0;for(const auto& x:g){w.number(x);w.comparison();auto a=x<0?-x:x;if(a>maximum)maximum=std::move(a);}
    CertifiedNormal out;out.exact_ray=w.codec(g);if(maximum==0){out.state=CertifiedNormalState::Undefined;return out;}
    P3 r;Q sum=0;for(unsigned i=0;i<3;++i){r[i]=w.div(g[i],maximum);sum=w.add(sum,w.mul(r[i],r[i]));}
    support_internal::require(sum>=1&&sum<=3,"GEOMETRY_NORMAL_SCALE","exact scaled squared norm must lie in [1,3]");
    NumericExecutionScope execution;
    ScopedMpfrEnvironment environment("finite geometric normal","normal enclosure requires verifiable thread-local MPFR state");
    auto precision=std::min<std::size_t>(64,request.maximum_precision_bits);
    for(;;){w.node();charge_refinement();w.record(w.product(24,precision+16));
        Number sl(precision),su(precision),nl(precision),nu(precision),rl(precision),ru(precision),lo(precision),hi(precision);
        Number width_lower(precision+8),returned_width(precision+8);
        w.record(request.maximum_component_width.size()+1);
        support_internal::require(mpfr_set_str(width_lower.x,request.maximum_component_width.c_str(),10,MPFR_RNDD)==0,"GEOMETRY_NORMAL_MPFR_WIDTH","validated width must parse into a directed MPFR bound");
        mpfr_set_q(sl.x,sum.mpq(),MPFR_RNDD);mpfr_set_q(su.x,sum.mpq(),MPFR_RNDU);mpfr_sqrt(nl.x,sl.x,MPFR_RNDD);mpfr_sqrt(nu.x,su.x,MPFR_RNDU);
        support_internal::require(mpfr_number_p(nl.x)&&mpfr_number_p(nu.x)&&mpfr_sgn(nl.x)>0,"GEOMETRY_NORMAL_MPFR_RANGE","MPFR exponent range cannot represent the certified positive norm");
        std::array<RationalInterval,3> bounds;bool reached=true;
        for(unsigned i=0;i<3;++i){w.node();mpfr_set_q(rl.x,r[i].mpq(),MPFR_RNDD);mpfr_set_q(ru.x,r[i].mpq(),MPFR_RNDU);
            if(r[i]>=0){mpfr_div(lo.x,rl.x,nu.x,MPFR_RNDD);mpfr_div(hi.x,ru.x,nl.x,MPFR_RNDU);}else{mpfr_div(lo.x,rl.x,nl.x,MPFR_RNDD);mpfr_div(hi.x,ru.x,nu.x,MPFR_RNDU);}
            support_internal::require(mpfr_number_p(lo.x)&&mpfr_number_p(hi.x),"GEOMETRY_NORMAL_MPFR_RANGE","unit enclosure must remain finite before dyadic conversion");
            auto lower=dyadic(lo.x,precision,MPFR_RNDD,w),upper=dyadic(hi.x,precision,MPFR_RNDU,w);w.comparison();support_internal::require(lower<=upper,"GEOMETRY_NORMAL_INTERVAL","directed unit enclosure inverted");auto actual_width=w.add(upper,-lower);
            // Returned endpoints lie on a 2^-p grid in [-1,1]. Their width is
            // exactly representable with p+8 significant bits. Comparing that
            // exact value to a LOWER bound of the requested decimal is safe.
            w.comparison();
            if(mpfr_zero_p(width_lower.x))reached&=actual_width==0;
            else{support_internal::require(mpfr_set_q(returned_width.x,actual_width.mpq(),MPFR_RNDN)==0,"GEOMETRY_NORMAL_MPFR_RANGE","returned dyadic width must be represented exactly");reached&=mpfr_cmp(returned_width.x,width_lower.x)<=0;}
            bounds[i]={w.text(lower),w.text(upper)};
        }
        out.unit_components=std::move(bounds);out.target_reached=reached;out.state=reached?CertifiedNormalState::Certified:CertifiedNormalState::Unresolved;
        if(reached||precision==request.maximum_precision_bits)return out;
        precision=std::min(request.maximum_precision_bits,precision*2);
    }
}
Result<OriginalNormalQuery> original_normals_with_work(const PiecewiseFaceSupportRef& ref,const P3& p,const NormalQueryRequest& request,AnalysisWork& work){
    const auto before=work.used;OriginalNormalQuery out;if(stopped(work)){if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{AnalysisScope scope(work);Ledger ledger(work);auto& w=ledger.w;validate_request(request,w);auto hit=face_query_with_work(ref,p,work);if(!hit)return {std::nullopt,hit.diagnostics};if(hit.value->state!=GeometryQueryState::Complete){out.diagnostics=hit.value->diagnostics;out.consumption=difference(work.used,before);return success(std::move(out));}
        out.state=GeometryQueryState::Complete;
        for(const auto& h:hit.value->pieces){w.node();const PiecewiseFacePieceRef* piece=nullptr;for(const auto& x:ref.pieces()){w.comparison();if(x.ordinal()==h.piece){piece=&x;break;}}support_internal::require(piece,"GEOMETRY_PIECE_OWNER","piece hit outside actual face owner");
            for(auto fi:h.source_facts){w.node();const auto& f=piece->source_facts().at(fi).record();if(!f.effective)continue;w.record(f.source.value.size()+1);OriginalPieceNormal n;n.piece=piece->ordinal();n.source=fi;n.original_source=f.source;n.differentiability=f.differentiability;
                w.record(f.positive_ray_keys.size());for(const auto& ray:f.positive_ray_keys){P3 g;for(unsigned i=0;i<3;++i)g[i]=w.derived(ray[i]);auto normal=normalize(g,request,w);if(!normal.target_reached)out.state=GeometryQueryState::Unresolved;n.normals.push_back(std::move(normal));}w.record();out.pieces.push_back(std::move(n));
            }
        }
        w.record();out.owner=std::make_shared<const PiecewiseFaceSupportRef>(ref);
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=OriginalNormalQuery{};out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail::geometry_internal
namespace algoplasma::geometry::implicit {
Result<OriginalNormalQuery> PiecewiseFaceSupportRef::effective_normals(const ExactPhysicalPoint& p,NormalQueryRequest r)const{
    detail::AnalysisWork work{r.budget,{}};const auto before=work.used;
    try{if(detail::geometry_internal::stopped(work)){OriginalNormalQuery out;if(work.failure)out.diagnostics.push_back(*work.failure);return detail::success(std::move(out));}detail::AnalysisScope scope(work);detail::geometry_internal::Ledger ledger(work);auto point=detail::geometry_internal::parse_point(p,ledger.w);auto result=detail::geometry_internal::original_normals_with_work(*this,point,r,work);if(result)result.value->consumption=detail::difference(work.used,before);return result;}
    catch(const detail::support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const detail::Failure& e){if(!work.failure)return detail::failure<OriginalNormalQuery>(e);OriginalNormalQuery out;out.consumption=detail::difference(work.used,before);out.diagnostics.push_back(*work.failure);return detail::success(std::move(out));}
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)
