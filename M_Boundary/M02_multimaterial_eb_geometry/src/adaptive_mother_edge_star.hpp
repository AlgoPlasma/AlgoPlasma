// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "adaptive_mother_faces.hpp"

namespace algoplasma::geometry::implicit::detail {
void adaptive_mother_edge_stars(const AdaptiveLeafFacesOutcome&,const AdaptiveCurveOutcome&,
                                AdaptiveMotherFacesOutcome&,const MotherTopologyLimits&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
