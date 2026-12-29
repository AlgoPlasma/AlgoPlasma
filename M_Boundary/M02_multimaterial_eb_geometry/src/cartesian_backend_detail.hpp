// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "area_support_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
/// A child may return a Partial/Unresolved value after consuming its allowance.
/// Propagate its environment/parent failure before any successful-output fee.
inline void cartesian_propagate_failure(const AnalysisWork& work,const std::vector<Diagnostic>& diagnostics) {
    rethrow_numeric_environment_failure(diagnostics);
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
}
/// Dispatch existing owning backends with the caller's parent AnalysisWork.
/// This adapter creates neither a new ledger nor a geometric proof.
template<class Context,class Function>
auto with_cartesian_backend(const Context& c,AreaBackend backend,Function&& function) {
    switch(backend) {
    case AreaBackend::Product: if(c.product)return function(*c.product);break;
    case AreaBackend::Affine: if(c.affine)return function(*c.affine);break;
    case AreaBackend::Algebraic: if(c.algebraic)return function(*c.algebraic);break;
    case AreaBackend::Ordinary: break;
    }
    fail("CARTESIAN_BACKEND_OWNER","accepted stratified backend must own its actual partition","cartesian backend");
}
template<class Context>
Result<StratifiedSelection> cartesian_select(const Context& c,AreaBackend backend,StrictSelector selector,AnalysisWork& work) {
    return with_cartesian_backend(c,backend,[&](const auto& p){return select_with_work(p,std::move(selector),work);});
}
template<class Context>
Result<PlanarAreaSupport> cartesian_area(const Context& c,AreaBackend backend,const StratifiedSelection& selected,std::size_t component,AnalysisWork& work) {
    return with_cartesian_backend(c,backend,[&](const auto& p){return area_with_work(p,selected,component,work);});
}
inline StratifiedPointQuery cartesian_query(const ProductPartition& p,const std::array<std::string,2>& point,AnalysisWork& work){return product_query(*ProductAccess::owned(p),point,work);}
inline StratifiedPointQuery cartesian_query(const AffinePartition& p,const std::array<std::string,2>& point,AnalysisWork& work){return affine_query(*AffineAccess::owned(p),point,work);}
inline StratifiedPointQuery cartesian_query(const AlgebraicPartition& p,const std::array<std::string,2>& point,AnalysisWork& work){return algebraic_query(*AlgebraicAccess::owned(p),point,work);}
template<class Partition>
bool cartesian_endpoint_zero(const Partition& p,const TraceKey& role,const SourceId& source,const std::string& fixed) {
    for(const auto& zero:p.zero_layers())if(zero.trace==role)
        for(const auto& plane:p.planes())if(plane.spec.key==zero.trace&&plane.spec.source==source&&plane.spec.role==(role.value=="cell_min"?"source minimum endpoint":"source maximum endpoint")&&same_coordinate(plane.spec.fixed,fixed))return true;
    return false;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
