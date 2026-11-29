// Opt-in high-order CEB cubic/axis finite-volume stencils.
//
// The transverse face and cell kernels follow the reference high-order CEB
// implementation: cubic monomials, an optional factor equal to the product of
// scaled signed distances to homogeneous Dirichlet walls, a 0.16 distance
// taper and a weighted minimum-change moment correction solved with Eigen
// JacobiSVD.  Coordinates are scaled by the caller's h for the basis and the
// taper, while the returned coefficients use physical units:
//   * face rows integrate -grad(phi).normal over the face (potential units),
//   * cell rows integrate phi over the physical x-z area (potential*m^2).
// The axis builder is the one-dimensional quartic reconstruction and
// integration used by the reference `along_axis()`.

#include "eb/eb_ceb_high_order.hpp"

#include <Eigen/Core>
#include <Eigen/SVD>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <unordered_map>
#include <utility>
#include <vector>

namespace eb::parallel {
namespace {

constexpr double kDistanceDecay = 0.16;
constexpr double kPerpendicularTolerance = 1.0e-8;
constexpr int kCubicDegree = 3;
constexpr std::size_t kAxisSupport = 5;
constexpr std::size_t kMaxWalls = 3;  // degree 3 - kMaxWalls is still usable

// Five-point Gauss-Legendre rule mapped to [0,1].  It is exact for degree 9,
// covering the cubic basis plus the linear Duffy Jacobian.
constexpr std::array<double, 5> kGaussNodes01 = {
    0.046910077030668004, 0.23076534494715845, 0.5, 0.7692346550528415,
    0.9530899229693320};
constexpr std::array<double, 5> kGaussWeights01 = {
    0.11846344252809454, 0.23931433524968324, 0.28444444444444444,
    0.23931433524968324, 0.11846344252809454};

bool finite(double value) { return std::isfinite(value); }

double dot(const CebVec2& a, const CebVec2& b) {
  return a.x * b.x + a.z * b.z;
}

double cross(const CebVec2& a, const CebVec2& b) {
  return a.x * b.z - a.z * b.x;
}

double ipow(double base, int exponent) {
  double result = 1.0;
  for (int i = 0; i < exponent; ++i) result *= base;
  return result;
}

bool normalized(const CebVec2& input, CebVec2& output) {
  if (!finite(input.x) || !finite(input.z)) return false;
  const double length = std::hypot(input.x, input.z);
  if (!(length > 0.0) || !finite(length)) return false;
  output = {input.x / length, input.z / length};
  return finite(output.x) && finite(output.z);
}

struct ScaledWall {
  double distance = 0.0;  // (point_on_wall - origin) . normal / h
  CebVec2 normal{};
};

bool build_scaled_walls(const std::vector<CebWallPlane>& walls,
                        const CebVec2& origin, double h,
                        std::vector<ScaledWall>& scaled) {
  if (walls.size() > kMaxWalls) return false;
  scaled.clear();
  scaled.reserve(walls.size());
  for (const CebWallPlane& wall : walls) {
    if (!finite(wall.point.x) || !finite(wall.point.z)) return false;
    CebVec2 normal;
    if (!normalized(wall.normal_out, normal)) return false;
    const CebVec2 offset{wall.point.x - origin.x, wall.point.z - origin.z};
    const double distance = dot(offset, normal) / h;
    if (!finite(distance)) return false;
    scaled.push_back({distance, normal});
  }
  return true;
}

// Product of scaled signed distances to the selected zero walls.  When
// `direction` is non-null the directional derivative of that product (in
// scaled coordinates) is written to `directional`.
double wall_product(const std::vector<ScaledWall>& walls, const CebVec2& xi,
                    const CebVec2* direction, double* directional) {
  if (walls.empty()) {
    if (directional != nullptr) *directional = 0.0;
    return 1.0;
  }
  std::array<double, kMaxWalls> terms{};
  for (std::size_t k = 0; k < walls.size(); ++k) {
    terms[k] = walls[k].distance - dot(xi, walls[k].normal);
  }
  double value = 1.0;
  for (std::size_t k = 0; k < walls.size(); ++k) value *= terms[k];
  if (directional != nullptr) {
    double derivative = 0.0;
    if (direction != nullptr) {
      for (std::size_t k = 0; k < walls.size(); ++k) {
        double other = 1.0;
        for (std::size_t j = 0; j < walls.size(); ++j) {
          if (j != k) other *= terms[j];
        }
        derivative -= dot(walls[k].normal, *direction) * other;
      }
    }
    *directional = derivative;
  }
  return value;
}

std::vector<std::pair<int, int>> make_powers(int degree) {
  std::vector<std::pair<int, int>> powers;
  powers.reserve(static_cast<std::size_t>((degree + 1) * (degree + 2) / 2));
  for (int i = 0; i <= degree; ++i) {
    for (int j = 0; j <= degree - i; ++j) powers.emplace_back(i, j);
  }
  return powers;
}

double monomial_value(const CebVec2& xi, const std::pair<int, int>& power) {
  return ipow(xi.x, power.first) * ipow(xi.z, power.second);
}

double monomial_directional(const CebVec2& xi,
                            const std::pair<int, int>& power,
                            const CebVec2& direction) {
  double result = 0.0;
  if (power.first > 0) {
    result += static_cast<double>(power.first) *
              ipow(xi.x, power.first - 1) * ipow(xi.z, power.second) *
              direction.x;
  }
  if (power.second > 0) {
    result += static_cast<double>(power.second) * ipow(xi.x, power.first) *
              ipow(xi.z, power.second - 1) * direction.z;
  }
  return result;
}

bool prepare_samples(const std::vector<WallSampleXZ>& samples,
                     const CebWeights& initial, std::vector<double>& w0) {
  if (samples.empty()) return false;
  std::unordered_map<std::int64_t, std::size_t> index;
  index.reserve(samples.size());
  for (std::size_t i = 0; i < samples.size(); ++i) {
    const WallSampleXZ& sample = samples[i];
    if (sample.id < 0 || !finite(sample.position.x) ||
        !finite(sample.position.z)) {
      return false;
    }
    if (!index.emplace(sample.id, i).second) return false;
  }
  w0.assign(samples.size(), 0.0);
  std::vector<char> seeded(samples.size(), 0);
  for (const auto& [id, coefficient] : initial) {
    if (id < 0 || !finite(coefficient)) return false;
    const auto found = index.find(id);
    if (found == index.end() || seeded[found->second]) return false;
    seeded[found->second] = 1;
    w0[found->second] = coefficient;
  }
  return true;
}

std::optional<Eigen::VectorXd> solve_weighted(
    const Eigen::MatrixXd& moments, const Eigen::VectorXd& taper,
    const Eigen::VectorXd& target, const Eigen::VectorXd& w0) {
  const Eigen::Index rows = moments.rows();
  const Eigen::Index columns = moments.cols();
  if (columns <= 0 || rows < columns) return std::nullopt;

  const Eigen::MatrixXd weighted = taper.asDiagonal() * moments;
  Eigen::JacobiSVD<Eigen::MatrixXd> svd(
      weighted, Eigen::ComputeThinU | Eigen::ComputeThinV);
  if (svd.info() != Eigen::Success) return std::nullopt;
  const auto& singular = svd.singularValues();
  if (singular.size() != columns) return std::nullopt;
  const double largest = singular(0);
  const double smallest = singular(columns - 1);
  const double tolerance =
      std::max(1.0e-12, 64.0 * std::numeric_limits<double>::epsilon()) *
      largest;
  if (!(largest > 0.0) || !finite(largest) || !finite(smallest) ||
      smallest <= tolerance || smallest <= 1.0e-10 * largest) {
    return std::nullopt;
  }

  Eigen::VectorXd residual = target - moments.transpose() * w0;
  if (!residual.allFinite()) return std::nullopt;
  Eigen::VectorXd projected = svd.matrixV().transpose() * residual;
  for (Eigen::Index k = 0; k < columns; ++k) projected(k) /= singular(k);
  Eigen::VectorXd weights =
      w0 + taper.asDiagonal() * (svd.matrixU() * projected);
  if (!weights.allFinite()) return std::nullopt;
  return weights;
}

CebWeights sorted_weights(const std::vector<WallSampleXZ>& samples,
                          const Eigen::VectorXd& weights) {
  CebWeights result;
  result.reserve(samples.size());
  for (std::size_t i = 0; i < samples.size(); ++i) {
    result.emplace_back(samples[i].id, weights(static_cast<Eigen::Index>(i)));
  }
  std::sort(result.begin(), result.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });
  return result;
}

double polygon_signed_area(const std::vector<CebVec2>& polygon) {
  if (polygon.empty()) return 0.0;
  // Use first-vertex-relative edges, like the triangle fan below.  Summing
  // cross products of large absolute coordinates loses the small residual
  // area of a tiny polygon translated far from the origin.
  const CebVec2& base = polygon.front();
  double twice_area = 0.0;
  for (std::size_t i = 1; i + 1 < polygon.size(); ++i) {
    const CebVec2 b{polygon[i].x - base.x, polygon[i].z - base.z};
    const CebVec2 c{polygon[i + 1].x - base.x,
                    polygon[i + 1].z - base.z};
    twice_area += cross(b, c);
  }
  return 0.5 * twice_area;
}

bool polygon_usable(const std::vector<CebVec2>& polygon) {
  if (polygon.size() < 3) return false;
  for (const CebVec2& point : polygon) {
    if (!finite(point.x) || !finite(point.z)) return false;
  }
  const double area = polygon_signed_area(polygon);
  return finite(area) && area != 0.0;
}

// Adds one ring through the oriented Duffy triangle rule.  `sign` is +1 for
// the outer ring and -1 for a hole.  The ring orientation itself is detected
// from its signed area, so the geometric integral is always positive for the
// outer ring and subtracted for holes.
bool add_ring_integral(const std::vector<CebVec2>& ring, double sign,
                       const CebVec2& origin, double h,
                       const std::vector<ScaledWall>& walls,
                       const std::vector<std::pair<int, int>>& powers,
                       Eigen::VectorXd& target) {
  const double twice_area = 2.0 * polygon_signed_area(ring);
  if (!finite(twice_area) || twice_area == 0.0) return false;
  const double orientation = twice_area > 0.0 ? 1.0 : -1.0;
  const double factor = sign * orientation;
  const CebVec2 base_offset{ring[0].x - origin.x,
                            ring[0].z - origin.z};
  if (!finite(base_offset.x) || !finite(base_offset.z)) return false;

  for (std::size_t j = 1; j + 1 < ring.size(); ++j) {
    const CebVec2 b{ring[j].x - ring[0].x, ring[j].z - ring[0].z};
    const CebVec2 c{ring[j + 1].x - ring[0].x, ring[j + 1].z - ring[0].z};
    const double triangle_cross = cross(b, c);
    if (!finite(triangle_cross) || triangle_cross == 0.0) continue;
    for (std::size_t ix = 0; ix < kGaussNodes01.size(); ++ix) {
      const double tx = kGaussNodes01[ix];
      const double wx = kGaussWeights01[ix];
      for (std::size_t iz = 0; iz < kGaussNodes01.size(); ++iz) {
        const double ty = kGaussNodes01[iz];
        const double wy = kGaussWeights01[iz];
        // Accumulate the local Duffy offset first; adding b,c to the large
        // absolute ring coordinate would discard the tiny translated offsets.
        const CebVec2 point_offset{
            base_offset.x + tx * b.x + (1.0 - tx) * ty * c.x,
            base_offset.z + tx * b.z + (1.0 - tx) * ty * c.z};
        const double weight =
            factor * wx * wy * (1.0 - tx) * triangle_cross;
        if (!finite(point_offset.x) || !finite(point_offset.z) ||
            !finite(weight)) {
          return false;
        }
        const CebVec2 xi{point_offset.x / h, point_offset.z / h};
        if (!finite(xi.x) || !finite(xi.z)) return false;
        const double wall = wall_product(walls, xi, nullptr, nullptr);
        if (!finite(wall)) return false;
        for (std::size_t k = 0; k < powers.size(); ++k) {
          target(static_cast<Eigen::Index>(k)) +=
              weight * monomial_value(xi, powers[k]) * wall;
        }
      }
    }
  }
  return target.allFinite();
}

std::vector<std::size_t> nearest_axis_support(const std::vector<double>& x,
                                              double target) {
  if (x.size() < kAxisSupport) return {};
  std::vector<std::size_t> indices(x.size());
  std::iota(indices.begin(), indices.end(), std::size_t{0});
  std::partial_sort(
      indices.begin(), indices.begin() + kAxisSupport, indices.end(),
      [&](std::size_t a, std::size_t b) {
        const double da = std::abs(x[a] - target);
        const double db = std::abs(x[b] - target);
        if (da != db) return da < db;
        return a < b;  // stable tie by sample column / host id
      });
  indices.resize(kAxisSupport);
  std::sort(indices.begin(), indices.end());
  return indices;
}

std::optional<Eigen::VectorXd> quartic_derivative_weights(
    const std::vector<double>& x, const std::vector<std::size_t>& support,
    double target) {
  // Build the Vandermonde in a local coordinate centred at the target and
  // scaled by the largest support offset.  Physical offsets make the columns
  // span many orders of magnitude (for example a 0.1-um mesh); normalizing
  // keeps the singular-value rank test unit-independent.
  std::array<double, kAxisSupport> offsets{};
  double scale = 0.0;
  for (std::size_t k = 0; k < kAxisSupport; ++k) {
    const double offset = x[support[k]] - target;
    if (!finite(offset)) return std::nullopt;
    offsets[k] = offset;
    scale = std::max(scale, std::abs(offset));
  }
  if (!(scale > 0.0) || !finite(scale)) return std::nullopt;

  Eigen::MatrixXd vandermonde(kAxisSupport, kAxisSupport);
  for (std::size_t k = 0; k < kAxisSupport; ++k) {
    const double q = offsets[k] / scale;
    double power = 1.0;
    for (std::size_t r = 0; r < kAxisSupport; ++r) {
      vandermonde(static_cast<Eigen::Index>(k), static_cast<Eigen::Index>(r)) =
          power;
      power *= q;
    }
  }
  const Eigen::MatrixXd system = vandermonde.transpose();
  Eigen::JacobiSVD<Eigen::MatrixXd> svd(
      system, Eigen::ComputeThinU | Eigen::ComputeThinV);
  if (svd.info() != Eigen::Success) return std::nullopt;
  const auto& singular = svd.singularValues();
  if (singular.size() != static_cast<Eigen::Index>(kAxisSupport)) {
    return std::nullopt;
  }
  const double largest = singular(0);
  const double smallest = singular(singular.size() - 1);
  const double tolerance =
      std::max(1.0e-12, 64.0 * std::numeric_limits<double>::epsilon()) *
      largest;
  if (!(largest > 0.0) || !finite(largest) || !finite(smallest) ||
      smallest <= tolerance) {
    return std::nullopt;
  }
  Eigen::VectorXd rhs = Eigen::VectorXd::Zero(kAxisSupport);
  rhs(1) = 1.0;
  const Eigen::VectorXd normalized = svd.solve(rhs);
  if (!normalized.allFinite()) return std::nullopt;
  // d/dx = (1/scale) d/dq, so restore the physical derivative weights.
  const Eigen::VectorXd weights = normalized / scale;
  if (!weights.allFinite()) return std::nullopt;
  return weights;
}

std::optional<Eigen::VectorXd> quartic_cell_integral_weights(
    const std::vector<double>& x, const std::vector<std::size_t>& support,
    double lower, double upper) {
  const double width = upper - lower;
  if (!(width > 0.0) || !finite(width)) return std::nullopt;
  Eigen::VectorXd weights = Eigen::VectorXd::Zero(kAxisSupport);
  for (std::size_t g = 0; g < kGaussNodes01.size(); ++g) {
    const double node = lower + kGaussNodes01[g] * width;
    const double quadrature_weight = kGaussWeights01[g] * width;
    for (std::size_t k = 0; k < kAxisSupport; ++k) {
      double lagrange = 1.0;
      for (std::size_t l = 0; l < kAxisSupport; ++l) {
        if (l == k) continue;
        const double denominator = x[support[k]] - x[support[l]];
        if (!finite(denominator) || denominator == 0.0) return std::nullopt;
        lagrange *= (node - x[support[l]]) / denominator;
      }
      if (!finite(lagrange)) return std::nullopt;
      weights(static_cast<Eigen::Index>(k)) += quadrature_weight * lagrange;
    }
  }
  if (!weights.allFinite()) return std::nullopt;
  return weights;
}

}  // namespace

std::optional<CebWeights> build_ceb_cubic_face_flux(
    const CebPhysicalSegment& face, double h,
    const std::vector<WallSampleXZ>& samples,
    const std::vector<CebWallPlane>& zero_walls, const CebWeights& initial) {
  if (!(h > 0.0) || !finite(h)) return std::nullopt;
  if (!finite(face.a.x) || !finite(face.a.z) || !finite(face.b.x) ||
      !finite(face.b.z)) {
    return std::nullopt;
  }
  const double dx = face.b.x - face.a.x;
  const double dz = face.b.z - face.a.z;
  const double length = std::hypot(dx, dz);
  if (!(length > 0.0) || !finite(length)) return std::nullopt;
  const CebVec2 tangent{dx / length, dz / length};
  CebVec2 normal;
  if (!normalized(face.normal_out, normal) ||
      std::abs(dot(tangent, normal)) > kPerpendicularTolerance) {
    return std::nullopt;
  }

  const CebVec2 origin{0.5 * (face.a.x + face.b.x),
                       0.5 * (face.a.z + face.b.z)};
  std::vector<ScaledWall> walls;
  if (!build_scaled_walls(zero_walls, origin, h, walls)) return std::nullopt;

  const int degree = kCubicDegree - static_cast<int>(zero_walls.size());
  if (degree < 0) return std::nullopt;
  const auto powers = make_powers(degree);
  const std::size_t columns = powers.size();
  if (samples.size() < columns) return std::nullopt;

  std::vector<double> w0;
  if (!prepare_samples(samples, initial, w0)) return std::nullopt;

  const Eigen::Index rows = static_cast<Eigen::Index>(samples.size());
  const Eigen::Index cols = static_cast<Eigen::Index>(columns);
  Eigen::MatrixXd moments(rows, cols);
  Eigen::VectorXd taper(rows);
  for (Eigen::Index row = 0; row < rows; ++row) {
    const WallSampleXZ& sample = samples[static_cast<std::size_t>(row)];
    const CebVec2 xi{(sample.position.x - origin.x) / h,
                     (sample.position.z - origin.z) / h};
    if (!finite(xi.x) || !finite(xi.z)) return std::nullopt;
    const double wall = wall_product(walls, xi, nullptr, nullptr);
    if (!finite(wall)) return std::nullopt;
    taper(row) = std::exp(-kDistanceDecay * (xi.x * xi.x + xi.z * xi.z));
    if (!finite(taper(row))) return std::nullopt;
    for (Eigen::Index column = 0; column < cols; ++column) {
      moments(row, column) =
          monomial_value(xi, powers[static_cast<std::size_t>(column)]) * wall;
      if (!finite(moments(row, column))) return std::nullopt;
    }
  }

  Eigen::VectorXd target = Eigen::VectorXd::Zero(cols);
  for (std::size_t g = 0; g < kGaussNodes01.size(); ++g) {
    const double t = kGaussNodes01[g];
    const CebVec2 point{face.a.x + t * dx, face.a.z + t * dz};
    const CebVec2 xi{(point.x - origin.x) / h, (point.z - origin.z) / h};
    if (!finite(xi.x) || !finite(xi.z)) return std::nullopt;
    double wall_derivative = 0.0;
    const double wall = wall_product(walls, xi, &normal, &wall_derivative);
    if (!finite(wall) || !finite(wall_derivative)) return std::nullopt;
    const double physical_weight = kGaussWeights01[g] * length;
    for (Eigen::Index column = 0; column < cols; ++column) {
      const auto& power = powers[static_cast<std::size_t>(column)];
      const double value = monomial_value(xi, power);
      const double derivative = monomial_directional(xi, power, normal);
      // -integral grad(phi).normal ds with d/dx = (1/h) d/dxi.
      target(column) -= physical_weight * (1.0 / h) *
                        (derivative * wall + value * wall_derivative);
    }
  }
  if (!target.allFinite()) return std::nullopt;

  const auto weights =
      solve_weighted(moments, taper, target,
                     Eigen::Map<const Eigen::VectorXd>(
                         w0.data(),
                         static_cast<Eigen::Index>(w0.size())));
  if (!weights.has_value() || weights->size() != rows) return std::nullopt;
  return sorted_weights(samples, *weights);
}

std::optional<CebWeights> build_ceb_cubic_cell_integral(
    const CebComponent& component, CebVec2 origin, double h,
    const std::vector<WallSampleXZ>& samples,
    const std::vector<CebWallPlane>& zero_walls, const CebWeights& initial) {
  if (!(h > 0.0) || !finite(h) || !finite(origin.x) || !finite(origin.z)) {
    return std::nullopt;
  }
  if (!polygon_usable(component.outer)) return std::nullopt;
  double total_area = std::abs(polygon_signed_area(component.outer));
  for (const std::vector<CebVec2>& hole : component.holes) {
    if (!polygon_usable(hole)) return std::nullopt;
    total_area -= std::abs(polygon_signed_area(hole));
  }
  if (!(total_area > 0.0) || !finite(total_area)) return std::nullopt;

  std::vector<ScaledWall> walls;
  if (!build_scaled_walls(zero_walls, origin, h, walls)) return std::nullopt;

  const int degree = kCubicDegree - static_cast<int>(zero_walls.size());
  if (degree < 0) return std::nullopt;
  const auto powers = make_powers(degree);
  const std::size_t columns = powers.size();
  if (samples.size() < columns) return std::nullopt;

  std::vector<double> w0;
  if (!prepare_samples(samples, initial, w0)) return std::nullopt;

  const Eigen::Index rows = static_cast<Eigen::Index>(samples.size());
  const Eigen::Index cols = static_cast<Eigen::Index>(columns);
  Eigen::MatrixXd moments(rows, cols);
  Eigen::VectorXd taper(rows);
  for (Eigen::Index row = 0; row < rows; ++row) {
    const WallSampleXZ& sample = samples[static_cast<std::size_t>(row)];
    const CebVec2 xi{(sample.position.x - origin.x) / h,
                     (sample.position.z - origin.z) / h};
    if (!finite(xi.x) || !finite(xi.z)) return std::nullopt;
    const double wall = wall_product(walls, xi, nullptr, nullptr);
    if (!finite(wall)) return std::nullopt;
    taper(row) = std::exp(-kDistanceDecay * (xi.x * xi.x + xi.z * xi.z));
    if (!finite(taper(row))) return std::nullopt;
    for (Eigen::Index column = 0; column < cols; ++column) {
      moments(row, column) =
          monomial_value(xi, powers[static_cast<std::size_t>(column)]) * wall;
      if (!finite(moments(row, column))) return std::nullopt;
    }
  }

  Eigen::VectorXd target = Eigen::VectorXd::Zero(cols);
  if (!add_ring_integral(component.outer, 1.0, origin, h, walls, powers,
                         target)) {
    return std::nullopt;
  }
  for (const std::vector<CebVec2>& hole : component.holes) {
    if (!add_ring_integral(hole, -1.0, origin, h, walls, powers, target)) {
      return std::nullopt;
    }
  }

  const auto weights =
      solve_weighted(moments, taper, target,
                     Eigen::Map<const Eigen::VectorXd>(
                         w0.data(),
                         static_cast<Eigen::Index>(w0.size())));
  if (!weights.has_value() || weights->size() != rows) return std::nullopt;
  return sorted_weights(samples, *weights);
}

std::optional<CebAxisStencils> build_ceb_quartic_axis(
    const std::vector<double>& faces) {
  if (faces.size() < kAxisSupport - 1) return std::nullopt;  // need n >= 3
  for (std::size_t i = 0; i < faces.size(); ++i) {
    if (!finite(faces[i])) return std::nullopt;
    if (i > 0 && !(faces[i] > faces[i - 1])) return std::nullopt;
  }

  const std::size_t cells = faces.size() - 1;
  std::vector<double> samples(cells + 2);
  samples.front() = faces.front();
  for (std::size_t i = 1; i <= cells; ++i) {
    samples[i] = 0.5 * (faces[i - 1] + faces[i]);
  }
  samples.back() = faces.back();
  for (std::size_t i = 0; i < samples.size(); ++i) {
    if (!finite(samples[i])) return std::nullopt;
    if (i > 0 && !(samples[i] > samples[i - 1])) return std::nullopt;
  }

  CebAxisStencils result;
  result.face_derivative.reserve(faces.size());
  for (std::size_t j = 0; j < faces.size(); ++j) {
    const std::vector<std::size_t> support =
        nearest_axis_support(samples, faces[j]);
    if (support.size() != kAxisSupport) return std::nullopt;
    const auto weights = quartic_derivative_weights(samples, support, faces[j]);
    if (!weights.has_value()) return std::nullopt;
    CebWeights row;
    row.reserve(kAxisSupport);
    for (std::size_t k = 0; k < kAxisSupport; ++k) {
      const double value = (*weights)(static_cast<Eigen::Index>(k));
      if (!finite(value)) return std::nullopt;
      row.emplace_back(static_cast<std::int64_t>(support[k]), value);
    }
    std::sort(row.begin(), row.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    result.face_derivative.push_back(std::move(row));
  }

  result.cell_integral.reserve(cells);
  for (std::size_t c = 0; c < cells; ++c) {
    const double centre = 0.5 * (faces[c] + faces[c + 1]);
    const std::vector<std::size_t> support =
        nearest_axis_support(samples, centre);
    if (support.size() != kAxisSupport) return std::nullopt;
    const auto weights =
        quartic_cell_integral_weights(samples, support, faces[c], faces[c + 1]);
    if (!weights.has_value()) return std::nullopt;
    CebWeights row;
    row.reserve(kAxisSupport);
    for (std::size_t k = 0; k < kAxisSupport; ++k) {
      const double value = (*weights)(static_cast<Eigen::Index>(k));
      if (!finite(value)) return std::nullopt;
      row.emplace_back(static_cast<std::int64_t>(support[k]), value);
    }
    std::sort(row.begin(), row.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    result.cell_integral.push_back(std::move(row));
  }
  return result;
}

}  // namespace eb::parallel

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
