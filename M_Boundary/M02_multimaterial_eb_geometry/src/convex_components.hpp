// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "convex_partition.hpp"

namespace algoplasma::geometry::implicit::detail::convex {
struct Surface {
    std::array<std::size_t,2> volumes;
    std::vector<std::size_t> flags;
};
struct Opening {
    std::size_t volume;
    std::vector<std::size_t> flags;
};
enum class LoopInterior {Open,Negative,Positive};
// Orient each zero trace with its negative side on the left when
// looking from the positive host axis. A closed path has no endpoints.
struct Trace {
    std::array<std::size_t,2> openings;
    LoopInterior interior=LoopInterior::Open;
    std::vector<std::size_t> flags;
    std::vector<std::size_t> corners;
};
struct Layout {
    std::size_t negative=0;
    std::vector<std::vector<std::size_t>> volumes;
    std::vector<Surface> surfaces;
    std::array<std::vector<Opening>,6> openings;
    std::array<std::vector<Trace>,6> traces;
};
Layout components(const Cell&,Work&);
void trace_boundaries(const Field&,const Box&,const Cell&,Layout&,Work&);
void compatible(const Cell& left,const Layout&,const Cell& right,const Layout&,unsigned axis,Work&);
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:50 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-19 23:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)
