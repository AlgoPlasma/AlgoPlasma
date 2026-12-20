// SPDX-License-Identifier: GPL-3.0-only
#include "quadratic_envelope.hpp"
#include "mother_geometry_detail.hpp"
#include <algorithm>
#include <bitset>
#include <gmpxx.h>
#include <type_traits>

namespace algoplasma::geometry::implicit::detail::quad {
namespace {
using namespace root_relation;
// A pure min tree or a pure max tree. Visit the DAG once and keep every
// original divisor obligation, even for an ultimately inactive leaf.
std::vector<Quadratic> branches(const CheckedDefinition& def,const SourceId& id,
                                Algebra& math,bool& maximum){
    const auto& d=SupportAccess::definition(def);
    auto root=d.roots.at(d.functions.at(id.value));
    while(d.nodes.at(root).op==Op::Reference)root=d.nodes.at(root).a;
    const auto op=d.nodes.at(root).op;
    if(op!=Op::Min&&op!=Op::Max)return {};
    maximum=op==Op::Max;
    Lowering lowering(def,math);
    math.work.record(math.work.product(d.nodes.size(),4));
    std::vector<bool> seen(d.nodes.size(),false);
    std::vector<std::size_t> todo{root};
    std::vector<Quadratic> result;
    while(!todo.empty()){
        const auto i=todo.back();todo.pop_back();
        if(seen.at(i))continue;
        seen[i]=true;
        math.work.node();
        const auto& node=d.nodes.at(i);
        if(node.op==Op::Reference){todo.push_back(node.a);continue;}
        if(node.op==op){todo.push_back(node.b);todo.push_back(node.a);continue;}
        auto q=decode(lowering.checked_node(i),lowering);
        if(!q)return {};
        for(int a=0;a<3;++a){
            math.work.comparison();
            if(q->square[a]<=0||(!result.empty()&&q->square[a]!=result.front().square[a]))return {};
        }
        math.work.record(7);
        result.push_back(std::move(*q));
    }
    return result;
}

// All values (including curvature times squared interval length) use
// one positive scale. Use GMP if the sums might not fit a signed word.
struct Scale {
    mpz_class denominator=1;
    std::size_t numerator_bits=0;
    void include(const Q& y,Algebra& math){
        numerator_bits=std::max(numerator_bits,mpz_sizeinbase(mpq_numref(y.mpq()),2));
        mpz_lcm(denominator.get_mpz_t(),denominator.get_mpz_t(),mpq_denref(y.mpq()));
        if(mpz_sizeinbase(denominator.get_mpz_t(),2)>math.limits.derived_bits)
            math.unavailable("QUADRATIC_SCALE_LIMIT","common envelope scale exceeds proof limits");
    }
    template<class Code> Code integer(const Q& q)const{
        mpz_class v;
        mpz_divexact(v.get_mpz_t(),denominator.get_mpz_t(),mpq_denref(q.mpq()));
        v*=mpz_class(mpq_numref(q.mpq()));
        if constexpr(std::is_same_v<Code,mpz_class>)return v;
        else return v.get_si();
    }
};

struct Axis {
    std::vector<Q> values;
    Q minimum;
    std::optional<std::size_t> turning;
};

template<class Code>
std::array<Code,8> values(const typename EnvelopeTable<Code>::Leaf& leaf,const LocalIndex& p){
    const auto& x=leaf.cells[0][p[0]];
    const auto& y=leaf.cells[1][p[1]];
    const auto& z=leaf.cells[2][p[2]];
    std::array<Code,8> v;
    for(unsigned i=0;i<8;++i)v[i]=x.value[i&1]+y.value[(i>>1)&1]+z.value[i>>2];
    return v;
}

Byte first_corner(Byte mask){
    for(Byte i=0;i<8;++i)if(mask&(1u<<i))return i;
    fail("CONNECTIVITY_ENVELOPE_UNRESOLVED","missing strict corner","quadratic envelope");
}

// Unite sets sharing an actual strict vertex. A shared EB arc is handled
// separately because on the zero set there are no strict vertices.
void merge(std::array<Byte,8>& sets,Byte& count,Byte mask){
    if(!mask)return;
    Byte keep=0;
    for(Byte i=0;i<count;++i){
        if(sets[i]&mask)mask|=sets[i];
        else sets[keep++]=sets[i];
    }
    sets[keep++]=mask;
    count=keep;
}
}

std::optional<Envelope> lower_envelope(const CheckedDefinition& def,const SourceId& source,
                                     const ExactGridDescriptor& grid,Algebra& math,
                                     std::vector<Quadratic>& forms){
    bool maximum=false;
    forms=branches(def,source,math,maximum);
    if(forms.empty())return {};
    Scale scale;
    std::vector<std::array<Axis,3>> raw(forms.size());
    std::array<std::vector<Q>,3> bends;
    auto& w=math.work;
    for(int a=0;a<3;++a){
        const auto& edges=grid.exact_edges[a];
        w.record(w.product(edges.size(),w.sum(4,w.product(8,forms.size()))));
        std::vector<Q> knots;
        for(const auto& text:edges)knots.push_back(w.derived(text));
        for(std::size_t j=1;j<knots.size();++j){
            const auto h=math.add(knots[j],math.negate(knots[j-1]));
            bends[a].push_back(math.multiply(forms[0].square[a],math.multiply(h,h)));
            scale.include(bends[a].back(),math);
        }
        for(std::size_t k=0;k<forms.size();++k){
            const auto& q=forms[k];
            auto& table=raw[k][a];
            const auto eval=[&](const Q& x){
                auto y=math.multiply(x,math.add(q.linear[a],math.multiply(q.square[a],x)));
                return a==0?math.add(q.constant,y):y;
            };
            const auto center=math.divide(math.negate(q.linear[a]),math.multiply(2,q.square[a]));
            for(std::size_t j=0;j<knots.size();++j){
                w.node();
                table.values.push_back(eval(knots[j]));
                scale.include(table.values.back(),math);
                w.comparison();w.comparison();
                if(j&&knots[j-1]<center&&center<knots[j]){
                    table.turning=j-1;
                    table.minimum=eval(center);
                    scale.include(table.minimum,math);
                }
            }
        }
    }
    // Including the common denominator is a conservative bound before
    // division. Leave room for two sums of three signed axis values.
    const auto bits=scale.numerator_bits+mpz_sizeinbase(scale.denominator.get_mpz_t(),2);
    if(bits+3>math.limits.derived_bits)
        math.unavailable("QUADRATIC_SCALE_LIMIT","scaled envelope exceeds the derived bit budget");
    const auto make=[&](auto tag)->Envelope{
        using Code=decltype(tag);
        EnvelopeTable<Code> model;
        model.maximum=maximum;
        model.leaves.resize(raw.size());
        for(int a=0;a<3;++a){
            for(const auto& x:bends[a])model.curvature[a].push_back(scale.integer<Code>(x));
            for(std::size_t k=0;k<raw.size();++k){
                auto& leaf=model.leaves[k];
                const auto& table=raw[k][a];
                auto left=scale.integer<Code>(table.values[0]);
                for(std::size_t j=0;j+1<table.values.size();++j){
                    w.node();w.comparison();w.comparison();
                    const auto right=scale.integer<Code>(table.values[j+1]);
                    const bool turning=table.turning==j;
                    const typename EnvelopeTable<Code>::Range range{turning?scale.integer<Code>(table.minimum):std::min(left,right),std::max(left,right)};
                    leaf.cells[a].push_back({range,{left,right},turning});
                    if(j%width==0)leaf.blocks[a].push_back(range);
                    else{
                        w.comparison();w.comparison();
                        auto& r=leaf.blocks[a].back();
                        r.low=std::min(r.low,range.low);r.high=std::max(r.high,range.high);
                    }
                    left=right;
                }
            }
        }
        return model;
    };
    if(sizeof(long)>=8&&bits<=59)return make(std::int64_t{});
    return make(mpz_class{});
}

template<class Code> int EnvelopeTable<Code>::classify(const LocalIndex& p,bool block)const{
    bool all=true;
    for(const auto& leaf:leaves){
        const auto range=[&](unsigned a){
            return block?leaf.blocks[a][p[a]/width]:leaf.cells[a][p[a]].range;
        };
        const auto x=range(0),y=range(1),z=range(2);
        const bool above=x.low+y.low+z.low>0,below=x.high+y.high+z.high<0;
        if(maximum?above:below)return maximum?positive:negative;
        all=all&&(maximum?below:above);
    }
    return all?(maximum?negative:positive):0;
}

// Each branch difference is affine. Agreement at all simplex vertices
// therefore proves dominance everywhere on that simplex, including ties.
template<class Code> EnvelopeCut EnvelopeTable<Code>::cut(const LocalIndex& p)const{
    auto v=values<Code>(leaves.front(),p);
    for(std::size_t k=1;k<leaves.size();++k){
        const auto q=values<Code>(leaves[k],p);
        for(int i=0;i<8;++i)v[i]=maximum?std::max(v[i],q[i]):std::min(v[i],q[i]);
    }
    Byte minus=0;
    for(unsigned i=0;i<8;++i){
        if(v[i]==0)return {0,EnvelopeCut::vertex_zero};
        if(v[i]<0)minus|=1u<<i;
    }
    std::array<Byte,4> supported{};
    for(const auto& leaf:leaves){
        const auto q=values<Code>(leaf,p);
        Byte active=0;
        for(int i=0;i<8;++i)if(v[i]==q[i])active|=1u<<i;
        if(active==255&&!leaf.cells[0][p[0]].turning&&!leaf.cells[1][p[1]].turning&&
           !leaf.cells[2][p[2]].turning)return {minus,EnvelopeCut::monotone};
        if(std::bitset<8>(active).count()<4)continue;
        for(unsigned d=0;d<4;++d){
            unsigned index=0;
            simplices(d,[&](Byte t){
                if((t&active)==t)supported[d]|=1u<<index;
                ++index;
            });
        }
    }
    // On a simplex the negative vertex hull is strictly negative by
    // convexity. Nonnegative mixed Bernstein coefficients on the positive
    // hull certify strict positivity there (the diagonal terms are >0).
    // Along each line joining these hulls the original quadratic has one
    // crossing. This proves connectivity without replacing curved geometry.
    for(Byte d=0;d<4;++d)if(supported[d]==63){
        bool valid=true;
        simplices(d,[&](Byte t){
            const Byte positive_vertices=t&~minus;
            for(unsigned i=0;i<8;++i)if(positive_vertices&(1u<<i))
                for(unsigned j=i+1;j<8;++j)if(positive_vertices&(1u<<j)){
                    Code bend=0;
                    for(unsigned a=0;a<3;++a)if((i^j)&(1u<<a))bend+=curvature[a][p[a]];
                    if(v[i]+v[j]<bend)valid=false;
                }
        });
        if(valid)return {minus,d};
    }
    return {minus,EnvelopeCut::unproved};
}

// Precharge per item. At most 8(L-1) envelope, 16 sign, 8L equality,
// 24L support, and 4*6*6 Bernstein comparisons for L leaves.
template<class Code> std::size_t EnvelopeTable<Code>::range_cost()const{return 2*leaves.size();}
template<class Code> std::size_t EnvelopeTable<Code>::cut_cost()const{return 40*leaves.size()+152;}

template struct EnvelopeTable<std::int64_t>;
template struct EnvelopeTable<mpz_class>;

EnvelopeParts EnvelopeCut::parts(unsigned fixed,unsigned high)const{
    EnvelopeParts out;
    const auto add=[&](Byte mask){
        merge(out.masks[0],out.count[0],mask&minus);
        merge(out.masks[1],out.count[1],mask&~minus);
    };
    Byte vertices=0;
    for(unsigned i=0;i<8;++i)if((i&fixed)==high)vertices|=1u<<i;
    if(diagonal==monotone){
        add(vertices);
        if(!fixed&&minus&&minus!=255){
            out.masks[2][0]=1;out.count[2]=1;
            out.anchors[0]={first_corner(minus),first_corner(Byte(~minus))};
        }
    }else if(fixed){
        const auto start=(diagonal&~fixed)|high;
        const auto end=start^(7^fixed);
        unsigned t=0;
        for(unsigned axis:{1u,2u,4u})if(axis!=fixed){
            const Byte triangle=(1u<<start)|(1u<<end)|(1u<<(start^axis));
            out.triangles[t++]=triangle;
            add(triangle);
        }
    }else{
        std::array<Byte,6> mixed{};
        Byte i=0;
        simplices(diagonal,[&](Byte tet){
            add(tet);
            if((tet&minus)&&(tet&~minus)){
                mixed[i]=tet;
                out.anchors[i]={first_corner(tet&minus),first_corner(tet&~minus)};
                Byte joined=1u<<i;
                for(unsigned j=0;j<i;++j){
                    const Byte common=tet&mixed[j];
                    if(std::bitset<8>(common).count()==3&&(common&minus)&&(common&~minus))
                        joined|=1u<<j;
                }
                merge(out.masks[2],out.count[2],joined);
            }
            ++i;
        });
    }
    for(unsigned s=0;s<3;++s){
        auto& sets=out.masks[s];
        // Use the least physical corner (or first simplex) for stable IDs.
        for(unsigned i=1;i<out.count[s];++i)
            for(unsigned j=i;j&&first_corner(sets[j])<first_corner(sets[j-1]);--j)
                std::swap(sets[j],sets[j-1]);
    }
    return out;
}
} // namespace algoplasma::geometry::implicit::detail::quad

// 2026-12-18 12:11 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-18 12:18 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)
