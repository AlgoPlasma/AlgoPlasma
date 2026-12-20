// SPDX-License-Identifier: GPL-3.0-only
#include "algebraic_context.hpp"
#include "analysis_budget_detail.hpp"
#include "shared_analysis_budget.hpp"
#include "implicit_detail.hpp"
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <new>
#include <optional>
#include <stdexcept>
#include <thread>
#include <vector>
namespace g=algoplasma::geometry;
namespace d=g::implicit::detail;
using Context=d::AlgebraicContext;
using K=Context::Kernel;
using Z=CORE::BigInt;
using P1=CGAL::Polynomial<Z>;
using P2=Context::Traits::Polynomial_2;
using Curve=K::Curve_analysis_2;
using Pair=K::Curve_pair_analysis_2;
namespace {
thread_local bool forbid_new=false;
thread_local std::size_t allocation_calls=0;
std::atomic<std::size_t> checks{0};
__attribute__((noinline)) void* allocate(std::size_t n) {
    if(forbid_new)std::abort();
    ++allocation_calls;
    if(auto* p=std::malloc(n?n:1))return p;
    throw std::bad_alloc{};
}
void expect(bool value,const char* text) {++checks;if(!value)throw std::runtime_error(text);}
void empty() {const auto n=d::NativeAnalysisLifetime::live_keepers();expect(n.curves==0&&n.pairs==0,"every typed keeper ends with its kernel workspace");}
struct Shapes {
    P2 x{P1(Z(0),Z(1))},y{P1(Z(0)),P1(Z(1))},one{P1(Z(1))};
    P2 circle=x*x+y*y-one;
};
void curve_query(Context& context,const Curve& curve,const P2& polynomial,const K::Bound& q) {
    const auto& line=curve.status_line_at_exact_x(K::Algebraic_real_1(q));
    expect(line.number_of_events()>0,"a real status line has exact curve points");
    for(int i=0;i<line.number_of_events();++i)
        expect(context.kernel().is_zero_at_2_object()(polynomial,line.algebraic_real_2(i)),"status points retain the original defining polynomial");
}
void pair_queries(Pair& pair) {
    const auto n=pair.number_of_status_lines_with_event();
    expect(n==2,"circle and horizontal axis have two critical/intersection event abscissae");
    for(int i=0;i<n;++i)expect(pair.status_line_at_event(i).number_of_events()==1,"CPA event has the one actual shared point");
    expect(pair.status_line_of_interval(1).number_of_events()==3,"CPA middle interval retains circle's two branches and the axis");
}

void eviction() {
    d::NumericExecutionScope numeric;
    {Context c;Shapes s;using Cache=std::remove_reference_t<decltype(c.kernel().curve_cache_2())>;Cache cache(&c.kernel(),0);
     auto retained=cache(s.circle);curve_query(c,retained,s.circle,K::Bound(1)/3);
     const auto status_id=retained.status_line_at_exact_x(K::Algebraic_real_1(K::Bound(1)/3)).id();
     (void)cache(s.y);expect(cache.size()==1,"real zero-limit LRU evicts its previous entry");
     expect(!cache.find(s.circle).second,"actual original curve is absent from the LRU");
     expect(retained.status_line_at_exact_x(K::Algebraic_real_1(K::Bound(1)/3)).id()==status_id,"evicted live owner keeps its exact status until workspace teardown");}
    empty();
}

void teardown() {
    d::NumericExecutionScope numeric;d::CoreKernelScope restore;
    CORE::get_static_defRelPrec()=CORE::extLong(79);CORE::get_static_defBFdivRelPrec()=CORE::extLong(61);
    d::AnalysisWork w;d::AnalysisScope paid(w);std::optional<Context> c;c.emplace();
    {Shapes s;auto a=c->kernel().construct_curve_2_object()(s.circle);auto b=c->kernel().construct_curve_2_object()(s.y);
     auto pair=c->kernel().construct_curve_pair_2_object()(a,b);pair_queries(pair);}
    const auto used=w.used;const auto allocations=allocation_calls;
    forbid_new=true;c.reset();forbid_new=false;
    expect(allocation_calls==allocations,"native cycle teardown performed no global allocation");
    expect(d::equal_consumption(used,w.used),"teardown did not charge the parent ledger");
    expect(CORE::get_static_defRelPrec()==CORE::extLong(79)&&CORE::get_static_defBFdivRelPrec()==CORE::extLong(61),"both independent CORE precisions restored");empty();
}

}
void* operator new(std::size_t n){return allocate(n);}
void* operator new[](std::size_t n){return allocate(n);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
int main() try {
    eviction();
    teardown();
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
