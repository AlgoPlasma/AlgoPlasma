// Weighted Kerkhof cubic CEB wall-flux stencil.
//
// The algebra intentionally follows the weighted reference implementation in
// LumiPIC's cartesian_eb_operator.cpp (`build_quadratic_wall_flux`):
//   * row 0 is the owner and seeds the two-point normal derivative,
//   * rows 1..m-1 are the caller's connected samples in their given order,
//   * the six scaled moments are d, d*s, d^2, d*s^2, d*s*d and d^3,
//   * the taper is exp(-0.16*(s^2+d^2)),
//   * the face-average functional is [1,0,0,(ell/h)^2/12,0,0].
// Keeping the same row order and accumulation makes the exported coefficients
// directly comparable with the reference operator.  This module only builds
// the local stencil; adjacency and fallback policy stay with the host.

#include "eb/eb_ceb_wall_flux.hpp"

#include <Eigen/Core>
#include <Eigen/SVD>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace eb::parallel {
namespace {

constexpr double kDistanceDecay = 0.16;
constexpr std::size_t kMinSamples = 6;
constexpr std::size_t kMaxSamples = 12;
constexpr double kPerpendicularTolerance = 1.0e-10;

bool finite(double value) { return std::isfinite(value); }

double dot(const CebVec2& a, const CebVec2& b) {
  return a.x * b.x + a.z * b.z;
}

bool valid_sample(const WallSampleXZ& sample,
                  const std::vector<std::int64_t>& ids, const CebVec2& mid,
                  const CebVec2& into_gas, double side_tolerance) {
  if (sample.id < 0 || !finite(sample.position.x) ||
      !finite(sample.position.z)) {
    return false;
  }
  if (std::find(ids.begin(), ids.end(), sample.id) != ids.end()) return false;
  const CebVec2 delta{sample.position.x - mid.x, sample.position.z - mid.z};
  return dot(delta, into_gas) > side_tolerance;
}

}  // namespace

std::optional<CebWallFluxStencil> build_ceb_wall_flux_stencil(
    const CebPhysicalSegment& wall, double h, const WallSampleXZ& owner,
    const std::vector<WallSampleXZ>& connected_samples) {
  if (!(h > 0.0) || !finite(h)) return std::nullopt;
  if (!finite(wall.a.x) || !finite(wall.a.z) || !finite(wall.b.x) ||
      !finite(wall.b.z) || !finite(wall.normal_out.x) ||
      !finite(wall.normal_out.z)) {
    return std::nullopt;
  }

  const double dx = wall.b.x - wall.a.x;
  const double dz = wall.b.z - wall.a.z;
  const double ell = std::hypot(dx, dz);
  if (!(ell > 0.0) || !finite(ell)) return std::nullopt;
  const CebVec2 tangent{dx / ell, dz / ell};
  if (!finite(tangent.x) || !finite(tangent.z)) return std::nullopt;

  const double normal_length =
      std::hypot(wall.normal_out.x, wall.normal_out.z);
  if (!(normal_length > 0.0) || !finite(normal_length)) return std::nullopt;
  const CebVec2 normal{wall.normal_out.x / normal_length,
                       wall.normal_out.z / normal_length};
  if (!finite(normal.x) || !finite(normal.z) ||
      std::abs(dot(tangent, normal)) > kPerpendicularTolerance) {
    return std::nullopt;
  }

  const std::size_t total = connected_samples.size() + 1;
  if (total < kMinSamples || total > kMaxSamples) return std::nullopt;

  const CebVec2 mid{0.5 * (wall.a.x + wall.b.x),
                    0.5 * (wall.a.z + wall.b.z)};
  // Outward normal points into the solid, so this is the gas direction.
  const CebVec2 into_gas{-normal.x, -normal.z};
  const double side_tolerance = 1.0e-12 * std::max(1.0, h);

  std::vector<std::int64_t> ids;
  std::vector<CebVec2> deltas;
  ids.reserve(total);
  deltas.reserve(total);

  if (!valid_sample(owner, ids, mid, into_gas, side_tolerance)) {
    return std::nullopt;
  }
  ids.push_back(owner.id);
  deltas.push_back(
      {owner.position.x - mid.x, owner.position.z - mid.z});

  for (const WallSampleXZ& sample : connected_samples) {
    if (!valid_sample(sample, ids, mid, into_gas, side_tolerance)) {
      return std::nullopt;
    }
    ids.push_back(sample.id);
    deltas.push_back(
        {sample.position.x - mid.x, sample.position.z - mid.z});
  }

  const int m = static_cast<int>(total);
  Eigen::MatrixXd moments(m, 6);
  Eigen::VectorXd taper(m);
  for (int row = 0; row < m; ++row) {
    const CebVec2& delta = deltas[static_cast<std::size_t>(row)];
    const double s = dot(delta, tangent) / h;
    const double d = dot(delta, into_gas) / h;
    if (!finite(s) || !finite(d)) return std::nullopt;
    // u = Vw + (d/h) P2(s/h,d/h); the row is
    // (d/h) * [1, s, d, s^2, s*d, d^2] in scaled coordinates.
    moments(row, 0) = d;
    moments(row, 1) = d * s;
    moments(row, 2) = d * d;
    moments(row, 3) = d * s * s;
    moments(row, 4) = d * s * d;
    moments(row, 5) = d * d * d;
    taper(row) = std::exp(-kDistanceDecay * (s * s + d * d));
    for (int column = 0; column < 6; ++column) {
      if (!finite(moments(row, column))) return std::nullopt;
    }
    if (!finite(taper(row))) return std::nullopt;
  }

  Eigen::JacobiSVD<Eigen::MatrixXd> svd(
      taper.asDiagonal() * moments,
      Eigen::ComputeThinU | Eigen::ComputeThinV);
  const auto& singular = svd.singularValues();
  const double smax = singular(0);
  const double rank_tolerance =
      std::max(1.0e-12, 64.0 * std::numeric_limits<double>::epsilon()) * smax;
  if (!(smax > 0.0) || !finite(smax) || singular(5) <= rank_tolerance ||
      singular(5) <= 1.0e-10 * smax) {
    return std::nullopt;
  }

  // The face-average outward flux after removing epsilon*area/h is the linear
  // functional [1,0,0,(ell/h)^2/12,0,0] on the P2 coefficient vector.
  Eigen::VectorXd functional(6);
  functional.setZero();
  functional(0) = 1.0;
  const double ratio = ell / h;
  functional(3) = ratio * ratio / 12.0;

  // Keep the owner's small-cut-cell two-point normal term as the seed, then
  // enforce the six exact moments with the distance-weighted minimum change.
  Eigen::VectorXd weights = Eigen::VectorXd::Zero(m);
  const double owner_distance = dot(deltas.front(), into_gas);
  if (!(owner_distance > 0.0) || !finite(owner_distance)) {
    return std::nullopt;
  }
  weights(0) = h / owner_distance;
  const Eigen::VectorXd residual_moments =
      functional - moments.transpose() * weights;
  Eigen::VectorXd projected = svd.matrixV().transpose() * residual_moments;
  for (int k = 0; k < 6; ++k) projected(k) /= singular(k);
  weights += taper.asDiagonal() * (svd.matrixU() * projected);

  std::vector<std::pair<std::int64_t, double>> sorted_weights;
  sorted_weights.reserve(total);
  double sum_weights = 0.0;
  for (int row = 0; row < m; ++row) {
    const double value = weights(row);
    if (!finite(value)) return std::nullopt;
    sum_weights += value;
    sorted_weights.emplace_back(ids[static_cast<std::size_t>(row)], value);
  }
  if (!finite(sum_weights)) return std::nullopt;
  std::sort(sorted_weights.begin(), sorted_weights.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });

  CebWallFluxStencil result;
  result.wall_coefficient = sum_weights / h;
  if (!finite(result.wall_coefficient)) return std::nullopt;
  result.cell_coefficients.reserve(sorted_weights.size());
  for (const auto& [id, weight] : sorted_weights) {
    // The normal derivative out of the gas is -w/h for each gas sample.
    const double coefficient = -weight / h;
    if (!finite(coefficient)) return std::nullopt;
    result.cell_coefficients.emplace_back(id, coefficient);
  }
  return result;
}

}  // namespace eb::parallel

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
