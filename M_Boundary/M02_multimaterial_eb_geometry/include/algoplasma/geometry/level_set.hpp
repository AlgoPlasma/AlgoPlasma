// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/material_connectivity.hpp>

namespace algoplasma::geometry::implicit {
namespace detail { struct LevelSetLattice; }
/// One candidate zero surface. Bind the sampled field to the exact grid,
/// layer and geometry version of the requesting snapshot. Coordinates are
/// in metres. Values may be any consistently scaled finite scalar field.
/// They need not be a signed distance. Negative and positive labels are
/// distinct. The reference normal points from negative to positive.
struct NodalLevelSet {
    std::string grid_id,grid_version,geometry_version;
    LayerKey layer{};
    SourceId source{"phi"};
    MaterialId negative,positive;
    RegionTag negative_region{"negative"},positive_region{"positive"};
    std::vector<SurfaceTag> tags;
    std::vector<double> values;
    /// Projection binds the exact lattice. Copy this handle with the
    /// field between steps. For raw input the caller declares the layout
    /// through the grid passed to the builder.
    std::shared_ptr<const detail::LevelSetLattice> lattice;
};

/// Cartesian nodal values in (i,j,k) order, k fastest. In each physical
/// cell sort normalized coordinates in descending order. The corresponding
/// chain of unit steps from the lower to the upper corner defines a simplex.
/// Interpolate linearly on each simplex, with a common trace on every wall.
Result<MaterialConnectivity> build_material_topology(
    const NodalLevelSet&,const MaterialTopologyRequest&,ConnectivityOnly);

/// Axisymmetric values in (r,z) order, z fastest. Use the lower-left to
/// upper-right diagonal in each radial/axial cell, then rotate the continuous
/// piecewise affine field over each physical sector.
Result<ImplicitTopologyOutcome> build_material_topology(
    const NodalLevelSet&,const CylindricalGridView&,const MaterialTopologyOptions&);
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
