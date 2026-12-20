// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/implicit.hpp>
#include <mpfr.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
int checks=0;
void expect(bool value,const std::string& label) {
    ++checks;if(!value)throw std::runtime_error("check failed: "+label);
}
template<class T> T take(g::Result<T> result) {
    if(!result) {
        for(const auto& d:result.diagnostics)std::cerr<<d.code<<" "<<d.location<<" "<<d.message<<'\n';
        throw std::runtime_error("required operation failed");
    }
    return std::move(*result.value);
}
template<class T> bool code(const g::Result<T>& result,const std::string& expected) {
    return !result&&std::any_of(result.diagnostics.begin(),result.diagnostics.end(),[&](const auto& d){return d.code==expected;});
}
bool code(const v::FunctionRange& range,const std::string& expected) {
    return std::any_of(range.diagnostics.begin(),range.diagnostics.end(),[&](const auto& d){return d.code==expected;});
}
bool contains(const v::Bounds& b,long double expected) {
    return static_cast<long double>(b.lower)<=expected&&expected<=static_cast<long double>(b.upper);
}
v::Input input(std::string expression) {
    v::Input result;result.functions={{{"f"},std::move(expression)}};result.materials={{"negative"},{"positive"}};
    result.rules={{{"n"},{"negative"},"f < 0"},{{"p"},{"positive"},"f > 0"}};return result;
}
v::Prepared prepare(v::Input source) {return take(v::prepare(take(v::check(std::move(source)))));}
v::FunctionRange evaluate(const std::string& expression,const v::Box& box) {
    auto prepared=prepare(input(expression));return take(prepared.make_workspace().evaluate({"f"},box));
}
v::Box box(double lo,double hi) {return {{{lo,hi},{0,0},{0,0}}};}
void squared_products() {
    const v::Box across_axes{{{-0.75,0.5},{-0.75,0.5},{0,0}}};
    auto radius=evaluate("sqrt(x*x+y*y)",across_axes);
    expect(radius.domain==v::Domain::Valid&&radius.value&&radius.value->lower==0&&
           contains(*radius.value,std::sqrt(1.125L)),"radial product has a nonnegative enclosure across both axes");
    expect(radius.smoothness==v::Smoothness::DerivativeUnavailable&&!radius.derivative&&
           code(radius,"DERIVATIVE_UNAVAILABLE"),"radial product keeps missing derivative at the origin");
    auto off_axis=evaluate("sqrt(x*x+y*y)",v::binary_point({-0.375,0.5,0}));
    expect(off_axis.value&&contains(*off_axis.value,0.625L)&&
           off_axis.derivative&&contains((*off_axis.derivative)[0],-0.6L)&&
           contains((*off_axis.derivative)[1],0.8L)&&contains((*off_axis.derivative)[2],0),
           "radial product preserves analytic derivatives away from the origin");

    auto square=evaluate("x*x",box(-0.75,0.5));
    expect(square.value&&square.value->lower==0&&square.value->upper==0.5625&&
           square.derivative&&(*square.derivative)[0].lower==-1.5&&(*square.derivative)[0].upper==1,
           "square encloses analytic value and derivative on an asymmetric interval");
    auto rounded=evaluate("x*x",box(0.1,0.1));
    mpfr_t exact;
    mpfr_init2(exact,128);
    mpfr_set_d(exact,0.1,MPFR_RNDN);
    mpfr_sqr(exact,exact,MPFR_RNDN);
    const bool encloses_exact_square=rounded.value&&mpfr_cmp_d(exact,rounded.value->lower)>=0&&
        mpfr_cmp_d(exact,rounded.value->upper)<=0;
    mpfr_clear(exact);
    expect(encloses_exact_square,"square rounds outward for an inexact binary64 product");

    auto named=input("base*alias");
    named.functions.insert(named.functions.end(),{{{"alias"},"first"},{{"first"},"base"},{{"base"},"x+0.25"}});
    auto checked=take(v::check(named));
    auto named_square=take(take(v::prepare(checked)).make_workspace().evaluate({"f"},across_axes));
    expect(named_square.value&&named_square.value->lower==0&&named_square.value->upper==0.5625&&
           named_square.derivative&&(*named_square.derivative)[0].lower==-1&&(*named_square.derivative)[0].upper==1.5,
           "named aliases to a shared expression have a square enclosure");
    const auto& record=checked.sources().front();
    expect(named_square.source==g::SourceId{"f"}&&checked.input().functions.front().expression=="base*alias"&&
           record.dependencies==std::vector<std::string>{"base","alias"}&&record.tokens[1].text=="*"&&record.tokens[1].offset==4,
           "square preserves original source text, dependencies and product location");
    auto coordinate=input("coord*x");
    coordinate.functions.push_back({{"coord"},"x"});
    auto coordinate_square=take(prepare(coordinate).make_workspace().evaluate({"f"},across_axes));
    expect(coordinate_square.value&&coordinate_square.value->lower==0&&coordinate_square.value->upper==0.5625,
           "a coordinate alias matches a separate occurrence of the same coordinate");

    auto product=evaluate("sqrt(x*y)",across_axes);
    expect(product.domain==v::Domain::Unresolved&&!product.value&&code(product,"SQRT_DOMAIN"),
           "different coordinates with equal ranges can have a negative product");
    auto negative=evaluate("sqrt(x*y)",v::binary_point({-0.5,0.25,0}));
    expect(negative.domain==v::Domain::Invalid&&!negative.value&&code(negative,"SQRT_DOMAIN"),
           "negative coordinate product remains invalid under sqrt");
    auto different=input("sqrt(left*right)");
    different.functions.insert(different.functions.end(),{{{"left"},"x"},{{"right"},"y"}});
    auto distinct=take(prepare(different).make_workspace().evaluate({"f"},across_axes));
    expect(distinct.domain==v::Domain::Unresolved&&!distinct.value&&code(distinct,"SQRT_DOMAIN"),
           "aliases with equal ranges and different coordinates remain distinct");

    auto singular=input("pole*pole");
    singular.functions.push_back({{"pole"},"1/x"});
    auto workspace=prepare(singular).make_workspace();
    for(const auto& query : {std::make_pair(box(-1,1),v::Domain::Unresolved),std::make_pair(box(0,0),v::Domain::Invalid)}) {
        auto failed=take(workspace.evaluate({"f"},query.first));
        expect(failed.domain==query.second&&!failed.value&&!failed.derivative&&failed.diagnostics.size()==1&&
               failed.diagnostics.front().code=="DIVISION_DOMAIN"&&failed.diagnostics.front().location=="functions/pole@1",
               "a squared pole retains the original operand's domain and diagnostic location");
    }
    auto branch=input("branch*branch");
    branch.functions.push_back({{"branch"},"abs(x)"});
    auto nonsmooth=take(prepare(branch).make_workspace().evaluate({"f"},across_axes));
    expect(nonsmooth.smoothness==v::Smoothness::NonsmoothCandidate&&nonsmooth.branches.size()==1&&
           nonsmooth.branches.front().location=="functions/branch@0",
           "squaring an abs source preserves its original branch evidence");
    auto direct=input("radical*radical");
    direct.functions.push_back({{"radical"},"sqrt(x)"});
    auto unavailable=take(prepare(direct).make_workspace().evaluate({"f"},box(0,1)));
    expect(unavailable.domain==v::Domain::Valid&&!unavailable.derivative&&
           unavailable.smoothness==v::Smoothness::DerivativeUnavailable&&unavailable.diagnostics.size()==1&&
           unavailable.diagnostics.front().location=="functions/radical@0",
           "square retains the original operand's unavailable derivative");
}

void w1(const std::string& examples) {
    auto source=take(v::read_json_file(examples+"/implicit_w1.json"));auto prepared=prepare(source);auto workspace=prepared.make_workspace();
    auto domain=take(v::decimal_box({"0","-0.5","-1"},{"1","0.5","1"}));
    auto r=take(workspace.evaluate({"w1"},domain));
    expect(r.domain==v::Domain::Valid&&r.derivative&&(*r.derivative)[2].lower>=0.875,"W1 entire-box monotone lower bound");
    const long double pi=std::acos(-1.L);
    for(const auto& p:std::vector<std::array<double,3>>{{0.125,0.125,0.375},{0.3125,-0.1875,-0.25},{0.6875,0.25,0.625}}) {
        auto q=take(workspace.evaluate({"w1"},v::binary_point(p)));long double x=p[0],y=p[1],z=p[2];
        long double expected=z+std::sin(z)/8-std::sin(4*pi*x)*std::cos(pi*y)/4;
        expect(q.value&&contains(*q.value,expected),"W1 independent general-phase value");
        expect(q.derivative&&contains((*q.derivative)[0],-pi*std::cos(4*pi*x)*std::cos(pi*y)),"W1 independent dx");
        expect(contains((*q.derivative)[1],pi/4*std::sin(4*pi*x)*std::sin(pi*y)),"W1 independent dy");
        expect(contains((*q.derivative)[2],1+std::cos(z)/8),"W1 independent dz");
    }
    auto top=take(workspace.query(take(v::decimal_box({"0","-0.5","0.5"},{"1","0.5","1"}))));
    expect(top.material.state==v::MaterialState::Interior&&top.material.material->value=="plus","W1 positive slab");
    auto bottom=take(workspace.query(take(v::decimal_box({"0","-0.5","-1"},{"1","0.5","-0.5"}))));
    expect(bottom.material.state==v::MaterialState::Interior&&bottom.material.material->value=="minus","W1 negative slab");
}
void rules(const std::string& examples) {
    auto source=take(v::read_json_file(examples+"/implicit_three_materials.json"));
    for(bool reverse:{false,true})for(const std::string scale:{"1","1e-12","1e12"}) {
        auto changed=source;if(reverse)std::reverse(changed.rules.begin(),changed.rules.end());
        for(auto& f:changed.functions)f.expression=scale+"*("+f.expression+")";
        auto prepared=prepare(changed);auto workspace=prepared.make_workspace();
        for(const auto& point:std::vector<std::pair<std::array<double,3>,std::string>>{
            {{0,0,0.5},"A"},{{2,0,0},"B"},{{2,0,1},"C"}}) {
            auto query=take(workspace.query(v::binary_point(point.first)));
            expect(query.material.state==v::MaterialState::Interior&&query.material.material->value==point.second,"three materials invariant under rule order/scaling");
            expect(query.material.zero_sources.empty(),"hidden exact plane zero does not leak");
        }
    }
    auto workspace=prepare(source).make_workspace();
    auto boundary=take(workspace.query(v::binary_point({1,0,0.25})));
    expect(boundary.material.state==v::MaterialState::BoundaryCandidate&&!boundary.material.material,"strict cylinder zero not assigned");
    auto hidden=take(workspace.query(v::Box{{{-0.25,0.25},{-0.25,0.25},{0.5,0.5}}}));
    expect(hidden.material.state==v::MaterialState::Interior&&hidden.material.material->value=="A","hidden zero on entire pure-material box");
    auto unknown=take(workspace.query(v::Box{{{0.5,1.5},{0,0},{0,0}}}));
    expect(unknown.material.state==v::MaterialState::InsufficientEvidence,"range crossing distinct from exact zero");
    auto overlap=input("x");overlap.rules[1].expression="f < 0";
    expect(take(prepare(overlap).make_workspace().query(v::binary_point({-1,0,0}))).material.state==v::MaterialState::RuleOverlap,"true overlap");
    expect(take(prepare(overlap).make_workspace().query(v::binary_point({1,0,0}))).material.state==v::MaterialState::RuleGap,"true omission");
    auto logical=input("x");logical.functions.push_back({{"hidden"},"y"});
    logical.rules={{{"n"},{"negative"},"f < 0 or (hidden > 0 and hidden < 0)"},{{"p"},{"positive"},"not (f < 0)"}};
    expect(take(prepare(logical).make_workspace().query(v::binary_point({-1,0,0}))).material.state==v::MaterialState::Interior,"or true ignores zero");
    auto zero=take(prepare(logical).make_workspace().query(v::binary_point({0,0,0})));
    expect(zero.material.state==v::MaterialState::BoundaryCandidate,"not preserves boundary unknown");
    auto same=input("x");same.materials={{"same"}};for(auto& rule:same.rules)rule.material={"same"};
    expect(take(prepare(same).make_workspace().query(v::binary_point({-1,0,0}))).material.material->value=="same","disjoint regions share material");
    auto unrelated=input("x");unrelated.functions.push_back({{"bad"},"log(y)"});
    auto unused=take(prepare(unrelated).make_workspace().query(v::binary_point({1,-1,0})));
    expect(unused.material.state==v::MaterialState::Interior&&unused.functions[1].domain==v::Domain::Invalid,"unrelated invalid source retains independent domain report");
    unrelated.rules[0].expression="f < 0 and bad > 0";
    expect(take(prepare(unrelated).make_workspace().query(v::binary_point({1,-1,0}))).material.state==v::MaterialState::Interior,"false conjunction removes irrelevant domain failure");
    unrelated.rules[0].expression="bad < 0";unrelated.rules[1].expression="bad > 0";
    expect(take(prepare(unrelated).make_workspace().query(v::binary_point({1,-1,0}))).material.state==v::MaterialState::IllegalQuery,"relevant domain failure gives illegal material query");
}
void domains() {
    struct Case {std::string expression;v::Box box;v::Domain expected;};
    for(const auto& c:std::vector<Case>{
        {"1/x",box(0,0),v::Domain::Invalid},{"1/x",box(-1,1),v::Domain::Unresolved},
        {"log(x)",box(-2,-1),v::Domain::Invalid},{"log(x)",box(0,1),v::Domain::Unresolved},
        {"sqrt(x)",box(-2,-1),v::Domain::Invalid},{"sqrt(x)",box(-1,1),v::Domain::Unresolved},
        {"tan(x)",box(1,2),v::Domain::Unresolved},{"x^0.5",box(-2,-1),v::Domain::Invalid},
        {"x^0.5",box(-1,1),v::Domain::Unresolved},{"x^-2",box(0,0),v::Domain::Invalid},
        {"exp(x)",box(10000,10000),v::Domain::Unresolved},{"(1/x)^0",box(0,0),v::Domain::Invalid}}) {
        auto result=evaluate(c.expression,c.box);
        expect(result.domain==c.expected&&!result.value&&!result.derivative&&!result.diagnostics.empty(),"whole-domain failure "+c.expression);
    }
    auto atzero=evaluate("sqrt(x)",box(0,0));
    expect(atzero.domain==v::Domain::Valid&&atzero.value&&atzero.sign==v::Sign::Zero,"sqrt zero valid value");
    expect(!atzero.derivative&&atzero.smoothness==v::Smoothness::DerivativeUnavailable,"sqrt zero derivative separate");
    auto interval=evaluate("sqrt(x)",box(0,1));expect(interval.domain==v::Domain::Valid&&contains(*interval.value,1)&&!interval.derivative,"sqrt valid closed domain finite value");
    auto square=evaluate("x^0",box(0,0));expect(square.domain==v::Domain::Valid&&contains(*square.value,1),"documented defined 0^0");
    expect(code(v::check(input("log(-1)")),"STATIC_DOMAIN"),"static log rejected");
    expect(code(v::check(input("sqrt(-1)")),"STATIC_DOMAIN"),"static sqrt rejected");
    expect(code(v::check(input("1/0")),"STATIC_DOMAIN"),"static division rejected");
    expect(code(v::check(input("x/0")),"STATIC_DOMAIN"),"constant zero denominator rejected before query");
    expect(code(v::check(input("x^1025")),"POWER_CAPABILITY"),"integer exponent capability explicit");
    auto both=evaluate("sqrt(x)+log(-y)",v::Box{{{-1,1},{1,2},{0,0}}});
    expect(both.domain==v::Domain::Invalid,"confirmed invalid operand dominates unresolved operand");
    auto propagated=evaluate("sqrt(x)+1",box(0,1));
    expect(propagated.domain==v::Domain::Valid&&!propagated.derivative&&!propagated.diagnostics.empty(),"derivative unavailable diagnostic survives composition");
    // The exact ratio is 1, but ordinary intervals cannot certify that identity.
    // Missing integer evidence must not become evidence of an illegal real input.
    auto unproved=prepare(input("x^(0.1/0.1)"));auto unproved_workspace=unproved.make_workspace();
    for(double base:{-2.,0.}) {
        auto range=take(unproved_workspace.evaluate({"f"},v::binary_point({base,0,0})));
        expect(range.domain==v::Domain::Unresolved&&code(range,"POWER_CAPABILITY")&&!range.value&&!range.derivative,"unproved integer exponent is a capability limit");
    }
    auto uncertain_material=take(unproved_workspace.query(v::binary_point({-2,0,0})));
    expect(uncertain_material.material.state==v::MaterialState::InsufficientEvidence&&!uncertain_material.material.material,"unproved integer material query remains insufficient");
    expect(uncertain_material.material.unresolved_sources==std::vector<g::SourceId>{{"f"}}&&code(uncertain_material.functions[0],"POWER_CAPABILITY"),"unproved integer source evidence retained");
    auto positive_base=take(unproved_workspace.query(v::binary_point({2,0,0})));
    expect(positive_base.functions[0].domain==v::Domain::Valid&&contains(*positive_base.functions[0].value,2)&&positive_base.functions[0].derivative&&contains((*positive_base.functions[0].derivative)[0],1),"unproved integer positive-base exp/log path retained");
    expect(positive_base.material.state==v::MaterialState::Interior&&positive_base.material.material->value=="positive","positive-base material remains confirmed");
    auto literal=evaluate("x^1",v::binary_point({-2,0,0}));
    expect(literal.domain==v::Domain::Valid&&contains(*literal.value,-2)&&literal.derivative&&contains((*literal.derivative)[0],1),"proven integer negative base remains valid");
    for(const std::string expression:{"x^0.5","x^0.1"}) {
        auto noninteger=evaluate(expression,v::binary_point({-2,0,0}));
        expect(noninteger.domain==v::Domain::Invalid&&code(noninteger,"POWER_DOMAIN"),"certified noninteger negative base remains illegal");
    }
    auto ratio_pole=evaluate("(1/x)^(0.1/0.1)",box(0,0));
    expect(ratio_pole.domain==v::Domain::Invalid&&code(ratio_pole,"DIVISION_DOMAIN"),"unproved exponent does not mask an invalid base");
    for(const std::string expression:{"sqrt(x)^0","abs(x)^0","min(x,0)^0","max(x,0)^0","abs(x)^abs(0)"}) {
        auto constant=evaluate(expression,box(0,0));
        expect(constant.domain==v::Domain::Valid&&constant.value&&contains(*constant.value,1)&&constant.derivative.has_value(),"defined zero power has constant value/derivative");
        for(const auto& derivative:*constant.derivative)expect(derivative.lower==0&&derivative.upper==0,"zero power derivative exactly zero");
        expect(constant.smoothness==v::Smoothness::Smooth&&constant.branches.empty()&&constant.diagnostics.empty(),"zero power removes inactive derivative/branch evidence");
    }
    auto restored=evaluate("sqrt(x)^0+abs(y)",v::binary_point({0,0,0}));
    expect(restored.smoothness==v::Smoothness::NonsmoothCandidate&&restored.branches.size()==1&&restored.branches[0].operation=="abs"&&!code(restored,"DERIVATIVE_UNAVAILABLE"),"zero power cleanup retains other active branches");
    auto invalid_zero=evaluate("sqrt(x)^0",box(-1,-1));
    expect(invalid_zero.domain==v::Domain::Invalid&&code(invalid_zero,"SQRT_DOMAIN"),"zero power keeps invalid original base");
    auto crossing_zero=evaluate("sqrt(x)^0",box(-1,1));
    expect(crossing_zero.domain==v::Domain::Unresolved&&code(crossing_zero,"SQRT_DOMAIN"),"zero power keeps unresolved original base");
    auto prepared=prepare(input("x"));auto workspace=prepared.make_workspace();
    expect(!workspace.query(box(2,1)),"reversed binary box rejected");
    expect(!workspace.query(box(0,std::numeric_limits<double>::infinity())),"infinite query rejected");
    expect(!workspace.query(v::binary_point({std::numeric_limits<double>::quiet_NaN(),0,0})),"NaN query rejected");
    expect(!workspace.evaluate({"absent"},box(0,0)),"missing query function");
}

void invalid_input(const std::string& examples) {
    expect(code(v::parse_json("{\"schema_version\":2,\"schema_version\":2}"),"DUPLICATE_KEY"),"duplicate JSON key");
    auto json=take(v::read_json_file(examples+"/implicit_w1.json"));
    auto unit=json;unit.length_unit="mm";expect(code(v::check(unit),"SI_UNITS"),"non-SI length rejected");
    unit=json;unit.angle_unit="deg";expect(code(v::check(unit),"SI_UNITS"),"non-SI angle rejected");
    auto missing=input("missing+x");expect(code(v::check(missing),"UNDEFINED_SYMBOL"),"unknown expression reference");
    auto cycle=input("g+x");cycle.functions.push_back({{"g"},"f-y"});expect(code(v::check(cycle),"EXPRESSION_CYCLE"),"cycle rejected");
    auto conflict=input("x");conflict.parameters={{"f","1"}};expect(code(v::check(conflict),"SYMBOL_CONFLICT"),"symbol conflict");
    auto duplicate=input("x");duplicate.functions.push_back(duplicate.functions.front());expect(code(v::check(duplicate),"DUPLICATE_ID"),"duplicate source");
    auto rule=input("x");rule.rules[0].expression="f == 0";expect(!v::check(rule),"equality not a volume rule");
    rule=input("x");rule.rules[0].expression="f < 1";expect(code(v::check(rule),"STRICT_RULE"),"nonzero comparison rejected");
    auto reserved=input("x");reserved.parameters={{"pi","3.14"}};expect(code(v::check(reserved),"SYMBOL_NAME"),"pi cannot be overwritten");
    auto longtext=input(std::string(v::Limits::expression_bytes+1,'x'));expect(code(v::check(longtext),"EXPRESSION_BUDGET"),"expression length budget");
    auto deep=input(std::string(140,'(')+"x"+std::string(140,')'));expect(code(v::check(deep),"AST_BUDGET"),"nested parser budget");
    std::string chain="x";for(int i=0;i<140;++i)chain+="+x";
    expect(code(v::check(input(chain)),"AST_BUDGET"),"flat syntax deep AST budget");
    // This combination was accepted on the reviewer's default stack, without a
    // reproduced crash. It now has an explicit shared activity-budget rejection.
    v::Input combined;
    for(int i=0;i<128;++i) {
        auto expression=i==127?std::string("x"):std::string(127,'(')+"f"+std::to_string(i+1)+std::string(127,')');
        combined.functions.push_back({{"f"+std::to_string(i)},std::move(expression)});
    }
    combined.materials={{"negative"},{"positive"}};
    combined.rules={{{"n"},{"negative"},"f0 < 0"},{{"p"},{"positive"},"f0 > 0"}};
    auto combined_result=v::check(combined);
    expect(code(combined_result,"AST_BUDGET")&&combined_result.diagnostics.front().message.find("shared active")!=std::string::npos,"128 sources times 127 parentheses share one activity budget");
    for(int i=0;i<128;++i)combined.functions[i].expression=i==127?"x":"f"+std::to_string(i+1);
    expect(static_cast<bool>(v::check(combined)),"128 plain forward references remain supported");
    expect(static_cast<bool>(v::check(input(std::string(127,'(')+"x"+std::string(127,')')))),"single expression depth boundary remains supported");
    std::string tokens="x";for(int i=0;i<2050;++i)tokens+="+x";
    expect(code(v::check(input(tokens)),"TOKEN_BUDGET"),"token budget before recursive parsing");
    auto declarations=input("x");declarations.parameters.resize(v::Limits::declarations+1);
    expect(code(v::check(declarations),"INPUT_BUDGET"),"programmatic declaration budget");
    auto nodes=input("x");std::string balanced="x";for(int i=0;i<5;++i)balanced="("+balanced+"+"+balanced+")";
    for(int i=0;i<600;++i)nodes.functions.push_back({{"node_"+std::to_string(i)},balanced});
    expect(code(v::check(nodes),"NODE_BUDGET"),"aggregate DAG node budget");
    expect(code(v::parse_json(std::string(v::Limits::document_bytes+1,' ')),"INPUT_BUDGET"),"document budget");
    expect(code(v::parse_json("{\"bad\":0}"),"UNKNOWN_FIELD"),"unknown field rejected");
    auto pair=input("x");pair.surfaces={{{"s"},{"f"},g::MaterialId{"negative"},std::nullopt}};
    expect(code(v::check(pair),"MATERIAL_PAIR"),"incomplete pair rejected");
    expect(!v::read_json_file(examples+"/does_not_exist.json"),"file failure");
}

void coordinates() {
    auto source=input("r*cos(theta)+z");source.coordinates=v::Coordinates::RThetaZ;
    auto prepared=prepare(source);auto workspace=prepared.make_workspace();
    auto result=take(workspace.evaluate({"f"},v::binary_point({0.5,0.25,0.125})));
    expect(result.value&&contains(*result.value,0.5L*std::cos(0.25L)+0.125L),"r theta z value");
    expect(result.derivative&&contains((*result.derivative)[0],std::cos(0.25L))&&contains((*result.derivative)[1],-0.5L*std::sin(0.25L))&&contains((*result.derivative)[2],1),"source-coordinate partials");
    expect(code(workspace.query(v::binary_point({-0.5,0,0})),"QUERY_RADIUS"),"negative radius rejected");
    expect(take(workspace.evaluate({"f"},v::binary_point({0,0.25,0}))).domain==v::Domain::Valid,"axis source value only");
    expect(code(v::check(input("r+x")),"UNDEFINED_SYMBOL"),"coordinate symbols are explicit");
}
}
int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("expected a fixture directory");
    const std::string dir = argv[1];
    w1(dir);
    rules(dir);
    domains();
    squared_products();
    invalid_input(dir);
    coordinates();
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 15:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:31 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
