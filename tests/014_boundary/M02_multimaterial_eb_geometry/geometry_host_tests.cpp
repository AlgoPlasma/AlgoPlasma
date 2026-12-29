// SPDX-License-Identifier: GPL-3.0-only
#include "moment_cases.hpp"
#include <cfenv>
#include <cstdlib>
#include <cstdio>
#include <exception>
#include <future>
#include <xmmintrin.h>

namespace {
using namespace moment_cases;
struct Control {
    unsigned short x87;
    unsigned sse;
    int mode;
};
Control current(){
    unsigned short word;
    asm volatile("fnstcw %0":"=m"(word));
    return {word,_mm_getcsr()&~0x3fu,std::fegetround()};
}
bool same(Control a,Control b){
    return a.x87==b.x87 && a.sse==b.sse && a.mode==b.mode;
}
Control host;
void at_shutdown(){
    if(!same(current(),host))std::_Exit(6);
}
// Installed before ordinary C++ static initializers. The second process
// supplies a host policy that an unconditional reset would also corrupt.
__attribute__((constructor(201))) void before_dependencies(){
    if(std::getenv("M02_TEST_DOWNWARD")&&std::fesetround(FE_DOWNWARD))std::_Exit(4);
    host=current();
    if(std::atexit(at_shutdown))std::_Exit(5);
}

void consumer(){
    const auto initial=current();
    const auto region=definition("z-.25");
    auto exhausted=cube();
    exhausted.budget.maximum_records=0;
    expect(!build_material_topology(region,exhausted,ConnectivityOnly{})&&same(initial,current()),
           "topology rejection changed host controls");
    const auto graph=take(build_material_topology(region,cube(),ConnectivityOnly{}));
    expect(same(initial,current()),"topology changed host controls");
    const auto bank=take(prepare_moments(graph));
    const auto cell=graph.fragments_at({0,0,0});
    near(take(take(bank.volume(cell[0].address)).at({}))+
         take(take(bank.volume(cell[1].address)).at({})),1.);
    expect(same(initial,current()),"moment read changed host controls");
    MomentRequest short_request;
    short_request.maximum_points=0;
    expect(!prepare_moments(graph,short_request)&&same(initial,current()),
           "rejection changed host controls");
}
} // namespace

int main() try {
    const auto start=current();
    std::printf("host before x87=%x mxcsr=%x, main x87=%x mxcsr=%x\n",
                unsigned(host.x87),host.sse,unsigned(start.x87),start.sse);
    std::fflush(stdout);
    expect(same(host,start),"dependency initialization changed host controls");
    std::promise<void> start_work;
    auto ready=start_work.get_future();
    auto worker=std::async(std::launch::async,[&]{
        expect(same(host,current()),"worker inherited altered rounding");
        expect(std::fesetround(FE_TOWARDZERO)==0,"worker initialization");
        ready.wait();
        consumer();
    });
    start_work.set_value();
    consumer();
    worker.get();
    expect(same(host,current()),"worker affected main thread");
    expect(std::fesetround(FE_TOWARDZERO)==0,"shutdown policy");
    host=current();
    return 0;
}catch(const std::exception& e){
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}

// 2026-12-27 14:06 +0800 | Kunpeng Zhong | create (Codex-assisted)
