// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "coupled_section_detail.hpp"
#include <algoplasma/geometry/planar_algebraic.hpp>

namespace algoplasma::geometry::implicit::detail {

struct CoupledMosaicAddress {std::size_t strip,stratum;};
struct CoupledMosaicStrip {
    AlgebraicPartition partition;
    std::vector<std::optional<std::size_t>> canonical;
};
struct CoupledMosaicAtom {
    std::size_t canonical; ///< One physical projected entity for both closed windows.
    std::array<std::size_t,2> local; ///< Actual strata in the lower and upper window.
};
struct CoupledMosaicJoin {
    int axis;
    std::int64_t fixed_index;
    std::array<std::size_t,2> windows;
    std::vector<CoupledMosaicAtom> points,arcs; ///< In increasing tangential coordinate order.
};
struct CoupledRootKnot {
    std::optional<std::size_t> trace; ///< Original q restriction when the knot can meet q.
    Sign certified_sign=Sign::Zero; ///< Used only for knots strictly outside the certified q root range.
};
struct CoupledFiberMosaic {
    std::array<std::size_t,2> shape{}; ///< Profile and axial window counts.
    std::vector<CoupledRootKnot> root_knots; ///< The actual host's fixed root-axis positions in increasing order.
    std::vector<CoupledMosaicStrip> strips; ///< First by profile, then by axial position.
    std::vector<CoupledMosaicAddress> representatives;
    std::vector<CoupledMosaicJoin> joins;
    std::size_t original_plane_analyses=0;
};

enum class CoupledAxialWindows { WholeInterval, PhysicalCells };
struct CoupledFiberRestrictions {
    AlgebraicRequest request;
    std::vector<CoupledRootKnot> root_knots;
};
CoupledFiberRestrictions coupled_fiber_restrictions(const CoupledSectionProof&,const ExactGridDescriptor&,AnalysisWork&);
Result<CoupledFiberMosaic> build_coupled_fiber_mosaic_with_work(const CoupledSectionProof&,const ExactGridDescriptor&,
    const MaterialTopologyLimits&,AnalysisWork&,CoupledAxialWindows=CoupledAxialWindows::WholeInterval);

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 19:29 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 19:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
