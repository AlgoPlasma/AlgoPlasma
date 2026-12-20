// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/active_material_interface_index.hpp>

namespace algoplasma::geometry::implicit::detail {
struct AnalysisWork;

using CylindricalActiveMaterialSide=implicit::CylindricalActiveMaterialSide;
using CylindricalActiveMaterialFace=implicit::CylindricalActiveMaterialFace;
using CylindricalActiveMaterialFaces=CylindricalActiveMaterialInterfaceIndex;

Result<CylindricalActiveMaterialFaces> index_cylindrical_active_material_faces(
    const CylindricalMLHierarchy&,const AnalysisBudget& = {});
Result<CylindricalActiveMaterialFaces> index_cylindrical_active_material_faces_with_work(
    const CylindricalMLHierarchy&,AnalysisWork&);
}

// 2026-12-04 23:39 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 23:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
