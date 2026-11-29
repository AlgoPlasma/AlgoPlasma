#pragma once

#include "eb/eb_geometry.hpp"

#include <array>
#include <stdexcept>

namespace eb::parallel {

enum class VirtualInterpolationOrder {
  None,
  // Linear in the wall-normal coordinate only.
  NormalLinear,
  // The normal slope varies linearly with local position.
  LinearSlope
};

// Weights for extrapolating a wall value to `target` from up to eight cell
// centers.  `weights[i]` corresponds to `centers[i]`.  Evaluation is
//
//   wall_value + sum(weights[i] * (values[i] - wall_value)),
//
// so a nonzero or time-varying wall_value is supported.  The wall normal and
// signed distances come from the selected local wall; wall intersections and
// corner selection are left to the caller.
struct VirtualInterpolation {
  std::array<double, 8> weights{};
  int count = 0;
  VirtualInterpolationOrder order = VirtualInterpolationOrder::None;

  bool valid() const noexcept;

  // Throws std::logic_error when !valid().
  double apply(const std::array<double, 8>& values, double wall_value) const;
};

// Builds interpolation weights for a locally planar wall patch.  The outward
// normal is normalized from wall.area_vector.  Signed normal distances are
// dot(wall.point - x, n) / h, and Cartesian offsets are (center - target) / h.
// An invalid wall, sample set or length scale leaves the result invalid.
VirtualInterpolation make_virtual_interpolation(
    const Surface& wall, const Vec3& target,
    const std::array<Vec3, 8>& centers, int count, double h);

}  // namespace eb::parallel

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
