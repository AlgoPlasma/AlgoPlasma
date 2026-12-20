// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include <mpfr.h>
#include <cmath>

namespace algoplasma::geometry::implicit::detail {
namespace {
bool digit(char c) {return c>='0'&&c<='9';}
bool decimal_syntax(const std::string& token) {
    std::size_t i=0;if(i<token.size()&&(token[i]=='+'||token[i]=='-'))++i;
    bool digits=false;while(i<token.size()&&digit(token[i])){digits=true;++i;}
    if(i<token.size()&&token[i]=='.'){++i;while(i<token.size()&&digit(token[i])){digits=true;++i;}}
    if(!digits)return false;
    if(i<token.size()&&(token[i]=='e'||token[i]=='E')) {
        ++i;if(i<token.size()&&(token[i]=='+'||token[i]=='-'))++i;
        auto start=i;while(i<token.size()&&digit(token[i]))++i;
        if(i==start)return false;
    }
    return i==token.size();
}
struct Number {
    Number(){mpfr_init2(value,256);}
    ~Number(){mpfr_clear(value);}
    mpfr_t value;
};
}
ibex::Interval decimal(const std::string& token,const std::string& location) {
    if(token.empty()||token.size()>Limits::numeric_bytes)fail("NUMBER_BUDGET","numeric token must have 1..256 bytes",location);
    if(!decimal_syntax(token))fail("NUMBER_SYNTAX","expected a finite decimal token",location);
    auto e=token.find_first_of("eE");
    if(e!=std::string::npos) {
        auto i=e+1;if(token[i]=='+'||token[i]=='-')++i;
        unsigned exponent=0;
        for(;i<token.size();++i) {
            exponent=exponent*10+static_cast<unsigned>(token[i]-'0');
            if(exponent>static_cast<unsigned>(Limits::maximum_decimal_exponent))
                fail("NUMBER_BUDGET","decimal exponent magnitude exceeds 100000",location);
        }
    }
    Number number;
    if(mpfr_set_str(number.value,token.c_str(),10,MPFR_RNDD)!=0)fail("NUMBER_SYNTAX","cannot parse decimal",location);
    double lower=mpfr_get_d(number.value,MPFR_RNDD);
    if(mpfr_set_str(number.value,token.c_str(),10,MPFR_RNDU)!=0)fail("NUMBER_SYNTAX","cannot parse decimal",location);
    double upper=mpfr_get_d(number.value,MPFR_RNDU);
    if(!std::isfinite(lower)||!std::isfinite(upper))fail("NUMBER_RANGE","decimal has no finite binary64 enclosure",location);
    return {lower,upper};
}
ibex::Interval pi() {
    Number number;mpfr_const_pi(number.value,MPFR_RNDD);double lower=mpfr_get_d(number.value,MPFR_RNDD);
    mpfr_const_pi(number.value,MPFR_RNDU);return {lower,mpfr_get_d(number.value,MPFR_RNDU)};
}
bool finite(const ibex::Interval& value) {
    return !value.is_empty()&&std::isfinite(value.lb())&&std::isfinite(value.ub());
}
Bounds checked_decimal_bounds(const std::string& token) {
    auto result=decimal_bounds(token);
    if(!result) {
        const auto& diagnostic=result.diagnostics.front();
        fail(diagnostic.code,diagnostic.message,diagnostic.location);
    }
    return *result.value;
}
std::shared_ptr<const Prepared> numerical(std::shared_ptr<const Definition> definition) {
    auto prepared=std::make_shared<Prepared>();prepared->definition=std::move(definition);
    const auto& nodes=prepared->definition->nodes;
    prepared->squared_products.resize(nodes.size());
    std::vector<std::size_t> identities;
    identities.reserve(nodes.size());
    // Children precede their parents. References inherit the target identity,
    // and coordinate slots share identities above the range of AST indices.
    for(std::size_t index=0;index<nodes.size();++index) {
        const auto& node=nodes[index];
        std::size_t identity=index;
        switch(node.op) {
        case Op::Reference:identity=identities[node.a];break;
        case Op::Coordinate:identity=nodes.size()+node.coordinate;break;
        case Op::Multiply:prepared->squared_products[index]=identities[node.a]==identities[node.b];break;
        default:break;
        }
        identities.push_back(identity);
        prepared->constants.push_back(node.op==Op::Number?decimal(node.token,node.location):node.op==Op::Pi?pi():ibex::Interval(0));
    }
    return prepared;
}
void validate_static(const Definition& definition) {
    // A non-owning alias is used only during this synchronous validation call.
    auto prepared=numerical(std::shared_ptr<const Definition>(&definition,[](const Definition*){}));
    Workspace workspace(prepared);workspace.evaluate(binary_point({0,0,0}));
    for(std::size_t i=0;i<definition.nodes.size();++i) {
        const auto& node=definition.nodes[i];
        if(node.op==Op::Power&&definition.nodes[node.b].constant) {
            const auto& exponent=workspace.values[node.b].value;
            if(exponent.lb()==exponent.ub()&&std::trunc(exponent.lb())==exponent.lb()&&std::abs(exponent.lb())>Limits::maximum_integer_power)
                fail("POWER_CAPABILITY","integer exponent exceeds supported [-1024,1024]",node.location);
        }
        if(node.op==Op::Divide&&definition.nodes[node.b].constant&&workspace.values[node.b].value==ibex::Interval(0))
            fail("STATIC_DOMAIN","divisor is identically zero",node.location);
        if(node.constant&&workspace.values[i].domain!=Domain::Valid) {
            const auto& diagnostics=workspace.values[i].diagnostics;
            fail("STATIC_DOMAIN",diagnostics.empty()?"constant expression cannot be evaluated reliably":diagnostics.front().message,node.location);
        }
    }
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
Result<Bounds> decimal_bounds(const std::string& token) {
    try {
        detail::NumericExecutionScope numeric_execution;
        detail::ScopedMpfrEnvironment mpfr_environment("number","decimal bounds require verifiable thread-local MPFR state");
        auto interval=detail::decimal(token,"number");
        return detail::success(Bounds{interval.lb(),interval.ub()});
    }
    catch(const detail::Failure& e){return detail::failure<Bounds>(e);}
}
Result<Box> decimal_point(const std::array<std::string,3>& coordinates) {
    try {
        detail::NumericExecutionScope numeric_execution;
        Box box;
        for(std::size_t i=0;i<3;++i) {
            auto value=decimal_bounds(coordinates[i]);
            if(!value){for(auto& d:value.diagnostics)if(!detail::is_numeric_environment_failure(d))d.location="point/"+std::to_string(i);return {std::nullopt,std::move(value.diagnostics)};}
            box[i]=*value.value;
        }
        return detail::success(box);
    }catch(const detail::Failure& e){return detail::failure<Box>(e);}
}
Result<Box> decimal_box(const std::array<std::string,3>& lower,const std::array<std::string,3>& upper) {
    try {
        detail::NumericExecutionScope numeric_execution;
        auto a=decimal_point(lower);
        detail::rethrow_numeric_environment_failure(a.diagnostics);
        auto b=decimal_point(upper);
        detail::rethrow_numeric_environment_failure(b.diagnostics);
        if(!a)return a;
        if(!b)return b;
        // Compare source endpoints before widening to binary64. 2048 bits distinguish
        // finite decimal significands within the 256-byte input-token budget.
        Box box;
        for(std::size_t i=0;i<3;++i) {
            mpfr_t lo,hi;mpfr_init2(lo,2048);mpfr_init2(hi,2048);
            mpfr_set_str(lo,lower[i].c_str(),10,MPFR_RNDD);mpfr_set_str(hi,upper[i].c_str(),10,MPFR_RNDU);
            bool reversed=mpfr_cmp(lo,hi)>0;mpfr_clear(lo);mpfr_clear(hi);
            if(reversed)return {std::nullopt,{{"QUERY_BOX","lower endpoint exceeds upper endpoint","box/"+std::to_string(i)}}};
            box[i]={(*a.value)[i].lower,(*b.value)[i].upper};
        }
        return detail::success(box);
    }catch(const detail::Failure& e){return detail::failure<Box>(e);}
}
Box binary_point(const std::array<double,3>& point) {
    Box box;for(std::size_t i=0;i<3;++i)box[i]={point[i],point[i]};return box;
}
Result<Prepared> prepare(const CheckedDefinition& definition) {
    try{detail::NumericExecutionScope numeric_execution;return detail::success(Prepared(detail::numerical(definition.data_)));}
    catch(const detail::Failure& e){return detail::failure<Prepared>(e);}
}
const Input& Prepared::input() const noexcept{return data_->definition->input;}
Workspace Prepared::make_workspace() const{return Workspace(std::make_unique<detail::Workspace>(data_));}
Workspace::Workspace(std::unique_ptr<detail::Workspace> data):data_(std::move(data)){}
Workspace::~Workspace()=default;
Workspace::Workspace(Workspace&&) noexcept=default;
Workspace& Workspace::operator=(Workspace&&) noexcept=default;
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:48 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
