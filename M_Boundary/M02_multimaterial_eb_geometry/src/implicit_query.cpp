// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_detail.hpp"
#include "implicit_logic_detail.hpp"
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail {
namespace {
using I=ibex::Interval;
Bounds bounds(const I& value){return {value.lb(),value.ub()};}
bool binary(Op op) {
    return op==Op::Add||op==Op::Subtract||op==Op::Multiply||op==Op::Divide||
        op==Op::Power||op==Op::Min||op==Op::Max;
}
bool leaf(Op op){return op==Op::Number||op==Op::Pi||op==Op::Coordinate;}
Sign range_sign(const I& value) {
    if(value.lb()>0)return Sign::Positive;
    if(value.ub()<0)return Sign::Negative;
    return value.lb()==0&&value.ub()==0?Sign::Zero:Sign::Unresolved;
}
void issue(Jet& jet,Domain domain,const std::string& code,const std::string& message,const Node& node) {
    jet.domain=domain;jet.differentiable=false;jet.diagnostics={{code,message,node.location}};
}
void derivative_issue(Jet& jet,const std::string& message,const Node& node) {
    jet.differentiable=false;jet.diagnostics={{"DERIVATIVE_UNAVAILABLE",message,node.location}};
}
void validate_box(const Box& box,Coordinates coordinates) {
    for(std::size_t i=0;i<3;++i) {
        if(!std::isfinite(box[i].lower)||!std::isfinite(box[i].upper)||box[i].lower>box[i].upper)
            fail("QUERY_BOX","requires finite ordered binary64 bounds","box/"+std::to_string(i));
    }
    if(cylindrical_coordinates(coordinates)&&box[0].lower<0)fail("QUERY_RADIUS","source radius must be nonnegative","box/0");
}
}
void Workspace::evaluate(const Box& box) {
    NumericExecutionScope numeric_execution;
    const auto& definition=*prepared->definition;
    values.clear();values.resize(definition.nodes.size());
    for(std::size_t index=0;index<definition.nodes.size();++index) {
        const auto& node=definition.nodes[index];auto& out=values[index];
        if(node.op==Op::Number||node.op==Op::Pi)out.value=prepared->constants[index];
        else if(node.op==Op::Coordinate) {
            out.value=I(box[node.coordinate].lower,box[node.coordinate].upper);out.derivative[node.coordinate]=1;
        } else {
            const auto& a=values[node.a];const auto& b=values[node.b];
            if(a.domain!=Domain::Valid||(binary(node.op)&&b.domain!=Domain::Valid)) {
                const auto& failed=a.domain==Domain::Invalid?a:
                    binary(node.op)&&b.domain==Domain::Invalid?b:a.domain!=Domain::Valid?a:b;
                out.domain=failed.domain;out.differentiable=false;out.diagnostics=failed.diagnostics;
                continue;
            }
            out.differentiable=a.differentiable&&(!binary(node.op)||b.differentiable);
            out.nonsmooth=a.nonsmooth||(binary(node.op)&&b.nonsmooth);
            out.diagnostics=a.diagnostics;
            if(out.diagnostics.empty()&&binary(node.op))out.diagnostics=b.diagnostics;
            const auto& x=a.value;const auto& y=b.value;
            switch(node.op) {
            case Op::Reference:out=a;break;
            case Op::Negate:
                out.value=-x;for(int d=0;d<3;++d)out.derivative[d]=-a.derivative[d];break;
            case Op::Add:case Op::Subtract:
                out.value=node.op==Op::Add?x+y:x-y;
                for(int d=0;d<3;++d)out.derivative[d]=node.op==Op::Add?a.derivative[d]+b.derivative[d]:a.derivative[d]-b.derivative[d];
                break;
            case Op::Multiply:
                out.value=prepared->squared_products[index]?ibex::sqr(x):x*y;
                for(int d=0;d<3;++d)out.derivative[d]=a.derivative[d]*y+x*b.derivative[d];
                break;
            case Op::Divide:
                if(y.lb()<=0&&y.ub()>=0) {
                    issue(out,y.lb()==0&&y.ub()==0?Domain::Invalid:Domain::Unresolved,"DIVISION_DOMAIN","divisor is zero or its range cannot exclude zero",node);break;
                }
                out.value=x/y;
                for(int d=0;d<3;++d)out.derivative[d]=(a.derivative[d]*y-x*b.derivative[d])/ibex::sqr(y);
                break;
            case Op::Power: {
                const bool integer=definition.nodes[node.b].constant&&y.lb()==y.ub()&&std::trunc(y.lb())==y.lb();
                if(integer) {
                    if(std::abs(y.lb())>Limits::maximum_integer_power) {
                        issue(out,Domain::Unresolved,"POWER_CAPABILITY","integer exponent exceeds supported [-1024,1024]",node);break;
                    }
                    int power=static_cast<int>(y.lb());
                    if(power<0&&x.lb()<=0&&x.ub()>=0) {
                        issue(out,x.lb()==0&&x.ub()==0?Domain::Invalid:Domain::Unresolved,"POWER_DOMAIN","negative integer power requires nonzero base",node);break;
                    }
                    out.value=power==0?I(1):ibex::pow(x,power);
                    if(power==0) {
                        // Domain checks above still apply to both original operands.
                        // Once valid, the result is constant even if the base's
                        // derivative or branch regularity could not be established.
                        out.differentiable=true;out.nonsmooth=false;out.suppress_branch_descent=true;
                        out.diagnostics.erase(std::remove_if(out.diagnostics.begin(),out.diagnostics.end(),
                            [](const auto& diagnostic){return diagnostic.code=="DERIVATIVE_UNAVAILABLE";}),out.diagnostics.end());
                        for(auto& derivative:out.derivative)derivative=0;
                    } else for(int d=0;d<3;++d)out.derivative[d]=I(power)*(power==1?I(1):ibex::pow(x,power-1))*a.derivative[d];
                } else {
                    if(x.lb()<=0) {
                        const bool excludes_integers=std::ceil(y.lb())>std::floor(y.ub());
                        if(!excludes_integers) {
                            issue(out,Domain::Unresolved,"POWER_CAPABILITY","nonpositive base requires a certified constant integer exponent; integrality is unproved",node);break;
                        }
                        issue(out,x.ub()<=0?Domain::Invalid:Domain::Unresolved,"POWER_DOMAIN","noninteger/variable power requires strictly positive base on entire box",node);break;
                    }
                    auto logarithm=ibex::log(x);out.value=ibex::exp(y*logarithm);
                    for(int d=0;d<3;++d)out.derivative[d]=out.value*(b.derivative[d]*logarithm+y*a.derivative[d]/x);
                }
                break;
            }
            case Op::Sin:case Op::Cos: {
                out.value=node.op==Op::Sin?ibex::sin(x):ibex::cos(x);
                auto factor=node.op==Op::Sin?ibex::cos(x):-ibex::sin(x);
                for(int d=0;d<3;++d)out.derivative[d]=factor*a.derivative[d];
                break;
            }
            case Op::Tan: {
                auto cosine=ibex::cos(x);
                if(cosine.lb()<=0&&cosine.ub()>=0) {
                    issue(out,Domain::Unresolved,"TAN_DOMAIN","cannot exclude a tangent pole on entire box",node);break;
                }
                out.value=ibex::tan(x);
                for(int d=0;d<3;++d)out.derivative[d]=a.derivative[d]/ibex::sqr(cosine);
                break;
            }
            case Op::Exp:
                out.value=ibex::exp(x);for(int d=0;d<3;++d)out.derivative[d]=out.value*a.derivative[d];break;
            case Op::Log:
                if(x.lb()<=0) {
                    issue(out,x.ub()<=0?Domain::Invalid:Domain::Unresolved,"LOG_DOMAIN","log requires strictly positive argument on entire box",node);break;
                }
                out.value=ibex::log(x);for(int d=0;d<3;++d)out.derivative[d]=a.derivative[d]/x;break;
            case Op::Sqrt:
                if(x.lb()<0) {
                    issue(out,x.ub()<0?Domain::Invalid:Domain::Unresolved,"SQRT_DOMAIN","sqrt argument cannot be negative on requested box",node);break;
                }
                out.value=ibex::sqrt(x);
                if(x.lb()==0)derivative_issue(out,"sqrt value is valid, finite derivative at zero is not established",node);
                else for(int d=0;d<3;++d)out.derivative[d]=a.derivative[d]/(I(2)*out.value);
                break;
            case Op::Abs:
                out.value=ibex::abs(x);
                if(x.lb()>0)out.derivative=a.derivative;
                else if(x.ub()<0)for(int d=0;d<3;++d)out.derivative[d]=-a.derivative[d];
                else {
                    out.nonsmooth=true;out.branch_candidate=true;
                    for(int d=0;d<3;++d)out.derivative[d]=I(-1,1)*a.derivative[d];
                }
                break;
            case Op::Min:case Op::Max: {
                bool minimum=node.op==Op::Min;
                out.value=minimum?I(std::min(x.lb(),y.lb()),std::min(x.ub(),y.ub())):I(std::max(x.lb(),y.lb()),std::max(x.ub(),y.ub()));
                bool choose_a=minimum?x.ub()<y.lb():x.lb()>y.ub();
                bool choose_b=minimum?y.ub()<x.lb():y.lb()>x.ub();
                if(choose_a||choose_b) {
                    const auto& chosen=choose_a?a:b;out.derivative=chosen.derivative;
                    out.differentiable=chosen.differentiable;out.nonsmooth=chosen.nonsmooth;
                    out.diagnostics=chosen.diagnostics;
                } else {
                    out.nonsmooth=true;out.branch_candidate=true;
                    for(int d=0;d<3;++d)out.derivative[d]=a.derivative[d]|b.derivative[d];
                }
                break;
            }
            default:break;
            }
        }
        if(out.domain==Domain::Valid&&!finite(out.value))
            issue(out,Domain::Unresolved,"RANGE_OVERFLOW","no finite whole-box value enclosure is available",node);
        if(out.domain==Domain::Valid&&out.differentiable)
            for(const auto& derivative:out.derivative)if(!finite(derivative)) {
                derivative_issue(out,"no finite whole-box derivative enclosure is available",node);break;
            }
    }
}
FunctionRange Workspace::range(std::size_t function) const {
    const auto& definition=*prepared->definition;auto root=definition.roots[function];const auto& jet=values[root];
    FunctionRange result;result.source=definition.input.functions[function].id;result.domain=jet.domain;result.diagnostics=jet.diagnostics;
    if(jet.domain!=Domain::Valid)return result;
    result.value=bounds(jet.value);result.sign=range_sign(jet.value);
    result.smoothness=jet.differentiable?(jet.nonsmooth?Smoothness::NonsmoothCandidate:Smoothness::Smooth):Smoothness::DerivativeUnavailable;
    if(jet.differentiable) {
        std::array<Bounds,3> derivative;for(int d=0;d<3;++d)derivative[d]=bounds(jet.derivative[d]);result.derivative=derivative;
    }
    // Traverse the owned DAG iteratively; candidate provenance is not copied into
    // every intermediate Jet and therefore does not grow exponentially on reused DAGs.
    std::vector<bool> seen(values.size(),false);std::vector<std::size_t> stack{root};
    while(!stack.empty()) {
        auto index=stack.back();stack.pop_back();if(seen[index])continue;seen[index]=true;
        const auto& node=definition.nodes[index];const auto& value=values[index];
        if(value.branch_candidate&&(node.op==Op::Abs||node.op==Op::Min||node.op==Op::Max)) {
            BranchCandidate candidate;candidate.node=index;candidate.location=node.location;
            candidate.operation=node.op==Op::Abs?"abs":node.op==Op::Min?"min":"max";
            candidate.alternatives=node.op==Op::Abs?std::vector<CandidateBranch>{{node.a,-1},{node.a,1}}:
                std::vector<CandidateBranch>{{node.a,1},{node.b,1}};
            result.branches.push_back(std::move(candidate));
        }
        if(leaf(node.op)||value.suppress_branch_descent)continue;
        if((node.op==Op::Min||node.op==Op::Max)&&!value.branch_candidate) {
            const auto& a=values[node.a].value;const auto& b=values[node.b].value;
            bool choose_a=node.op==Op::Min?a.ub()<b.lb():a.lb()>b.ub();stack.push_back(choose_a?node.a:node.b);
        } else {stack.push_back(node.a);if(binary(node.op))stack.push_back(node.b);}
    }
    std::sort(result.branches.begin(),result.branches.end(),[](const auto& a,const auto& b){return a.node<b.node;});
    return result;
}

MaterialQuery Workspace::classify() const {
    const auto& d=*prepared->definition;charge_record(d.roots.size());std::vector<SourceEvidence> evidence;
    for(std::size_t i=0;i<d.roots.size();++i) {
        const auto& value=values[d.roots[i]];charge_record(value.diagnostics.size());
        evidence.push_back({d.input.functions[i].id,value.domain==Domain::Valid?range_sign(value.value):Sign::Unresolved,value.domain,value.diagnostics});
    }
    return execute_rules(d,evidence);
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
Result<FunctionRange> Workspace::evaluate(const SourceId& source,const Box& box) {
    try {
        detail::NumericExecutionScope numeric_execution;
        if(!data_)detail::fail("WORKSPACE_MOVED","workspace has been moved from","workspace");
        const auto& definition=*data_->prepared->definition;
        detail::validate_box(box,definition.input.coordinates);
        auto function=definition.functions.find(source.value);
        if(function==definition.functions.end())detail::fail("UNDEFINED_SOURCE","unknown query source: "+source.value,"query");
        data_->evaluate(box);return detail::success(data_->range(function->second));
    } catch(const detail::Failure& e){return detail::failure<FunctionRange>(e);}
}
Result<Query> Workspace::query(const Box& box) {
    try {
        detail::NumericExecutionScope numeric_execution;
        if(!data_)detail::fail("WORKSPACE_MOVED","workspace has been moved from","workspace");
        detail::validate_box(box,data_->prepared->definition->input.coordinates);data_->evaluate(box);
        Query result;
        for(std::size_t i=0;i<data_->prepared->definition->roots.size();++i)result.functions.push_back(data_->range(i));
        result.material=data_->classify();return detail::success(std::move(result));
    } catch(const detail::Failure& e){return detail::failure<Query>(e);}
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
