// SPDX-License-Identifier: GPL-3.0-only
#include "planar_algebraic_detail.hpp"
#include <algorithm>
#include <sstream>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Exponent=std::pair<unsigned,unsigned>;
using Sparse=std::map<Exponent,Rational>;
struct Fraction { Sparse numerator,denominator; };
class Proof {
    const Definition& d;
    const AlgebraicRequest& r;
    Rational fixed;
    std::map<std::size_t,Fraction> memo;
    std::vector<Sparse> denominators;
    Sparse one() const{charge_record();return {{{0,0},Rational(1)}};}
    void check(const Sparse& p) const {
        if(p.size()>r.maximum_terms)fail("ALGEBRAIC_TERM_BUDGET","expanded polynomial exceeds term limit","algebraic proof");
        for(const auto& t:p){if(t.first.first+t.first.second>r.maximum_degree){
            fail("ALGEBRAIC_DEGREE_BUDGET","polynomial degree exceeds limit","algebraic proof");}
            if(affine_bits(t.second)>r.maximum_coefficient_bits)
                fail("ALGEBRAIC_COEFFICIENT_BUDGET","rational coefficient exceeds bit limit","algebraic proof");}
    }
    void insert(Sparse& p,Exponent e,Rational q) {
        auto found=p.find(e);
        if(found!=p.end()){q=affine_add(found->second,q,r.maximum_coefficient_bits);if(q==0)p.erase(found);else found->second=q;}
        else if(q!=0){if(p.size()>=r.maximum_terms)fail("ALGEBRAIC_TERM_BUDGET","term allocation exceeds limit","algebraic proof");charge_record();p.emplace(e,std::move(q));}
    }
    Sparse add(const Sparse& a,const Sparse& b,int sign=1) {
        Sparse out;for(const auto& t:a)insert(out,t.first,t.second);for(const auto& t:b)insert(out,t.first,sign==1?t.second:-t.second);check(out);return out;
    }
    Sparse mul(const Sparse& a,const Sparse& b) {
        if(a.empty()||b.empty())return {};
        unsigned da=0,db=0;for(const auto& t:a)da=std::max(da,t.first.first+t.first.second);for(const auto& t:b)db=std::max(db,t.first.first+t.first.second);
        if(da>r.maximum_degree||db>r.maximum_degree-da)fail("ALGEBRAIC_DEGREE_BUDGET","degree checked before multiplication","algebraic proof");
        Sparse out;for(const auto& x:a)for(const auto& y:b){charge_node();insert(out,{x.first.first+y.first.first,x.first.second+y.first.second},affine_mul(x.second,y.second,r.maximum_coefficient_bits));}
        check(out);return out;
    }
    void normalize(Fraction& f) {
        if(f.denominator.empty())fail("ALGEBRAIC_ORIGINAL_DOMAIN","original divisor is identically zero","algebraic proof");
        if(f.denominator.size()==1&&f.denominator.begin()->first==Exponent{0,0}){
            const auto q=f.denominator.begin()->second;for(auto& t:f.numerator)t.second=affine_div(t.second,q,r.maximum_coefficient_bits);f.denominator=one();}
        check(f.numerator);check(f.denominator);
    }
    Fraction get(std::size_t index) {
        auto found=memo.find(index);if(found!=memo.end()){charge_record(found->second.numerator.size()+found->second.denominator.size());return found->second;}
        charge_node();const auto& n=d.nodes.at(index);Fraction out;
        if(n.op==Op::Number){auto q=original_rational(n.token,r.maximum_input_bits);if(q!=0)insert(out.numerator,{0,0},q);out.denominator=one();}
        else if(n.op==Op::Coordinate){out.denominator=one();if(n.coordinate==r.axes[0])insert(out.numerator,{1,0},Rational(1));
            else if(n.coordinate==r.axes[1])insert(out.numerator,{0,1},Rational(1));else if(fixed!=0)insert(out.numerator,{0,0},fixed);}
        else if(n.op==Op::Reference)out=get(n.a);
        else if(n.op==Op::Negate){out=get(n.a);for(auto& t:out.numerator)t.second=-t.second;}
        else if(n.op==Op::Add||n.op==Op::Subtract||n.op==Op::Multiply||n.op==Op::Divide||n.op==Op::Power){
            // Both children are visited before any annihilation or zero power.
            auto a=get(n.a),b=get(n.b);
            if(n.op==Op::Add||n.op==Op::Subtract){out.numerator=add(mul(a.numerator,b.denominator),mul(b.numerator,a.denominator),n.op==Op::Add?1:-1);out.denominator=mul(a.denominator,b.denominator);}
            else if(n.op==Op::Multiply){out.numerator=mul(a.numerator,b.numerator);out.denominator=mul(a.denominator,b.denominator);}
            else if(n.op==Op::Divide){
                if(b.numerator.empty())fail("ALGEBRAIC_ORIGINAL_DOMAIN","original divisor is zero","algebraic proof");
                charge_record(1+b.numerator.size());denominators.push_back(b.numerator);
                out.numerator=mul(a.numerator,b.denominator);out.denominator=mul(a.denominator,b.numerator);
            } else {
                if(b.denominator!=one()||b.numerator.size()>1||(!b.numerator.empty()&&b.numerator.begin()->first!=Exponent{0,0}))
                    fail("ALGEBRAIC_PROOF_UNSUPPORTED","exponent is not a nonnegative rational integer constant","algebraic proof");
                Rational exponent=b.numerator.empty()?Rational(0):b.numerator.begin()->second;
                if(mpz_cmp_ui(mpq_denref(exponent.get_mp()),1)!=0||exponent<0)
                    fail("ALGEBRAIC_PROOF_UNSUPPORTED","exponent is not a nonnegative integer","algebraic proof");
                Integer power(mpq_numref(exponent.get_mp()));
                auto degree=[](const Sparse& p){unsigned result=0;for(const auto& t:p)result=std::max(result,t.first.first+t.first.second);return result;};
                auto numerator_degree=degree(a.numerator),denominator_degree=degree(a.denominator);
                // Compare the exact integer before any machine conversion or
                // expansion. Degree bounds nonconstant bases, not constants.
                for(auto base_degree:{numerator_degree,denominator_degree})if(base_degree&&mpz_cmp_ui(power.get_mp(),r.maximum_degree/base_degree)>0)
                    fail("ALGEBRAIC_DEGREE_BUDGET","actual polynomial power exceeds configured degree before expansion","algebraic proof");
                out={one(),one()};
                if(power==0){} // The original children and divisor guards were already visited.
                else if(!numerator_degree&&!denominator_degree&&a.numerator.empty())out.numerator.clear();
                else if(!numerator_degree&&!denominator_degree&&(a.numerator.begin()->second==1||a.numerator.begin()->second==-1)){
                    if(a.numerator.begin()->second==-1&&mpz_odd_p(power.get_mp()))out.numerator.begin()->second=-1;
                } else {
                    // The loop is bounded by exponent bit length and the same
                    // work/coefficient limits. No exponent is truncated.
                    while(power>0){charge_node();
                        if(mpz_odd_p(power.get_mp())){out.numerator=mul(out.numerator,a.numerator);out.denominator=mul(out.denominator,a.denominator);}
                        mpz_fdiv_q_2exp(power.get_mp(),power.get_mp(),1);
                        if(power>0){a.numerator=mul(a.numerator,a.numerator);a.denominator=mul(a.denominator,a.denominator);}
                    }
                }
            }
        } else fail("ALGEBRAIC_PROOF_UNSUPPORTED","original AST is not a bounded rational bivariate expression",n.location);
        normalize(out);charge_record(out.numerator.size()+out.denominator.size()+1);memo.emplace(index,out);return out;
    }
    AlgebraicPolynomial save(const Sparse& p) {
        AlgebraicPolynomial out;for(const auto& t:p){charge_record();out.terms.push_back({t.first.first,t.first.second,text(t.second)});}return out;
    }
public:
    Proof(const CheckedDefinition& definition,const AlgebraicRequest& request,const PlaneTraceSpec& plane)
      :d(SupportAccess::definition(definition)),r(request),fixed(original_rational(plane.fixed,request.maximum_input_bits)){}
    AlgebraicAnalysis source(const PlaneTraceSpec& plane) {
        auto found=d.functions.find(plane.source.value);if(found==d.functions.end())fail("ALGEBRAIC_SOURCE","unknown original source",plane.key.value);
        auto f=get(d.roots.at(found->second));AlgebraicAnalysis out;out.source=plane.source;out.fixed=plane.fixed;
        out.numerator=save(f.numerator);out.denominator=save(f.denominator);
        std::set<std::string> seen;
        for(const auto& p:denominators){auto saved=save(p);auto key=algebraic_polynomial_key(saved);if(!seen.count(key)){charge_record(2);seen.insert(key);out.original_denominators.push_back(std::move(saved));}}
        out.evidence="exact original AST rational identity; original divisor zero sets checked on the closed request before publication";
        return out;
    }
};
}
std::string algebraic_polynomial_key(const AlgebraicPolynomial& p) {
    std::ostringstream stream;for(const auto& t:p.terms)stream<<t.u<<','<<t.v<<':'<<t.coefficient.size()<<':'<<t.coefficient<<';';return stream.str();
}
AlgebraicAnalysis prove_algebraic(const CheckedDefinition& definition,const AlgebraicRequest& request,const PlaneTraceSpec& plane){return Proof(definition,request,plane).source(plane);}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
