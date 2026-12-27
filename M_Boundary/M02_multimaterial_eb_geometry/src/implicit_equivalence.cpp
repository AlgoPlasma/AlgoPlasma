// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_equivalence.hpp"
#include "implicit_support_detail.hpp"
#include <cmath>

namespace algoplasma::geometry::implicit::detail {
std::shared_ptr<const Prepared> numerical(std::shared_ptr<const Definition>);
namespace {
// The interval evaluator propagates all operand domains, including operands
// under zero powers. A value bound alone does not certify a smooth factor.
bool regular(const Jet& v){
    return v.domain==Domain::Valid&&v.differentiable&&!v.nonsmooth;
}
int strict_sign(const Jet& v){
    if(!regular(v))return 0;
    return v.value.lb()>0?1:v.value.ub()<0?-1:0;
}

// Preserve opposite orientation explicitly, so users of the original rule
// table can keep their source IDs, negative/positive labels and surface tags.
struct Carrier {
    std::size_t root;
    int orientation=1;
    void descend(const Definition& d){
        while(d.nodes[root].op==Op::Reference||d.nodes[root].op==Op::Negate){
            charge_node();
            if(d.nodes[root].op==Op::Negate)orientation=-orientation;
            root=d.nodes[root].a;
        }
    }
};
}

const CheckedDefinition& field_owner(const CheckedDefinition& input)noexcept{
    const auto& link=SupportAccess::definition(input).signed_field;
    return link?link->original:input;
}

CheckedDefinition equivalent_field(const CheckedDefinition& definition,const SourceId& source,
                                   const Box& box,AnalysisWork& work){
    AnalysisScope scope(work);
    const auto& d=SupportAccess::definition(definition);
    if(d.signed_field)return definition;
    const auto found=d.functions.find(source.value);
    if(found==d.functions.end())fail("UNDEFINED_SOURCE","unknown geometric source",source.value);
    const auto function=found->second;
    const auto original=d.roots.at(function);
    Carrier carrier{original};
    carrier.descend(d);
    const auto op=d.nodes[carrier.root].op;
    if(op!=Op::Multiply&&op!=Op::Divide)return definition;
    // A coordinate jet alone cannot certify Cartesian regularity at the axis
    // or identify the two sides of the periodic angular seam.
    if(cylindrical_coordinates(d.input.coordinates))return definition;
    for(const auto& axis:box)
        if(!std::isfinite(axis.lower)||!std::isfinite(axis.upper)||axis.lower>axis.upper)return definition;

    charge_record(16*d.nodes.size());
    const auto owner=std::make_shared<CheckedDefinition>(definition);
    Workspace workspace(numerical(std::shared_ptr<const Definition>(owner,&d)));
    charge_evaluation();
    workspace.evaluate(box);
    const auto& values=workspace.values;
    if(!regular(values[original]))return definition;
    bool reduced=false;
    for(;;){
        charge_node();
        const auto& n=d.nodes[carrier.root];
        if(n.op!=Op::Multiply&&n.op!=Op::Divide)break;
        const auto left=strict_sign(values[n.a]);
        const auto right=strict_sign(values[n.b]);
        // Either no factor is certified, or there is no zero to construct.
        if((left!=0)==(right!=0))break;
        if(n.op==Op::Divide&&!right)break;
        carrier.orientation*=right?right:left;
        carrier.root=right?n.a:n.b;
        reduced=true;
        carrier.descend(d);
    }
    if(!reduced||!regular(values[carrier.root]))return definition;
    if(carrier.orientation<0&&d.nodes.size()+d.logic.size()>=Limits::total_nodes)return definition;
    // Count the temporary working copy before allocation. The immutable
    // provenance strings and token records are bounded input metadata.
    charge_record(1+d.nodes.size()+d.logic.size()+d.roots.size()+d.rule_roots.size());
    auto view=std::make_shared<Definition>(d);
    charge_record(9+source.value.size());
    view->signed_field=std::make_shared<const SignedFieldOwner>(SignedFieldOwner{definition,source,box});
    if(carrier.orientation<0){
        // Append a private unary node. Other functions may still reference
        // the original product, including its original numeric magnitude.
        charge_record(1+view->nodes.size());
        auto negate=d.nodes[original];
        negate.op=Op::Negate;
        negate.a=carrier.root;
        negate.b=0;
        negate.token="-";
        negate.constant=d.nodes[carrier.root].constant;
        negate.depth=d.nodes[carrier.root].depth+1;
        carrier.root=view->nodes.size();
        view->nodes.push_back(std::move(negate));
    }
    view->roots[function]=carrier.root;
    return SupportAccess::geometry_view(std::move(view));
}
}

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | create (Codex-assisted)
