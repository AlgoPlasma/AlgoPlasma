// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/material_connectivity.hpp>
#include <functional>
#include <stdexcept>

namespace algoplasma::geometry::implicit {struct AlgebraicRootAddress;}
namespace algoplasma::geometry::implicit::detail {struct MomentWork;}
namespace algoplasma::geometry::implicit::detail::integration {
struct CompactAccess {
    static const ConnectivityData& data(const MaterialConnectivity& graph){return *graph.data_;}
};
using Real=long double;
using Vec=std::array<Real,3>;
struct MissingSupport : std::runtime_error {using std::runtime_error::runtime_error;};
Real number(const std::string&); // Exact rational spelling or decimal, converted for integration.
Real abscissa(const AlgebraicRootAddress&);
struct Metric {
    Vec x;       // Physical XYZ
    Vec normal;  // Oriented area density against the two unit parameters, in XYZ.
};
struct Chart {
    std::function<Metric(Real,Real)> map; // [0,1]^2, original bounded branch only
    bool polynomial=false; // affine/bilinear position and affine area density of fixed direction
    int weight=1; // signed decomposition (e.g. inner ring), multiplies scalar and vector
    Vec origin{}; // XYZ offset kept separate from the mapped displacement
    // Both fiber maps are affine in t. Their area density is constant
    // for LinearFiber and affine of fixed sign for AffineFiber.
    enum class Rule { General, SmoothStrip, LinearFiber, AffineFiber };
    static constexpr unsigned coarse_order=6, fine_order=12;
    static unsigned polynomial_order(unsigned degree){return (degree+3)/2;}
    static unsigned fiber_order(unsigned degree){return (degree+2)/2;}
    bool quadratic_height=false; // g=(-h_x,-h_y,1) affine in physical (x,y)
    Rule rule=Rule::General;
    Vec residual{}; // low part of origin for exact translated Cartesian supports
    // A translated fixed-angle triangle can recover the small radial
    // displacement before adding its absolute physical origin.
    struct Ray { Real radius,cosine,sine; };
    std::optional<Ray> ray{};
};
struct Revolution {
    // Rotate the segment (r0,z0) -> (r1,z1) over unwrapped radians.
    // Optional curvature adds bend*t*(1-t) to z(t). Reference is sign*(-dz,dr) in RZ.
    Real r0,z0,r1,z1,low,high;
    int sign;
    Real bend=0;
    Real axial_origin=0; // Exact axial inputs are translated before conversion.
    Real radial_origin=0; // r0 and r1 relative to this radius.
};
struct Surface {
    std::vector<Chart> charts;
    std::vector<Revolution> rotated;
    bool rz=false; // the whole support admits RZ moments, including fixed-angle cuts
};
// A simple planar loop (in either winding) with a known reference ray.
void polygon(Surface&,const std::vector<Vec>&,Vec ray,int weight=1);
Surface rectangle(Vec low,Vec high,int axis,int sign=1);
const ExactGridDescriptor& compact_grid(const MaterialConnectivity&);
// Lower bounds, counting one mandatory chart per EB or split opening.
// A polynomial entry may in fact need a more expensive rule.
struct MinimumCharts {
    std::size_t polynomial=0,fibers=0,strips=0;
    // One expansion centre per face, one polynomial rule per triangle.
    std::optional<std::size_t> nodal_triangles{};
    // Per-simplex counts do not each require a new face centre.
    std::size_t curved_flags=0,mixed_triangles=0;
};
MinimumCharts compact_minimum(const MaterialConnectivity&);
// Only exceptional volumes and coincident interfaces need explicit addresses.
void compact_exceptions(const MaterialConnectivity&,
    const std::function<void(ConnectivityIndex,std::size_t)>&,
    const std::function<void(const ConnectivityFace&)>&);
Surface compact_surface(const MaterialConnectivity&,const ConnectivityFace&);
Surface cartesian_surface(const GeometricFaceRef&,const ImplicitFaceDirection&);
std::optional<Surface> cylindrical_surface(MomentWork&,const GeometricFaceRef&);
} // namespace algoplasma::geometry::implicit::detail::integration

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
