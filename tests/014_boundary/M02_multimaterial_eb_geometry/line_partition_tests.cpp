// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/line_partition.hpp>
#include <gmp.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
int checks=0;
void expect(bool b,const std::string& name){++checks;if(!b)throw std::runtime_error(name);}
template<class T>T take(g::Result<T> r) {
    if(!r){for(auto& d:r.diagnostics)std::cerr<<d.code<<" "<<d.message<<"\n";throw std::runtime_error("operation failed");}
    return std::move(*r.value);
}
v::Input input(std::string expression) {
    v::Input in;in.functions={{{"f"},std::move(expression)}};in.materials={{"m"}};in.rules={{{"r"},{"m"},"f < 0"}};return in;
}
v::LineRequest request(std::string lower="-1",std::string upper="1") {
    return {{{"f"}},{0,{"0","0","0"},std::move(lower),std::move(upper)},{}};
}
v::LinePartition partition(std::string expression,v::LineRequest r=request()) {
    return take(v::partition_line(take(v::check(input(std::move(expression)))),std::move(r)));
}
void complete(const v::LinePartition& p,std::size_t roots,std::size_t intervals) {
    if(p.completeness()!=v::LineCompleteness::Complete)
        for(auto& d:p.diagnostics())std::cerr<<d.code<<" "<<d.location<<"\n";
    expect(p.completeness()==v::LineCompleteness::Complete,"complete");
    expect(p.unresolved_spans().empty(),"no unresolved spans");expect(p.roots().size()==roots,"root count");
    expect(p.open_intervals().size()==intervals,"interval count");expect(p.endpoint_events().size()==2,"request endpoints accounted");
    for(const auto& root:p.roots()) {
        const auto& scope=root.support.uniqueness_scope();
        expect(scope.certified,"complete root has an original-source uniqueness certificate");
        expect(scope.sources.size()==root.sources.size()&&std::all_of(root.sources.begin(),root.sources.end(),[&](const auto& c){
            return std::find(scope.sources.begin(),scope.sources.end(),c.source)!=scope.sources.end();}),"uniqueness certificate covers every contributing original source");
    }
}
bool encloses(const v::RootLocation& p,double x){return p.enclosure.lower<=x&&p.enclosure.upper>=x;}
bool exact_width_at_most(const v::RootLocation& location,const std::string& width) {
    mpq_t lower,upper,target;mpq_inits(lower,upper,target,nullptr);
    bool parsed=mpq_set_str(lower,location.lower.c_str(),10)==0&&
        mpq_set_str(upper,location.upper.c_str(),10)==0&&mpq_set_str(target,width.c_str(),10)==0;
    if(parsed){mpq_canonicalize(target);mpq_sub(upper,upper,lower);parsed=mpq_cmp(upper,target)<=0;}
    mpq_clears(lower,upper,target,nullptr);return parsed;
}
bool rational_leq(const std::string& a,const std::string& b) {
    mpq_t x,y;mpq_inits(x,y,nullptr);bool ok=mpq_set_str(x,a.c_str(),10)==0&&mpq_set_str(y,b.c_str(),10)==0&&mpq_cmp(x,y)<=0;
    mpq_clears(x,y,nullptr);return ok;
}
bool scope_contains(const v::RootScope& scope,const std::string& point) {
    return rational_leq(scope.lower,point)&&rational_leq(point,scope.upper);
}
bool scope_contains_location(const v::RootScope& scope,const v::RootLocation& location) {
    return rational_leq(scope.lower,location.lower)&&rational_leq(location.upper,scope.upper);
}
const v::RootRecord& matching_root(const v::LinePartition& p,const v::RootSupport& reference) {
    auto found=std::find_if(p.roots().begin(),p.roots().end(),[&](const auto& root){return take(v::compare_roots(root.support,reference))==v::RootOrder::Equal;});
    if(found==p.roots().end())throw std::runtime_error("expected common algebraic root missing");return *found;
}
void product_scopes() {
    const std::string expression="(x^2-2)*sin(10*pi*x)";
    auto p=partition(expression,request("1","2"));complete(p,12,11);
    auto reference=partition("x^2-2",request("1","2"));const auto& root=matching_root(p,reference.roots()[0].support);
    const auto& scope=root.support.uniqueness_scope();
    for(int k=10;k<=20;++k)expect(!scope_contains(scope,std::to_string(k)+"/10"),"product uniqueness scope excludes every neighboring phase root");
    mpq_t lower,upper,square;mpq_inits(lower,upper,square,nullptr);
    mpq_set_str(lower,scope.lower.c_str(),10);mpq_set_str(upper,scope.upper.c_str(),10);
    mpq_mul(square,lower,lower);expect(mpq_cmp_ui(square,2,1)<0,"source scope lower independently lies below sqrt2");
    mpq_mul(square,upper,upper);expect(mpq_cmp_ui(square,2,1)>0,"source scope upper independently lies above sqrt2");mpq_clears(lower,upper,square,nullptr);
    for(const auto& event:p.roots())expect(rational_leq("1",event.support.uniqueness_scope().lower)&&rational_leq(event.support.uniqueness_scope().upper,"2"),"source scope is clipped to original request");
    auto coarse=take(root.support.locate("1",0));
    expect(coarse.target_reached&&exact_width_at_most(coarse,"1")&&scope_contains_location(scope,coarse),"coarse zero-step query respects original-source certificate");
    expect(scope_contains_location(scope,root.location),"published initial location respects source scope");
    expect(p.roots().front().request_lower&&p.roots().back().request_upper&&
           p.roots().front().support.uniqueness_scope().lower=="1"&&p.roots().back().support.uniqueness_scope().upper=="2","endpoint root scopes stay in the request");
    const std::string q_expression="(x^2-2)*(x-141/100)*(x-71/50)";
    auto in=input(expression);in.functions.push_back({{"q"},q_expression});auto r=request("1","2");r.sources.push_back({"q"});
    auto multi=take(v::partition_line(take(v::check(in)),r));complete(multi,14,13);
    auto q=partition(q_expression,request("1","2"));
    const auto& q_root=matching_root(q,reference.roots()[0].support);const auto& common=matching_root(multi,reference.roots()[0].support);
    const auto& joined=common.support.uniqueness_scope();
    expect(common.sources.size()==2&&joined.certified&&joined.sources.size()==2,"common event owns two original-source certificates");
    expect(rational_leq(scope.lower,joined.lower)&&rational_leq(joined.upper,scope.upper)&&
           rational_leq(q_root.support.uniqueness_scope().lower,joined.lower)&&rational_leq(joined.upper,q_root.support.uniqueness_scope().upper),"common-source scope intersects both valid individual scopes");
    expect(!scope_contains(joined,"141/100")&&!scope_contains(joined,"71/50"),"joint scope excludes neighboring roots of the second source");
    expect(scope_contains_location(joined,common.location)&&scope_contains_location(joined,take(common.support.locate("1",0))),"joint initial and coarse locations respect intersected scope");
    auto near=partition("(x-1)*(x-1-2^-40)",request("0","2"));complete(near,2,3);
    expect(!scope_contains(near.roots()[0].support.uniqueness_scope(),"1099511627777/1099511627776")&&
           !scope_contains(near.roots()[1].support.uniqueness_scope(),"1"),"close-root certificates exclude the exact neighboring root");
    for(bool root_limit:{true,false}) {
        auto partial_request=request("1","2");
        // Admit both factors, then exhaust the root budget during enumeration.
        if(root_limit)partial_request.budget.maximum_roots=10;else partial_request.budget.maximum_refinement_steps=0;
        auto partial=partition(expression,partial_request);
        expect(partial.completeness()==v::LineCompleteness::Partial&&!partial.unresolved_spans().empty(),"incomplete source-root or separator budget remains partial");
        expect(std::any_of(partial.roots().begin(),partial.roots().end(),[](const auto& event){return !event.support.uniqueness_scope().certified;}),"partial algebraic factor has no false original-source certificate");
    }
    auto zero_request=request("1","2");zero_request.budget.maximum_roots=10;
    auto zero_product=partition(expression+"*cos(pi/2)",zero_request);complete(zero_product,0,1);
    expect(zero_product.zero_spans().size()==1,"whole-source exact zero factor precedes interrupted root enumeration");
}

void near_roots() {
    auto p=partition("x*(x-2^-30)");complete(p,2,3);
    expect(encloses(p.roots()[0].location,0)&&encloses(p.roots()[1].location,std::ldexp(1.,-30)),"near distinct roots");
    expect(p.open_intervals()[1].signs[0].sign==v::Sign::Negative,"narrow negative interval retained");
    auto in=input("x^2-2");in.functions.push_back({{"g"},"(x^2-2)*(x+3)"});
    in.functions.push_back({{"zero"},"y"});in.functions.push_back({{"constant"},"7"});
    auto r=request("0","2");r.sources={{"f"},{"g"},{"zero"},{"constant"}};
    auto same=take(v::partition_line(take(v::check(in)),r));complete(same,1,2);
    expect(same.roots()[0].sources.size()==2,"same algebraic root combines original sources");
    expect(same.zero_spans().size()==1,"zero source preserved alongside normal source");
    expect(same.open_intervals()[0].signs[2].sign==v::Sign::Zero&&same.open_intervals()[0].signs[3].sign==v::Sign::Positive,"all source signs retained");
    auto multi=input("(x^2-2)*(x+1/2)");multi.functions.push_back({{"q"},"(x^2-2)^2"});
    auto mr=request("-2","2");mr.sources={{"f"},{"q"}};auto algebraic=take(v::partition_line(take(v::check(multi)),mr));complete(algebraic,3,4);
    for(auto index:{0,2})expect(algebraic.roots()[index].sources.size()==2&&algebraic.roots()[index].sources[0].multiplicity==1&&algebraic.roots()[index].sources[1].multiplicity==2,"two common irrational roots retain both multiplicities");
    for(const auto& interval:algebraic.open_intervals())expect(interval.signs[1].sign==v::Sign::Positive,"square original sign across all intervals");
    product_scopes();
}

}
int main() try {
    near_roots();
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 16:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 16:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)
