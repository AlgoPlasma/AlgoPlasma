// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "convex_charts.hpp"
#include "mother_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
Result<FragmentPointQuery> volume_query(const MotherVolumeAddress&,const Point&,AnalysisWork&);
Result<FiniteFaceQuery> face_query(const FiniteFaceSupportRef&,const MotherFaceAddress&,const Point&,AnalysisWork&);
Result<PiecewiseFeatureQuery> feature_query(const MotherFeatureAddress&,const Point&,AnalysisWork&);
Result<FiniteOriginalNormalQuery> patch_normals(const FiniteFaceSupportRef&,const MotherFaceAddress&,
                const Point&,const NormalQueryRequest&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 18:05 +0800 | Kunpeng Zhong | create (Codex-assisted)
