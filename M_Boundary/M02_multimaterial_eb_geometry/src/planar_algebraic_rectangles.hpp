// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/planar_algebraic.hpp>

namespace algoplasma::geometry::implicit::detail {

struct AnalysisWork;
struct AlgebraicRectangles {
    std::array<std::size_t,2> shape{};
    std::vector<AlgebraicPartition> partitions;
    std::size_t original_plane_analyses=0;
};

/// Build closed rectangles between the supplied physical knots. The optional
/// second axis uses the entire request interval when there are no extra knots.
/// Partitions are ordered by the first interval and then the second interval.
/// Prove the original restrictions once and charge each internal physical
/// line once over the full request, with one ledger for all native builds.
Result<AlgebraicRectangles> algebraic_rectangles_with_work(const CheckedDefinition&,AlgebraicRequest,
    const std::vector<std::string>& first_knots,const std::vector<std::string>* second_knots,AnalysisWork&);

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 19:27 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 20:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
