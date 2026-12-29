// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_support_detail.hpp"
#include "core_execution.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace algoplasma::geometry::implicit::detail {
namespace {
std::size_t rational_bits(const Rational& q) {
    return std::max(mpz_sizeinbase(mpq_numref(q.get_mp()),2),mpz_sizeinbase(mpq_denref(q.get_mp()),2));
}
Rational phase_multiply(const Rational& a,const Rational& b,std::size_t limit) {
    if(a==0||b==0)return Rational(0);
    if(rational_bits(a)+rational_bits(b)>limit+1)
        fail("LINE_COEFFICIENT_BUDGET","phase product exceeds exact bit budget before expansion","line");
    auto q=a*b;
    if(rational_bits(q)>limit)fail("LINE_COEFFICIENT_BUDGET","phase product exceeds exact bit budget","line");
    return q;
}
Rational phase_add(const Rational& a,const Rational& b,std::size_t limit) {
    if(rational_bits(a)+rational_bits(b)+1>limit+2)
        fail("LINE_COEFFICIENT_BUDGET","phase sum exceeds exact bit budget before expansion","line");
    auto q=a+b;
    if(rational_bits(q)>limit)fail("LINE_COEFFICIENT_BUDGET","phase sum exceeds exact bit budget","line");
    return q;
}
Integer floor(const Rational& q){Integer r;mpz_fdiv_q(r.get_mp(),mpq_numref(q.get_mp()),mpq_denref(q.get_mp()));return r;}
Integer ceil(const Rational& q){return -floor(-q);}
int rational_sign(const Rational& q){return q>0?1:q<0?-1:0;}
Sign public_sign(int s){return s>0?Sign::Positive:s<0?Sign::Negative:Sign::Zero;}
int phase_sign(Rational phase,bool cosine) {
    if(cosine)phase+=Rational(1)/2;
    if(CORE::denominator(phase)==1)return 0;
    return mpz_even_p(floor(phase).get_mp())?1:-1;
}
Rational value(const std::vector<std::string>& coefficients,const Rational& x) {
    Rational result(0);for(auto i=coefficients.rbegin();i!=coefficients.rend();++i)result=result*x+Rational(*i);return result;
}
Rational width_value(const std::string& s) {
    auto slash=s.find('/');
    if(slash==std::string::npos)return original_rational(s,4096);
    if(s.size()>8192||slash==0||slash+1==s.size()||
       !std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||c=='/';})||
       s.find('/',slash+1)!=std::string::npos)
        fail("ROOT_WIDTH","width requires a positive decimal or exact rational","root");
    Integer n,d;
    // Public digit strings are decimal, including leading zeroes; CORE's
    // string constructor defaults to base 0 and would interpret them as octal.
    if(mpz_set_str(n.get_mp(),s.substr(0,slash).c_str(),10)!=0||
       mpz_set_str(d.get_mp(),s.substr(slash+1).c_str(),10)!=0||
       d==0||mpz_sizeinbase(n.get_mp(),2)>4096||mpz_sizeinbase(d.get_mp(),2)>4096)
        fail("ROOT_WIDTH","invalid or over-budget rational width","root");
    return Rational(n,d);
}
}
Polynomial polynomial(const std::vector<std::string>& coefficients,std::size_t bits) {
    Integer denominator(1);
    for(const auto& s:coefficients) {
        Integer d=CORE::denominator(Rational(s));Integer g=CORE::gcd(denominator,d);
        Integer factor=d/g;
        if(mpz_sizeinbase(denominator.get_mp(),2)+mpz_sizeinbase(factor.get_mp(),2)>bits+1)
            fail("LINE_COEFFICIENT_BUDGET","common denominator exceeds bit budget before expansion","line");
        denominator*=factor;
        if(mpz_sizeinbase(denominator.get_mp(),2)>bits)
            fail("LINE_COEFFICIENT_BUDGET","common denominator exceeds coefficient bit budget","line");
    }
    std::vector<Integer> integers;
    for(const auto& s:coefficients) {
        auto q=Rational(s);auto factor=denominator/CORE::denominator(q);auto n=CORE::numerator(q);
        if(mpz_sizeinbase(n.get_mp(),2)+mpz_sizeinbase(factor.get_mp(),2)>bits+1)
            fail("LINE_COEFFICIENT_BUDGET","cleared coefficient exceeds bit budget before expansion","line");
        integers.push_back(n*factor);
        if(mpz_sizeinbase(integers.back().get_mp(),2)>bits)
            fail("LINE_COEFFICIENT_BUDGET","cleared integer coefficient exceeds bit budget","line");
    }
    return Polynomial(integers.begin(),integers.end());
}
std::vector<std::pair<Algebraic,int>> solve(const std::vector<std::string>& coefficients) {
    Kernel kernel;std::vector<std::pair<Algebraic,int>> roots;
    kernel.solve_1_object()(polynomial(coefficients),std::back_inserter(roots));return roots;
}
RootSupport rational_root(const Rational& q,const std::string& method,Bounds) {
    RootData d;d.rational=text(q);d.method=method;d.scope={outward(q,q),text(q),text(q),true,{}};
    d.bracket=outward(q,q);return SupportAccess::root(std::move(d));
}
RootSupport coordinate_root(const std::string& q,const std::string& method,Bounds scope){return rational_root(Rational(q),method,scope);}
RootSupport sourced_root(RootSupport root,const RestrictedSource& source) {
    RootData data=SupportAccess::get(root);data.provenance=SupportAccess::owned(source);
    if(std::find(data.scope.sources.begin(),data.scope.sources.end(),source.source())==data.scope.sources.end()) {
        data.scope.sources.push_back(source.source());
        if(data.scope.certified)data.scope_evidence.push_back({data.provenance,data.scope});
    }
    return SupportAccess::root(std::move(data));
}
RootLocation scoped_location(RootLocation location,const RootScope& scope,const std::string& width) {
    if(scope.certified) {
        Rational lo=std::max(Rational(location.lower),Rational(scope.lower));
        Rational hi=std::min(Rational(location.upper),Rational(scope.upper));
        if(lo>hi)fail("ROOT_SCOPE_INVARIANT","reliable root location and certified source scope do not intersect","root");
        location.lower=text(lo);location.upper=text(hi);location.enclosure=outward(lo,hi);
        location.target_reached=hi-lo<=width_value(width);
        if(location.target_reached)location.diagnostics.clear();
    }
    return location;
}
Result<RootSupport> intersect_supports(const RootSupport& a,const RootSupport& b) {
    try {
        RootData out=SupportAccess::get(a);const auto& other=SupportAccess::get(b);
        Rational lo=std::max(Rational(out.scope.lower),Rational(other.scope.lower));
        Rational hi=std::min(Rational(out.scope.upper),Rational(other.scope.upper));
        if(lo>hi)fail("ROOT_SCOPE_INVARIANT","confirmed common roots have disjoint exact scopes","root");
        auto sources=out.scope.sources;
        for(const auto& source:other.scope.sources)
            if(std::find(sources.begin(),sources.end(),source)==sources.end())sources.push_back(source);
        out.scope={outward(lo,hi),text(lo),text(hi),out.scope.certified&&other.scope.certified,std::move(sources)};
        out.scope_evidence.insert(out.scope_evidence.end(),other.scope_evidence.begin(),other.scope_evidence.end());
        return success(SupportAccess::root(std::move(out)));
    } catch(const Failure& e){return failure<RootSupport>(e);}
}
RootOrder compare_locations(const RootLocation& a,const RootLocation& b) {
    if(a.lower==a.upper&&b.lower==b.upper&&Rational(a.lower)==Rational(b.lower))return RootOrder::Equal;
    if(Rational(a.upper)<Rational(b.lower))return RootOrder::Less;
    if(Rational(b.upper)<Rational(a.lower))return RootOrder::Greater;
    return RootOrder::Unresolved;
}
KnownRoots isolate_known(const RestrictedSource& source,LineConsumption& used) {
    const auto& s=SupportAccess::get(source);KnownRoots out;out.zero=s.zero;
    if(out.zero)return out;
    if(s.route==SupportRoute::Unsupported){out.unresolved=s.diagnostics.empty()?"unsupported exact structure":s.diagnostics.front().code;return out;}
    auto lo=original_rational(s.binding.lower,4096),hi=original_rational(s.binding.upper,4096);
    auto scope=outward(lo,hi);
    // Establish whole-source zero/nonzero-factor status before a root budget
    // can interrupt enumeration. A later exact zero factor cancels all events.
    for(const auto& factor:s.factors) {
        bool zero_factor=factor.kind==FactorDescription::Kind::Polynomial?
            factor.coefficients.size()==1&&Rational(factor.coefficients[0])==0:
            Rational(factor.a)==0&&phase_sign(Rational(factor.b),factor.kind==FactorDescription::Kind::Cos)==0;
        if(zero_factor){out.zero=true;return out;}
    }
    auto add=[&](RootSupport root,unsigned multiplicity) {
        root=sourced_root(std::move(root),source);
        for(auto& existing:out.roots) {
            auto order=compare_roots(existing.support,root);
            rethrow_numeric_environment_failure(order.diagnostics);
            if(!order)fail(order.diagnostics.front().code,order.diagnostics.front().message,s.source.value);
            if(*order.value==RootOrder::Equal){*existing.multiplicity+=multiplicity;return;}
        }
        if(out.roots.size()>=s.budget.maximum_roots)fail("LINE_ROOT_BUDGET","distinct source roots exceed budget",s.source.value);
        out.roots.push_back({std::move(root),multiplicity});
    };
    try {
        for(const auto& f:s.factors) {
            if(f.kind==FactorDescription::Kind::Polynomial) {
                if(f.coefficients.size()==1) {
                    if(Rational(f.coefficients[0])==0){out.zero=true;out.roots.clear();return out;}
                    continue;
                }
                CoreKernelScope core_execution;
                polynomial(f.coefficients,s.budget.maximum_coefficient_bits);
                auto roots=solve(f.coefficients);Kernel kernel;
                for(std::size_t i=0;i<roots.size();++i) {
                    auto& root=roots[i].first;
                    if(kernel.compare_1_object()(root,lo)==CGAL::SMALLER||kernel.compare_1_object()(root,hi)==CGAL::LARGER)continue;
                    charge_record();RootData d;d.method="exact rational polynomial (CORE)";
                    // This is only a factor isolation interval until the full
                    // original-source zero set has been merged and ordered.
                    d.scope={outward(root.low(),root.high()),text(root.low()),text(root.high()),false,{}};d.coefficients=f.coefficients;d.ordinal=i;
                    add(SupportAccess::root(std::move(d)),static_cast<unsigned>(roots[i].second)*f.power);
                }
            } else {
                Rational a(f.a),b(f.b);bool cosine=f.kind==FactorDescription::Kind::Cos;
                if(a==0) {
                    if(phase_sign(b,cosine)==0){out.zero=true;out.roots.clear();return out;}
                    continue;
                }
                Rational offset=cosine?Rational(1)/2:Rational(0);
                auto bits=s.budget.maximum_coefficient_bits;
                auto phase=[&](const Rational& x){return phase_add(phase_add(phase_multiply(a,x,bits),b,bits),-offset,bits);};
                Rational first=phase(lo),last=phase(hi);if(last<first)std::swap(first,last);
                Integer k=ceil(first),end=floor(last);
                if(end>=k&&end-k+1>Integer(static_cast<unsigned long>(s.budget.maximum_roots)))
                    fail("LINE_ROOT_BUDGET","phase enumeration exceeds root budget before iteration",s.source.value);
                for(;k<=end;++k) {
                    charge_record();
                    auto q=phase_multiply(phase_add(phase_add(Rational(k),offset,bits),-b,bits),Rational(1)/a,bits);
                    add(rational_root(q,"exact rational pi phase",scope),f.power);
                }
            }
        }
        // Exact root comparison orders all factors of this original source.
        for(std::size_t i=1;i<out.roots.size();++i)for(std::size_t j=i;j>0;--j) {
            auto order=compare_roots(out.roots[j-1].support,out.roots[j].support);
            rethrow_numeric_environment_failure(order.diagnostics);
            if(!order||*order.value==RootOrder::Unresolved)
                fail("LINE_SOURCE_ROOT_ORDER_UNRESOLVED","cannot order the complete original-source roots",s.source.value);
            if(*order.value!=RootOrder::Greater)break;
            std::swap(out.roots[j-1],out.roots[j]);
        }
        std::map<std::size_t,std::string> separators;
        for(std::size_t i=0;i<out.roots.size();++i) {
            RootData data=SupportAccess::get(out.roots[i].support);
            if(data.scope.certified)continue; // Exact rational singleton.
            auto separator=[&](std::size_t index)->std::string {
                auto cached=separators.find(index);
                if(cached!=separators.end())return cached->second;
                charge_record();
                auto point=witness(&out.roots[index].support,&out.roots[index+1].support,s.binding,s.budget,used);
                if(!point)fail("LINE_SOURCE_ROOT_SCOPE_UNRESOLVED","budget cannot separate original-source neighbor roots",s.source.value);
                return separators.emplace(index,std::move(*point)).first->second;
            };
            Rational lower=i==0?lo:Rational(separator(i-1));
            Rational upper=i+1==out.roots.size()?hi:Rational(separator(i));
            data.scope={outward(lower,upper),text(lower),text(upper),true,{s.source}};
            data.scope_evidence={{SupportAccess::owned(source),data.scope}};
            out.roots[i].support=SupportAccess::root(std::move(data));
        }
    } catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic))throw;out.unresolved=e.diagnostic.code;}
    return out;
}
Sign sign_at(const RestrictedSource& source,const std::string& rational,LineConsumption& used,std::size_t maximum) {
    if(const auto* work=current_analysis_work()){
        if(work->failure)fail(work->failure->code,work->failure->message,work->failure->location);
        if(work->shared)(void)remaining_resource(*work,AnalysisResource::Nodes);
    }
    const auto& s=SupportAccess::get(source);Rational x(rational);
    // A trigonometric sign product can contain factors certified only on the
    // original closed restriction. Outside it evaluate the actual function.
    const bool outside_product=s.route==SupportRoute::TrigonometricProduct&&
        (x<original_rational(s.binding.lower,4096)||x>original_rational(s.binding.upper,4096));
    if(!outside_product&&(s.route==SupportRoute::Polynomial||s.route==SupportRoute::TrigonometricProduct)) {
        if(s.zero)return Sign::Zero;
        int result=rational_sign(Rational(s.scale));
        for(const auto& f:s.factors) {
            int current=f.kind==FactorDescription::Kind::Polynomial?rational_sign(value(f.coefficients,x)):
                phase_sign(Rational(f.a)*x+Rational(f.b),f.kind==FactorDescription::Kind::Cos);
            if(f.power%2==0&&current!=0)current=1;
            result*=current;
        }
        return public_sign(result);
    }
    if(!outside_product)if(auto exact=point_structure(source,rational))return sign_at(*exact,rational,used,maximum);
    auto r=evaluate(source,outward(x,x),used,maximum);
    rethrow_numeric_environment_failure(r.diagnostics);
    return r&&r.value->domain==Domain::Valid?r.value->sign:Sign::Unresolved;
}
RootSupport monotone_root(const RestrictedSource& source,Bounds scope,int lower_sign,int upper_sign) {
    if(lower_sign==0)return rational_root(binary(scope.lower),"certified monotone endpoint",scope);
    if(upper_sign==0)return rational_root(binary(scope.upper),"certified monotone endpoint",scope);
    RootData d;d.method="continuous strictly monotone sign bracket";
    Rational lower=std::max(binary(scope.lower),original_rational(source.binding().lower,4096));
    Rational upper=std::min(binary(scope.upper),original_rational(source.binding().upper,4096));
    d.scope={outward(lower,upper),text(lower),text(upper),true,{}};d.bracket=scope;
    d.source=SupportAccess::owned(source);d.provenance=d.source;
    return SupportAccess::root(std::move(d));
}
std::optional<std::string> witness(const RootSupport* lower,const RootSupport* upper,const LineBinding& b,const LineBudget& budget,LineConsumption& used) {
    auto l=original_rational(b.lower,4096),u=original_rational(b.upper,4096);
    Rational width=(u-l)/4;
    auto query=[&](const RootSupport& root) {
        const auto& d=SupportAccess::get(root);
        auto steps=budget.maximum_refinement_steps;
        if(d.source)steps=std::min(steps,(budget.maximum_evaluations-used.evaluations)/2);
        auto r=root.locate(text(width),steps);
        rethrow_numeric_environment_failure(r.diagnostics);
        if(r){used.evaluations+=r.value->evaluations;used.refinement_steps+=r.value->steps;}
        return r;
    };
    for(std::size_t i=0;i<=budget.maximum_refinement_steps;++i) {
        Rational a=l,c=u;
        if(lower){auto r=query(*lower);if(!r)return {};a=Rational(r.value->upper);}
        if(upper){auto r=query(*upper);if(!r)return {};c=Rational(r.value->lower);}
        if(a<c)return text((a+c)/2);
        width/=2;
    }
    return {};
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
const std::string& RootSupport::method() const noexcept{return data_->method;}
const RootScope& RootSupport::uniqueness_scope() const noexcept{return data_->scope;}
Result<RootLocation> RootSupport::locate(const std::string& maximum_width,std::size_t maximum_steps) const {
    using namespace detail;
    try {
        NumericExecutionScope numeric_execution;
        charge_location();
        maximum_steps=refinement_limit(maximum_steps);
        Rational width=width_value(maximum_width);
        if(width<=0)fail("ROOT_WIDTH","maximum width must be positive","root");
        RootLocation out;Rational lo,hi;
        if(!data_->rational.empty()){lo=Rational(data_->rational);hi=lo;}
        else if(!data_->coefficients.empty()) {
            CoreKernelScope core_execution;
            auto roots=solve(data_->coefficients);const auto& root=roots.at(data_->ordinal).first;
            lo=root.low();hi=root.high();
            // A precision hint is only a starting point. Acceptance uses actual enclosure width.
            long bits=static_cast<long>(mpz_sizeinbase(mpq_denref(width.get_mp()),2))-
                static_cast<long>(mpz_sizeinbase(mpq_numref(width.get_mp()),2))+3;
            bits=std::max(0L,bits);
            Kernel kernel;
            while(hi-lo>width&&out.steps<maximum_steps) {
                charge_refinement();
                auto enclosure=kernel.approximate_absolute_1_object()(root,bits++);
                lo=enclosure.first;hi=enclosure.second;++out.steps;
            }
        } else {
            Bounds bracket=data_->bracket;const auto source=SupportAccess::source(*data_->source);
            LineConsumption used;
            while(binary(bracket.upper)-binary(bracket.lower)>width&&out.steps<maximum_steps) {
                charge_refinement();
                double midpoint=bracket.lower+(bracket.upper-bracket.lower)/2;
                if(!(midpoint>bracket.lower&&midpoint<bracket.upper))break;
                auto f=evaluate(source,{midpoint,midpoint},used,4*maximum_steps+4);
                rethrow_numeric_environment_failure(f.diagnostics);
                if(!f||f.value->domain!=Domain::Valid)break;
                auto range=evaluate(source,bracket,used,4*maximum_steps+4);
                rethrow_numeric_environment_failure(range.diagnostics);
                if(!range||range.value->domain!=Domain::Valid||range.value->smoothness!=Smoothness::Smooth||!range.value->derivative)break;
                auto derivative=(*range.value->derivative)[source.binding().axis];
                bool increasing=derivative.lower>0,decreasing=derivative.upper<0;
                if(!increasing&&!decreasing)break;
                auto s=f.value->sign;Bounds next=bracket;
                if(s==Sign::Zero){next={midpoint,midpoint};}
                else if(s==Sign::Negative||s==Sign::Positive) {
                    bool left=(s==Sign::Positive)==increasing;
                    if(left)next.upper=midpoint;else next.lower=midpoint;
                } else if(f.value->value) {
                    // Mean-value interval Newton preserves the already established root.
                    ibex::Interval m(midpoint),v(f.value->value->lower,f.value->value->upper),d(derivative.lower,derivative.upper);
                    auto contraction=m-v/d;
                    next.lower=std::max(next.lower,contraction.lb());next.upper=std::min(next.upper,contraction.ub());
                }
                ++out.steps;
                if(next.lower>next.upper)fail("ROOT_INVARIANT","certified root contraction became empty","root");
                if(next.lower==bracket.lower&&next.upper==bracket.upper)break;
                bracket=next;
            }
            lo=binary(bracket.lower);hi=binary(bracket.upper);out.evaluations=used.evaluations;
        }
        out.lower=text(lo);out.upper=text(hi);out.enclosure=outward(lo,hi);out.target_reached=hi-lo<=width;
        out=scoped_location(std::move(out),data_->scope,maximum_width);
        if(!out.target_reached)out.diagnostics.push_back({"ROOT_PRECISION_UNRESOLVED","refinement budget exhausted or binary64 interval precision stagnated; enclosure retained","root"});
        return success(std::move(out));
    } catch(const Failure& e){return failure<RootLocation>(e);}
}
Result<RootOrder> compare_roots(const RootSupport& a,const RootSupport& b,std::size_t maximum_steps) {
    using namespace detail;
    try {
        NumericExecutionScope numeric_execution;
        charge_comparison();
        maximum_steps=refinement_limit(maximum_steps);
        const auto& x=SupportAccess::get(a);const auto& y=SupportAccess::get(b);
        if(&x==&y)return success(RootOrder::Equal);
        bool exact_x=!x.rational.empty()||!x.coefficients.empty(),exact_y=!y.rational.empty()||!y.coefficients.empty();
        if(exact_x&&exact_y) {
            CoreKernelScope core_execution(!x.coefficients.empty()||!y.coefficients.empty());
            CGAL::Comparison_result result;Kernel kernel;
            if(!x.rational.empty()&&!y.rational.empty())result=CGAL::compare(Rational(x.rational),Rational(y.rational));
            else if(!x.coefficients.empty()&&!y.coefficients.empty()) {
                auto xr=solve(x.coefficients),yr=solve(y.coefficients);
                result=kernel.compare_1_object()(xr.at(x.ordinal).first,yr.at(y.ordinal).first);
            } else if(!x.coefficients.empty()) {
                auto xr=solve(x.coefficients);result=kernel.compare_1_object()(xr.at(x.ordinal).first,Rational(y.rational));
            } else {
                auto yr=solve(y.coefficients);result=CGAL::opposite(kernel.compare_1_object()(yr.at(y.ordinal).first,Rational(x.rational)));
            }
            return success(result==CGAL::SMALLER?RootOrder::Less:result==CGAL::LARGER?RootOrder::Greater:RootOrder::Equal);
        }
        Rational width(1);
        for(std::size_t i=0;i<=maximum_steps;++i) {
            auto l=a.locate(text(width),maximum_steps);
            rethrow_numeric_environment_failure(l.diagnostics);
            auto r=b.locate(text(width),maximum_steps);
            rethrow_numeric_environment_failure(r.diagnostics);
            if(!l||!r)return success(RootOrder::Unresolved);
            if(Rational(l.value->upper)<Rational(r.value->lower))return success(RootOrder::Less);
            if(Rational(r.value->upper)<Rational(l.value->lower))return success(RootOrder::Greater);
            width/=2;
        }
        return success(RootOrder::Unresolved);
    } catch(const Failure& e){return failure<RootOrder>(e);}
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
