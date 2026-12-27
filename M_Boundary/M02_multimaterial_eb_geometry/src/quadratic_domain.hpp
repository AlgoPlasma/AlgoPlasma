// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit::detail {
struct AnalysisWork;
struct QuadraticDomain;
namespace quad {struct Quadratic;}

// One exact source description shared by the cell records. Only G.T can
// bind a complete connected opening to all pieces of the stated sign.
std::shared_ptr<const QuadraticDomain> certify_quadratic_domain(
    const CheckedDefinition&,const SourceId&,AnalysisWork&);
std::shared_ptr<const QuadraticDomain> certify_quadratic_domain(
    const CheckedDefinition&,const SourceId&,AnalysisWork&,const CartesianFaceAssembly*,bool affine_carrier=false);
bool definite_quadratic(const QuadraticDomain&);
struct QuadraticPatch {
    const quad::Quadratic* form{};
    std::array<std::string,3> lower,upper;
    std::array<std::optional<std::string>,3> stationary;
    int axis=3;
    bool positive=false;
};
std::optional<QuadraticPatch> quadratic_patch(const GeometricFaceRef&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 18:22 +0800 | Kunpeng Zhong | create (Codex-assisted)
