// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "material_connectivity_detail.hpp"
#include "separable_partition.hpp"

namespace algoplasma::geometry::implicit::detail {
struct ConnectivityLocation;
namespace height {
using geometry_internal::Q;
using geometry_internal::Work;
using geometry_internal::P3;

// In a permutation (x,y,z), F = scale*(z-H), H = P(x)+B(x)y or
// c + dx + ey + a cos(pi*(kx+phase)). All coefficients are exact, including the phase.
struct Law {
    int x,y,z;
    Q scale;
    std::array<Q,4> p{};
    std::array<Q,2> b{};
    convex::Profiles profile{};
    const std::optional<convex::Harmonic>& wave()const{return profile.wave[x];}
    int compare(const Q& u,const Q& v,const Q& level,Work&)const;
};

// A trim retains a separated, monotone edge/level event or a rational
// grid knot. Orientation is the sign of dH/dx on its isolating interval.
struct Trim {
    Q low,high;
    std::size_t edge=0,level=0;
    int orientation=0;
    long double offset=0; // uniquely rounded distance from column origin
};
struct Run {
    std::size_t first,last; // inclusive range of open slabs
    unsigned side;          // 0 below the graph, 1 above, 2 on the EB
};
enum class Bound { Lower,Upper,Bottom,Top,Graph };
struct Tile {
    std::size_t slab;
    Bound lower,upper;
};
struct Opening {
    Run range;
    std::vector<Tile> tiles;
    std::vector<std::array<Bound,2>> polygon; // affine end wall in (y,z)
};
struct Atlas {
    SourceId source;
    Law law;
    std::array<std::vector<Q>,3> edges;
    std::vector<std::vector<Trim>> cuts;
    std::map<std::size_t,std::vector<Run>> bodies;
    std::map<SectionFaceKey,std::vector<Opening>> faces;
};
struct Snapshot {
    Atlas mesh;
    struct Binding {LocalIndex cell;int axis;std::size_t local;};
    std::map<const void*,Binding> rows;
};
std::shared_ptr<const Snapshot> snapshot(const CheckedDefinition&,const SourceId&,const CartesianFaceAssembly&,AnalysisWork&);
const Snapshot::Binding* binding(const GeometricFaceRef&,const Atlas*&);
bool assemble(const CheckedDefinition&,const SourceId&,const MaterialTopologyRequest&,
              ConnectivityData&,AnalysisWork&);
void locate(ConnectivityLocation&);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
