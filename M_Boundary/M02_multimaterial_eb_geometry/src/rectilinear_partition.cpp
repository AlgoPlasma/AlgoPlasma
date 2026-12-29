// SPDX-License-Identifier: GPL-3.0-only
#include "rectilinear_partition.hpp"
#include "implicit_logic_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail::rectilinear {
namespace {
struct Knot {
    std::optional<std::size_t> host;
    bool event=false;
};
using Events=std::map<Q,Knot>;

// Coverage is a disjunction, not a list of physical surfaces. Every
// candidate must exclude zero or have an axis-aligned zero carrier. Thus
// no original zero can occur inside any open box in the common refinement.
bool collect(Branch& branch,std::array<Events,3>& events,Work& w){
    const auto& proof=*branch.proof;
    for(const auto& candidate:proof.candidates()){
        w.node();
        const auto& c=candidate.coefficients;
        int axis=-1;
        for(int a=0;a<3;++a)if(w.derived(c[a])!=0){
            if(axis!=-1)return false;
            axis=a;
        }
        const auto offset=w.derived(c[3]);
        if(axis<0){
            if(offset==0)return false;
            continue;
        }
        auto& knots=events[axis];
        branch.directions|=1u<<axis;
        const auto root=w.div(-offset,w.derived(c[axis]));
        w.comparison();w.comparison();
        if(root>knots.begin()->first&&root<knots.rbegin()->first){
            w.record();
            knots[root].event=true;
        }
    }
    return true;
}
void check(AnalysisWork& work){
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
}

// A top-level lattice operation acts on ordered signs exactly. Keep these
// gates as a DAG instead of expanding the Cartesian product of all active
// choices. The existing affine compiler still checks every other subtree,
// with its original operands and all its closed-domain obligations.
struct Compiler {
    const CheckedDefinition& original;
    const Definition& d;
    PiecewiseAffineRequest& request;
    std::array<Events,3>& events;
    std::vector<Branch>& branches;
    Work& w;
    std::map<std::size_t,std::size_t> memo;

    std::size_t compile(std::size_t node){
        w.node();
        auto old=memo.find(node);
        if(old!=memo.end())return old->second;
        const auto& n=d.nodes.at(node);
        if(n.op==Op::Reference)return compile(n.a);
        Branch branch;
        if(n.op==Op::Min||n.op==Op::Max||n.op==Op::Negate){
            branch.a=compile(n.a);
            if(n.op==Op::Negate)branch.kind=Branch::Reverse;
            else{
                branch.b=compile(n.b);
                branch.kind=n.op==Op::Min?Branch::Minimum:Branch::Maximum;
            }
        }else{
            const auto function=d.functions.at(request.source.value);
            auto owner=original;
            if(d.roots[function]!=node){
                w.record(1+d.nodes.size()+d.roots.size()+d.logic.size()+d.rule_roots.size());
                auto subtree=std::make_shared<Definition>(d);
                subtree->roots[function]=node;
                owner=SupportAccess::geometry_view(std::move(subtree));
            }
            auto result=piecewise_affine_with_work(owner,request,w.work);
            check(w.work);
            if(!result.proof)throw Uncertified{};
            branch.proof=std::move(result.proof);
            if(!collect(branch,events,w))throw Uncertified{};
        }
        w.record(2);
        const auto index=branches.size();
        branches.push_back(std::move(branch));
        memo.emplace(node,index);
        return index;
    }
};
}

bool Partition::refine(const CheckedDefinition& original,const std::vector<SourceId>& sources,
                       const ExactGridDescriptor& grid,Work& w){
    if(sources.empty())return false;
    PiecewiseAffineRequest request;
    std::array<Events,3> events;
    for(unsigned a=0;a<3;++a){
        const auto& edges=grid.original.edges[a];
        request.lower[a]=edges.front();
        request.upper[a]=edges.back();
        const auto& knots=grid.exact_edges[a];
        w.record(knots.size());
        for(std::size_t i=0;i<knots.size();++i)events[a].emplace(w.derived(knots[i]),Knot{i});
    }
    const auto& d=SupportAccess::definition(original);
    w.record(sources.size());
    Compiler compiler{original,d,request,events,branches,w,{}};
    for(const auto& id:sources){
        request.source=id;
        const auto root=d.roots.at(d.functions.at(id.value));
        this->sources.push_back({id,compiler.compile(root)});
    }

    // Host walls subdivide the same strict-sign sector. Record which knots
    // need a separate zero-seam test even when a cut lands on a grid plane.
    for(unsigned a=0;a<3;++a){
        auto& axis=axes[a];
        std::size_t owner=0,sector=0;
        w.record(w.product(events[a].size(),3));
        for(const auto& [q,knot]:events[a]){
            if(knot.host)owner=*knot.host;
            if(knot.event)++sector;
            axis.knots.push_back(q);
            if(owner<grid.cell_shape[a]){
                axis.host.push_back(owner);
                axis.sector.push_back(sector);
            }
        }
    }
    return true;
}
LocalIndex Partition::host(LocalIndex point)const{
    for(unsigned a=0;a<3;++a)point[a]=axes[a].host[point[a]];
    return point;
}

// Every supported operation is continuous on the checked closed domain.
// Inside an open brick every candidate is strictly signed. On a relatively
// open tile a candidate is either strictly signed or identically zero. By
// continuity the original value cannot switch sign or switch between zero
// and nonzero there. One exact rational evaluation identifies this constant
// sign, including on a knot hidden by min/max and at an inactive contact.
Evidence& Partition::classify(LocalIndex p,int axis,Work& w){
    LocalIndex key;
    for(int a=0;a<3;++a)key[a]=2*axes[a].sector[p[a]]+(a!=axis);
    w.comparison();
    const auto prior=cache.find(key);
    if(prior!=cache.end())return prior->second;
    std::array<std::string,3> witness;
    for(int a=0;a<3;++a){
        const auto& intervals=axes[a].knots;
        const auto& lo=intervals[p[a]];
        witness[a]=w.text(a==axis?lo:w.div(w.add(lo,intervals[p[a]+1]),2));
    }
    w.record(sources.size()+branches.size()+1);
    Evidence evidence;
    std::vector<int> values;
    values.reserve(branches.size());
    for(auto& branch:branches){
        w.node();
        if(branch.kind==Branch::Reverse)values.push_back(-values[branch.a]);
        else if(branch.kind==Branch::Minimum)values.push_back(std::min(values[branch.a],values[branch.b]));
        else if(branch.kind==Branch::Maximum)values.push_back(std::max(values[branch.a],values[branch.b]));
        else{
            // Only coordinates supporting a possible zero affect this sign.
            auto slot=key;
            for(unsigned a=0;a<3;++a)if(!(branch.directions&(1u<<a)))slot[a]=0;
            const auto prior=branch.signs.find(slot);
            if(prior!=branch.signs.end()){values.push_back(prior->second);continue;}
            auto result=piecewise_affine_query_with_work(*branch.proof,witness,w.work);
            check(w.work);
            if(!result.value)throw Uncertified{};
            const auto q=w.derived(*result.value);
            const int sign=q<0?-1:q>0?1:0;
            w.record();
            branch.signs.emplace(slot,sign);
            values.push_back(sign);
        }
    }
    for(const auto& source:sources){
        const int value=values[source.root];
        const Sign sign=value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;
        if(axis==3&&sign==Sign::Zero)throw Uncertified{};
        w.record(1+source.id.value.size());
        evidence.signs.push_back({source.id,sign,Domain::Valid,{}});
    }
    return cache.emplace(key,std::move(evidence)).first->second;
}

const Evidence& Partition::interior(LocalIndex p,const CheckedDefinition& definition,Work& w){
    auto& evidence=classify(p,3,w);
    if(evidence.label)return evidence;
    auto result=interpret_with_work(definition,evidence.signs,w.work);
    check(w.work);
    if(!result||!result.value->complete)throw Uncertified{};
    auto& label=result.value->query;
    if(label.state!=MaterialState::Interior||!label.material)throw Uncertified{};
    auto existing=std::find_if(labels.begin(),labels.end(),[&](const MaterialQuery& q){
        w.comparison();
        return q.material==label.material&&q.confirmed_regions==label.confirmed_regions;
    });
    evidence.label=static_cast<std::size_t>(existing-labels.begin());
    if(existing==labels.end()){
        w.record(1+label.confirmed_regions.size());
        w.record(label.material->value.size());
        for(const auto& region:label.confirmed_regions)w.record(region.value.size());
        labels.push_back(std::move(label));
    }
    return evidence;
}
}

// 2026-12-26 17:13 +0800 | Kunpeng Zhong | create (Codex-assisted)
