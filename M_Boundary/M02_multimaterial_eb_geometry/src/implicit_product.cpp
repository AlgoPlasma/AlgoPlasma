// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_closed_box.hpp"
#include "planar_product_detail.hpp"
#include <algorithm>
#include <map>
#include <sstream>
namespace algoplasma::geometry::implicit::detail {
namespace {
std::size_t bits(const Rational& q) {
    return std::max(mpz_sizeinbase(mpq_numref(q.get_mp()),2),mpz_sizeinbase(mpq_denref(q.get_mp()),2));
}
void arithmetic_room(const Rational& a,const Rational& b,std::size_t limit) {
    // Check before both the product and the cross-products in rational addition.
    if(bits(a)>limit||bits(b)>limit||bits(a)+bits(b)+2>limit)
        fail("PRODUCT_COEFFICIENT_BUDGET","separation proof exceeds exact arithmetic budget","product");
}
struct Summary {
    unsigned mask=0;
    bool separated=true;
    bool bounded_sine=false;
    std::optional<Rational> number,pi_multiple;
    bool zero() const{return number&&*number==0;}
};
struct AffineFactor {
    unsigned mask=0;
    Rational offset=0,slope=0;
};
class Separation {
    const Definition& definition;
    const ProductRequest& request;
    Rational fixed;
    std::size_t limit;
    std::map<std::size_t,Summary> memo;
    std::map<std::size_t,std::optional<AffineFactor>> affine_memo;
public:
    Separation(const CheckedDefinition& d,const ProductRequest& r,const PlaneTraceSpec& p)
      :definition(SupportAccess::definition(d)),request(r),fixed(original_rational(p.fixed,r.budget.line.maximum_coefficient_bits)),limit(r.budget.line.maximum_coefficient_bits){}
    Summary get(std::size_t index) {
        auto found=memo.find(index);if(found!=memo.end())return found->second;
        charge_node();const auto& n=definition.nodes.at(index);Summary s;
        if(n.op==Op::Number)s.number=original_rational(n.token,limit);
        else if(n.op==Op::Pi)s.pi_multiple=Rational(1);
        else if(n.op==Op::Coordinate) {
            if(n.coordinate==request.axes[0])s.mask=1;
            else if(n.coordinate==request.axes[1])s.mask=2;
            else s.number=fixed;
        } else {
            auto a=get(n.a);
            if(n.op==Op::Reference)s=a;
            else if(n.op==Op::Negate) {
                s=a;if(s.number)s.number=-*s.number;if(s.pi_multiple)s.pi_multiple=-*s.pi_multiple;
            } else if(n.op==Op::Add||n.op==Op::Subtract||n.op==Op::Multiply||n.op==Op::Divide||n.op==Op::Power||n.op==Op::Min||n.op==Op::Max) {
                auto b=get(n.b);s.mask=a.mask|b.mask;
                if(n.op==Op::Add||n.op==Op::Subtract) {
                    s.separated=s.mask!=3;
                    if(b.zero()){s=a;}
                    else if(a.zero()){s=b;if(n.op==Op::Subtract){if(s.number)s.number=-*s.number;if(s.pi_multiple)s.pi_multiple=-*s.pi_multiple;}}
                    else if(a.number&&b.number) {
                        arithmetic_room(*a.number,*b.number,limit);
                        s.number=n.op==Op::Add?*a.number+*b.number:*a.number-*b.number;
                    } else if(a.pi_multiple&&b.pi_multiple) {
                        arithmetic_room(*a.pi_multiple,*b.pi_multiple,limit);
                        s.pi_multiple=n.op==Op::Add?*a.pi_multiple+*b.pi_multiple:*a.pi_multiple-*b.pi_multiple;
                        if(*s.pi_multiple==0)s.number=Rational(0);
                    }
                } else if(n.op==Op::Multiply||n.op==Op::Divide) {
                    s.separated=a.separated&&b.separated;
                    if(n.op==Op::Multiply&&(a.zero()||b.zero())){s.mask=0;s.number=Rational(0);s.separated=true;}
                    else if(a.number&&b.number&&!(n.op==Op::Divide&&*b.number==0)) {
                        arithmetic_room(*a.number,*b.number,limit);
                        s.number=n.op==Op::Multiply?*a.number**b.number:*a.number / *b.number;
                    } else if(a.pi_multiple&&b.number&&!(n.op==Op::Divide&&*b.number==0)) {
                        arithmetic_room(*a.pi_multiple,*b.number,limit);
                        s.pi_multiple=n.op==Op::Multiply?*a.pi_multiple**b.number:*a.pi_multiple / *b.number;
                    } else if(n.op==Op::Multiply&&a.number&&b.pi_multiple) {
                        arithmetic_room(*a.number,*b.pi_multiple,limit);s.pi_multiple=*a.number**b.pi_multiple;
                    }
                } else if(n.op==Op::Power) {
                    bool integer=b.number&&mpz_cmp_ui(mpq_denref(b.number->get_mp()),1)==0;
                    bool bounded=integer&&*b.number>=-32&&*b.number<=32;
                    s.separated=s.mask!=3||(a.separated&&b.mask==0&&bounded);
                    if(bounded&&*b.number==0){s.mask=0;s.number=Rational(1);}
                    else if(a.number&&bounded) {
                        int exponent=static_cast<int>(mpz_get_si(mpq_numref(b.number->get_mp())));
                        if(exponent>=0||*a.number!=0) {
                            auto count=static_cast<unsigned>(std::abs(exponent));Rational q(1);
                            for(unsigned i=0;i<count;++i){arithmetic_room(q,*a.number,limit);q*=*a.number;}
                            if(exponent<0)q=Rational(1)/q;
                            s.number=std::move(q);
                        }
                    }
                } else s.separated=s.mask!=3;
            } else {
                s.mask=a.mask;s.separated=s.mask!=3;
                if(n.op==Op::Sin&&s.mask==3)s.bounded_sine=bounded_sine_product(n.a);
                if(a.number&&*a.number==0) {
                    if(n.op==Op::Sin||n.op==Op::Tan||n.op==Op::Abs||n.op==Op::Sqrt)s.number=Rational(0);
                    if(n.op==Op::Cos||n.op==Op::Exp)s.number=Rational(1);
                }
                if(a.pi_multiple&&(n.op==Op::Sin||n.op==Op::Cos)) {
                    const auto& q=*a.pi_multiple;
                    if(n.op==Op::Sin&&mpz_cmp_ui(mpq_denref(q.get_mp()),1)==0)s.number=Rational(0);
                    if(n.op==Op::Cos&&mpz_cmp_ui(mpq_denref(q.get_mp()),2)==0)s.number=Rational(0);
                }
            }
        }
        if(s.number){s.mask=0;s.separated=true;}
        memo.emplace(index,s);return s;
    }
    Summary source(const SourceId& id){return get(definition.roots.at(definition.functions.at(id.value)));}

private:
    std::optional<AffineFactor> affine(std::size_t index) {
        auto found=affine_memo.find(index);
        if(found!=affine_memo.end())return found->second;
        charge_node();
        auto result=read_affine(index);
        charge_record();
        affine_memo.emplace(index,result);
        return result;
    }

    std::optional<AffineFactor> read_affine(std::size_t index) {
        const auto shape=get(index);
        if(shape.number)return AffineFactor{0,*shape.number,0};
        if(shape.mask!=1&&shape.mask!=2)return std::nullopt;
        const auto& node=definition.nodes.at(index);
        if(node.op==Op::Coordinate)return AffineFactor{shape.mask,0,1};
        if(node.op==Op::Reference)return affine(node.a);
        if(node.op!=Op::Negate&&node.op!=Op::Add&&node.op!=Op::Subtract&&
           node.op!=Op::Multiply&&node.op!=Op::Divide)return std::nullopt;
        auto left=affine(node.a);
        if(!left)return std::nullopt;
        if(node.op==Op::Negate)return AffineFactor{left->mask,-left->offset,-left->slope};
        auto right=affine(node.b);
        if(!right||(left->mask|right->mask)==3)return std::nullopt;
        if(node.op==Op::Add||node.op==Op::Subtract){
            arithmetic_room(left->offset,right->offset,limit);
            arithmetic_room(left->slope,right->slope,limit);
            const bool subtract=node.op==Op::Subtract;
            return AffineFactor{shape.mask,subtract?left->offset-right->offset:left->offset+right->offset,
                subtract?left->slope-right->slope:left->slope+right->slope};
        }
        if(node.op==Op::Multiply&&right->slope!=0)std::swap(left,right);
        if(right->slope!=0||(node.op==Op::Divide&&right->offset==0))return std::nullopt;
        const Rational scale=node.op==Op::Divide?Rational(1)/right->offset:right->offset;
        arithmetic_room(left->offset,scale,limit);arithmetic_room(left->slope,scale,limit);
        return AffineFactor{shape.mask,left->offset*scale,left->slope*scale};
    }

    Rational maximum_magnitude(const AffineFactor& factor) const{
        const auto axis=factor.mask==1?0u:1u;
        Rational magnitude(0);
        for(const auto* bound:{&request.lower[axis],&request.upper[axis]}){
            const auto x=original_rational(*bound,limit);
            arithmetic_room(factor.slope,x,limit);
            const Rational term=factor.slope*x;
            arithmetic_room(factor.offset,term,limit);
            const Rational v=factor.offset+term;
            magnitude=std::max(magnitude,v<0?-v:v);
        }
        return magnitude;
    }

    bool bounded_sine_product(std::size_t argument) {
        auto original=&definition.nodes.at(argument);
        while(original->op==Op::Reference||original->op==Op::Negate){
            charge_node();original=&definition.nodes.at(original->a);
        }
        if(original->op!=Op::Multiply)return false;
        const auto a=affine(original->a),b=affine(original->b);
        if(!a||!b||a->slope==0||b->slope==0||(a->mask|b->mask)!=3)return false;
        const auto lo=maximum_magnitude(*a),hi=maximum_magnitude(*b);
        arithmetic_room(lo,hi,limit);
        // The positive lower bound on cos throughout [-1,1] gives both the
        // exact zero set and the original sine's sign on this closed plane.
        return lo*hi<=1;
    }
};
std::string finite_decimal(const Rational& q,std::size_t limit) {
    Integer den,num;mpz_set(den.get_mp(),mpq_denref(q.get_mp()));mpz_set(num.get_mp(),mpq_numref(q.get_mp()));
    unsigned two=0,five=0;
    while(mpz_divisible_ui_p(den.get_mp(),2)){mpz_divexact_ui(den.get_mp(),den.get_mp(),2);++two;}
    while(mpz_divisible_ui_p(den.get_mp(),5)){mpz_divexact_ui(den.get_mp(),den.get_mp(),5);++five;}
    if(den!=1)fail("PRODUCT_WITNESS_DECIMAL","witness requires an exact finite decimal","product");
    unsigned scale=std::max(two,five);
    if(mpz_sizeinbase(num.get_mp(),2)+(scale-two)+3*(scale-five)>limit)
        fail("PRODUCT_COEFFICIENT_BUDGET","finite-decimal witness conversion exceeds arithmetic budget before expansion","product");
    for(unsigned i=two;i<scale;++i)num*=2;
    for(unsigned i=five;i<scale;++i)num*=5;
    std::string digits=text(num);
    while(scale&&digits.back()=='0'){digits.pop_back();--scale;}
    auto result=scale?digits+"e-"+std::to_string(scale):digits;
    if(result.size()>Limits::numeric_bytes)fail("PRODUCT_WITNESS_DECIMAL","exact witness exceeds original numeric token bound","product");
    return result;
}
std::vector<std::string> candidates(const std::string& lower,const std::string& upper,std::size_t limit) {
    auto a=original_rational(lower,limit),b=original_rational(upper,limit);
    arithmetic_room(a,b,limit);auto delta=b-a;
    std::vector<std::string> out;
    for(int k:{4,0,8,2,6,1,3,5,7}) {
        arithmetic_room(delta,Rational(k,8),limit);auto step=delta*Rational(k,8);arithmetic_room(a,step,limit);
        out.push_back(finite_decimal(a+step,limit));
    }
    return out;
}
PlanarRequest planar_request(const ProductRequest& r,const PlaneTraceSpec& p) {
    PlanarRequest q;q.source=p.source;q.axes=r.axes;q.fixed=p.fixed;q.lower=r.lower;q.upper=r.upper;q.budget=r.budget;return q;
}
}
std::string plane_identity(const CheckedDefinition& d,const ProductRequest& r,const PlaneTraceSpec& p) {
    auto q=planar_request(r,p);validate_planar(d,q);
    std::ostringstream key;key<<p.source.value.size()<<':'<<p.source.value<<':'<<r.axes[0]<<':'<<r.axes[1]<<':'<<original_coordinate(p.fixed);
    for(int i=0;i<2;++i)key<<':'<<original_coordinate(r.lower[i])<<':'<<original_coordinate(r.upper[i]);
    return key.str();
}
PlaneAnalysis analyze_product(const CheckedDefinition& d,const ProductRequest& r,const PlaneTraceSpec& p,AnalysisWork& work,std::size_t& witness_attempts) {
    PlaneAnalysis out;out.source=p.source;out.fixed=p.fixed;auto q=planar_request(r,p);
    auto range=planar_range(d,q,PlaneProof::Sign);
    if(range.domain!=Domain::Valid)fail("PRODUCT_ORIGINAL_DOMAIN","original source is not valid on the whole closed rectangle",p.key.value);
    if(range.sign==Sign::Zero) {
        out.route=ProductRoute::WholeZero;out.entire_sign=Sign::Zero;out.evidence="valid whole-domain exact zero range";return out;
    }
    // A conservative C1 gate implies the required continuity. Mere evaluability
    // does not certify continuity; unresolved/nonsmooth branches remain Partial.
    if(range.smoothness!=Smoothness::Smooth||!range.derivative)
        fail("PRODUCT_CONTINUITY_UNPROVEN","whole-domain smoothness/continuity was not certified",p.key.value);
    if(range.sign==Sign::Negative||range.sign==Sign::Positive) {
        out.route=ProductRoute::StrictSign;out.entire_sign=range.sign;out.evidence="valid smooth whole-domain strict sign";return out;
    }
    auto structure=Separation(d,r,p).source(p.source);
    if(!structure.separated&&!structure.bounded_sine)fail("PRODUCT_SEPARATION_UNPROVEN","original AST has an unsupported cross-axis sum or operation",p.key.value);
    if(structure.zero()) {
        out.route=ProductRoute::WholeZero;out.entire_sign=Sign::Zero;out.evidence="original AST exact zero on valid smooth whole domain";return out;
    }
    out.route=structure.mask==3?ProductRoute::Separated:ProductRoute::SingleAxis;
    out.evidence=structure.bounded_sine?
        "original sine of two single-axis affine factors; exact argument magnitude at most one on the closed rectangle":
        "same AST: univariate operations, zero additions, separated products/divisions and bounded integer powers; valid smooth closed domain";
    PlanarContext context{d,q,0,1,std::nullopt,std::nullopt,Sign::Unresolved};
    auto u=candidates(r.lower[0],r.upper[0],r.budget.line.maximum_coefficient_bits);
    auto v=candidates(r.lower[1],r.upper[1],r.budget.line.maximum_coefficient_bits);
    for(const auto& a:u)for(const auto& b:v) {
        if(out.witness_candidates>=r.maximum_witness_candidates)
            fail("PRODUCT_WITNESS_BUDGET","bounded original-source witness search exhausted",p.key.value);
        ++out.witness_candidates;++witness_attempts;auto sign=planar_point_sign(context,{a,b},work);
        if(sign!=Sign::Negative&&sign!=Sign::Positive)continue;
        charge_record();out.witness=ProductWitness{{a,b},sign};
        for(int axis=0;axis<2;++axis) {
            LineBinding binding;binding.axis=r.axes[axis];binding.lower=r.lower[axis];binding.upper=r.upper[axis];
            binding.fixed[3-r.axes[0]-r.axes[1]]=p.fixed;binding.fixed[r.axes[1-axis]]=out.witness->point[1-axis];
            charge_record();out.fibers[axis]=std::move(binding);
        }
        return out;
    }
    fail("PRODUCT_WITNESS_UNRESOLVED","no certified nonzero original-source witness in the bounded candidate set",p.key.value);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
