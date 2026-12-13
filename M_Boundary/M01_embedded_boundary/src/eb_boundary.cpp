#include "eb/eb_boundary.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace eb::parallel {
namespace {

struct Stencil {
  std::vector<std::pair<std::int64_t, double>> weights;
  double constant = 0.0;
  bool high_order = false;
};

bool solve3(std::array<Vec3, 3> a, Vec3 b, Vec3& x) {
  double scale = 0.0;
  for (const auto& row : a) {
    for (int d = 0; d < 3; ++d) scale = std::max(scale, std::abs(row[d]));
  }
  if (scale == 0.0) return false;
  for (int k = 0; k < 3; ++k) {
    int pivot = k;
    for (int r = k + 1; r < 3; ++r) {
      if (std::abs(a[r][k]) > std::abs(a[pivot][k])) pivot = r;
    }
    if (std::abs(a[pivot][k]) < 1e-12 * scale) return false;
    std::swap(a[k], a[pivot]);
    std::swap(b[k], b[pivot]);
    for (int r = k + 1; r < 3; ++r) {
      const double factor = a[r][k] / a[k][k];
      for (int c = k; c < 3; ++c) a[r][c] -= factor * a[k][c];
      b[r] -= factor * b[k];
    }
  }
  for (int k = 2; k >= 0; --k) {
    double value = b[k];
    for (int j = k + 1; j < 3; ++j) value -= a[k][j] * x[j];
    x[k] = value / a[k][k];
  }
  return true;
}

std::int64_t global_cell_id(const LocalGeometry& geom, std::int64_t i,
                            std::int64_t j, std::int64_t k) {
  return (k * static_cast<std::int64_t>(geom.n) + j) *
             static_cast<std::int64_t>(geom.n) +
         i;
}

// Global column for an active cell, or -1 when the cell is outside the local
// box/halo or has zero gas volume.
std::int64_t active_global_id(const LocalGeometry& geom, std::int64_t i,
                              std::int64_t j, std::int64_t k) {
  const CellData* cell = geom.cell_at(i, j, k);
  if (cell == nullptr || !cell->active()) return -1;
  return global_cell_id(geom, i, j, k);
}

// Unit wall value: the old Dirichlet constant is kept without the potential
// callback and represents the coefficient of a unit wall value.
Stencil boundary_stencil(const LocalGeometry& geom, std::int64_t owner_i,
                         std::int64_t owner_j, std::int64_t owner_k,
                         const Vec3& xb, const Vec3& outward) {
  const auto owner_row = [&](std::int64_t i, std::int64_t j, std::int64_t k) {
    return active_global_id(geom, i, j, k);
  };
  const auto center = [&](std::int64_t i, std::int64_t j, std::int64_t k) {
    return geom.center(i, j, k);
  };
  Stencil stencil;
  const double boundary = 1.0;
  const Vec3 inward = outward * -1.0;
  int axis = 0;
  for (int d = 1; d < 3; ++d) {
    if (std::abs(inward[d]) > std::abs(inward[axis])) axis = d;
  }
  const int direction = inward[axis] > 0.0 ? 1 : -1;
  const std::array<std::int64_t, 3> owner{owner_i, owner_j, owner_k};
  const double ray_coordinate = (xb[axis] - geom.origin[axis]) / geom.h - 0.5;
  int plane =
      direction > 0 ? static_cast<int>(std::floor(ray_coordinate)) + 1
                    : static_cast<int>(std::ceil(ray_coordinate)) - 1;
  while ((plane - ray_coordinate) / inward[axis] < 0.5) plane += direction;
  const int t0 = (axis + 1) % 3;
  const int t1 = (axis + 2) % 3;
  std::array<Stencil, 2> interpolated;
  std::array<double, 2> distance{};
  bool available = true;
  for (int p = 0; p < 2 && available; ++p) {
    distance[p] = (plane + p * direction - ray_coordinate) / inward[axis];
    const Vec3 x = xb + inward * (geom.h * distance[p]);
    const double a = (x[t0] - geom.origin[t0]) / geom.h - 0.5;
    const double b = (x[t1] - geom.origin[t1]) / geom.h - 0.5;
    const int ia = static_cast<int>(std::round(a));
    const int ib = static_cast<int>(std::round(b));
    const double u = a - ia;
    const double v = b - ib;
    const std::array<double, 3> wa{0.5 * u * (u - 1.0), 1.0 - u * u,
                                   0.5 * u * (u + 1.0)};
    const std::array<double, 3> wb{0.5 * v * (v - 1.0), 1.0 - v * v,
                                   0.5 * v * (v + 1.0)};
    for (int j = 0; j < 3 && available; ++j) {
      for (int i = 0; i < 3; ++i) {
        std::array<std::int64_t, 3> index = owner;
        index[axis] = plane + p * direction;
        index[t0] = ia + i - 1;
        index[t1] = ib + j - 1;
        if (index[0] < 0 || index[0] >= geom.domain_cells[0] ||
            index[1] < 0 || index[1] >= geom.domain_cells[1] ||
            index[2] < 0 || index[2] >= geom.domain_cells[2]) {
          available = false;
          break;
        }
        const std::int64_t row = owner_row(index[0], index[1], index[2]);
        if (row < 0) {
          available = false;
          break;
        }
        interpolated[p].weights.emplace_back(row, wa[i] * wb[j]);
      }
    }
  }
  if (available) {
    const double d1 = distance[0];
    const double d2 = distance[1];
    stencil.constant = (1.0 / d1 + 1.0 / d2) * boundary;
    const std::array<double, 2> coefficient{-d2 / (d1 * (d2 - d1)),
                                            d1 / (d2 * (d2 - d1))};
    for (int p = 0; p < 2; ++p) {
      for (const auto& [row, weight] : interpolated[p].weights) {
        stencil.weights.emplace_back(row, coefficient[p] * weight);
      }
    }
    stencil.high_order = true;
    return stencil;
  }

  std::vector<std::pair<std::int64_t, Vec3>> neighbours;
  std::array<int, 3> signs{};
  for (int d = 0; d < 3; ++d) {
    signs[d] =
        inward[d] > 0.0
            ? 1
            : (inward[d] < 0.0
                   ? -1
                   : (owner[d] < geom.domain_cells[d] / 2 ? 1 : -1));
  }
  for (int mask = 1; mask < 8; ++mask) {
    std::array<std::int64_t, 3> index = owner;
    for (int d = 0; d < 3; ++d) {
      if ((mask >> d) & 1) index[d] += signs[d];
    }
    if (index[0] < 0 || index[0] >= geom.domain_cells[0] ||
        index[1] < 0 || index[1] >= geom.domain_cells[1] ||
        index[2] < 0 || index[2] >= geom.domain_cells[2]) {
      continue;
    }
    const std::int64_t row = owner_row(index[0], index[1], index[2]);
    if (row >= 0) {
      neighbours.emplace_back(
          row, (center(index[0], index[1], index[2]) - xb) / geom.h);
    }
  }
  const auto least_squares = [&]() {
    std::array<Vec3, 3> gram{};
    for (const auto& item : neighbours) {
      for (int d = 0; d < 3; ++d) {
        for (int e = 0; e < 3; ++e) {
          gram[d][e] += item.second[d] * item.second[e];
        }
      }
    }
    Vec3 multiplier{};
    if (!solve3(gram, outward, multiplier)) return false;
    stencil.weights.clear();
    stencil.constant = 0.0;
    for (const auto& [row, dx] : neighbours) {
      const double weight = dot(dx, multiplier);
      stencil.weights.emplace_back(row, weight);
      stencil.constant -= weight * boundary;
    }
    return true;
  };
  if (least_squares()) return stencil;
  // General last-resort fallback: the original +-2 search is not restricted to
  // walls touching the outer box.  Keep only true gas centers on the inward
  // side of this wall and use the nearest twelve.
  neighbours.clear();
  for (int k = -2; k <= 2; ++k) {
    for (int j = -2; j <= 2; ++j) {
      for (int i = -2; i <= 2; ++i) {
        const std::int64_t ii = owner[0] + i;
        const std::int64_t jj = owner[1] + j;
        const std::int64_t kk = owner[2] + k;
        if (ii < 0 || ii >= geom.domain_cells[0] || jj < 0 ||
            jj >= geom.domain_cells[1] || kk < 0 ||
            kk >= geom.domain_cells[2]) {
          continue;
        }
        const std::int64_t row = owner_row(ii, jj, kk);
        if (row < 0) continue;
        const Vec3 c = center(ii, jj, kk);
        const Vec3 dx = c - xb;
        if (dot(dx, inward) <= 0.0 || !(geom.level_at(c) > 0.0)) continue;
        neighbours.emplace_back(row, dx / geom.h);
      }
    }
  }
  std::sort(neighbours.begin(), neighbours.end(),
            [](const auto& a, const auto& b) {
              return norm(a.second) < norm(b.second);
            });
  if (neighbours.size() > 12) neighbours.resize(12);
  if (least_squares()) return stencil;
  throw std::runtime_error(
      "Rank-deficient distributed boundary stencil at cell (" +
      std::to_string(owner[0]) + "," + std::to_string(owner[1]) + "," +
      std::to_string(owner[2]) + "): enlarge halo");
}

}  // namespace

std::vector<WallStencil> build_wall_stencils(const LocalGeometry& geom) {
  if (geom.is_ceb()) {
    throw std::logic_error(
        "build_wall_stencils is not available for CEB geometry: the uniform "
        "stencil model does not apply to physical nonuniform axes");
  }
  std::vector<WallStencil> rows;
  const int nx = geom.box_n[0];
  const int ny = geom.box_n[1];
  const int nz = geom.box_n[2];
  for (int kk = 0; kk < nz; ++kk) {
    for (int jj = 0; jj < ny; ++jj) {
      for (int ii = 0; ii < nx; ++ii) {
        const std::int64_t i = geom.box_lo[0] + ii;
        const std::int64_t j = geom.box_lo[1] + jj;
        const std::int64_t k = geom.box_lo[2] + kk;
        if (!geom.partition.owns(i, j, k)) continue;
        const CellData* cell = geom.cell_at(i, j, k);
        if (cell == nullptr || !cell->active() ||
            !(cell->boundary.area > 0.0)) {
          continue;
        }
        const double magnitude = norm(cell->boundary.area_vector);
        if (!(magnitude > 0.0) || !std::isfinite(magnitude)) continue;
        const Vec3 outward = cell->boundary.area_vector / magnitude;
        const Stencil stencil =
            boundary_stencil(geom, i, j, k, cell->boundary.point, outward);
        WallStencil row;
        row.cell_id = global_cell_id(geom, i, j, k);
        row.point = cell->boundary.point;
        row.outward_normal = outward;
        row.normal_area = magnitude;
        row.wall_coefficient = stencil.constant / geom.h;
        row.cell_coefficients.reserve(stencil.weights.size());
        for (const auto& [column, weight] : stencil.weights) {
          row.cell_coefficients.emplace_back(column, weight / geom.h);
        }
        row.quadratic = stencil.high_order;
        rows.push_back(std::move(row));
      }
    }
  }
  return rows;
}

}  // namespace eb::parallel

// M01 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
