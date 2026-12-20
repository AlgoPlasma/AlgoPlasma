// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "finite_geometry_detail.hpp"
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit::detail {
struct Prepared;
class SingleSourceMaterialQuota;

// On this exact closed XYZ box, F = |h| times the stored signed plane.
// These coefficients describe the geometry and its direction, never the
// original scalar value or the magnitude of its derivative.
struct SignedFactorPlane {
    CheckedDefinition definition;
    SourceId source;
    std::array<std::string,3> lower,upper;
    std::array<std::string,4> plane;
    std::size_t root,multiplier;
    int multiplier_sign;
    std::shared_ptr<const Prepared> prepared;
};

std::optional<SignedFactorPlane> prove_signed_factor_plane(const CheckedDefinition&,const SourceId&,
    const std::array<std::string,3>&,const std::array<std::string,3>&,AnalysisWork&);
std::optional<Sign> signed_factor_plane_sign(const SignedFactorPlane&,const geometry_internal::P3&,
    geometry_internal::Work&,bool* on_scope_boundary=nullptr);
Result<FiniteSourceQuery> signed_factor_source_with_work(const SignedFactorPlane&,const geometry_internal::P3&,AnalysisWork&);
inline void forget_signed_factor_carrier(BoundaryPosition& position){
    position.joint.reset();
    position.original_roots={};position.dynamic_roots={};position.bindings={};position.locations={};
}

std::optional<Result<ImplicitTopologyOutcome>> try_signed_factor_topology_with_work(const CheckedDefinition&,
    const ImplicitTopologyRequest&,const MaterialTopologyRequest*,BoundaryComplexOutcome&,AnalysisWork&,
    const AnalysisConsumption&,SingleSourceMaterialQuota*);
Result<ImplicitTopologyOutcome> signed_factor_carrier_topology_with_work(const CheckedDefinition&,
    ImplicitTopologyRequest,AnalysisWork&,SingleSourceMaterialQuota*);
}
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)
