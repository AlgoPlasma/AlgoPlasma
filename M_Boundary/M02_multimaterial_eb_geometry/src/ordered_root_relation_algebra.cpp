// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_relation_algebra.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail::root_relation {
[[noreturn]] void Algebra::unavailable(const char* code,const char* message)const{throw NonCertificate{{code,message,"original root relation"}};}
std::size_t Algebra::bits(const Q& q)const{return geometry_internal::Work::number_bits(q);}
Q Algebra::add(const Q& a,const Q& b){
    work.node();using W=geometry_internal::Work;
    if(std::max(W::numerator_bits(a)+W::denominator_bits(b),W::numerator_bits(b)+W::denominator_bits(a))+1>limits.derived_bits||W::denominator_bits(a)+W::denominator_bits(b)>limits.derived_bits)unavailable("ORDERED_RELATION_DERIVED_LIMIT","sum forecast exceeds private derived-bit capability");
    work.record();return Q(a+b);
}
Q Algebra::multiply(const Q& a,const Q& b){
    work.node();using W=geometry_internal::Work;
    if(W::numerator_bits(a)+W::numerator_bits(b)>limits.derived_bits||W::denominator_bits(a)+W::denominator_bits(b)>limits.derived_bits)unavailable("ORDERED_RELATION_DERIVED_LIMIT","product forecast exceeds private derived-bit capability");
    work.record();return Q(a*b);
}
Q Algebra::divide(const Q& a,const Q& b){
    work.node();using W=geometry_internal::Work;
    if(b==0)unavailable("ORDERED_RELATION_DIVISOR_UNRESOLVED","zero exact divisor cannot support a residual certificate");
    if(W::numerator_bits(a)+W::denominator_bits(b)>limits.derived_bits||W::denominator_bits(a)+W::numerator_bits(b)>limits.derived_bits)unavailable("ORDERED_RELATION_DERIVED_LIMIT","quotient forecast exceeds private derived-bit capability");
    work.record();return Q(a/b);
}
Q Algebra::negate(const Q& a){work.record();return Q(-a);}
Q Algebra::original(const std::string& token){
    work.record(work.product(2,work.sum(token.size(),64)));
    try{auto value=original_rational(token,limits.input_bits);Q out;mpq_set(out.mpq(),value.get_mp());if(bits(out)>limits.input_bits)unavailable("ORDERED_RELATION_INPUT_LIMIT","original literal exceeds private input-bit capability");return out;}
    catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(work.work.failure)throw;if(e.diagnostic.code=="LINE_COEFFICIENT_BUDGET")unavailable("ORDERED_RELATION_INPUT_LIMIT","original literal exceeds private input-bit capability");throw;}
}
std::string Algebra::text(const Q& q){if(bits(q)>limits.derived_bits)unavailable("ORDERED_RELATION_DERIVED_LIMIT","saved rational exceeds derived-bit capability");return work.text(q);}
void Algebra::insert(Polynomial& p,const Exponent& exponent,const Q& value){
    work.node();if(exponent[0]+exponent[1]+exponent[2]>limits.degree)unavailable("ORDERED_RELATION_DEGREE_LIMIT","total degree exceeds private capability before term insertion");
    work.comparison();auto found=p.find(exponent);
    work.record();auto coefficient=found==p.end()?value:add(found->second,value);
    if(bits(coefficient)>limits.coefficient_bits)unavailable("ORDERED_RELATION_COEFFICIENT_LIMIT","exact normalized coefficient exceeds private capability");
    if(coefficient==0){if(found!=p.end())p.erase(found);return;}
    if(found==p.end()){
        if(p.size()>=limits.terms)unavailable("ORDERED_RELATION_TERM_LIMIT","term count exceeds private capability before allocation");
        work.record();p.emplace(exponent,std::move(coefficient));
    }else found->second=std::move(coefficient);
}
Polynomial Algebra::copy(const Polynomial& p){work.record(p.size());return p;}
Fraction Algebra::copy(const Fraction& f){work.record();return {copy(f.numerator),copy(f.denominator)};}
Polynomial Algebra::one(){work.record();return {{{0,0,0},Q(1)}};}
unsigned Algebra::degree(const Polynomial& p)const{unsigned d=0;for(const auto& t:p){work.node();d=std::max(d,t.first[0]+t.first[1]+t.first[2]);}return d;}
Polynomial Algebra::plus(const Polynomial& a,const Polynomial& b,int sign){Polynomial out;for(const auto& t:a)insert(out,t.first,t.second);for(const auto& t:b){if(sign>0)insert(out,t.first,t.second);else insert(out,t.first,negate(t.second));}return out;}
Polynomial Algebra::times(const Polynomial& a,const Polynomial& b){
    work.node();if(a.empty()||b.empty())return {};
    auto da=degree(a),db=degree(b);if(da>limits.degree||db>limits.degree-da)unavailable("ORDERED_RELATION_DEGREE_LIMIT","total degree forecast before polynomial product");
    // The iteration bound is checked before arithmetic; only actual distinct
    // output terms allocate, each behind the separate term/record gate.
    auto pairs=work.product(a.size(),b.size());if(pairs>work.product(limits.terms,limits.terms))unavailable("ORDERED_RELATION_TERM_LIMIT","bounded product-pair count exceeded");
    Polynomial out;for(const auto& x:a)for(const auto& y:b){work.node();Exponent e{};for(unsigned i=0;i<3;++i)e[i]=x.first[i]+y.first[i];insert(out,e,multiply(x.second,y.second));}return out;
}
Polynomial Algebra::scale(const Polynomial& p,const Q& q){Polynomial out;for(const auto& t:p)insert(out,t.first,multiply(t.second,q));return out;}
void Algebra::normalize(Fraction& f){
    if(f.denominator.empty())unavailable("ORDERED_RELATION_ORIGINAL_DOMAIN","original rational denominator is zero");
    if(f.denominator.size()==1&&f.denominator.begin()->first==Exponent{}){
        const auto& q=f.denominator.begin()->second;
        for(auto& t:f.numerator){work.node();auto coefficient=divide(t.second,q);if(bits(coefficient)>limits.coefficient_bits)unavailable("ORDERED_RELATION_COEFFICIENT_LIMIT","constant denominator normalization exceeds coefficient capability");t.second=std::move(coefficient);}
        f.denominator=one();
    }
}
RootRelationPolynomial Algebra::save(const Polynomial& p){RootRelationPolynomial out;work.record(p.size());out.reserve(p.size());for(const auto& t:p)out.push_back({t.first,text(t.second)});return out;}
Fraction Lowering::get(std::size_t index){
    auto& a=algebra;auto& w=a.work;w.node();w.comparison();auto cached=memo.find(index);if(cached!=memo.end())return a.copy(cached->second);
    const auto& n=definition.nodes.at(index);Fraction out;w.record(2);
    if(n.op==Op::Number){auto q=a.original(n.token);a.insert(out.numerator,{},q);out.denominator=a.one();}
    else if(n.op==Op::Coordinate){Exponent e{};e.at(static_cast<unsigned>(n.coordinate))=1;a.insert(out.numerator,e,Q(1));out.denominator=a.one();}
    else if(n.op==Op::Reference)out=get(n.a);
    else if(n.op==Op::Negate){out=get(n.a);out.numerator=a.scale(out.numerator,Q(-1));}
    else if(n.op==Op::Add||n.op==Op::Subtract||n.op==Op::Multiply||n.op==Op::Divide||n.op==Op::Power){
        // Preserve every original child/divisor obligation before multiplication
        // by zero or exponent zero can simplify the resulting rational value.
        auto first=get(n.a),second=get(n.b);
        if(n.op==Op::Add||n.op==Op::Subtract){out.numerator=a.plus(a.times(first.numerator,second.denominator),a.times(second.numerator,first.denominator),n.op==Op::Add?1:-1);out.denominator=a.times(first.denominator,second.denominator);}
        else if(n.op==Op::Multiply){out.numerator=a.times(first.numerator,second.numerator);out.denominator=a.times(first.denominator,second.denominator);}
        else if(n.op==Op::Divide){
            if(second.numerator.empty())a.unavailable("ORDERED_RELATION_ORIGINAL_DOMAIN","original divisor is identically zero");
            w.record();divisors.push_back({index,a.copy(second.numerator)});
            out.numerator=a.times(first.numerator,second.denominator);out.denominator=a.times(first.denominator,second.numerator);
        }else{
            if(second.denominator.size()!=1||second.denominator.begin()->first!=Exponent{}||second.denominator.begin()->second!=1||second.numerator.size()>1||(!second.numerator.empty()&&second.numerator.begin()->first!=Exponent{}))a.unavailable("ORDERED_RELATION_AST_UNSUPPORTED","only proved nonnegative integer constant powers are supported");
            w.record();Q exponent=second.numerator.empty()?Q(0):second.numerator.begin()->second;
            if(exponent<0||mpz_cmp_ui(mpq_denref(exponent.mpq()),1)!=0)a.unavailable("ORDERED_RELATION_AST_UNSUPPORTED","power is not a nonnegative integer constant");
            w.record();Integer power(mpq_numref(exponent.mpq()));
            auto dn=a.degree(first.numerator),dd=a.degree(first.denominator);
            for(auto degree:{dn,dd})if(degree&&mpz_cmp_ui(power.get_mp(),a.limits.degree/degree)>0)a.unavailable("ORDERED_RELATION_DEGREE_LIMIT","integer exponent exceeds total degree before expansion");
            out={a.one(),a.one()};
            if(power==0){}
            else if(!dn&&!dd&&first.numerator.empty())out.numerator.clear();
            else if(!dn&&!dd&&first.numerator.size()==1&&(first.numerator.begin()->second==1||first.numerator.begin()->second==-1)){
                if(first.numerator.begin()->second==-1&&mpz_odd_p(power.get_mp()))out.numerator=a.scale(out.numerator,Q(-1));
            }else while(power>0){w.node();if(mpz_odd_p(power.get_mp())){out.numerator=a.times(out.numerator,first.numerator);out.denominator=a.times(out.denominator,first.denominator);}mpz_fdiv_q_2exp(power.get_mp(),power.get_mp(),1);if(power>0){first.numerator=a.times(first.numerator,first.numerator);first.denominator=a.times(first.denominator,first.denominator);}}
        }
    }else a.unavailable("ORDERED_RELATION_AST_UNSUPPORTED","original DAG node is outside bounded rational three-variable algebra");
    a.normalize(out);w.record();memo.emplace(index,a.copy(out));return out;
}
Fraction Lowering::source(const SourceId& source){auto& w=algebra.work;w.node();w.comparison();auto found=definition.functions.find(source.value);if(found==definition.functions.end())fail("ORDERED_RELATION_SOURCE","checked original source is absent","root relation");return get(definition.roots.at(found->second));}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
