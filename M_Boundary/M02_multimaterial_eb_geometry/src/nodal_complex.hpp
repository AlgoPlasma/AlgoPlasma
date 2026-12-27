// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_connectivity_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct ConnectivityLocation;
namespace nodal {
using Point=geometry_internal::P3;
using Number=geometry_internal::Q;
using Triangle=std::array<std::size_t,3>;
using Permutation=std::array<unsigned,3>;
inline constexpr std::array<Permutation,6> order{{
    {0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}}};
inline constexpr unsigned absent=8;
struct Simplex {
    std::array<unsigned,2> body{absent,absent};
    // One oriented coplanar triangle separates the two closed halves.
    std::size_t plane=0;
};
using Split=std::array<Simplex,6>;
inline Point difference(const Point& a,const Point& b){
    return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};
}
inline Point cross(const Point& a,const Point& b){
    return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}
inline Number dot(const Point& a,const Point& b){
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}
}

// Only finite, oriented supports survive assembly. The input values can
// change immediately after the call, including for the next physical step.
struct NodalComplex {
    SourceId source;
    std::string geometry_version,version;
    std::vector<nodal::Point> vertices;
    std::vector<nodal::Triangle> triangles;
    // Mesh-independent positions are only compared by common grid edge.
    std::vector<signed char> signs;
    std::vector<std::pair<std::array<std::size_t,2>,std::size_t>> cuts;
    std::map<std::size_t,nodal::Split> split;
    nodal::Point area_vector(std::size_t i)const{
        const auto& t=triangles.at(i);
        const auto& a=vertices.at(t[0]);
        return nodal::cross(nodal::difference(vertices.at(t[1]),a),nodal::difference(vertices.at(t[2]),a));
    }
};
void locate_nodal(ConnectivityLocation&);
namespace integration {
struct Surface;
Surface nodal_surface(const NodalComplex&,const SectionFace&);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
