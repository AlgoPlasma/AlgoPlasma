// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit {

/// Choose the representation used to estimate Cartesian work. A snapshot
/// allows more work per cell and is the general starting point for both.
enum class TopologyRoute { Connectivity, Snapshot };

/// Prepare an owning request for a complete decimal grid.
/// The connectivity example also needs the following header.
/// \code{.cpp}
/// #include <algoplasma/geometry/material_connectivity.hpp>
/// auto req = make_topology_request(grid, "geometry-3", "graph-7");
/// if (req) build_material_topology(field, *req.value, ConnectivityOnly{});
/// \endcode
///
/// The optional syntax size counts function and rule nodes. The overload
/// taking a checked definition counts these automatically. Estimates use
/// grid shape, knot strings and identifiers, independent of cut positions.
/// They can be insufficient. Edit budget and limits before building to set
/// hard caps. Work records count cumulative operations, not bytes of memory.
Result<MaterialTopologyRequest> make_topology_request(
    const CartesianGrid3&,std::string geometry_version,std::string version,
    TopologyRoute route=TopologyRoute::Snapshot,std::size_t expression_nodes=1);
Result<MaterialTopologyRequest> make_topology_request(
    const CartesianGrid3&,std::string geometry_version,std::string version,
    const CheckedDefinition&,TopologyRoute route=TopologyRoute::Snapshot);

/// Same policy for a physical grid with uniform sectors over one full turn.
/// Pass the same grid to the build. The options retain no edge references.
Result<MaterialTopologyOptions> make_topology_options(
    const CylindricalGridView&,std::string geometry_version,std::string version,
    std::size_t expression_nodes=1);
Result<MaterialTopologyOptions> make_topology_options(
    const CylindricalGridView&,std::string geometry_version,std::string version,
    const CheckedDefinition&);
} // namespace algoplasma::geometry::implicit

// 2026-12-28 12:04 +0800 | Kunpeng Zhong | create (Codex-assisted)
