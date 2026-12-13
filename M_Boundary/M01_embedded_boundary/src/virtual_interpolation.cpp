#include "eb/virtual_interpolation.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace eb::parallel {
namespace {

struct FitWeights {
  std::array<double, 8> linear{};
  std::array<double, 8> affine{};
  bool usable = false;
  bool affine_ok = false;
};

// Partial-pivot solve of a 4x4 system; returns false if singular or non-finite.
bool solve4(std::array<std::array<double, 4>, 4> a,
            std::array<double, 4> b, std::array<double, 4>& x) {
  double scale = 0.0;
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      if (!std::isfinite(a[i][j])) return false;
      const double v = std::fabs(a[i][j]);
      if (v > scale) scale = v;
    }
  }
  if (!(scale > 0.0) || !std::isfinite(scale)) return false;
  const double tol = 1e-12 * scale;

  for (int k = 0; k < 4; ++k) {
    int p = k;
    double best = std::fabs(a[k][k]);
    for (int i = k + 1; i < 4; ++i) {
      const double v = std::fabs(a[i][k]);
      if (v > best) {
        best = v;
        p = i;
      }
    }
    if (!(best > tol)) return false;
    if (p != k) {
      for (int j = 0; j < 4; ++j) {
        const double t = a[p][j];
        a[p][j] = a[k][j];
        a[k][j] = t;
      }
      const double t = b[p];
      b[p] = b[k];
      b[k] = t;
    }
    const double pivot = a[k][k];
    for (int i = k + 1; i < 4; ++i) {
      const double f = a[i][k] / pivot;
      a[i][k] = 0.0;
      for (int j = k + 1; j < 4; ++j) a[i][j] -= f * a[k][j];
      b[i] -= f * b[k];
    }
  }

  for (int i = 3; i >= 0; --i) {
    double s = b[i];
    for (int j = i + 1; j < 4; ++j) s -= a[i][j] * x[j];
    if (!(std::fabs(a[i][i]) > tol)) return false;
    x[i] = s / a[i][i];
    if (!std::isfinite(x[i])) return false;
  }
  return true;
}

bool all_finite(const Vec3& value) {
  return std::isfinite(value[0]) && std::isfinite(value[1]) &&
         std::isfinite(value[2]);
}

// The tested fits: a constant normal slope is always attempted first; the
// 4x4 affine normal-slope fit replaces it only when all guards pass.
FitWeights make_weights(double d_node,
                        const std::array<double, 8>& distances,
                        const std::array<std::array<double, 3>, 8>& offsets,
                        int count) {
  FitWeights out;
  if (count <= 0 || count > 8 || !std::isfinite(d_node)) return out;

  // Constant normal slope: w_i = d_node * d_i / sum(d_i^2).
  double denom = 0.0;
  for (int i = 0; i < count; ++i) {
    const double d = distances[i];
    if (!std::isfinite(d)) return out;
    denom += d * d;
  }
  if (!(denom > 0.0) || !std::isfinite(denom)) return out;

  double l1 = 0.0;
  for (int i = 0; i < count; ++i) {
    const double w = d_node * distances[i] / denom;
    if (!std::isfinite(w)) return out;
    out.linear[i] = w;
    l1 += std::fabs(w);
    if (!(l1 <= 3.0)) return out;
  }
  out.usable = true;
  out.affine = out.linear;  // Fallback unless the affine fit succeeds.
  out.affine_ok = false;

  if (count < 4) return out;

  // Affine normal slope: v_i = d_i * [1, x, y, z], M z = e0.
  std::array<std::array<double, 4>, 4> M{};
  for (int i = 0; i < count; ++i) {
    const double d = distances[i];
    const std::array<double, 3>& o = offsets[i];
    if (!std::isfinite(o[0]) || !std::isfinite(o[1]) ||
        !std::isfinite(o[2])) {
      return out;
    }
    const std::array<double, 4> v{d, d * o[0], d * o[1], d * o[2]};
    for (int a = 0; a < 4; ++a) {
      if (!std::isfinite(v[a])) return out;
      for (int b = 0; b < 4; ++b) M[a][b] += v[a] * v[b];
    }
  }
  for (int a = 0; a < 4; ++a) {
    for (int b = 0; b < 4; ++b) {
      if (!std::isfinite(M[a][b])) return out;
    }
  }

  std::array<double, 4> z{};
  if (!solve4(M, std::array<double, 4>{1.0, 0.0, 0.0, 0.0}, z)) {
    return out;
  }

  std::array<double, 8> aw{};
  double affine_l1 = 0.0;
  for (int i = 0; i < count; ++i) {
    const double d = distances[i];
    const std::array<double, 3>& o = offsets[i];
    const double w =
        d_node * d * (z[0] + z[1] * o[0] + z[2] * o[1] + z[3] * o[2]);
    if (!std::isfinite(w)) return out;
    aw[i] = w;
    affine_l1 += std::fabs(w);
    if (!(affine_l1 <= 3.0)) return out;
  }

  // First-order moment check: sum(w_i d_i) = d_node and
  // sum(w_i d_i offset_i) = 0.
  const double mtol = 1e-9 * (1.0 + std::fabs(d_node));
  double m0 = 0.0;
  std::array<double, 3> m1{};
  for (int i = 0; i < count; ++i) {
    const double wd = aw[i] * distances[i];
    m0 += wd;
    for (int c = 0; c < 3; ++c) m1[c] += wd * offsets[i][c];
  }
  if (!std::isfinite(m0) || std::fabs(m0 - d_node) > mtol) return out;
  for (int c = 0; c < 3; ++c) {
    if (!std::isfinite(m1[c]) || std::fabs(m1[c]) > mtol) return out;
  }

  out.affine = aw;
  out.affine_ok = true;
  return out;
}

}  // namespace

bool VirtualInterpolation::valid() const noexcept {
  if (order == VirtualInterpolationOrder::None || count <= 0 || count > 8) {
    return false;
  }
  for (int i = 0; i < count; ++i) {
    if (!std::isfinite(weights[static_cast<std::size_t>(i)])) return false;
  }
  return true;
}

double VirtualInterpolation::apply(const std::array<double, 8>& values,
                                   double wall_value) const {
  if (!valid()) {
    throw std::logic_error("apply() called on an invalid VirtualInterpolation");
  }
  double result = wall_value;
  for (int i = 0; i < count; ++i) {
    result += weights[static_cast<std::size_t>(i)] *
              (values[static_cast<std::size_t>(i)] - wall_value);
  }
  return result;
}

VirtualInterpolation make_virtual_interpolation(
    const Surface& wall, const Vec3& target,
    const std::array<Vec3, 8>& centers, int count, double h) {
  VirtualInterpolation out;
  if (count <= 0 || count > 8) return out;
  if (!(h > 0.0) || !std::isfinite(h)) return out;
  if (!all_finite(wall.point) || !all_finite(target) ||
      !all_finite(wall.area_vector)) {
    return out;
  }
  const double area_norm = norm(wall.area_vector);
  if (!(area_norm > 0.0) || !std::isfinite(area_norm)) return out;
  const Vec3 normal = wall.area_vector / area_norm;
  const double d_node = dot(wall.point - target, normal) / h;
  if (!std::isfinite(d_node)) return out;

  std::array<double, 8> distances{};
  std::array<std::array<double, 3>, 8> offsets{};
  for (int i = 0; i < count; ++i) {
    if (!all_finite(centers[static_cast<std::size_t>(i)])) return out;
    const Vec3 delta = centers[static_cast<std::size_t>(i)] - target;
    const std::array<double, 3> offset{delta[0] / h, delta[1] / h,
                                       delta[2] / h};
    if (!std::isfinite(offset[0]) || !std::isfinite(offset[1]) ||
        !std::isfinite(offset[2])) {
      return out;
    }
    offsets[static_cast<std::size_t>(i)] = offset;
    distances[static_cast<std::size_t>(i)] =
        dot(wall.point - centers[static_cast<std::size_t>(i)], normal) / h;
  }

  const FitWeights fit = make_weights(d_node, distances, offsets, count);
  if (!fit.usable) return out;
  out.count = count;
  if (fit.affine_ok) {
    out.weights = fit.affine;
    out.order = VirtualInterpolationOrder::LinearSlope;
  } else {
    out.weights = fit.linear;
    out.order = VirtualInterpolationOrder::NormalLinear;
  }
  return out;
}

}  // namespace eb::parallel

// M01 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
