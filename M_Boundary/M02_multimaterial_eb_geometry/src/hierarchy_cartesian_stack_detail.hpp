// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "hierarchy_ml_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

struct CartesianMLHierarchyData {
    using OriginalWindows=std::variant<std::monostate,ImplicitTopologySnapshot,std::vector<ImplicitTopologySnapshot>>;
    std::vector<HierarchyLevel> levels;
    std::vector<OriginalWindows> original;
    std::vector<MLInterfacePiece> pieces;
    std::vector<std::array<CartesianMLOriginalFaceUse,2>> endpoints;
    std::vector<std::vector<CartesianMLIntermediateSource>> intermediate;
    AnalysisConsumption used;
};

struct WindowFace {
    const ImplicitFaceRecord* face;
    const ImplicitIncidenceRecord* use;
    const ImplicitFragmentRecord* body;
    CellKey physical;
};
using WindowEnd=std::map<std::size_t,WindowFace>;

using CartesianMLCoarseFaceGroups=std::map<std::size_t,std::vector<std::size_t>>;
using CartesianMLCutRows=std::map<std::size_t,std::size_t>;

void collect_cartesian_ml_donors(const WindowFace&,std::vector<MLInterfaceDonor>&,geometry_internal::Work&);
ImplicitFaceDirection cartesian_ml_direction(const MLInterfacePiece&,unsigned axis);
std::array<HierarchyFaceSideRecord,2> cartesian_ml_sides(const MLInterfacePiece&,
    const HierarchyFragmentAddress&,const HierarchyFragmentAddress&);
std::vector<HierarchyFragmentId> append_cartesian_ml_direct(HierarchyLevelData&,const HierarchyLevelData&,
    const CartesianGrid3&,geometry_internal::Work&);
void finalize_cartesian_ml_coarse_faces(CartesianMLHierarchyData&,HierarchyLevelData&,
    const CartesianMLCoarseFaceGroups&,unsigned axis,geometry_internal::Work&);
CartesianMLHierarchy publish_cartesian_ml_levels(std::shared_ptr<CartesianMLHierarchyData>,
    std::vector<CartesianMLParentDraft>&,const MaterialTopologyLimits&,const AnalysisConsumption&,geometry_internal::Work&);
CartesianMLHierarchy publish_cartesian_ml_nested_blocks(const CheckedDefinition&,const CartesianMLStackPlan&,
    const std::vector<CartesianMLCoverageView>&,const MaterialTopologyOptions&,const AnalysisConsumption&,geometry_internal::Work&);

}

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | create (Codex-assisted)
