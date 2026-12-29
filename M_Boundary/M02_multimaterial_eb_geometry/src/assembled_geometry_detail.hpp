// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/assembled_geometry.hpp>
#include "shared_geometry_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct AssemblyContext {
    // Value tables own only original/downstream contexts. Facades point here;
    // no entry stores a facade to this context or a Snapshot/builder reference.
    std::vector<AssembledFeatureRecord> features;
    std::vector<AssembledOccurrence> occurrences;
    std::vector<std::vector<std::size_t>> feature_occurrences;
};
struct AssembledGeometryAccess {
    static AssembledFeatureSupportRef feature(std::shared_ptr<const AssemblyContext> p,std::size_t n){return AssembledFeatureSupportRef(std::move(p),n);}
    static AssembledOccurrenceRef occurrence(std::shared_ptr<const AssemblyContext> p,std::size_t n){return AssembledOccurrenceRef(std::move(p),n);}
    static const AssemblyContext& get(const AssembledFeatureSupportRef& p){return *p.owner_;}
    static std::shared_ptr<const AssemblyContext> owner(const AssembledFeatureSupportRef& p){return p.owner_;}
};
namespace assembled_geometry_internal {
Result<PiecewiseFeatureQuery> query_with_work(const AssembledFeatureSupportRef&,const geometry_internal::P3&,AnalysisWork&);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
