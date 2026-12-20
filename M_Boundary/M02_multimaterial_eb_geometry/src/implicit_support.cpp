// SPDX-License-Identifier: GPL-3.0-only
#include "exact_quarter_turn.hpp"
#include "implicit_support_detail.hpp"
#include <mpfr.h>
#include <algorithm>
#include <cmath>
#include <sstream>

namespace algoplasma::geometry::implicit::detail {
std::string text(const Rational& q){std::ostringstream s;s<<q;return s.str();}
std::string text(const Integer& q){std::ostringstream s;s<<q;return s.str();}
Rational binary(double x){return Rational(x);}
Bounds outward(const Rational& lo,const Rational& hi) {
    mpfr_t v;mpfr_init2(v,128);
    mpfr_set_q(v,lo.get_mp(),MPFR_RNDD);double l=mpfr_get_d(v,MPFR_RNDD);
    mpfr_set_q(v,hi.get_mp(),MPFR_RNDU);double u=mpfr_get_d(v,MPFR_RNDU);
    mpfr_clear(v);return {l,u};
}
namespace {
std::size_t bits(const Rational& q) {
    return std::max(mpz_sizeinbase(mpq_numref(q.get_mp()),2),mpz_sizeinbase(mpq_denref(q.get_mp()),2));
}
void bounded(const Rational& q,std::size_t limit) {
    if(bits(q)>limit)fail("LINE_COEFFICIENT_BUDGET","exact rational exceeds coefficient bit budget","line");
}
Integer power10(std::size_t n){Integer r(1);for(std::size_t i=0;i<n;++i)r*=10;return r;}
Rational decimal_rational(const std::string& token,std::size_t limit,bool meter) {
    if(token.size()>Limits::numeric_bytes)fail("LINE_NUMBER","requires a finite original decimal token","line");
    if(meter)charge_record(token.size());
    auto checked=decimal_bounds(token);
    rethrow_numeric_environment_failure(checked.diagnostics);
    if(!checked)fail("LINE_NUMBER","requires a finite original decimal token","line");
    std::size_t i=0;bool negative=false;
    if(token[i]=='+'||token[i]=='-'){negative=token[i]=='-';++i;}
    std::string digits;long fraction=0;bool point=false;
    while(i<token.size()&&token[i]!='e'&&token[i]!='E') {
        if(token[i]=='.')point=true;
        else {digits+=token[i];if(point)++fraction;}++i;
    }
    long exponent=0;
    if(i<token.size())exponent=std::stol(token.substr(i+1));
    auto first=digits.find_first_not_of('0');
    if(first==std::string::npos)return Rational(0);
    digits.erase(0,first);
    long shift=exponent-fraction;
    // Decimal length is bounded before allocating powers of ten or large integers.
    const auto forecast=(digits.size()+static_cast<std::size_t>(std::abs(shift)))*4;
    if(forecast>limit+4)
        fail("LINE_COEFFICIENT_BUDGET","original decimal exceeds exact bit budget before conversion","line");
    if(meter)charge_record(2*(forecast+16));
    Integer n;
    if(mpz_set_str(n.get_mp(),digits.c_str(),10)!=0)
        fail("LINE_NUMBER","original decimal significand conversion failed","line");
    if(negative)n=-n;
    Rational q=shift>=0?Rational(n*power10(static_cast<std::size_t>(shift))):
        Rational(n,power10(static_cast<std::size_t>(-shift)));
    bounded(q,limit);return q;
}
}
Rational original_rational(const std::string& token,std::size_t limit) {
    return decimal_rational(token,limit,false);
}
Rational recorded_original_rational(const std::string& token,std::size_t limit) {
    return decimal_rational(token,limit,true);
}
namespace {
void trim(Poly& p){while(p.size()>1&&p.back()==0)p.pop_back();}
bool zero(const Poly& p){return p.size()==1&&p[0]==0;}
enum class Kind { Polynomial, PiPolynomial, Product, PointInterval, Unsupported };
struct Expression {
    Kind kind=Kind::Polynomial;
    Poly p{Rational(0)};
    Rational scale{1};
    std::vector<FactorDescription> factors;
};
Expression unsupported(){Expression x;x.kind=Kind::Unsupported;return x;}
bool is_zero(const Expression& x){return x.kind==Kind::Polynomial&&zero(x.p);}
bool constant(const Expression& x){return x.kind==Kind::Polynomial&&x.p.size()==1;}
void require_structure_work(){
    const auto* work=current_analysis_work();
    if(!work)return;
    if(work->failure)fail(work->failure->code,work->failure->message,work->failure->location);
    if(work->shared)(void)remaining_resource(*work,AnalysisResource::Nodes);
}
class Extraction {
public:
    Extraction(const Definition& d,const LineBinding& b,const LineBudget& budget,std::optional<Rational> active={})
        :d(d),b(b),budget(budget),active(std::move(active)){}
    Expression at_point(std::size_t root,const std::array<Rational,3>& p){
        point=&p;
        return run(root);
    }
    Expression run(std::size_t root) {
        auto cached=cache.find(root);if(cached!=cache.end())return cached->second;
        if(point){charge_node();charge_record(3);}
        const auto& n=d.nodes[root];Expression out;
        if(n.op==Op::Number)out.p={original_rational(n.token,budget.maximum_coefficient_bits)};
        else if(n.op==Op::Pi){out.kind=Kind::PiPolynomial;out.p={Rational(1)};}
        else if(n.op==Op::Coordinate) {
            if(n.coordinate==b.axis&&!active&&budget.maximum_degree<1)
                fail("LINE_DEGREE_BUDGET","active coordinate exceeds exact degree budget before construction","line");
            out.p=point?Poly{(*point)[n.coordinate]}:n.coordinate==b.axis?(active?Poly{*active}:Poly{Rational(0),Rational(1)}):
                Poly{original_rational(b.fixed[n.coordinate],budget.maximum_coefficient_bits)};
        } else {
            auto a=run(n.a);
            if(n.op==Op::Reference)out=a;
            else if(n.op==Op::Negate)out=scale(a,Rational(-1));
            else if(n.op==Op::Add||n.op==Op::Subtract)out=add(a,run(n.b),n.op==Op::Subtract);
            else if(n.op==Op::Multiply)out=multiply(a,run(n.b));
            else if(n.op==Op::Divide) {
                auto c=run(n.b);
                out=constant(c)&&c.p[0]!=0?scale(a,Rational(1)/c.p[0]):unsupported();
            } else if(n.op==Op::Power) {
                auto c=run(n.b);
                if(constant(a)&&constant(c)&&CORE::denominator(c.p[0])==1&&
                   c.p[0]>=-Limits::maximum_integer_power&&c.p[0]<=Limits::maximum_integer_power&&
                   (c.p[0]>=0||a.p[0]!=0)) {
                    int power=static_cast<int>(c.p[0].doubleValue());
                    Rational factor=power<0?Rational(1)/a.p[0]:a.p[0],q(1);
                    for(int k=0;k<std::abs(power);++k)q=mul(q,factor);
                    out.p={q};
                } else if(a.kind==Kind::Unsupported||!constant(c)||CORE::denominator(c.p[0])!=1||c.p[0]<0||
                   c.p[0]>Rational(static_cast<unsigned long>(budget.maximum_degree)))out=unsupported();
                else {
                    auto power=static_cast<unsigned>(c.p[0].doubleValue());
                    out.p={Rational(1)};
                    for(unsigned k=0;k<power;++k)out=multiply(out,a);
                }
            } else if(n.op==Op::Exp&&active&&is_zero(a)) {
                // Exact point structure must retain a proved original argument.
                out.p={Rational(1)};
            } else if(n.op==Op::Sin||n.op==Op::Cos) {
                if(is_zero(a)){out.p={Rational(n.op==Op::Sin?0:1)};}
                else if(a.kind==Kind::PiPolynomial&&a.p.size()<=2) {
                    // A value identity at a fixed point must not replace
                    // the original trigonometric factor on a whole line.
                    if(active&&a.p.size()==1){
                        charge_node();
                        if(auto turn=exact_quarter_turn(a.p.front().get_mp())){
                            out.p={Rational(n.op==Op::Sin?turn->sine:turn->cosine)};
                            cache.emplace(root,out);return out;
                        }
                        if(point){
                            out=phase_interval(a.p.front(),n.op==Op::Cos);
                            cache.emplace(root,out);return out;
                        }
                    }
                    FactorDescription f;f.kind=n.op==Op::Sin?FactorDescription::Kind::Sin:FactorDescription::Kind::Cos;
                    f.a=text(a.p.size()==2?a.p[1]:Rational(0));f.b=text(a.p[0]);
                    out.kind=Kind::Product;out.factors={f};
                } else if(n.op==Op::Sin&&a.kind==Kind::Polynomial&&a.p.size()<=2&&bounded_sine(a.p)) {
                    // A product of sign/zero factors does not represent the
                    // source value. A subsequent nonzero sum stays original.
                    charge_record();
                    FactorDescription factor;
                    for(const auto& q:a.p)factor.coefficients.push_back(text(q));
                    out.kind=Kind::Product;out.factors.push_back(std::move(factor));
                } else out=unsupported();
            } else out=unsupported();
        }
        validate_degree(out);
        cache.emplace(root,out);return out;
    }
private:
    // Fold sin(pi*q) to +/- cos(pi*d), 0 <= d <= 1/2. The chord
    // bound for sin gives 1-cos(pi*d) >= 2*d^2. Taylor's inequality
    // and pi^2 < 10 give 1-cos(pi*d) <= 5*d^2. Keep the cancellation
    // in rational arithmetic until the complete expression is enclosed.
    Expression phase_interval(Rational q,bool cosine){
        charge_node();
        if(cosine)q=sum(q,Rational(1)/2);
        Integer whole;
        mpz_fdiv_q(whole.get_mp(),mpq_numref(q.get_mp()),mpq_denref(q.get_mp()));
        const auto d=sum(sum(q,-Rational(whole)),Rational(-1)/2);
        const auto square=mul(d,d);
        const auto lower=std::max(Rational(0),sum(Rational(1),mul(Rational(-5),square)));
        const auto upper=sum(Rational(1),mul(Rational(-2),square));
        Expression out;out.kind=Kind::PointInterval;
        out.p=mpz_even_p(whole.get_mp())?Poly{lower,upper}:Poly{-upper,-lower};
        return out;
    }
    bool bounded_sine(const Poly& affine){
        charge_node();
        if(affine.size()==1)return affine[0]>=-1&&affine[0]<=1;
        for(const auto* bound:{&b.lower,&b.upper}){
            const auto x=original_rational(*bound,budget.maximum_coefficient_bits);
            const auto phase=sum(affine[0],mul(affine[1],x));
            if(phase< -1||phase>1)return false;
        }
        // cos(t) >= 1 - t*t/2 >= 1/2 on the image of the closed line.
        return true;
    }
    void validate_degree(const Expression& expression) const {
        if((expression.kind==Kind::Polynomial||expression.kind==Kind::PiPolynomial)&&
           expression.p.size()-1>budget.maximum_degree)
            fail("LINE_DEGREE_BUDGET","exact polynomial or pi phase exceeds degree budget","line");
        if(expression.kind==Kind::Product)for(const auto& factor:expression.factors) {
            auto degree=factor.kind==FactorDescription::Kind::Polynomial?factor.coefficients.size()-1:
                static_cast<std::size_t>(Rational(factor.a)!=0);
            if(degree>budget.maximum_degree)
                fail("LINE_DEGREE_BUDGET","exact factor or pi phase exceeds degree budget","line");
        }
    }
    Rational mul(const Rational& a,const Rational& c) {
        if(bits(a)+bits(c)>budget.maximum_coefficient_bits+1)
            fail("LINE_COEFFICIENT_BUDGET","multiplication exceeds bit budget before expansion","line");
        auto v=a*c;bounded(v,budget.maximum_coefficient_bits);return v;
    }
    Rational sum(const Rational& a,const Rational& c) {
        if(bits(a)+bits(c)+1>budget.maximum_coefficient_bits+2)
            fail("LINE_COEFFICIENT_BUDGET","addition exceeds bit budget before expansion","line");
        auto v=a+c;bounded(v,budget.maximum_coefficient_bits);return v;
    }
    Expression scale(Expression a,const Rational& c) {
        if(a.kind==Kind::Unsupported)return a;
        if(a.kind==Kind::Product){a.scale=mul(a.scale,c);if(a.scale==0){a=Expression{};}return a;}
        for(auto& q:a.p)q=mul(q,c);
        if(a.kind==Kind::PointInterval){
            if(c<0)std::swap(a.p[0],a.p[1]);
            return a;
        }
        trim(a.p);if(zero(a.p))a.kind=Kind::Polynomial;return a;
    }
    Expression add(Expression a,Expression c,bool negative) {
        if(a.kind==Kind::Unsupported||c.kind==Kind::Unsupported)return unsupported();
        if(negative)c=scale(c,Rational(-1));
        if(is_zero(a))return c;
        if(is_zero(c))return a;
        if(a.kind==Kind::PointInterval||c.kind==Kind::PointInterval){
            if(constant(a))std::swap(a,c);
            if(a.kind!=Kind::PointInterval||(!constant(c)&&c.kind!=Kind::PointInterval))return unsupported();
            a.p[0]=sum(a.p[0],c.p.front());a.p[1]=sum(a.p[1],c.p.back());
            return a;
        }
        if(a.kind!=c.kind||a.kind==Kind::Product)return unsupported();
        a.p.resize(std::max(a.p.size(),c.p.size()),Rational(0));
        for(std::size_t i=0;i<c.p.size();++i)a.p[i]=sum(a.p[i],c.p[i]);
        trim(a.p);if(zero(a.p))a.kind=Kind::Polynomial;return a;
    }
    void append(Expression& out,const Expression& a) {
        if(a.kind==Kind::Product){out.scale=mul(out.scale,a.scale);out.factors.insert(out.factors.end(),a.factors.begin(),a.factors.end());}
        else if(constant(a))out.scale=mul(out.scale,a.p[0]);
        else {
            FactorDescription f;for(const auto& q:a.p)f.coefficients.push_back(text(q));out.factors.push_back(std::move(f));
        }
        if(out.factors.size()>budget.maximum_roots)fail("LINE_ROOT_BUDGET","factor count exceeds root budget","line");
    }
    Expression multiply(Expression a,Expression c) {
        // Unsupported operands are never discarded, including multiplication by zero.
        if(a.kind==Kind::Unsupported||c.kind==Kind::Unsupported)return unsupported();
        if(is_zero(a)||is_zero(c))return Expression{};
        if(a.kind==Kind::PointInterval||c.kind==Kind::PointInterval){
            if(constant(a))return scale(c,a.p.front());
            if(constant(c))return scale(a,c.p.front());
            return unsupported();
        }
        if(a.kind==Kind::PiPolynomial&&c.kind==Kind::PiPolynomial)return unsupported();
        if(a.kind==Kind::Product||c.kind==Kind::Product) {
            if(a.kind==Kind::PiPolynomial||c.kind==Kind::PiPolynomial)return unsupported();
            Expression out;out.kind=Kind::Product;append(out,a);append(out,c);return out;
        }
        if(a.p.size()+c.p.size()-2>budget.maximum_degree)
            fail("LINE_DEGREE_BUDGET","polynomial degree exceeds budget before multiplication","line");
        Expression out;out.kind=a.kind==Kind::PiPolynomial||c.kind==Kind::PiPolynomial?Kind::PiPolynomial:Kind::Polynomial;
        out.p.assign(a.p.size()+c.p.size()-1,Rational(0));
        for(std::size_t i=0;i<a.p.size();++i)for(std::size_t j=0;j<c.p.size();++j)
            out.p[i+j]=sum(out.p[i+j],mul(a.p[i],c.p[j]));
        trim(out.p);return out;
    }
    const Definition& d;const LineBinding& b;const LineBudget& budget;std::optional<Rational> active;
    const std::array<Rational,3>* point=nullptr;
    std::map<std::size_t,Expression> cache;
};
}
std::optional<Bounds> trigonometric_point_bounds(const CheckedDefinition& def,const SourceId& source,
        const std::array<Rational,3>& point,const LineBudget& budget){
    require_structure_work();
    const auto& d=SupportAccess::definition(def);
    try{
        for(const auto& x:point)bounded(x,budget.maximum_coefficient_bits);
        const LineBinding binding{};
        const auto root=d.roots.at(d.functions.at(source.value));
        const auto result=Extraction(d,binding,budget,point[0]).at_point(root,point);
        if(result.kind==Kind::PointInterval)return outward(result.p.front(),result.p.back());
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))throw;
        require_structure_work();
    }
    return {};
}

std::optional<RestrictedSource> point_structure(const RestrictedSource& source,const std::string& rational) {
    require_structure_work();
    auto out=SupportAccess::get(source);const auto& d=SupportAccess::definition(out.definition);
    try {
        auto expression=Extraction(d,out.binding,out.budget,Rational(rational)).run(d.roots[d.functions.at(out.source.value)]);
        out.factors.clear();out.zero=false;out.scale="1";
        if(expression.kind==Kind::Polynomial&&expression.p.size()==1) {
            out.route=SupportRoute::Polynomial;out.zero=zero(expression.p);
            FactorDescription f;f.coefficients={text(expression.p[0])};out.factors={f};
        } else if(expression.kind==Kind::Product) {
            out.route=SupportRoute::TrigonometricProduct;out.scale=text(expression.scale);out.factors=std::move(expression.factors);
        } else return {};
        return SupportAccess::source(std::move(out));
    } catch(const Failure& e) {
        if(is_numeric_environment_failure(e.diagnostic))throw;
        require_structure_work();
        return {};
    }
}
Result<FunctionRange> evaluate(const RestrictedSource& source,Bounds extent,LineConsumption& used,std::size_t maximum) {
    if(used.evaluations>=maximum)return {std::nullopt,{{"LINE_EVALUATION_BUDGET","range call budget exhausted",source.source().value}}};
    const auto& s=SupportAccess::get(source);
    auto box=decimal_point(s.binding.fixed);if(!box)return {std::nullopt,box.diagnostics};
    (*box.value)[s.binding.axis]=extent;
    auto p=prepare(s.definition);if(!p)return {std::nullopt,p.diagnostics};
    auto workspace=p.value->make_workspace();charge_evaluation();++used.evaluations;
    return workspace.evaluate(s.source,*box.value);
}
std::string relative_width(const LineBinding& b,unsigned bits_) {
    Rational width=original_rational(b.upper,4096)-original_rational(b.lower,4096);
    for(unsigned i=0;i<bits_;++i)width/=2;
    return text(width);
}
std::string original_coordinate(const std::string& s){return text(original_rational(s,4096));}
std::string binary_coordinate(double x){return text(binary(x));}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
const SourceId& RestrictedSource::source() const noexcept{return data_->source;}
const LineBinding& RestrictedSource::binding() const noexcept{return data_->binding;}
SupportRoute RestrictedSource::route() const noexcept{return data_->route;}
const std::vector<Diagnostic>& RestrictedSource::diagnostics() const noexcept{return data_->diagnostics;}
Result<RestrictedSource> restrict_source(const CheckedDefinition& definition,const SourceId& source,LineBinding b,const LineBudget& budget) {
    using namespace detail;
    try {
        NumericExecutionScope numeric_execution;
        require_structure_work();
        if(b.axis<0||b.axis>2)fail("LINE_AXIS","active source axis must be 0, 1 or 2","line");
        if(budget.maximum_coefficient_bits>4096||budget.maximum_degree>32||budget.location_relative_bits>4096)
            fail("LINE_BUDGET","exact degree/bits exceed supported 32/4096 or location bits exceed 4096","line");
        // The active fixed entry is semantically ignored, including validation.
        b.fixed[b.axis]="0";
        auto lo=original_rational(b.lower,4096),hi=original_rational(b.upper,4096);
        if(lo>=hi)fail("LINE_INTERVAL","requires strictly increasing original decimal endpoints","line");
        for(int i=0;i<3;++i)if(i!=b.axis)original_rational(b.fixed[i],4096);
        if(cylindrical_coordinates(definition.input().coordinates)&&
           (b.axis==0?lo<0:original_rational(b.fixed[0],4096)<0))
            fail("LINE_RADIUS","source radius must be nonnegative","line");
        const auto& d=SupportAccess::definition(definition);auto it=d.functions.find(source.value);
        if(it==d.functions.end())fail("LINE_SOURCE","source is not declared",source.value);
        RestrictedData out{definition,source,b,budget,SupportRoute::GeneralInterval,"1",{},false,{}};
        try {
            auto expression=Extraction(d,b,budget).run(d.roots[it->second]);
            if(expression.kind==Kind::Polynomial) {
                out.route=SupportRoute::Polynomial;out.zero=zero(expression.p);
                FactorDescription f;for(const auto& q:expression.p)f.coefficients.push_back(text(q));out.factors={f};
            } else if(expression.kind==Kind::Product) {
                out.route=SupportRoute::TrigonometricProduct;out.scale=text(expression.scale);out.factors=std::move(expression.factors);
            }
        } catch(const Failure& e) {
            if(is_numeric_environment_failure(e.diagnostic))throw;
            require_structure_work();
            out.route=SupportRoute::Unsupported;out.diagnostics={e.diagnostic};
        }
        return success(SupportAccess::source(std::move(out)));
    } catch(const Failure& e){return failure<RestrictedSource>(e);}
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:43 +0800 | Kunpeng Zhong | edit (Codex-assisted)
