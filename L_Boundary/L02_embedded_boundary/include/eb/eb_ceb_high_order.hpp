#pragma once

// Opt-in high-order CEB finite-volume stencils.
//
// The builders reconstruct a local cubic potential around a face midpoint or a
// caller-supplied cell origin.  The local polynomial space is
//
//   monomials of total degree <= 3 - n_walls
//   times the product of signed distances to n_walls planar homogeneous
//   Dirichlet walls (all distances scaled by h).
//
// This is the transverse part of the reference high-order CEB discretisation:
// a cubic reconstruction with an optional zero-wall factor.  Coefficients are
// obtained with the same distance taper exp(-0.16*(s^2+d^2)) on scaled
// coordinates and the weighted minimum-change moment correction
//
//   w = w0 + D * (A^T D)^+ * (b - A^T w0)
//
// solved through Eigen JacobiSVD.  The caller supplies the local connected
// samples, the compatible wall planes and the seed coefficients; this module
// performs no host adjacency, topology, Poisson solve or global numbering.
//
// Face functional
// ---------------
// `build_ceb_cubic_face_flux()` returns integrated coefficients for
//
//   - integral_over_face grad(phi) . normal_out ds      (unit y depth)
//
// with the face midpoint as expansion origin.  The returned weights multiply
// sample potentials and already have the units of the integrated flux.  A
// shared gas face is built once from either side; the host applies the same
// coefficients with the opposite sign for the neighbouring control volume.
//
// Cell functional
// ---------------
// `build_ceb_cubic_cell_integral()` returns coefficients for the field
// integral over the physical x-z gas polygon (m^2).  `component.outer` is
// integrated with oriented triangle/Duffy quadrature and every hole is
// subtracted.  `origin` is chosen by the caller and only affects the local
// polynomial parameterisation, not the represented cubic space.
//
// Axis functional
// ---------------
// `build_ceb_quartic_axis()` uses the physical, strictly increasing face
// coordinates.  The sample columns are
//
//   column 0      left boundary point
//   columns 1..n  cell centres
//   column n+1    right boundary point
//
// and each row selects the five nearest samples (stable ties by column id,
// returned in original column order).  Quartic Vandermonde derivatives give
// the positive axial derivative at every face (n+1 rows, 1/length).  A
// five-point Gauss rule integrates the quartic across every cell (n rows,
// length).  Callers form face_derivative[j] - face_derivative[j+1] for the
// stiffness row and may eliminate known end potentials themselves.
//
// The builders return std::nullopt for unusable geometry, invalid or missing
// sample ids, non-finite values, too few samples, or a rank-deficient moment
// system.  All returned coefficients are finite and sorted by sample id.
// `initial` seed coefficients use the same units as the returned row (face:
// integrated-flux weights, cell: area weights); every seed id must be present
// in `samples` and may appear only once.
//
// The implementation is compiled into AlgoPlasma::L02_EB only when the CMake
// option L02_EB_ENABLE_CEB_HIGH_ORDER is ON (default OFF).  In that build,
// consumers also see ALGOPLASMA_L02_EB_HAVE_CEB_HIGH_ORDER=1.  The rest of L02
// does not depend on Eigen.

#include "eb/eb_ceb_wall_flux.hpp"

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace eb::parallel {

using CebWeights = std::vector<std::pair<std::int64_t, double>>;

// One planar homogeneous Dirichlet wall.  `point` is any point on the plane
// and `normal_out` points out of the gas (into the solid).
struct CebWallPlane {
  CebVec2 point{};
  CebVec2 normal_out{};
};

std::optional<CebWeights> build_ceb_cubic_face_flux(
    const CebPhysicalSegment& face, double h,
    const std::vector<WallSampleXZ>& samples,
    const std::vector<CebWallPlane>& zero_walls,
    const CebWeights& initial);

std::optional<CebWeights> build_ceb_cubic_cell_integral(
    const CebComponent& component, CebVec2 origin, double h,
    const std::vector<WallSampleXZ>& samples,
    const std::vector<CebWallPlane>& zero_walls,
    const CebWeights& initial);

struct CebAxisStencils {
  std::vector<CebWeights> face_derivative;
  std::vector<CebWeights> cell_integral;
};

std::optional<CebAxisStencils> build_ceb_quartic_axis(
    const std::vector<double>& faces);

}  // namespace eb::parallel

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
