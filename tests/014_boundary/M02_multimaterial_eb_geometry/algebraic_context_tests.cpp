// SPDX-License-Identifier: GPL-3.0-only
#include "algebraic_context.hpp"
#include "numeric_execution.hpp"
#include "parallel_tasks.hpp"
#include <algoplasma/geometry/line_partition.hpp>
#include <algoplasma/geometry/implicit_topology.hpp>
#include <CGAL/Algebraic_kernel_d/Shear_controller.h>
#include <array>
#include <atomic>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <vector>
namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
using Context=d::AlgebraicContext;
using Z=CORE::BigInt;
using P1=CGAL::Polynomial<Z>;
using P2=Context::Traits::Polynomial_2;
using K=Context::Kernel;
static_assert(!std::is_copy_constructible_v<Context> && !std::is_move_constructible_v<Context>);
static_assert(!std::is_copy_assignable_v<Context> && !std::is_move_assignable_v<Context>);
static_assert(std::is_nothrow_swappable_v<Context::CKvA>);
namespace {
struct ControlledExit final : std::exception {};
std::atomic<std::size_t> checks{0};
void expect(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result){
    if(!result){for(const auto& e:result.diagnostics)std::cerr<<e.code<<' '<<e.message<<'\n';throw std::runtime_error("geometry operation failed");}
    return std::move(*result.value);
}

void arrangement(Context& context,const std::vector<P2>& curves,std::size_t vertices,std::size_t edges,std::size_t faces,std::size_t isolated){
    Context::Arrangement result(&context.traits());
    for(const auto& p:curves){auto curve=context.traits().construct_curve_2_object()(p);expect(curve.kernel()==&context.kernel(),"native curve retains the stable local kernel address");CGAL::insert(result,curve);}
    std::size_t actual=0;for(auto p=result.vertices_begin();p!=result.vertices_end();++p)actual+=p->is_isolated();
    expect(result.is_valid(),"real algebraic arrangement is valid");
    expect(result.number_of_vertices()==vertices&&result.number_of_edges()==edges&&result.number_of_faces()==faces&&actual==isolated,"library zero-set incidence agrees with the analytic case");
}

void stream_test(){
    d::NumericExecutionScope numeric;
    auto& stream=CGAL::get_default_random();
    const auto caller=stream;
    {
        Context outer;
        expect(stream==CGAL::Random(1u),"fresh root isolation stream");
        (void)stream.get_int(0,37);
        const auto advanced=stream;
        try {
            Context inner;
            expect(stream==CGAL::Random(1u),"nested workspace starts independently");
            (void)stream.get_int(0,13);
            throw ControlledExit{};
        } catch(const ControlledExit&) {}
        expect(stream==advanced,"exception restores the advanced parent stream");
    }
    expect(stream==caller,"normal exit restores the caller stream");
}

void shear_test(){
    d::NumericExecutionScope numeric;Context context;auto& kernel=context.kernel();
    const P2 x(P1(Z(0),Z(1))),y(P1(Z(0)),P1(Z(1))),one(P1(Z(1))),circle=x*x+y*y-one;
    auto original=kernel.construct_curve_2_object()(circle);auto sheared=original.shear_primitive_part(Z(1));
    auto direct=kernel.construct_curve_2_object()((x+y)*(x+y)+y*y-one);
    expect(sheared.kernel()==&kernel&&sheared.number_of_status_lines_with_event()==2,"public shear constructs a valid bound kernel and two events");
    for(int i=0;i<2;++i){auto event=sheared.status_line_at_event(i);auto branches=event.number_of_incident_branches(0);
        expect(kernel.is_zero_at_1_object()(P1(Z(-2),Z(0),Z(1)),event.x()),"sheared unit-circle critical x is an exact sqrt(2) root");
        expect(event.number_of_events()==1&&!event.covers_line()&&branches.first==(i?2:0)&&branches.second==(i?0:2),"exact event has the expected left and right branches");}
    auto cached=sheared.status_line_of_interval(1);const K::Bound zero(0),half=K::Bound(1)/K::Bound(2);
    const auto q=cached.x()==K::Algebraic_real_1(zero)?half:zero;auto status=sheared.status_line_at_exact_x(q);auto control=direct.status_line_at_exact_x(q);
    expect(cached.x()!=K::Algebraic_real_1(q)&&!status.is_event()&&status.number_of_events()==2&&control.number_of_events()==2,"a different rational query exercises fresh status-line construction");
    const P2 transformed=(x+y)*(x+y)+y*y-one;
    for(int i=0;i<2;++i)expect(kernel.is_zero_at_2_object()(transformed,status.algebraic_real_2(i)),"fresh shear points lie on the actual transformed polynomial");
    auto line=kernel.construct_curve_2_object()(x-y);
    auto forward=kernel.construct_curve_pair_2_object()(original,line);
    auto reverse=kernel.construct_curve_pair_2_object()(line,original);
    expect(forward.id()==reverse.id(),"opposite input orders reuse the same native curve pair");
    expect(forward.curve_analysis(false).polynomial_2()<forward.curve_analysis(true).polynomial_2(),
        "exact polynomials determine the evaluation order");
    for(int i=0;i<2;++i){bool rejected=false;try{(void)line.shear_primitive_part(Z(1));}catch(const CGAL::internal::Non_generic_position_exception&){rejected=true;}expect(rejected,"bad s=1 is consistently rejected without corrupting the curve");}
    auto recovered=line.shear_primitive_part(Z(2));auto sample=recovered.status_line_at_exact_x(half);
    expect(recovered.kernel()==&kernel&&sample.number_of_events()==1&&kernel.is_zero_at_2_object()(x+y,sample.algebraic_real_2(0)),"s=2 recovers the exact x+y line after rejected shears");
    std::vector<std::pair<K::Algebraic_real_2,K::Multiplicity_type>> roots;
    kernel.solve_2_object()(x-y*y,y*y-one,std::back_inserter(roots));unsigned negative=0,positive=0;
    for(const auto& entry:roots){expect(kernel.is_zero_at_2_object()(x-one,entry.first),"same-x intersections have exact x=1");negative+=kernel.is_zero_at_2_object()(y+one,entry.first);positive+=kernel.is_zero_at_2_object()(y-one,entry.first);}
    expect(roots.size()==2&&negative==1&&positive==1,"curve-pair analysis retains both exact intersections (1,+/-1)");
}
void batch_test(){
    using State=v::FaceTaskState;
    auto run=d::run_cell_batches(11,4,[](std::size_t i,std::size_t){return i!=5;});
    for(std::size_t i=0;i<11;++i)
        expect(run.states.at(i)==(i>=8?State::NotStarted:i==5?State::Failed:State::Succeeded),
            "a soft failure finishes its batch without visiting the next one");
    d::ParallelTaskOptions options;
    int launches=0;
    options.start_thread=[&](std::function<void()> fn){
        if(++launches==2)throw std::runtime_error("injected launch failure");
        return std::thread(std::move(fn));
    };
    auto aborted=d::run_cell_batches(11,4,[](auto,auto){return true;},nullptr,options);
    expect(aborted.launch_error&&aborted.actual_workers==1,"partial launch releases waiting workers");
    for(auto state:aborted.states)expect(state==State::NotStarted,"a failed launch never starts a cell");

    // Both original cells belong to one batch, even when the first one
    // already requires the section fallback. Account for the actual work.
    v::Input in;
    in.functions={{{"F"},"max(z-.5,y-.5+(x-.5)^2/4)"}};
    in.materials={{"negative"},{"positive"}};
    in.rules={{{"negative"},{"negative"},"F<0"},{{"positive"},{"positive"},"F>0"}};
    const auto def=take(v::check(std::move(in)));
    v::MaterialTopologyRequest req;
    req.grid.id="face";req.grid.version="1";req.geometry_version="1";req.version="1";
    req.grid.edges={{{"0","1"},{"0","1"},{"0",".5","1"}}};
    req.worker_count=4;
    // Give the reference run room for the section proof. The next two
    // runs use its measured cost and one less, not this initial allowance.
    req.budget.maximum_records=1u<<18;
    auto first=take(v::build_material_topology(def,req));
    expect(first.snapshot&&first.snapshot->fragments().size()==3&&first.execution_report
        &&first.execution_report->cell_stage().started_tasks==2
        &&first.execution_report->cell_stage().failed_tasks==2&&first.consumption.records>0,
        "the complete batch supplies a three-body graph");
    req.budget.maximum_records=first.consumption.records;
    auto exact=take(v::build_material_topology(def,req));
    expect(exact.snapshot&&exact.snapshot->signature()==first.snapshot->signature()
        &&exact.consumption.records==req.budget.maximum_records,"stable record boundary on retry");
    --req.budget.maximum_records;
    auto shortfall=take(v::build_material_topology(def,req));
    expect(!shortfall.snapshot&&!shortfall.failures.empty()&&!shortfall.failures.front().diagnostics.empty()
        &&shortfall.failures.front().diagnostics.front().code=="ANALYSIS_RECORD_BUDGET",
        "one missing record refuses the entire graph");
}
void tight_budget_test(std::size_t workers){
    // A 2x2x2 patch of the torus straddles the inner wall. With unscoped
    // isolation, identical requests used to alternate between two budgets.
    v::Input in;
    in.functions={{{"f"},"(((x)-1/2)^2+((y)-1/2)^2+((z)-1/2)^2+(9/32)^2-(7/64)^2)^2"
                          "-4*(9/32)^2*(((x)-1/2)^2+((y)-1/2)^2)"}};
    in.materials={{"neg"},{"pos"}};
    in.rules={{{"inside"},{"neg"},"f<0"},{{"outside"},{"pos"},"f>0"}};
    in.surfaces={{{"wall"},{"f"},g::MaterialId{"neg"},g::MaterialId{"pos"}}};
    const auto def=take(v::check(std::move(in)));
    v::MaterialTopologyRequest request;
    request.grid.id="f5-b-hole";
    request.grid.first_cell={3,-5,11};
    for(auto& edges:request.grid.edges)edges={"0.25","0.375","0.5"};
    request.grid.version="grid";
    request.geometry_version="geometry";
    request.version="formal";
    auto& b=request.budget;
    b.maximum_records=200000000;b.maximum_evaluations=10000000;b.maximum_comparisons=50000000;
    b.maximum_location_calls=1000000;b.maximum_traces=262144;b.line.maximum_refinement_steps=256;
    auto build=[&](std::size_t limit){
        b.maximum_nodes=limit;
        const auto before=CGAL::get_default_random();
        auto out=take(v::build_material_topology(def,request));
        expect(before==CGAL::get_default_random(),"topology preserves caller state on success and refusal");
        expect(out.execution_report&&out.execution_report->cell_stage().actual_workers==request.worker_count,
            "all requested workers entered the physical-cell stage");
        return out;
    };
    const auto work=[](const v::AnalysisConsumption& u){
        return std::array<std::size_t,8>{u.nodes,u.evaluations,u.records,u.comparisons,
            u.location_calls,u.refinement_steps,u.line_analyses,u.cache_hits};
    };
    const auto reference=build(200000000);
    const auto used=reference.consumption.nodes;
    expect(reference.snapshot&&used>0,"torus reference publishes a graph");
    const auto& graph=*reference.snapshot;
    expect(graph.cells().size()==8&&graph.fragments().size()==12&&graph.faces().size()==53
        &&graph.incidences().size()==73,"torus material volumes and finite face inventory");
    request.worker_count=workers;
    // The execution report accounts for the requested worker slots. Compare
    // every counter within a configuration and the geometry across counts.
    const auto expected=workers==1?reference.consumption:build(200000000).consumption;
    expect(expected.nodes==used,"physical cell scheduling cannot select different geometry work");
    auto check=[&](std::size_t limit){
        const auto out=build(limit);
        if(limit>=used){
            expect(out.snapshot&&work(out.consumption)==work(expected)
                &&out.snapshot->identity_key()==reference.snapshot->identity_key()
                &&out.snapshot->signature()==reference.snapshot->signature(),"exact budget reproduces the complete graph and work");
        }else{
            expect(!out.snapshot&&out.consumption.nodes==limit&&out.boundary_failure,
                "insufficient nodes close without publishing a partial graph");
            expect(!out.failures.empty()&&!out.failures.front().diagnostics.empty()
                &&out.failures.front().diagnostics.front().code=="ANALYSIS_NODE_BUDGET",
                "first cause identifies the exhausted node budget");
        }
        return work(out.consumption);
    };
    const auto tight=check(312480);
    const auto saved=CGAL::get_default_random();
    CGAL::get_default_random()=CGAL::Random(314159u);
    if(workers==1)shear_test();
    const auto shortfall=check(used-1);
    check(used);
    if(workers>1)expect(check(used-1)==shortfall,"parallel refusal reproduces all counters");
    expect(check(312480)==tight,"same work after unrelated curves, failed requests and a caller seed change");
    CGAL::get_default_random()=saved;
    std::cout<<"torus nodes="<<used<<" workers="<<workers<<'\n';
}

v::CheckedDefinition definition(){v::Input input;input.functions={{{"f"},"x^2-2"}};input.materials={{"m"}};input.rules={{{"r"},{"m"},"f<0"}};return take(v::check(input));}
void mixed(std::size_t workers){
    // All worker counts execute the same eight translated circles and 1D
    // requests. Output slots contain only plain project strings, never handles.
    constexpr std::size_t tasks=8;std::vector<std::string> enclosures(tasks);
    auto run=d::run_parallel_tasks(tasks,workers,[&](std::size_t index,std::size_t){
        stream_test();
        d::NumericExecutionScope numeric;
        auto dfn=definition();v::LineRequest request;request.sources={{"f"}};request.binding.axis=0;request.binding.lower="0";request.binding.upper="2";
        {
        Context context;
        const P2 x(P1(Z(0),Z(1))),y(P1(Z(0)),P1(Z(1))),one(P1(Z(1))),offset(P1(Z(static_cast<int>(index))));
        const P2 circle=(x-offset)*(x-offset)+y*y-one;auto retained=context.traits().construct_curve_2_object()(circle);
        arrangement(context,{circle},2,2,2,0);
        auto line=take(v::partition_line(dfn,request));expect(line.roots().size()==1,"nested original 1D polynomial route has one sqrt(2) root");
        auto position=take(line.roots()[0].support.locate("1e-25"));expect(position.target_reached,"original 1D locator runs under the same recursive gateway");
        {Context inner;arrangement(inner,{x*x+y*y-one},2,2,2,0);}
        auto status=retained.status_line_at_exact_x(K::Bound(static_cast<int>(index)));
        expect(retained.kernel()==&context.kernel()&&status.number_of_events()==2,"mixed 1D/2D work restores each worker's retained lazy curve");
        for(int i=0;i<2;++i)expect(context.kernel().is_zero_at_2_object()(circle,status.algebraic_real_2(i)),"each worker keeps its own exact curve support");
        enclosures[index]=position.lower+","+position.upper;
        }
        // This 1D call is outside any local 2D context, so it also exercises
        // the shared gateway while another worker can be doing native 2D work.
        auto standalone=take(v::partition_line(dfn,request));auto position=take(standalone.roots().at(0).support.locate("1e-25"));
        expect(position.target_reached&&position.lower+","+position.upper==enclosures[index],"standalone and nested original 1D routes agree during mixed worker execution");
        return true;
    });
    if(run.launch_error)std::rethrow_exception(run.launch_error);
    for(auto error:run.errors)if(error)std::rethrow_exception(error);
    expect(run.actual_workers==workers,"every requested real worker entered mixed kernel work");
    for(auto n:run.worker_tasks)expect(n>0,"every worker actually owned at least one native task");
    for(const auto& box:enclosures)expect(!box.empty()&&box==enclosures.front(),"fixed 1D requests have identical exact enclosures across independent mixed tasks");
    std::cout<<"workers="<<run.actual_workers<<" mixed_tasks="<<tasks<<" root_enclosure="<<enclosures.front()<<'\n';
}
}
int main() try {
    shear_test();
    mixed(4);
    batch_test();
    tight_budget_test(4);
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 16:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 16:40 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 22:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:09 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:31 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
