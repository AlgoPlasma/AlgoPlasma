// SPDX-License-Identifier: GPL-3.0-only
#include "signed_factor_plane.hpp"
#include "planar_affine_detail.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
std::shared_ptr<const Prepared> numerical(std::shared_ptr<const Definition>);

namespace {
using Coefficients=std::array<Rational,4>;
constexpr std::size_t coefficient_bits=512;

bool constant(const Coefficients& coefficients){
    return coefficients[0]==0&&coefficients[1]==0&&coefficients[2]==0;
}

std::optional<Coefficients> affine(const Node& node,const std::vector<std::optional<Coefficients>>& prior,
    const std::vector<Jet>& values){
    Coefficients out{};
    if(node.op==Op::Number){out[3]=original_rational(node.token,coefficient_bits);return out;}
    if(node.op==Op::Coordinate){out[node.coordinate]=1;return out;}
    if(node.op==Op::Pi)return {};
    const auto& a=prior[node.a];const auto& b=prior[node.b];
    const auto& x=values[node.a].value;const auto& y=values[node.b].value;
    switch(node.op){
    case Op::Reference:return a;
    case Op::Negate:
        if(!a)return {};
        for(std::size_t i=0;i<out.size();++i)out[i]=-(*a)[i];
        return out;
    case Op::Abs:
        if(x.lb()>0)return a;
        if(!a||x.ub()>=0)return {};
        for(std::size_t i=0;i<out.size();++i)out[i]=-(*a)[i];
        return out;
    case Op::Min:
        if(x.ub()<y.lb())return a;
        if(y.ub()<x.lb())return b;
        return {};
    case Op::Max:
        if(x.lb()>y.ub())return a;
        if(y.lb()>x.ub())return b;
        return {};
    case Op::Add:case Op::Subtract:
        if(!a||!b)return {};
        for(std::size_t i=0;i<out.size();++i)
            out[i]=affine_add((*a)[i],node.op==Op::Add?(*b)[i]:-(*b)[i],coefficient_bits);
        return out;
    case Op::Multiply:
        if(!a||!b||(!constant(*a)&&!constant(*b)))return {};
        for(std::size_t i=0;i<out.size();++i)
            out[i]=constant(*a)?affine_mul((*a)[3],(*b)[i],coefficient_bits):affine_mul((*a)[i],(*b)[3],coefficient_bits);
        return out;
    case Op::Divide:
        if(!a||!b||!constant(*b)||(*b)[3]==0)return {};
        for(std::size_t i=0;i<out.size();++i)out[i]=affine_div((*a)[i],(*b)[3],coefficient_bits);
        return out;
    default:return {};
    }
}

int strict_sign(const Jet& jet){
    if(jet.domain!=Domain::Valid)return 0;
    return jet.value.lb()>0?1:jet.value.ub()<0?-1:0;
}

bool crosses_interior(const Coefficients& plane,const std::array<std::string,3>& lower,
    const std::array<std::string,3>& upper){
    Rational lo=plane[3],hi=plane[3];
    for(int axis=0;axis<3;++axis){
        charge_node();const auto a=original_rational(lower[axis],4096),b=original_rational(upper[axis],4096);
        lo=affine_add(lo,affine_mul(plane[axis],plane[axis]<0?b:a,4096),4096);
        hi=affine_add(hi,affine_mul(plane[axis],plane[axis]<0?a:b,4096),4096);
    }
    return lo<0&&hi>0;
}

Bounds exact_bounds(const geometry_internal::Q& q){
    Rational value;mpq_set(value.get_mp(),q.mpq());return outward(value,value);
}
}

std::optional<SignedFactorPlane> prove_signed_factor_plane(const CheckedDefinition& definition,const SourceId& source,
    const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,AnalysisWork& work){
    const auto& ast=SupportAccess::definition(definition);
    const auto found=ast.functions.find(source.value);
    if(found==ast.functions.end())return {};
    const auto original=ast.roots.at(found->second);
    std::size_t product=original;int outer_sign=1;
    while(ast.nodes[product].op==Op::Reference||ast.nodes[product].op==Op::Negate){
        charge_node();if(ast.nodes[product].op==Op::Negate)outer_sign=-outer_sign;
        product=ast.nodes[product].a;
    }
    const auto& root=ast.nodes[product];
    if(root.op!=Op::Multiply)return {};

    // Retain the checked owner for all subsequent evaluations of the actual
    // multiplier node. No function reparse or interval identity is involved.
    geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    w.record(w.product(16,ast.nodes.size()));
    auto prepared=numerical(std::shared_ptr<const Definition>(std::make_shared<CheckedDefinition>(definition),&ast));
    Workspace workspace(prepared);
    const auto box=decimal_box(lower,upper);
    rethrow_numeric_environment_failure(box.diagnostics);
    if(!box){const auto& issue=box.diagnostics.front();fail(issue.code,issue.message,issue.location);}
    charge_evaluation();workspace.evaluate(*box.value);
    const auto& values=workspace.values;
    if(values[original].domain!=Domain::Valid)return {};
    const auto a_sign=strict_sign(values[root.a]),b_sign=strict_sign(values[root.b]);
    if(!a_sign&&!b_sign)return {};
    const auto multiplier=a_sign?root.a:root.b;
    const auto carrier=a_sign?root.b:root.a;
    const auto multiplier_sign=a_sign?a_sign:b_sign;

    // Only the active affine subtree matters. Earlier unrelated DAG nodes
    // must not impose a coefficient limit on this proof.
    w.record(w.product(5,ast.nodes.size()));
    std::vector<bool> needed(carrier+1);
    needed[carrier]=true;
    for(std::size_t next=carrier+1;next>0;){
        const auto i=--next;if(!needed[i])continue;
        charge_node();const auto& n=ast.nodes[i];
        switch(n.op){
        case Op::Number:case Op::Coordinate:case Op::Pi:break;
        case Op::Abs:case Op::Negate:case Op::Reference:needed[n.a]=true;break;
        case Op::Min:case Op::Max:{
            const auto& x=values[n.a].value;const auto& y=values[n.b].value;
            if(n.op==Op::Min?x.ub()<y.lb():x.lb()>y.ub())needed[n.a]=true;
            else if(n.op==Op::Min?y.ub()<x.lb():y.lb()>x.ub())needed[n.b]=true;
            break;
        }
        case Op::Add:case Op::Subtract:case Op::Multiply:case Op::Divide:needed[n.a]=needed[n.b]=true;break;
        default:break;
        }
    }
    std::vector<std::optional<Coefficients>> coefficients(carrier+1);
    for(std::size_t i=0;i<=carrier;++i)if(needed[i]){
        charge_node();coefficients[i]=affine(ast.nodes[i],coefficients,values);
    }
    const auto& affine_plane=coefficients[carrier];
    if(!affine_plane||constant(*affine_plane)||!crosses_interior(*affine_plane,lower,upper))return {};
    std::array<std::string,4> plane;
    for(std::size_t i=0;i<plane.size();++i){
        const Rational signed_coefficient=outer_sign*multiplier_sign*(*affine_plane)[i];
        plane[i]=text(signed_coefficient);w.record(1+plane[i].size());
    }
    w.record(12+source.value.size());
    for(int axis=0;axis<3;++axis)w.record(lower[axis].size()+upper[axis].size());
    return SignedFactorPlane{definition,source,lower,upper,std::move(plane),original,multiplier,multiplier_sign,std::move(prepared)};
}

std::optional<Sign> signed_factor_plane_sign(const SignedFactorPlane& proof,const geometry_internal::P3& point,
    geometry_internal::Work& w,bool* on_scope_boundary){
    for(int a=0;a<3;++a){
        const auto lo=geometry_internal::decimal_number(proof.lower[a],w);
        const auto hi=geometry_internal::decimal_number(proof.upper[a],w);
        w.comparison();if(point[a]<lo||point[a]>hi)return {};
        if(on_scope_boundary&&(point[a]==lo||point[a]==hi))*on_scope_boundary=true;
    }
    auto value=w.derived(proof.plane[3]);
    for(int a=0;a<3;++a)value=w.add(value,w.mul(w.derived(proof.plane[a]),point[a]));
    return value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;
}

Result<FiniteSourceQuery> signed_factor_source_with_work(const SignedFactorPlane& proof,const geometry_internal::P3& point,AnalysisWork& work){
    using namespace finite_internal;
    const auto before=work.used;
    if(geometry_internal::stopped(work))return success(stopped<FiniteSourceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        bool on_scope_boundary=false;
        if(signed_factor_plane_sign(proof,point,w,&on_scope_boundary)!=Sign::Zero){
            auto original=original_point_with_work(proof.definition,proof.source,point,work);
            if(original)original.value->consumption=difference(work.used,before);
            return original;
        }
        NumericExecutionScope numeric;
        Box box;for(int a=0;a<3;++a)box[a]=exact_bounds(point[a]);
        w.record(w.product(16,proof.prepared->definition->nodes.size()));
        Workspace workspace(proof.prepared);
        FiniteSourceQuery out;out.state=GeometryQueryState::Complete;
        out.domain=Domain::Valid;out.exact_value="0";out.value=Bounds{0,0};
        if(on_scope_boundary){
            // Strict active-branch inequalities at this point persist by
            // continuity. Check a genuine surrounding domain before using
            // that argument for the ambient derivative at a closed-box edge.
            auto halo=box;bool bounded=true;
            const auto infinity=std::numeric_limits<double>::infinity();
            for(auto& axis:halo){
                axis={std::nextafter(axis.lower,-infinity),std::nextafter(axis.upper,infinity)};
                bounded=bounded&&std::isfinite(axis.lower)&&std::isfinite(axis.upper);
            }
            if(bounded){charge_evaluation();workspace.evaluate(halo);}
            if(!bounded||workspace.values[proof.root].domain!=Domain::Valid){
                w.record(3);out.smoothness=Smoothness::DerivativeUnavailable;
                out.diagnostics.push_back({"SIGNED_FACTOR_AMBIENT_DOMAIN_UNRESOLVED",
                    "the closed-box identity gives the exact zero, but an ambient source neighbourhood is unproved","signed factor plane"});
                out.consumption=difference(work.used,before);return success(std::move(out));
            }
        }
        charge_evaluation();workspace.evaluate(box);
        const auto& h=workspace.values.at(proof.multiplier);
        if(strict_sign(h)!=proof.multiplier_sign)fail("SIGNED_FACTOR_SCOPE_UNRESOLVED",
            "original multiplier on this point must retain the certified closed-box sign","signed factor plane");

        // At exact g=0, continuity of h is sufficient for differentiability
        // of the product. Use actual h, even at an abs/sqrt kink of h.
        out.smoothness=Smoothness::Smooth;
        std::array<Bounds,3> gradient;
        const auto magnitude=proof.multiplier_sign>0?h.value:-h.value;
        for(int a=0;a<3;++a){
            const auto coefficient=exact_bounds(w.derived(proof.plane[a]));
            const auto component=magnitude*ibex::Interval(coefficient.lower,coefficient.upper);
            if(!finite(component))fail("SIGNED_FACTOR_GRADIENT_UNRESOLVED","no finite original gradient bound","signed factor plane");
            gradient[a]={component.lb(),component.ub()};
        }
        out.gradient=gradient;w.record(6);out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        rethrow_numeric_environment_failure({e.diagnostic});
        if(work.failure)return success(stopped<FiniteSourceQuery>(work,before));
        return failure<FiniteSourceQuery>(e);
    }
}
}
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)
