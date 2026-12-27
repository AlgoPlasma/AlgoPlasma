// SPDX-License-Identifier: GPL-3.0-only
#include "separable_partition.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
using Algebra=root_relation::Algebra;
struct AxisTerm {
    bool fold;
    Q weight,rate,phase;
};
// The linear part may temporarily carry one symbolic factor of pi.
// Nonlinear terms have one coordinate each and cannot enter a denominator.
struct Sum {
    Form affine{};
    bool pi=false;
    std::array<std::optional<AxisTerm>,3> terms;
    bool linear()const{
        return std::none_of(terms.begin(),terms.end(),[](const auto& t){return bool(t);});
    }
    bool scalar()const{return linear()&&affine.linear==Point{};}
};
class Collector {
    const Definition& def;
    Algebra& a;
    std::map<std::size_t,Sum> cache;
    [[noreturn]] void reject()const{
        a.unavailable("SEPARABLE_EXPRESSION_UNSUPPORTED","requires independent univariate profiles");
    }
    Sum scale(Sum x,const Q& factor)const{
        x.affine.constant=a.multiply(x.affine.constant,factor);
        for(auto& c:x.affine.linear)c=a.multiply(c,factor);
        for(auto& t:x.terms)if(t)t->weight=a.multiply(t->weight,factor);
        return x;
    }
    Sum plus(Sum x,const Sum& y)const{
        if(x.pi!=y.pi)reject();
        x.affine.constant=a.add(x.affine.constant,y.affine.constant);
        for(unsigned k=0;k<3;++k){
            x.affine.linear[k]=a.add(x.affine.linear[k],y.affine.linear[k]);
            if(x.terms[k]&&y.terms[k])reject();
            if(y.terms[k])x.terms[k]=y.terms[k];
        }
        return x;
    }
    Sum collect(const Node& n){
        const auto op=n.op;
        Sum out;
        if(op==Op::Number){out.affine.constant=a.original(n.token);return out;}
        if(op==Op::Pi){out.pi=true;out.affine.constant=1;return out;}
        if(op==Op::Coordinate){out.affine.linear.at(n.coordinate)=1;return out;}
        const auto& x=get(n.a);
        if(op==Op::Negate)return scale(x,-1);
        if(op==Op::Abs||op==Op::Sin||op==Op::Cos){
            const bool fold=op==Op::Abs;
            if(!x.linear()||x.pi==fold||x.scalar())reject();
            for(unsigned k=0;k<3;++k)if(x.affine.linear[k]!=0){
                if(!out.linear())reject();
                auto phase=x.affine.constant;
                if(op==Op::Sin)phase=a.add(phase,Q(-1,2));
                out.terms[k]=AxisTerm{fold,1,x.affine.linear[k],phase};
            }
            return out;
        }
        if(op!=Op::Multiply&&op!=Op::Divide&&op!=Op::Add&&op!=Op::Subtract)reject();
        const auto& y=get(n.b);
        if(op==Op::Add)return plus(x,y);
        if(op==Op::Subtract)return plus(x,scale(y,-1));
        if(op==Op::Divide){
            if(!y.scalar()||y.pi||y.affine.constant==0)reject();
            return scale(x,a.divide(1,y.affine.constant));
        }
        if(!x.scalar()&&!y.scalar())reject();
        const auto& factor=x.scalar()?x:y;
        const auto& other=x.scalar()?y:x;
        if(factor.pi&&(!other.linear()||other.pi))reject();
        out=scale(other,factor.affine.constant);
        out.pi=other.pi||factor.pi;
        return out;
    }
    const Sum& get(std::size_t id){
        a.work.node();
        const auto& node=def.nodes.at(id);
        if(node.op==Op::Reference)return get(node.a);
        const auto it=cache.find(id);
        if(it!=cache.end())return it->second;
        a.work.record(4);
        return cache.emplace(id,collect(node)).first->second;
    }
public:
    Collector(const Definition& d,Algebra& algebra):def(d),a(algebra){}
    Field extract(const SourceId& source,bool height=false){
        const auto& sum=get(def.roots.at(def.functions.at(source.value)));
        if(sum.pi)reject();
        Field field;
        auto& profiles=field.profiles.emplace();
        std::optional<Form> cusp;
        bool harmonic=false;
        for(unsigned k=0;k<3;++k){
            const auto& term=sum.terms[k];
            if(!term){
                if(!height&&sum.affine.linear[k]==0)reject();
                continue;
            }
            if(term->weight==0)reject();
            // The Cartesian height proof handles drift on one harmonic
            // axis. Other consumers assume all profiles are independent.
            if(sum.affine.linear[k]!=0){
                if(!height||term->fold)reject();
                for(unsigned j=0;j<3;++j)if(j!=k&&sum.terms[j])reject();
            }
            if(!term->fold){
                profiles.wave[k]=Harmonic{term->weight,term->rate,term->phase};
                harmonic=true;
                continue;
            }
            if(cusp)reject();
            profiles.fold=k;
            profiles.center=a.divide(a.negate(term->phase),term->rate);
            field.maximum=term->weight>0;
            auto& delta=cusp.emplace();
            delta.linear[k]=a.multiply(term->weight,term->rate);
            delta.constant=a.multiply(term->weight,term->phase);
        }
        if(!harmonic)reject();
        a.work.record(5);
        if(!cusp)field.terms.push_back(sum.affine);
        else for(int side:{-1,1}){
            auto branch=sum.affine;
            branch.linear[*profiles.fold]=a.multiply(side,cusp->linear[*profiles.fold]);
            branch.constant=a.add(branch.constant,a.multiply(side,cusp->constant));
            field.terms.push_back(std::move(branch));
        }
        return field;
    }
};
}
std::optional<Field> lower_profiles(const CheckedDefinition& def,const SourceId& source,root_relation::Algebra& algebra){
    const auto& input=SupportAccess::definition(def);
    try{return Collector(input,algebra).extract(source);}
    catch(const root_relation::NonCertificate&){return std::nullopt;}
}
std::optional<Field> lower_height_profile(const CheckedDefinition& def,const SourceId& source,
                                          root_relation::Algebra& algebra){
    try{return Collector(SupportAccess::definition(def),algebra).extract(source,true);}
    catch(const root_relation::NonCertificate&){return std::nullopt;}
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
