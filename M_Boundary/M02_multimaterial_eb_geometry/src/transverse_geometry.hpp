// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "transverse_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
enum class TransverseCarrierKind { GridLine, OriginalRootOnPlane, SourceIntersection };
struct TransverseCarrier {
    TransverseCarrierKind kind=TransverseCarrierKind::GridLine;
    std::optional<std::size_t> source;
    std::array<std::optional<std::string>,3> fixed;
    std::string key;
};
std::size_t transverse_copy_cost(const AlgebraicPointSupport&,geometry_internal::Work&);
std::size_t transverse_copy_cost(const JointArcSupport&,geometry_internal::Work&);
int transverse_local_axis(const std::array<int,2>&,int);
AlgebraicRootAddress transverse_rational_root(const geometry_internal::Q&,geometry_internal::Work&);
JointArcSupport transverse_native_arc(const TransverseContext&,const TransverseNativeAddress&,geometry_internal::Work&);
AlgebraicPointSupport transverse_projected_point(const TransverseContext&,const TransverseNativeAddress&,AnalysisWork&,geometry_internal::Work&);
std::optional<AlgebraicRootAddress> transverse_coordinate(const TransverseContext&,const TransverseNativeAddress&,int,AnalysisWork&,geometry_internal::Work&);
int transverse_compare_points(const TransverseContext&,const TransverseNativeAddress&,const TransverseNativeAddress&,AnalysisWork&,geometry_internal::Work&);
TransverseCarrier transverse_carrier(const TransverseContext&,std::size_t,std::size_t,geometry_internal::Work&);
std::optional<AlgebraicPointSupport> transverse_point_on_arc(const TransverseContext&,const TransverseNativeAddress&,const TransverseNativeAddress&,AnalysisWork&,geometry_internal::Work&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
