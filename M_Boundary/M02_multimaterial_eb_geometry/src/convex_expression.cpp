// SPDX-License-Identifier: GPL-3.0-only
#include "convex_partition.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
using root_relation::Polynomial;
using root_relation::Algebra;
using root_relation::Lowering;
using root_relation::Exponent;
struct Branches {
    std::vector<Polynomial> terms;
    bool maximum=false;
};

// Separate algebraic lowering from geometry. Only combine branches if the
// original operations prove a single minimum or a single maximum of them.
class Extractor {
    Algebra& math;
    const Definition& definition;
    Lowering rational;
    std::map<std::size_t,Branches> saved;
    [[noreturn]] void reject()const{
        math.unavailable("CONVEX_EXPRESSION_UNSUPPORTED","expected a common positive quadratic and affine branches");
    }
    static bool constant(const Polynomial& p){
        return p.empty()||(p.size()==1&&p.begin()->first==Exponent{});
    }
    void reserve(std::size_t count){
        if(count>math.limits.terms)reject();
        math.work.record(count);
    }
    Branches scaled(const Branches& b,const Q& factor){
        reserve(b.terms.size());
        Branches out;
        out.maximum=(factor<0)!=b.maximum;
        for(const auto& p:b.terms)out.terms.push_back(math.scale(p,factor));
        return out;
    }
    Branches combine(const Branches& a,const Branches& b,Op op){
        Branches out;
        const bool pair=op==Op::Min||op==Op::Max;
        out.maximum=pair?op==Op::Max:a.terms.size()>1?a.maximum:b.maximum;
        if((a.terms.size()>1&&a.maximum!=out.maximum)||(b.terms.size()>1&&b.maximum!=out.maximum))reject();
        if(pair){
            reserve(a.terms.size()+b.terms.size());
            for(auto t:{&a,&b})for(const auto& p:t->terms)out.terms.push_back(math.copy(p));
        }else{
            reserve(math.work.product(a.terms.size(),b.terms.size()));
            for(const auto& p:a.terms)for(const auto& q:b.terms)out.terms.push_back(math.plus(p,q));
        }
        return out;
    }
    static bool scalar(const Branches& b){return b.terms.size()==1&&constant(b.terms.front());}
    static Q number(const Branches& b){
        return b.terms.front().empty()?Q(0):b.terms.front().begin()->second;
    }
    Branches expand(std::size_t index){
        const auto& node=definition.nodes.at(index);
        const auto op=node.op;
        if(op==Op::Min||op==Op::Max||op==Op::Add||op==Op::Subtract){
            const auto& a=get(node.a);
            const auto& b=get(node.b);
            if(op==Op::Subtract)return combine(a,scaled(b,-1),Op::Add);
            return combine(a,b,op);
        }
        if(op==Op::Negate)return scaled(get(node.a),-1);
        if(op==Op::Abs){
            const auto& x=get(node.a);
            if(x.terms.size()!=1)reject();
            return combine(x,scaled(x,-1),Op::Max);
        }
        if(op==Op::Multiply||op==Op::Divide){
            const auto& a=get(node.a);
            const auto& b=get(node.b);
            if(op==Op::Divide){
                if(!scalar(b)||number(b)==0)reject();
                return scaled(a,math.divide(1,number(b)));
            }
            if(scalar(a))return scaled(b,number(a));
            if(scalar(b))return scaled(a,number(b));
            if(a.terms.size()!=1||b.terms.size()!=1)reject();
        }
        const auto f=rational.checked_node(index);
        if(f.denominator.size()!=1||!constant(f.denominator)||f.denominator.begin()->second!=1)reject();
        reserve(1);
        return {{math.copy(f.numerator)},false};
    }
    const Branches& get(std::size_t id){
        const auto& n=definition.nodes.at(id);
        math.work.node();
        if(n.op==Op::Reference)return get(n.a);
        auto it=saved.find(id);
        if(it!=saved.end())return it->second;
        math.work.record();
        auto expanded=expand(id);
        return saved.emplace(id,std::move(expanded)).first->second;
    }
public:
    Extractor(const CheckedDefinition& def,Algebra& a):
        math(a),definition(SupportAccess::definition(def)),rational(def,math){}
    Field extract(const SourceId& source){
        const auto& e=get(definition.roots.at(definition.functions.at(source.value)));
        for(const auto& divisor:rational.divisors)
            if(!constant(divisor.numerator)||divisor.numerator.empty())reject();
        Field f;
        f.maximum=e.maximum;
        for(const auto& p:e.terms){
            Matrix h{};
            Form term{};
            for(const auto& [powers,c]:p){
                math.work.node();
                std::array<int,2> axes{};
                unsigned degree=0;
                for(int a=0;a<3;++a)for(unsigned j=0;j<powers[a];++j){
                    if(degree==2)reject();
                    axes[degree++]=a;
                }
                if(!degree)term.constant=c;
                if(degree==1)term.linear[axes[0]]=c;
                if(degree==2){
                    const auto i=axes[0],j=axes[1];
                    h[i][j]=h[j][i]=i==j?c:math.divide(c,2);
                }
            }
            math.work.comparison();
            if(!f.terms.empty()&&f.quadratic!=h)reject();
            f.quadratic=h;
            math.work.record(4);
            f.terms.push_back(std::move(term));
        }
        const auto& h=f.quadratic;
        const auto minor=[&](int i,int j){
            return math.add(math.multiply(h[1][i],h[2][j]),math.negate(math.multiply(h[1][j],h[2][i])));
        };
        const auto det=math.add(math.add(math.multiply(h[0][0],minor(1,2)),math.multiply(h[0][1],minor(2,0))),
                                math.multiply(h[0][2],minor(0,1)));
        if(h[0][0]<=0||math.multiply(h[0][0],h[1][1])<=math.multiply(h[0][1],h[0][1])||det<=0)reject();
        // Preserve declaration-independent geometric order. Equal polynomial
        // expressions share one geometric support, never a fictitious seam.
        const auto less=[&](const Form& a,const Form& b){
            math.work.comparison();
            return std::tie(a.linear,a.constant)<std::tie(b.linear,b.constant);
        };
        std::sort(f.terms.begin(),f.terms.end(),less);
        const auto equal=[&](const Form& a,const Form& b){
            math.work.comparison();return a.linear==b.linear&&a.constant==b.constant;
        };
        f.terms.erase(std::unique(f.terms.begin(),f.terms.end(),equal),f.terms.end());
        return f;
    }
};
}
std::optional<Field> lower(const CheckedDefinition& def,const SourceId& source,root_relation::Algebra& math){
    try{return Extractor(def,math).extract(source);}
    catch(const root_relation::NonCertificate&){return std::nullopt;}
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:50 +0800 | Kunpeng Zhong | create (Codex-assisted)
