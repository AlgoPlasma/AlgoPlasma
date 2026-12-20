// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/planar_area.hpp>
#include "planar_algebraic_box.hpp"
#include <atomic>
#include <algorithm>
#include <iostream>
#include <stdexcept>
namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace {
std::atomic<std::size_t> checks{0};
void expect(bool p,const std::string& message){++checks;if(!p)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result){if(!result){for(const auto& e:result.diagnostics)std::cerr<<e.code<<' '<<e.message<<'\n';throw std::runtime_error("operation failed");}return std::move(*result.value);}
v::CheckedDefinition definition(std::vector<std::string> expressions){v::Input input;
    for(std::size_t i=0;i<expressions.size();++i)input.functions.push_back({{"f"+std::to_string(i)},expressions[i]});
    input.materials={{{"m"}}};input.rules={{{"r"},{"m"},"f0 < 0"}};return take(v::check(std::move(input)));}
v::AlgebraicRequest request(std::size_t roles=1){v::AlgebraicRequest r;r.lower={"-2","-2"};r.upper={"2","2"};
    for(std::size_t i=0;i<roles;++i)r.planes.push_back({{"p"+std::to_string(i)},{"f"+std::to_string(i)},"0","original plane"});return r;}
v::StrictSelector atom(std::string trace,v::Sign sign){return {{{v::SelectorOp::Atom,{std::move(trace)},sign,0,0}},0};}
void check_structure(const v::AlgebraicPartition& p){
    if(p.completeness()!=v::LineCompleteness::Complete)for(const auto& e:p.diagnostics())std::cerr<<e.code<<' '<<e.message<<'\n';
    expect(p.completeness()==v::LineCompleteness::Complete,"complete general algebraic partition");expect(p.strata().size()==p.supports().size(),"one support per stratum");
    for(const auto& cell:p.strata()){
        expect(cell.id<p.strata().size()&&cell.signs.size()==p.planes().size(),"local identity and complete original sign vector");
        const auto& s=p.supports()[cell.id];expect(s.stratum==cell.id&&int(bool(s.point))+int(bool(s.arc))+int(bool(s.face))==1,"typed all-dimensional support");
        for(auto b:cell.boundary)expect(p.strata()[b].dimension<cell.dimension&&std::find(p.strata()[b].cofaces.begin(),p.strata()[b].cofaces.end(),cell.id)!=p.strata()[b].cofaces.end(),"reciprocal strictly descending incidence");
        if(s.face){for(const auto& walk:s.face->walks){expect(!walk.empty(),"complete nonempty oriented boundary walk");
                for(std::size_t i=0;i<walk.size();++i){const auto& a=walk[i];const auto& b=walk[(i+1)%walk.size()];auto ea=p.supports()[a.stratum].arc->endpoints,eb=p.supports()[b.stratum].arc->endpoints;
                    expect(ea[a.direction==1?1:0]==eb[b.direction==1?0:1],"boundary walk follows exact endpoints");}}
            for(auto point:s.face->isolated_points)expect(p.strata()[point].dimension==0&&std::find(cell.boundary.begin(),cell.boundary.end(),point)!=cell.boundary.end(),"isolated point has true direct face boundary");}
    }
    for(const auto& event:p.events()){expect(event.branches.size()==event.sectors.size(),"cyclic branches retain all sector occurrences");
        for(const auto& branch:event.branches){auto ends=p.supports()[branch.arc].arc->endpoints;expect(ends[branch.direction==1?0:1]==event.point,"outgoing branch occurrence starts at its point");}}
}
void complete(const v::AlgebraicPartition& p){
    check_structure(p);
    expect(p.consumption().native_calls>0,"actual generic algebraic backend work");
}
v::AlgebraicPartition build(std::vector<std::string> expressions,v::AlgebraicRequest r){auto p=take(v::partition_algebraic(definition(std::move(expressions)),std::move(r)));complete(p);return p;}
v::AlgebraicSelection select(const v::AlgebraicPartition& p,v::StrictSelector selector,std::size_t count){auto s=take(v::select_algebraic(p,std::move(selector)));expect(s.completeness()==v::LineCompleteness::Complete,"complete common selection");
    if(s.components().size()!=count){std::cerr<<"expected="<<count<<" actual="<<s.components().size()<<'\n';for(const auto& cell:p.strata()){std::cerr<<"stratum="<<cell.id<<" dim="<<cell.dimension<<" signs=";for(const auto& q:cell.signs)std::cerr<<int(q.sign)<<',';std::cerr<<'\n';}}
    expect(s.components().size()==count,"analytic strict component count");return s;}
void box_certificates(){
    auto section=[](const v::CheckedDefinition& d,const v::AlgebraicRequest& r){
        v::detail::AnalysisWork work{r.budget,{}};
        return take(v::detail::algebraic_section_with_work(d,r,work));
    };
    auto r=request(2);r.lower={"-0.25","1.5"};r.upper={"0.125","2.125"};
    auto d=definition({"((x-3)^2+y*y-1)*(2+y)","(x*y-3)/(4-x)"});
    auto p=section(d,r);check_structure(p);
    auto native=take(v::partition_algebraic(d,r));complete(native);
    expect(!p.consumption().native_calls&&p.strata().size()==9&&native.strata().size()==9,
        "positive and negative original rational traces certify one rectangle");
    for(const auto& s:p.strata()){
        const auto& expected=native.strata().at(s.id);
        expect(s.signs[0].sign==v::Sign::Positive&&s.signs[1].sign==v::Sign::Negative&&
            s.dimension==expected.dimension&&s.boundary==expected.boundary&&s.cofaces==expected.cofaces&&
            p.supports()[s.id].request_edges==native.supports()[s.id].request_edges,"same ordered incidences as native");
    }
    for(const auto& event:p.events()){
        const auto& ref=native.events().at(event.point);
        for(std::size_t i=0;i<2;++i)expect(event.branches[i].arc==ref.branches[i].arc&&
            event.branches[i].direction==ref.branches[i].direction&&event.sectors[i].face==ref.sectors[i].face,
            "identical oriented corner sectors");
    }
    for(auto x:{"-0.25","0","0.125"})for(auto y:{"1.5","1.75","2.125"}){
        auto q=take(p.query({x,y}));
        expect(q.stratum&&q.stratum==take(native.query({x,y})).stratum,"native query resolves the certified address");
    }
    r=request();r.lower={"-1","-1"};r.upper={"1","1"};
    for(auto f:{"x*x+y*y-2","x*x+y*y-1","x*x+y*y-0.01","(x-y)^2","x+1"}){
        auto cut=section(definition({f}),r);
        expect(cut.consumption().native_calls>0,"tangent, hidden and wall zeros require the exact arrangement");
    }
    auto hole=section(definition({"(x-0.25)/(x-0.25)"}),r);
    expect(hole.completeness()!=v::LineCompleteness::Complete&&hole.diagnostics().at(0).code=="ALGEBRAIC_ORIGINAL_DOMAIN",
        "a cancelled divisor cannot become a pure cell");
    r.maximum_entities=8;
    auto short_box=section(definition({"x+2"}),r);
    expect(short_box.completeness()!=v::LineCompleteness::Complete&&short_box.diagnostics().at(0).code=="ALGEBRAIC_ENTITY_BUDGET",
        "the nine-stratum rectangle still requires nine records");
    for(unsigned mode=0;mode<3;++mode){
        r=request();r.lower={"0","0"};r.upper={mode==0?"1024":"1","1"};
        r.maximum_derived_bits=mode==1?1:8;
        const auto f=definition({mode==2?"2048":"1"});
        auto old=take(v::partition_algebraic(f,r));auto fast=section(f,r);
        expect(old.completeness()!=v::LineCompleteness::Complete&&fast.completeness()==old.completeness()&&
            old.diagnostics().at(0).code=="ALGEBRAIC_DERIVED_BUDGET"&&fast.diagnostics().at(0).code==old.diagnostics().at(0).code,
            "the native bit limit on walls and coefficients also protects later reconstruction");
    }
}
void section_plane_reuse(){
    namespace detail=v::detail;
    const auto source=definition({"x+z-1","(x-3)/(x-3)"});
    auto r=request(2);r.lower={"0","0"};r.upper={".5","1"};
    detail::SectionPlaneProof plane;
    detail::AnalysisWork setup{r.budget,{}};
    const auto first=take(plane.first(source,r,setup));
    check_structure(first.partition);
    expect(first.partition.strata().front().signs[0].sign==v::Sign::Negative,"original rectangle is on the low side");
    const auto compare=[&](const v::CheckedDefinition& d,const v::AlgebraicRequest& box){
        detail::AnalysisWork baseline{box.budget,{}},local{box.budget,{}};
        auto ref=take(detail::algebraic_section_with_work(d,box,baseline));
        auto result=detail::finish_section_box(take(plane.prepare(d,box,local)),local);
        expect(detail::equal_consumption(baseline.used,local.used)&&
               detail::equal_consumption(ref.consumption().work,result.consumption().work)&&
               ref.completeness()==result.completeness()&&ref.consumption().native_calls==result.consumption().native_calls,
               "identical logical proof, closure and native fallback");
        if(!ref.diagnostics().empty()){
            expect(ref.diagnostics()[0].code==result.diagnostics().at(0).code,"same first diagnostic");
        }else{
            check_structure(result);
            expect(ref.strata().size()==result.strata().size()&&ref.zero_layers().size()==result.zero_layers().size(),
                   "independent rectangle topology");
            for(const auto& cell:ref.strata())for(std::size_t j=0;j<cell.signs.size();++j)
                expect(cell.signs[j].sign==result.strata().at(cell.id).signs.at(j).sign,"same signs on every stratum");
        }
        return result;
    };
    auto q=r;q.lower[0]="1.5";q.upper[0]="2";
    const auto high=compare(source,q);
    expect(high.strata().front().signs[0].sign==v::Sign::Positive,"no reuse of the first sign");
    q.lower[0]=".5";
    expect(compare(source,q).consumption().native_calls>0,"new intersection requires the exact kernel");
    q.lower[0]="2";q.upper[0]="3";
    expect(compare(source,q).diagnostics().at(0).code=="ALGEBRAIC_ORIGINAL_DOMAIN","cancelled pole on the far wall");
    q=r;q.planes[0].fixed="2";compare(source,q);
    q=r;q.axes={2,1};q.planes[0].fixed="1";compare(source,q);
    compare(definition({"2-x","y-y"}),r);
    q=r;q.maximum_degree=0;
    expect(compare(source,q).diagnostics().at(0).code=="ALGEBRAIC_DEGREE_BUDGET","changed proof limits");
    q=r;q.maximum_entities=8;
    expect(compare(source,q).diagnostics().at(0).code=="ALGEBRAIC_ENTITY_BUDGET","local entity limit");
    // An unaffordable proof must fail at exactly the original operation.
    for(unsigned i=0;i<3;++i){
        q=r;
        if(i!=1)q.budget.maximum_records=1;
        if(i!=0)q.budget.maximum_nodes=1;
        expect(!compare(source,q).diagnostics().empty(),"tight and competing limits");
    }
}
void corner_contacts() {
    // The squared distance at each corner is exactly 2. Moving the circle
    // inward creates four disjoint caps too narrow to resolve in double.
    auto r = request();
    r.lower = {"-1", "-1"};
    r.upper = {"1", "1"};
    const auto check = [&](const char* expression, std::size_t zero_points, std::size_t caps) {
        const auto p = build({expression}, r);
        std::size_t points = 0;
        for (const auto& cell : p.strata()) {
            if (cell.dimension == 0 && cell.signs.front().sign == v::Sign::Zero) ++points;
        }
        expect(points == zero_points, "exact wall intersection count");
        select(p, atom("p0", v::Sign::Positive), caps);
        select(p, atom("p0", v::Sign::Negative), 1);
    };
    check("x^2+y^2-1.99999999999999999999", 8, 4);
    check("x^2+y^2-2", 4, 0);
    check("x^2+y^2-2.00000000000000000001", 0, 0);
}
void wall_arc_signs(){
    // Two bivariate originals coincide with opposite pairs of walls.
    // The disjoint x and y ranges also catch a transposed free coordinate.
    auto r=request(3);
    r.lower={"1","-4"}; r.upper={"3","-1"};
    auto p=build({"(x-1)*(y+4)","-(x-3)*(y+1)","x*y/(-1-x^2-y^2)"},r);
    std::array<unsigned,4> seen{};
    for(const auto& s:p.supports())if(s.arc){
        expect(s.request_edges.size()==1,"every retained arc lies on exactly one wall");
        const auto edge=s.request_edges.front();
        ++seen.at(static_cast<std::size_t>(edge));
        const bool lower=edge==v::RectangleEdge::FirstLower||edge==v::RectangleEdge::SecondLower;
        const auto& signs=p.strata().at(s.stratum).signs;
        expect(signs[0].sign==(lower?v::Sign::Zero:v::Sign::Positive)&&
               signs[1].sign==(lower?v::Sign::Negative:v::Sign::Zero)&&
               signs[2].sign==v::Sign::Positive,"original signs on vertical and horizontal arcs");
    }
    expect(seen==std::array<unsigned,4>{1,1,1,1},"one exact arc on each wall");
}
void exact_ordinates(){
    // Query by an independent rational point and check the sign stored when
    // the stratum was built, including a non-dyadic horizontal intersection.
    const auto check=[](const v::AlgebraicPartition& p,const char* x,const char* y,
                        int dimension,v::Sign sign){
        const auto q=take(p.query({x,y}));
        expect(q.stratum && q.dimension==dimension && q.signs.at(0).sign==sign &&
               p.strata().at(*q.stratum).signs.at(0).sign==sign,"certified ordinate and original sign");
    };
    auto r=request();
    r.lower={"-1","-1"};r.upper={"1","1"};
    const auto cross=build({"(4*x-1)*(3*y-1)"},r);
    check(cross,"1/4","1/3",0,v::Sign::Zero);
    check(cross,"0","1/3",1,v::Sign::Zero);
    check(cross,"0","0.33333333333333333333",2,v::Sign::Positive);
    check(cross,"0","0.33333333333333333334",2,v::Sign::Negative);
    select(cross,atom("p0",v::Sign::Positive),2);
    select(cross,atom("p0",v::Sign::Negative),2);

    // The geometric carrier is square-free. Its original repeated factor
    // must vanish at exactly 1/3 and stay positive in both open strips.
    const auto repeated=build({"(3*y-1)^2"},r);
    check(repeated,"0","1/3",1,v::Sign::Zero);
    check(repeated,"0","0.33333333333333333333",2,v::Sign::Positive);
    check(repeated,"0","0.33333333333333333334",2,v::Sign::Positive);
    select(repeated,atom("p0",v::Sign::Positive),2);

    // A univariate polynomial can have multiple branches. Conversely a
    // polynomial linear in y may have a slope or intercept depending on x.
    const auto pair=build({"9*y^2-1"},r);
    check(pair,"0","-1/3",1,v::Sign::Zero);
    check(pair,"0","1/3",1,v::Sign::Zero);
    select(pair,atom("p0",v::Sign::Positive),2);
    r.lower={"1","0"};r.upper={"3","2"};
    check(build({"x*y-1"},r),"2","1/2",1,v::Sign::Zero);
    check(build({"3*y-x"},r),"2","2/3",1,v::Sign::Zero);
}
void clipped(){
    corner_contacts();
    auto r=request(2);r.lower={"-1","-1"};r.upper={"1","1"};auto p=build({"x^2+y^2-1","y+1"},r);select(p,atom("p0",v::Sign::Negative),1);select(p,atom("p0",v::Sign::Positive),4);select(p,atom("p1",v::Sign::Positive),1);
    std::size_t zero_bottom=0;for(const auto& s:p.supports())if(s.arc&&std::find(s.request_edges.begin(),s.request_edges.end(),v::RectangleEdge::SecondLower)!=s.request_edges.end())++zero_bottom;
    expect(zero_bottom==2,"coincident request edge split at exact tangency without duplication");
    auto half=request();half.lower={"-1","0"};half.upper={"1","1"};auto semicircle=build({"x^2+y^2-1"},half);
    bool curved=false;for(const auto& s:semicircle.supports())if(s.arc&&semicircle.strata()[s.stratum].signs[0].sign==v::Sign::Zero&&s.request_edges.empty())curved=true;
    expect(curved,"curved arc endpoints on boundary do not make the whole arc a request edge");
}
void budgets(){auto dfn=definition({"x^2+y^2-1"});for(auto type:{0,1,2,3}){auto r=request();if(type==0)r.budget.maximum_nodes=0;if(type==1)r.budget.maximum_records=0;if(type==2)r.maximum_entities=4;if(type==3)r.maximum_degree=1;
        auto p=take(v::partition_algebraic(dfn,r));expect(p.completeness()==v::LineCompleteness::Partial&&!p.diagnostics().empty(),"bounded construction retains explicit partial status");expect(p.consumption().work.nodes<=r.budget.maximum_nodes&&p.consumption().work.records<=r.budget.maximum_records,"actual hard limits retained");}
    auto r=request();r.planes.push_back({{"same"},{"f0"},"0.00","second role"});auto p=build({"x^2+y^2-1"},r);expect(p.consumption().plane_analyses==1&&p.consumption().plane_cache_hits==1,"equivalent original binding reuses proof but preserves roles");
    auto q=take(p.query({"0","0"}));expect(q.signs.size()==2,"cached source has both trace signs");
    auto other=build({"x^2+y^2-1"},r);auto selected=select(p,atom("p0",v::Sign::Positive),1);expect(!v::area_support(other,selected,0),"foreign immutable owner rejected");
    auto normal=take(p.query({"0","0"}));
    for(auto cap:{std::size_t(0),std::size_t(1),normal.consumption.nodes-1,normal.consumption.nodes,normal.consumption.nodes+1}){
        v::AnalysisBudget budget;budget.maximum_nodes=cap;auto q=take(p.query({"0","0"},budget));
        expect(q.consumption.nodes<=cap&&q.native_calls<=q.consumption.nodes,"query hard limit retains native and project work");
        expect((q.state==v::StratifiedPointState::InteriorStratum)==(cap>=normal.consumption.nodes),"query exact critical node budget");
        if(cap<normal.consumption.nodes)expect(!q.diagnostics.empty(),"failed reconstruction retains original reason");
    }
    auto again=take(p.query({"0","0"}));expect(again.stratum==normal.stratum&&again.native_calls==normal.native_calls&&again.consumption.nodes==normal.consumption.nodes,"repeated independent reconstruction has stable identity and cost");
    for(auto invalid:{"1/0","1/2/3","1.0/2"})expect(!p.query({invalid,"0"}),"invalid exact query is a precondition failure");
    std::size_t point=0;while(p.strata()[point].dimension!=0)++point;v::AnalysisBudget none;none.maximum_nodes=0;
    auto location=take(p.locate_point(point,"1e-20",none));expect(!location.target_reached&&location.lower[0].empty()&&location.lower[1].empty()&&location.upper[0].empty()&&location.upper[1].empty()&&!location.diagnostics.empty(),"unavailable position has no default fabricated coordinates");
}
}
int main(int argc,char** argv){try{const std::string name=argc>1?argv[1]:"";
    if (name == "clipped") {box_certificates();section_plane_reuse();wall_arc_signs();exact_ordinates();clipped();}
    else if (name == "budgets") budgets();
    else throw std::runtime_error("expected clipped or budgets");
    std::cout<<name<<" checks="<<checks.load()<<" passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 12:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-18 11:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-18 11:20 +0800 | Kunpeng Zhong | edit (Codex-assisted)
