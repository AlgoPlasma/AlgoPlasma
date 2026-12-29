// SPDX-License-Identifier: GPL-3.0-only
#include "planar_affine_detail.hpp"
#include <algorithm>
#include <map>
namespace algoplasma::geometry::implicit::detail {
std::size_t affine_bits(const Rational& q){return std::max(mpz_sizeinbase(mpq_numref(q.get_mp()),2),mpz_sizeinbase(mpq_denref(q.get_mp()),2));}
namespace {
void room(const Rational& a,const Rational& b,std::size_t limit) {
    if(affine_bits(a)>limit||affine_bits(b)>limit||affine_bits(a)+affine_bits(b)+2>limit)
        fail("AFFINE_BIT_BUDGET","bounded rational arithmetic exceeds bit limit before expansion","affine");
}
void bounded(const Rational& q,std::size_t limit){if(affine_bits(q)>limit)fail("AFFINE_BIT_BUDGET","rational coefficient or coordinate exceeds bit limit","affine");}
using Coeff=std::array<Rational,3>;
bool constant(const Coeff& a){return a[0]==0&&a[1]==0;}
class Proof {
    const Definition& d;const AffineRequest& r;Rational fixed;
    std::map<std::size_t,std::optional<Coeff>> memo;
public:
    Proof(const CheckedDefinition& definition,const AffineRequest& request,const PlaneTraceSpec& p)
      :d(SupportAccess::definition(definition)),r(request),fixed(original_rational(p.fixed,request.maximum_input_bits)){}
    std::optional<Coeff> get(std::size_t index) {
        auto found=memo.find(index);if(found!=memo.end())return found->second;
        charge_node();const auto& n=d.nodes.at(index);std::optional<Coeff> out;
        auto zero=[](){return Coeff{Rational(0),Rational(0),Rational(0)};};
        if(n.op==Op::Number){out=zero();(*out)[2]=original_rational(n.token,r.maximum_input_bits);}
        else if(n.op==Op::Coordinate) {
            out=zero();if(n.coordinate==r.axes[0])(*out)[0]=1;else if(n.coordinate==r.axes[1])(*out)[1]=1;else (*out)[2]=fixed;
        } else if(n.op!=Op::Pi) {
            auto a=get(n.a);
            if(n.op==Op::Reference)out=a;
            else if(n.op==Op::Negate&&a){out=*a;for(auto& q:*out)q=-q;}
            else if(n.op==Op::Add||n.op==Op::Subtract||n.op==Op::Multiply||n.op==Op::Divide||n.op==Op::Power) {
                auto b=get(n.b);
                if((n.op==Op::Add||n.op==Op::Subtract)&&a&&b) {
                    out=zero();for(int i=0;i<3;++i)(*out)[i]=affine_add((*a)[i],n.op==Op::Add?(*b)[i]:-(*b)[i],r.maximum_coefficient_bits);
                } else if(n.op==Op::Multiply) {
                    if((a&&constant(*a)&&(*a)[2]==0)||(b&&constant(*b)&&(*b)[2]==0))out=zero();
                    else if(a&&b&&(constant(*a)||constant(*b))) {
                        const auto& c=constant(*a)?*a:*b;const auto& x=constant(*a)?*b:*a;out=zero();
                        for(int i=0;i<3;++i)(*out)[i]=affine_mul(x[i],c[2],r.maximum_coefficient_bits);
                    }
                } else if(n.op==Op::Divide&&a&&b&&constant(*b)&&(*b)[2]!=0) {
                    out=zero();for(int i=0;i<3;++i)(*out)[i]=affine_div((*a)[i],(*b)[2],r.maximum_coefficient_bits);
                } else if(n.op==Op::Power&&b&&constant(*b)) {
                    auto exponent=(*b)[2];
                    if(exponent==0){out=zero();(*out)[2]=1;}
                    else if(exponent==1)out=a;
                    else if(a&&constant(*a)&&mpz_cmp_ui(mpq_denref(exponent.get_mp()),1)==0&&exponent>=-32&&exponent<=32&&((*a)[2]!=0||exponent>0)) {
                        auto power=mpz_get_si(mpq_numref(exponent.get_mp()));Rational q(1);
                        for(long i=0;i<std::abs(power);++i)q=affine_mul(q,(*a)[2],r.maximum_coefficient_bits);
                        if(power<0)q=affine_div(Rational(1),q,r.maximum_coefficient_bits);
                        out=zero();(*out)[2]=std::move(q);
                    }
                }
            }
        }
        if(out)for(const auto& q:*out)bounded(q,r.maximum_coefficient_bits);
        charge_record();memo.emplace(index,out);return out;
    }
    Coeff source(const SourceId& source) {
        auto out=get(d.roots.at(d.functions.at(source.value)));
        if(!out)fail("AFFINE_PROOF_UNSUPPORTED","original AST does not prove rational affine coefficients","affine");
        return *out;
    }
};
}
Rational affine_add(const Rational& a,const Rational& b,std::size_t limit){room(a,b,limit);auto q=a+b;bounded(q,limit);return q;}
Rational affine_mul(const Rational& a,const Rational& b,std::size_t limit){room(a,b,limit);auto q=a*b;bounded(q,limit);return q;}
Rational affine_div(const Rational& a,const Rational& b,std::size_t limit){if(b==0)fail("AFFINE_DIVISION","zero exact denominator","affine");room(a,b,limit);auto q=a/b;bounded(q,limit);return q;}
AffineCoefficients prove_affine(const CheckedDefinition& definition,const AffineRequest& request,const PlaneTraceSpec& p) {
    PlanarRequest r;r.source=p.source;r.axes=request.axes;r.fixed=p.fixed;r.lower=request.lower;r.upper=request.upper;r.budget=request.budget;
    auto range=planar_range(definition,r);
    if(range.domain!=Domain::Valid)fail("AFFINE_ORIGINAL_DOMAIN","original source domain is not valid on the whole closed rectangle",p.key.value);
    auto coefficients=Proof(definition,request,p).source(p.source);
    AffineCoefficients out{p.source,p.fixed,{},"same original AST rational affine identity; whole closed original domain valid"};
    for(int i=0;i<3;++i)out.coefficients[i]=text(coefficients[i]);
    return out;
}
Sign affine_sign(const AffineCoefficients& coefficients,const std::array<Rational,2>& point,std::size_t limit) {
    auto q=affine_add(affine_add(affine_mul(Rational(coefficients.coefficients[0]),point[0],limit),affine_mul(Rational(coefficients.coefficients[1]),point[1],limit),limit),Rational(coefficients.coefficients[2]),limit);
    return q==0?Sign::Zero:q<0?Sign::Negative:Sign::Positive;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
