// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_connectivity_detail.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail {
// The lower corner in the common exact refinement. A tile spans one
// interval along its two tangents and a single knot on its normal axis.
struct RectilinearTile {
    LocalIndex corner;
    unsigned axis;
    int direction;
};
struct RectilinearGeometry {
    std::array<std::vector<std::string>,3> knots;
    std::vector<SourceId> sources;
    std::vector<RectilinearTile> tiles;
    struct Brick {LocalIndex corner;std::size_t fragment;};
    std::map<std::size_t,std::vector<Brick>> cuts;
};
bool try_rectilinear_connectivity(const CheckedDefinition&,const std::vector<SourceId>&,
    const MaterialTopologyRequest&,ConnectivityData&,AnalysisWork&);
struct ConnectivityLocation;
void locate_rectilinear(ConnectivityLocation&);
}

// 2026-12-26 17:00 +0800 | Kunpeng Zhong | create (Codex-assisted)
