// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "coupled_fiber_topology.hpp"
#include <tuple>

namespace algoplasma::geometry::implicit::detail {

/// A host knot's local ordinal. The analytic root follows all fixed knots.
using FiberLevel = std::size_t;

struct FiberVertex {
    std::size_t stratum;
    FiberLevel level;
    bool operator==(const FiberVertex& other)const noexcept{
        return std::tie(stratum,level)==std::tie(other.stratum,other.level);
    }
    bool operator<(const FiberVertex& other)const noexcept{
        return std::tie(stratum,level)<std::tie(other.stratum,other.level);
    }
};

struct FiberEdge {
    std::size_t stratum;
    std::array<FiberLevel,2> levels;
    /// A lifted projected arc has one level. A fiber at a projected point has two.
    bool projected()const noexcept{return levels[0]==levels[1];}
    bool operator==(const FiberEdge& other)const noexcept{
        return std::tie(stratum,levels)==std::tie(other.stratum,other.levels);
    }
    bool operator<(const FiberEdge& other)const noexcept{
        return std::tie(stratum,levels)<std::tie(other.stratum,other.levels);
    }
};

struct DirectedFiberEdge { FiberEdge edge; int direction; };
struct CoupledFiberCurve {
    std::vector<DirectedFiberEdge> spans;
    std::array<std::size_t,2> vertices; ///< Physical endpoints in traversal order.
};
struct CoupledFiberCurveUse {
    std::size_t curve;
    int direction;
};
struct CoupledFiberGeometry {
    CoupledFiberTopology topology;
    std::vector<FiberVertex> vertices;
    std::vector<CoupledFiberCurve> curves;
    std::vector<std::vector<CoupledFiberCurveUse>> cycles; ///< One physical boundary cycle per face.
    bool increasing;
    std::vector<FiberLevel> root_at_stratum; ///< Canonical finite root level at each projected stratum.

    FiberLevel root_level()const noexcept{return topology.mosaic.root_knots.size();}
};

std::array<FiberLevel,2> coupled_body_interval(const CoupledFiberGeometry&,const CoupledFiberBody&,std::size_t stratum);
std::array<FiberVertex,2> coupled_edge_ends(const CoupledFiberGeometry&,const FiberEdge&);
Result<CoupledFiberGeometry> build_coupled_fiber_geometry_with_work(CoupledFiberTopology,
    const MaterialTopologyLimits&,AnalysisWork&);

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 18:18 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 21:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
