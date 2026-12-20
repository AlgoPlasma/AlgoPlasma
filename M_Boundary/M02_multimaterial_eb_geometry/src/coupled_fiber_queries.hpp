// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "coupled_fiber_geometry.hpp"
#include "curve_view_detail.hpp"

namespace algoplasma::geometry::implicit::detail {

Result<FragmentPointQuery> fiber_volume_query(const MotherVolumeAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<FiniteFaceQuery> fiber_face_query(const FiniteFaceSupportRef&,const MotherFaceAddress&,
    const geometry_internal::P3&,AnalysisWork&);
Result<FiniteSourceQuery> fiber_source_query(const CoupledFiberGeometry&,const SourceSupportRef&,
    const geometry_internal::P3&,AnalysisWork&);
Result<FiniteOriginalNormalQuery> fiber_original_normals(const FiniteFaceSupportRef&,const MotherFaceAddress&,
    const geometry_internal::P3&,const NormalQueryRequest&,int sigma,AnalysisWork&);
Result<PiecewiseFeatureQuery> fiber_feature_query(const MotherFeatureAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<BoundaryPosition> fiber_vertex_position(const MotherFeatureAddress&,const std::string&,AnalysisWork&);
void fiber_build_curve_view(CurveViewData&,const MotherFeatureAddress&,AnalysisWork&);
void fiber_chart_location(CurveChartLocation&,const MotherFeatureAddress&,std::size_t,const std::string*,
    ChartEnd,const std::string&,AnalysisWork&);

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 18:25 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 18:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
