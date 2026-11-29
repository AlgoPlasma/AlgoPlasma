#pragma once

// Opt-in CEB wall-flux stencil for one physical wall segment.
//
// This is a separate C++17 API from the legacy uniform-grid WallStencil in
// eb/eb_boundary.hpp.  It exposes the weighted Kerkhof d*P2 cubic potential
// reconstruction used experimentally by the LumiPIC Cartesian EB operator:
// the reference implementation is `build_quadratic_wall_flux()` in
// cartesian_eb_operator.cpp with `distance_decay = 0.16`, an owner
// two-point normal seed and a six-moment scaled least-squares fit.
//
// The caller selects the owner and the connected, same-y-layer gas samples;
// this module does not rebuild host adjacency.  Samples are passed in the
// caller's original order.  The owner is separate and must not appear in
// `connected_samples`; the total number of samples is 6..12 including the
// owner.  The returned cell_coefficients contain the owner and every accepted
// connected sample.
//
// The returned coefficients approximate the segment-averaged derivative in
// the outward normal direction (away from the gas):
//
//   du/dn_out ~= sum(cell_coefficients[i].second * u[cell_coefficients[i].first])
//                + wall_coefficient * u_wall
//
// Both returned coefficient sets have units 1/length, so the assembled sum
// has units of the field divided by length.  The host applies its own
// -epsilon*A factor, with A = wall.length()*dy for a 3-D y-extruded wall and
// A = wall.length() using unit y thickness in 2-D.  No epsilon, dy or wall
// potential is stored here.  Constant-voltage fixed and floating wall segments
// use the same stencil.  All returned cell IDs are sorted in ascending order.
//
// `h` is the background-cell scale sqrt(dx*dz) of the owner column, not the
// cut gas area.  The builder returns std::nullopt for unusable wall geometry,
// non-finite/duplicate/off-gas samples, an invalid sample count, non-finite
// moments or coefficients, or a rank-deficient moment system, so the caller
// can keep its existing two-point fallback.
//
// The implementation is compiled into AlgoPlasma::L02_EB only when the CMake
// option L02_EB_ENABLE_CEB_WALL_FLUX is ON (default OFF).  In that build,
// consumers also see ALGOPLASMA_L02_EB_HAVE_CEB_WALL_FLUX=1.  The rest of L02
// does not depend on Eigen.

#include "eb/eb_ceb.hpp"

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace eb::parallel {

struct WallSampleXZ {
  std::int64_t id = -1;
  CebVec2 position{};
};

struct CebWallFluxStencil {
  double wall_coefficient = 0.0;
  std::vector<std::pair<std::int64_t, double>> cell_coefficients;
};

std::optional<CebWallFluxStencil> build_ceb_wall_flux_stencil(
    const CebPhysicalSegment& wall, double h, const WallSampleXZ& owner,
    const std::vector<WallSampleXZ>& connected_samples);

}  // namespace eb::parallel

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
