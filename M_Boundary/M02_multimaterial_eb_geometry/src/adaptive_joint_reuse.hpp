// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "adaptive_grid_proofs.hpp"
#include <cstring>

namespace algoplasma::geometry::implicit::detail::joint_reuse {

enum class Op { None, ComparePoints, Coordinate, CompareRoot, Intersect, Split, Swap };

/// Exact local encoding for lookup, never published or persisted. Counted
/// lengths delimit all variable fields. No coordinate/curve identity is
/// inferred from a hash, an isolating interval or a native object address.
class Encoding {
public:
    Encoding(char* bytes,std::size_t capacity):bytes_(bytes),capacity_(capacity){}
    std::size_t size() const noexcept{return size_;}
    template<class... T> bool fields(const T&... args){return (put(args)&&...);}
private:
    char* bytes_;
    std::size_t capacity_,size_=0;
    bool append(const char* p,std::size_t n){
        if(n>capacity_-size_)return false;
        if(bytes_)std::memcpy(bytes_+size_,p,n);
        size_+=n;
        return true;
    }
    bool put(std::size_t n){return append(reinterpret_cast<const char*>(&n),sizeof n);}
    bool put(const std::string& s){return put(s.size())&&append(s.data(),s.size());}
    bool put(const JointLimits& l){
        return fields(l.degree,l.terms,l.degree_sum,l.entities,l.input_bits,l.coefficient_bits,l.derived_bits);
    }
    bool put(const AlgebraicTerm& t){return fields(t.u,t.v,t.coefficient);}
    bool put(const AlgebraicPolynomial& p){return put(p.terms);}
    bool put(const AlgebraicRootAddress& x){return fields(x.polynomial,x.lower,x.upper);}
    bool put(const AlgebraicPointSupport& p){return fields(p.carrier,p.x,p.fiber_ordinal);}
    bool put(const JointArcSupport& a){
        return fields(a.carrier,a.endpoints[0],a.endpoints[1],a.vertical,a.interior_branch,
                      a.endpoint_branches[0],a.endpoint_branches[1]);
    }
    bool put(const JointPointTransport& p){return fields(p.original,p.swapped,std::size_t(p.witness));}
    bool put(const JointSwapArc& swap){
        const auto* arc=std::get_if<JointArcTransport>(&swap);
        return arc&&fields(arc->original,arc->swapped,arc->direction,arc->endpoints[0],arc->endpoints[1]);
    }
    bool put(const JointSplit& split){return fields(std::size_t(split.kind),split.pieces);}
    bool put(const JointIntersection& i){
        if(const auto* p=std::get_if<JointPointContact>(&i))return fields(i.index(),p->point,p->multiplicity);
        return fields(i.index(),std::get<JointArcSupport>(i));
    }
    template<class T> bool put(const std::vector<T>& items){
        if(!put(items.size()))return false;
        for(const auto& item:items){
            charge_node();
            if(!put(item))return false;
        }
        return true;
    }
};

template<class T,class Compute,class... Args>
T evaluate(AnalysisWork& work,const JointLimits& limits,Compute compute,Op op,const Args&... args){
    auto* cache=AdaptiveGridProofs::current();
    // A successfully encoded list entry consumes at least one size word.
    // Allow for the last unsuccessful entry and lookup before starting.
    constexpr std::size_t max_key=4096,max_value=16384;
    // A cold comparison still needs its own comparison after the lookup.
    const bool compares=op==Op::ComparePoints||op==Op::CompareRoot;
    if(!cache||work.shared||
       remaining_resource(work,AnalysisResource::Nodes)<max_key/sizeof(std::size_t)+2||
       remaining_resource(work,AnalysisResource::Comparisons)<(compares?2u:1u))return compute();
    charge_node();
    char storage[max_key];
    Encoding input(storage,sizeof storage);
    if(!input.fields(std::size_t(op),limits,args...))return compute();
    const std::string_view key(storage,input.size());
    if(const auto* hit=cache->find(key)){
        if(hit->weight>=remaining_resource(work,AnalysisResource::Records))return compute();
        charge_record(1+hit->weight);
        record_cache_hit(work);
        return std::get<T>(hit->value);
    }
    auto value=compute();
    // Only fully constructed, bounded, owning values reach the table.
    if(!cache->has_space(key.size())||
       remaining_resource(work,AnalysisResource::Nodes)<max_value/sizeof(std::size_t)+1)return value;
    Encoding output(nullptr,max_value);
    if(output.fields(value))cache->store(key,output.size(),value);
    return value;
}

} // namespace algoplasma::geometry::implicit::detail::joint_reuse

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | create (Codex-assisted)
