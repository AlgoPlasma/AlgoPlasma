// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "convex_components.hpp"
#include "material_connectivity_detail.hpp"
#include <functional>

namespace algoplasma::geometry::implicit::detail::convex {
struct Region {
    Cell support;
    Layout layout;
    std::size_t first=0;
};
// Original functions and exact parameter domains survive the construction
// workspace. Regular boxes are described by the host grid alone.
struct Geometry {
    CheckedDefinition definition;
    SourceId source;
    Field field;
    std::map<std::size_t,Region> regions;
    // The six low bits select whole grid walls with default ownership.
    // A strict cell needs one sign bit, and never materializes a region.
    static constexpr unsigned char whole=63,positive=64,divided=128;
    std::vector<unsigned char> cells;
    ConnectivityCell cell(std::size_t row)const;
};
// Addresses are local to one finite cell. Both sides are present only
// at a physical zero. A branch equality at a strict point is invisible.
struct Location {
    using Sides=std::array<std::optional<std::size_t>,2>;
    Sides volumes;
    std::optional<std::size_t> surface;
    std::array<Sides,6> openings;
    std::array<std::optional<std::size_t>,6> traces;
    std::vector<std::size_t> active;
};
Location locate(const Field&,const Region&,const Point&,Work&);
using StrictCellSign=std::function<std::optional<unsigned>(const LocalIndex&)>;
void assemble(const CheckedDefinition&,const SourceId&,Field,const MaterialTopologyRequest&,
              ConnectivityData&,Work&,const StrictCellSign&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:50 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-19 23:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:13 +0800 | Kunpeng Zhong | edit (Codex-assisted)
