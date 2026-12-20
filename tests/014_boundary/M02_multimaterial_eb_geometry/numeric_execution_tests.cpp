// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_topology_detail.hpp"
#include "numeric_execution.hpp"
#include "cylindrical_grid_detail.hpp"
#include "cylindrical_ml_detail.hpp"
#include <mpfr.h>
#include <atomic>
#include <cfenv>
#include <cstring>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <xmmintrin.h>

// Linker wrappers belong only to this test executable. They can fail after a
// real state change, exercising constructor rollback without production hooks.
thread_local int environment_fault=0;
thread_local unsigned environment_skip=0;
thread_local unsigned environment_saves=0;
extern "C" int __real_fegetenv(fenv_t*);
extern "C" int __real_feholdexcept(fenv_t*);
extern "C" int __real_fesetround(int);
extern "C" int __real_fegetround();
extern "C" int __wrap_fegetenv(fenv_t* env) {
    ++environment_saves;
    if(environment_fault==1) {
        if(environment_skip) --environment_skip;
        else {environment_fault=0;return -1;}
    }
    return __real_fegetenv(env);
}
extern "C" int __wrap_feholdexcept(fenv_t* env) {
    int result=__real_feholdexcept(env);
    if(environment_fault==2) {environment_fault=0;return -1;}
    return result;
}
extern "C" int __wrap_fesetround(int mode) {
    if(environment_fault==3) {environment_fault=0;__real_fesetround(FE_DOWNWARD);return -1;}
    return __real_fesetround(mode);
}
extern "C" int __wrap_fegetround() {
    if(environment_fault==4) {environment_fault=0;return FE_TOWARDZERO;}
    return __real_fegetround();
}
namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
namespace {
std::atomic<std::size_t> checks{0};
void expect(bool value,const std::string& message) {
    ++checks;if(!value) throw std::runtime_error(message);
}
template<class T>T take(g::Result<T> result) {
    if(!result) throw std::runtime_error(result.diagnostics.front().code);
    return std::move(*result.value);
}
std::uint16_t cw() {std::uint16_t v;asm volatile("fnstcw %0":"=m"(v));return v;}
void cw(std::uint16_t v) {asm volatile("fldcw %0"::"m"(v):"memory");}
std::uint16_t sw() {std::uint16_t v;asm volatile("fnstsw %0":"=am"(v));return v;}
struct State {std::uint16_t control,flags;unsigned sse;int mode,exceptions;};
State state() {return {cw(),static_cast<std::uint16_t>(sw()&0x3f),_mm_getcsr(),std::fegetround(),std::fetestexcept(FE_ALL_EXCEPT)};}
bool same(const State& a,const State& b) {
    return a.control==b.control && a.flags==b.flags && a.sse==b.sse && a.mode==b.mode && a.exceptions==b.exceptions;
}
void standard() {std::fesetenv(FE_DFL_ENV);std::fesetround(FE_UPWARD);}
unsigned sse_mask() {
    alignas(16) unsigned char image[512]{};
    asm volatile("fxsave %0":"=m"(image));
    unsigned mask;std::memcpy(&mask,image+28,sizeof(mask));return mask?mask:0xffbf;
}
State preset(int mode,int precision=0x0300) {
    standard();std::fesetround(mode);
    cw(static_cast<std::uint16_t>((cw()&~0x0300)|precision));
    auto csr=_mm_getcsr()|0x8000u;
    if(sse_mask()&0x0040) csr|=0x0040; // DAZ is optional in the architecture.
    _mm_setcsr(csr);
    std::feraiseexcept(FE_INVALID|FE_DIVBYZERO);
    return state();
}
template<class F>auto under(int mode,F&& operation) {
    auto before=preset(mode);
    auto result=[&] {
        try {return operation();}
        catch(...) {
            auto after=state();standard();
            expect(same(before,after),"exception path restores full semantic environment");
            throw;
        }
    }();
    auto after=state();standard();
    expect(same(before,after),"caller masks, flags, x87 precision, MXCSR and rounding restored");
    return result;
}
v::Input input(const std::string& expression) {
    v::Input in;in.functions={{{"f"},expression}};in.materials={{"minus"},{"plus"}};
    in.rules={{{"n"},{"minus"},"f<0"},{{"p"},{"plus"},"f>0"}};return in;
}
v::CheckedDefinition definition(const std::string& expression) {return take(v::check(input(expression)));}
v::LineRequest line_request() {return {{{"f"}},{0,{"0","0","0"},"0","1"},{}};}
v::ImplicitTopologyRequest graph_request() {
    v::ImplicitTopologyRequest r;r.version="numeric-context";
    auto& f=r.boundary.preparation.faces;f.source={"f"};f.geometry_version="geometry";
    f.grid.id="grid";f.grid.version="v1";f.grid.layer={2,3};
    for(auto& edges:f.grid.edges)edges={"-1","1"};
    f.budget.maximum_traces=4096;f.budget.maximum_nodes=1048576;
    f.budget.maximum_evaluations=524288;f.budget.maximum_records=2097152;
    f.budget.maximum_comparisons=1048576;f.budget.maximum_location_calls=131072;
    return r;
}

void roots() {
    for(int mode:{FE_TONEAREST,FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO}) {
        for(const std::string expression:{"x*x-0.5","exp(x)-2"}) {
            auto c=definition(expression);auto request=line_request();
            auto source=take(under(mode,[&]{return v::restrict_source(c,{"f"},request.binding);}));
            expect(source.route()!=v::SupportRoute::Unsupported,"unchanged restricted route");
            auto line=take(under(mode,[&]{return v::partition_line(c,request);}));
            expect(line.completeness()==v::LineCompleteness::Complete && line.roots().size()==1,"complete original root");
            const auto& root=line.roots().front().support;
            auto narrow=take(under(mode,[&]{return root.locate("1e-12",128);}));
            expect(narrow.target_reached && root.uniqueness_scope().certified,"original unique root precision reached");
            mpfr_t x;mpfr_init2(x,768);mpfr_set_ui(x,2,MPFR_RNDN);
            if(expression=="exp(x)-2")mpfr_log(x,x,MPFR_RNDN);
            else {mpfr_set_d(x,0.5,MPFR_RNDN);mpfr_sqrt(x,x,MPFR_RNDN);}
            expect(mpfr_cmp_d(x,narrow.enclosure.lower)>=0 && mpfr_cmp_d(x,narrow.enclosure.upper)<=0,"independent original-root enclosure");mpfr_clear(x);
            if(expression=="exp(x)-2") {
                auto binary_limit=take(under(mode,[&]{return root.locate("1e-60",128);}));
                mpfr_init2(x,768);mpfr_set_ui(x,2,MPFR_RNDN);mpfr_log(x,x,MPFR_RNDN);
                expect(mpfr_cmp_d(x,binary_limit.enclosure.lower)>=0 && mpfr_cmp_d(x,binary_limit.enclosure.upper)<=0,"interval Newton retains reliable bound at binary64 stagnation");mpfr_clear(x);
            }
            auto coarse=take(under(mode,[&]{return root.locate("1",0);}));expect(coarse.target_reached,"zero-step existing scope may suffice");
            expect(!under(mode,[&]{return root.locate("0");}),"invalid root width keeps rejection");
            auto limited=take(under(mode,[&]{return root.locate("1e-60",0);}));expect(!limited.target_reached,"zero-step narrow request remains unresolved");
            expect(take(under(mode,[&]{return v::compare_roots(root,root,0);}))==v::RootOrder::Equal,"direct comparison identity");
            auto again=take(under(mode,[&]{return v::partition_line(c,request);}));
            auto order=take(under(mode,[&]{return v::compare_roots(root,again.roots().front().support,128);}));
            expect(order==v::RootOrder::Equal || expression=="exp(x)-2","separate exact supports compare without environment dependence");
            auto invalid=request.binding;invalid.axis=4;
            expect(!under(mode,[&]{return v::restrict_source(c,{"f"},invalid);}),"invalid restricted binding rejected");
        }
        // The unsimplified source is zero at 0, but its interval expression
        // contains the nondegenerate cancellation [a,b]-[a,b]. This proves
        // the first locator step takes m-v/d, rather than sign bisection.
        auto newton_definition=definition("z+sin(z)+0.1-0.1");
        auto newton_request=line_request();newton_request.binding.axis=2;
        newton_request.binding.lower="-1";newton_request.binding.upper="1";
        auto newton_line=take(under(mode,[&]{return v::partition_line(newton_definition,newton_request);}));
        if(newton_line.completeness()!=v::LineCompleteness::Complete || newton_line.roots().size()!=1)
            for(const auto& diagnostic:newton_line.diagnostics())std::cerr<<diagnostic.code<<' '<<diagnostic.message<<'\n';
        expect(newton_line.completeness()==v::LineCompleteness::Complete && newton_line.roots().size()==1,"Newton original complete root fixture");
        const auto& support=newton_line.roots().front().support;const auto& data=d::SupportAccess::get(support);
        expect(data.rational.empty() && data.coefficients.empty() && data.bracket.lower==-1 && data.bracket.upper==1,"first general midpoint is provably original zero");
        auto w=take(v::prepare(newton_definition)).make_workspace();
        auto midpoint=take(under(mode,[&]{return w.evaluate({"f"},v::binary_point({0,0,0}));}));
        auto derivative=take(under(mode,[&]{return w.evaluate({"f"},{{{0,0},{0,0},{-1,1}}});}));
        expect(midpoint.domain==v::Domain::Valid && midpoint.sign==v::Sign::Unresolved && midpoint.value && midpoint.value->lower<0 && midpoint.value->upper>0,"strictly straddling midpoint excludes all sign-update branches");
        expect(derivative.smoothness==v::Smoothness::Smooth && derivative.derivative && (*derivative.derivative)[2].lower>0,"whole original bracket derivative strictly positive");
        auto contracted=take(under(mode,[&]{return support.locate("1e-12",1);}));
        expect(contracted.steps==1 && contracted.evaluations==2 && contracted.target_reached && contracted.enclosure.lower<=0 && contracted.enclosure.upper>=0,"one actual interval Newton step contracts around the exact original root");
    }
}

void failures() {
    auto checked=definition("z");auto prepared=take(v::prepare(checked));auto workspace=prepared.make_workspace();
    auto request=graph_request();auto graph=take(v::build_implicit_topology(checked,request));expect(graph.snapshot.has_value(),"setup graph for independent failure entries");
    auto partition=take(v::partition_line(definition("x*x-0.5"),line_request()));auto root=partition.roots().front().support;
    for(int fault:{1,2,3,4}) {
        auto fail_call=[&](auto&& operation) {
            auto before=preset(FE_DOWNWARD);environment_fault=fault;
            auto result=operation();auto after=state();int remaining=environment_fault;environment_fault=0;standard();
            expect(remaining==0,"failure wrapper actually reached");expect(same(before,after),"mid-construction failure rolled back complete caller state");
            return result;
        };
        auto bad=fail_call([&]{return v::check(input("z"));});expect(!bad && bad.diagnostics.front().code.find("NUMERIC_ENVIRONMENT_")==0,"G.I returns setup diagnostic");
        expect(!fail_call([&]{return v::prepare(checked);}),"prepare catches setup failure");
        expect(!fail_call([&]{return v::decimal_bounds("0.1");}),"decimal catches setup failure");
        expect(!fail_call([&]{return v::decimal_point({"0","0","0"});}),"point catches setup failure");
        expect(!fail_call([&]{return v::decimal_box({"0","0","0"},{"1","1","1"});}),"box catches setup failure");
        expect(!fail_call([&]{return workspace.evaluate({"f"},v::binary_point({0,0,0}));}),"evaluate catches setup failure");
        expect(!fail_call([&]{return workspace.query(v::binary_point({0,0,0}));}),"query catches setup failure");
        expect(!fail_call([&]{return v::restrict_source(checked,{"f"},line_request().binding);}),"restriction catches setup failure");
        expect(!fail_call([&]{return v::partition_line(checked,line_request());}),"line catches setup failure");
        expect(!fail_call([&]{return root.locate("1e-6");}),"root locator catches setup failure");
        expect(!fail_call([&]{return v::compare_roots(root,root);}),"root comparison catches setup failure");
        auto outcome=take(fail_call([&]{return v::build_implicit_topology(checked,request);}));
        expect(!outcome.snapshot && !outcome.failures.empty() && outcome.consumption.records==0,"top-level Outcome reports setup failure without publishing");
        auto complex=take(fail_call([&]{return v::build_boundary_complex(checked,request.boundary);}));expect(!complex.complex && !complex.failures.empty(),"II catches scope setup failure");
        auto original=take(fail_call([&]{return v::prepare_cartesian_boundaries(checked,request.boundary.preparation);}));expect(!original.preparation && !original.failures.empty(),"I catches scope setup failure");
        auto faces=fail_call([&]{return v::assemble_cartesian_faces(checked,request.boundary.preparation.faces);});expect(!faces && faces.diagnostics.front().code.find("NUMERIC_ENVIRONMENT_")==0,"face assembly preserves its existing Result failure boundary");
        auto components=take(fail_call([&]{v::MaterialComponentsRequest r;r.material={"minus"};return graph.snapshot->material_components(r);}));expect(!components.result && !components.failures.empty(),"component query catches scope setup failure");
        const auto& fragment=graph.snapshot->fragments().front();
        auto volume=take(fail_call([&]{return fragment.volume.query({v::Coordinates::XYZ,{"0","0","0"}});}));expect(!volume.diagnostics.empty(),"fragment facade catches scope setup failure");
        const auto& boundary=*graph.snapshot->boundary_complex();
        expect(!fail_call([&]{return boundary.vertices().front().locate("1e-6");}),"point position catches scope setup failure");
        auto curve=take(fail_call([&]{return boundary.curves().front().query("0","1e-6");}));
        expect(curve.state==v::BoundaryCurveState::Unresolved && !curve.position && !curve.diagnostics.empty(),"curve position retains unresolved diagnostic on setup failure");
        expect(!fail_call([&]{return boundary.face_uses().front().pieces.front().query("0","1e-6");}),"restriction catches scope setup failure");
        auto sources=take(fail_call([&]{return v::rule_sources(checked);}));expect(!sources.complete && !sources.diagnostics.empty(),"rule source inspection catches scope setup failure");
        bool scalar_checked=false;
        for(const auto& analysis:boundary.preparation().analyses()) if(!analysis.partition().roots().empty()) {
            auto scalar=d::actual_root(analysis,0);
            auto located=take(fail_call([&]{return scalar.locate("1e-6");}));
            expect(!located.diagnostics.empty(),"scalar location catches setup failure and retains original coarse evidence");scalar_checked=true;break;
        }
        expect(scalar_checked,"scalar setup-failure control reached actual original root");
        d::AnalysisWork parent{{},{}};parent.used.records=5;d::AnalysisWork child{{},{}};
        {d::AnalysisScope outer(parent);environment_fault=fault;bool caught=false;
            try {d::AnalysisScope inner(child);}catch(const d::Failure&){caught=true;}
            expect(caught && environment_fault==0,"nested guard setup failure is observable");d::charge_record();}
        expect(parent.used.records==6 && child.used.records==0,"failed child constructor never changes TLS parent binding");
    }
}

template<class T>T require_result(g::Result<T> result) {
    if(!result) {
        const auto& diagnostic=result.diagnostics.front();
        d::fail(diagnostic.code,diagnostic.message,diagnostic.location);
    }
    return std::move(*result.value);
}
template<class F>void propagation_sites(const std::string& name,F&& operation) {
    auto invoke=[&](d::AnalysisWork& work) {
        if constexpr(std::is_invocable_v<F,d::AnalysisWork&>)operation(work);
        else operation();
    };
    standard();unsigned count=0;
    {d::AnalysisWork baseline{{},{}};d::AnalysisScope scope(baseline);environment_saves=0;invoke(baseline);count=environment_saves;}
    expect(count>0,"propagation control has actual numerical guards: "+name);
    std::set<unsigned> sites;
    for(unsigned i=1;i<=std::min(16u,count);++i)sites.insert(i);
    for(unsigned i=count>8?count-7:1;i<=count;++i)sites.insert(i);
    for(int mode:{FE_TONEAREST,FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO})for(auto site:sites) {
        d::AnalysisWork work{{},{}};work.used.nodes=3;work.used.evaluations=5;
        work.used.records=7;work.used.refinement_steps=11;work.used.location_calls=13;work.used.comparisons=17;
        auto caller=preset(mode);
        bool caught=false;g::Diagnostic diagnostic;
        {
            // Private kernels inherit the execution environment from their
            // real AnalysisScope caller; do not overwrite that environment.
            d::AnalysisScope parent(work);
            environment_saves=0;environment_skip=site-1;environment_fault=1;
            try {invoke(work);}catch(const d::Failure& failure){caught=true;diagnostic=failure.diagnostic;}
        }
        auto restored=state();auto calls=environment_saves;int remaining=environment_fault;
        environment_fault=0;environment_skip=0;standard();
        expect(remaining==0,"selected failure site actually injected: "+name);
        expect(caught && diagnostic.code=="NUMERIC_ENVIRONMENT_SAVE" &&
            diagnostic.message=="cannot save caller floating-point environment" && diagnostic.location=="numeric execution",
            "original environment code/message/location survives: "+name+" site "+std::to_string(site)+" actual="+diagnostic.code+"|"+diagnostic.message+"|"+diagnostic.location);
        expect(calls==site,"first environment failure stops unrelated numerical calls: "+name);
        expect(same(caller,restored),"delayed failure restores complete caller state: "+name);
        expect(work.used.nodes>=3 && work.used.evaluations>=5 && work.used.records>=7 &&
            work.used.refinement_steps>=11 && work.used.location_calls>=13 && work.used.comparisons>=17,
            "failure never resets the nonzero parent ledger prefix: "+name);
        if(name=="direct locator" && site>=2)
            expect(work.used.location_calls==14 && work.used.refinement_steps>=12,
                "locator and entered refinement charges are retained on inner failure");
        if(name=="direct locator" && site>=7)
            expect(work.used.evaluations>=6,"actual attempted evaluation charge is not refunded");
    }
    std::cout<<name<<" guard_inventory="<<count<<" tested_sites="<<sites.size()<<'\n';
}
void propagation() {
    // The cropped window cannot prove this tilted cap. A numerical failure
    // must propagate before the caller considers a full-host height proof.
    auto cap=input("z-.5-(x+y)/4");
    cap.surfaces={{{"wall"},{"f"},g::MaterialId{"minus"},g::MaterialId{"plus"}}};
    const auto slope=take(v::check(cap));
    const d::CylindricalGridRequest host{"tilted cap","host",{2,0},{"0",".5","1"},{"0",".5625"},4};
    v::MaterialTopologyOptions options;
    options.version="window";options.geometry_version="original";
    propagation_sites("cylindrical end window",[&](d::AnalysisWork& work){
        try{(void)d::publish_cylindrical_ml_window(slope,host,options,work);}
        catch(const d::Failure& failure){
            if(failure.diagnostic.code=="CYLINDRICAL_ML_AXIAL_SUPPORT")return;
            throw;
        }
        throw std::runtime_error("a cropped tilted cap unexpectedly succeeded");
    });
    auto request=line_request();request.binding.axis=2;request.binding.lower="-1";request.binding.upper="1";
    auto left=definition("z+sin(z)-0.1"),right=definition("z+sin(z)+0.1");
    auto a=take(v::partition_line(left,request)).roots().front().support;
    auto b=take(v::partition_line(right,request)).roots().front().support;
    propagation_sites("direct locator",[&]{require_result(a.locate("1/1000000000000",128));});
    propagation_sites("distinct general comparison",[&]{require_result(v::compare_roots(a,b,8));});
    propagation_sites("general line",[&]{auto result=require_result(v::partition_line(left,request));expect(result.completeness()==v::LineCompleteness::Complete,"normal general line complete");});
    auto source=d::SupportAccess::source(*d::SupportAccess::get(a).source);
    propagation_sites("original point sign",[&]{v::LineConsumption used{3,5,11};d::sign_at(source,"0",used,32768);});
    propagation_sites("original root witness",[&]{v::LineConsumption used{3,5,11};auto result=d::witness(&b,&a,request.binding,request.budget,used);expect(result.has_value(),"normal original witness exists");});
    auto polynomial=definition("(z*z-0.5)*(z-0.25)");
    auto exact=take(v::restrict_source(polynomial,{"f"},request.binding));
    propagation_sites("known source isolation",[&]{v::LineConsumption used{3,5,11};auto result=d::isolate_known(exact,used);expect(result.unresolved.empty() && result.roots.size()==3,"normal exact source isolation complete");});
    propagation_sites("exact line identity",[&]{auto result=require_result(v::partition_line(polynomial,request));expect(result.completeness()==v::LineCompleteness::Complete,"normal exact line complete");});
    v::CellRequest cell_request;cell_request.source={"f"};cell_request.lower={"0","0","0"};cell_request.upper={"1","1","1"};cell_request.preferred_axis=2;
    auto cell=take(v::partition_cartesian_cell(definition("z-x-y"),cell_request));
    expect(cell.completeness()==v::LineCompleteness::Complete && !cell.root_surfaces().empty(),"accepted affine support consumer fixture");
    auto surface=cell.root_surfaces().front().support;auto area=surface.projection();
    propagation_sites("area witness retry",[&](d::AnalysisWork& work){
        v::AreaWitnessBudget budget;budget.work=work.budget;
        auto result=require_result(d::witness_with_work(area,budget,work));
        if(std::any_of(result.diagnostics.begin(),result.diagnostics.end(),d::is_numeric_environment_failure))expect(!result.certified,"environment failure cannot certify or retry a witness");
        d::rethrow_numeric_environment_failure(result.diagnostics);expect(result.certified,"normal finite decimal area witness");
    });
    propagation_sites("cell closure consumer",[&](d::AnalysisWork& work){
        auto result=require_result(d::cell_query_with_work(*d::CellAccess::owned(surface),{"0.2","0.2","0.2"},work));
        if(std::any_of(result.diagnostics.begin(),result.diagnostics.end(),d::is_numeric_environment_failure))expect(result.state==v::CellPointState::Unresolved,"environment failure cannot certify point membership");
        d::rethrow_numeric_environment_failure(result.diagnostics);
    });
    propagation_sites("surface endpoint consumer",[&](d::AnalysisWork& work){
        auto result=require_result(d::cell_locate_with_work(surface,{"0.2","0.2"},"1e-12",work));
        if(std::any_of(result.diagnostics.begin(),result.diagnostics.end(),d::is_numeric_environment_failure))expect(result.state==v::CellRootState::Unresolved,"environment failure cannot certify a surface location");
        d::rethrow_numeric_environment_failure(result.diagnostics);
    });
    auto complex_request=graph_request().boundary;auto& grid=complex_request.preparation.faces.grid;
    grid.edges={std::vector<std::string>{"0","2"},{"0","1"},{"-2","0","2"}};
    auto complex_out=take(v::build_boundary_complex(definition("z-sin(3*x)"),complex_request));
    expect(complex_out.complex.has_value(),"accepted original scalar consumer fixture");
    std::optional<v::ScalarRootRef> scalar;
    for(const auto& analysis:complex_out.complex->preparation().analyses())if(analysis.binding().axis==2)
        for(std::size_t index=0;index<analysis.partition().roots().size();++index) {
            auto candidate=d::actual_root(analysis,index);const auto& data=d::SupportAccess::get(candidate.support());
            if(data.rational.empty() && data.coefficients.empty())scalar=candidate;
        }
    expect(scalar.has_value(),"consumer fixture retains a real general ScalarRootRef");
    propagation_sites("scalar location consumer",[&](d::AnalysisWork& work){
        const auto& input=*d::ComplexAccess::get(complex_out.complex->curves().front()).input;
        d::RootEquivalence roots(input.comparisons,work,4096);
        auto result=roots.locate(*scalar,"1e-30");expect(result.has_value(),"normal scalar retains reliable enclosure");
        d::rethrow_numeric_environment_failure(result->diagnostics);
    });
    std::vector<g::Diagnostic> ordinary{{"LINE_EVALUATION_BUDGET","ordinary limit","test"},{"ROOT_PRECISION_UNRESOLVED","ordinary precision","test"}};
    d::rethrow_numeric_environment_failure(ordinary);
    expect(!d::is_numeric_environment_failure(ordinary.front()),"non-environment diagnostic categories retain their existing fallback semantics");
}

}
int main(int argc,char** argv) {
    fenv_t saved;std::fegetenv(&saved);
    try {
        standard();
        const std::string name = argc==2 ? argv[1] : "";
        if (name=="failures") failures();
        else if (name=="propagation") propagation();
        else throw std::runtime_error("unknown numeric test");
        std::fesetenv(&saved);std::cout<<name<<" checks="<<checks.load()<<" passed\n";return 0;
    }catch(const std::exception& e){environment_fault=0;std::fesetenv(&saved);std::cerr<<e.what()<<'\n';return 1;}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:31 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
