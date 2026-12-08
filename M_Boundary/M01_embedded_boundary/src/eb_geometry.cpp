#include "eb/eb_geometry.hpp"

#include "eb/eb_ceb.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <omp.h>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace eb::parallel {
namespace {

constexpr double kPi = 3.14159265358979323846;

Vec3 vertex(const LocalGeometry& geom, std::int64_t i, std::int64_t j,
            std::int64_t k) {
  return {geom.origin[0] + static_cast<double>(i) * geom.h,
          geom.origin[1] + static_cast<double>(j) * geom.h,
          geom.origin[2] + static_cast<double>(k) * geom.h};
}

struct Point {
  Vec3 x;
  double level = 0.0;
};
using Polygon = std::vector<Point>;

Point intersection(const Point& a, const Point& b) {
  const double t = a.level / (a.level - b.level);
  return {a.x + (b.x - a.x) * t, 0.0};
}

Polygon clip(const Polygon& points) {
  Polygon out;
  for (std::size_t k = 0; k < points.size(); ++k) {
    const Point& a = points[k];
    const Point& b = points[(k + 1) % points.size()];
    if (a.level >= 0.0) out.push_back(a);
    if ((a.level < 0.0 && b.level > 0.0) || (a.level > 0.0 && b.level < 0.0)) {
      out.push_back(intersection(a, b));
    }
  }
  return out;
}

Surface surface(const Polygon& polygon) {
  Surface result;
  if (polygon.size() < 3) return result;
  for (std::size_t k = 1; k + 1 < polygon.size(); ++k) {
    const Vec3 area_vector =
        cross(polygon[k].x - polygon[0].x, polygon[k + 1].x - polygon[0].x) * 0.5;
    const double area = norm(area_vector);
    result.area += area;
    result.area_vector = result.area_vector + area_vector;
    result.centroid =
        result.centroid + (polygon[0].x + polygon[k].x + polygon[k + 1].x) * (area / 3.0);
  }
  if (result.area > 0.0) result.centroid = result.centroid / result.area;
  return result;
}

void tetrahedron(const std::array<Point, 4>& points, CellData& cell, double h) {
  int inside = 0;
  for (const auto& point : points) inside += point.level > 0.0;
  if (inside == 0) return;
  const double full =
      std::abs(dot(points[1].x - points[0].x,
                   cross(points[2].x - points[0].x, points[3].x - points[0].x))) /
      6.0;
  if (inside == 4) {
    Vec3 c{};
    for (const auto& point : points) c = c + point.x;
    cell.volume += full;
    cell.volume_centroid = cell.volume_centroid + c * (full / 4.0);
    return;
  }
  std::vector<Polygon> facets;
  for (int omit = 0; omit < 4; ++omit) {
    Polygon face;
    for (int j = 0; j < 4; ++j) {
      if (j != omit) face.push_back(points[j]);
    }
    if (dot(cross(face[1].x - face[0].x, face[2].x - face[0].x),
            points[omit].x - face[0].x) > 0.0) {
      std::swap(face[1], face[2]);
    }
    if (std::all_of(face.begin(), face.end(), [](const Point& p) { return p.level == 0.0; })) {
      continue;
    }
    auto kept = clip(face);
    if (kept.size() >= 3) facets.push_back(std::move(kept));
  }
  Polygon cap;
  const double duplicate_tolerance = 64.0 * std::numeric_limits<double>::epsilon() * h;
  auto add = [&](Point point) {
    for (const auto& existing : cap) {
      if (norm(existing.x - point.x) < duplicate_tolerance) return;
    }
    cap.push_back(point);
  };
  for (int j = 0; j < 4; ++j) {
    if (points[j].level == 0.0) add(points[j]);
    for (int k = j + 1; k < 4; ++k) {
      if ((points[j].level < 0.0 && points[k].level > 0.0) ||
          (points[j].level > 0.0 && points[k].level < 0.0)) {
        add(intersection(points[j], points[k]));
      }
    }
  }
  if (cap.size() >= 3) {
    Vec3 c{};
    for (const auto& point : cap) c = c + point.x;
    c = c / static_cast<double>(cap.size());
    Vec3 normal = cross(cap[1].x - cap[0].x, cap[2].x - cap[0].x);
    if (norm(normal) < 1e-30) throw std::runtime_error("Degenerate EB cap");
    normal = normal / norm(normal);
    for (const auto& point : points) {
      if (point.level > 0.0) {
        if (dot(normal, point.x - c) > 0.0) normal = normal * -1.0;
        break;
      }
    }
    Vec3 u = cap[0].x - c;
    u = u / norm(u);
    const Vec3 v = cross(normal, u);
    std::sort(cap.begin(), cap.end(), [&](const Point& a, const Point& b) {
      const Vec3 da = a.x - c;
      const Vec3 db = b.x - c;
      return std::atan2(dot(da, v), dot(da, u)) <
             std::atan2(dot(db, v), dot(db, u));
    });
    const Surface s = surface(cap);
    cell.boundary.area += s.area;
    cell.boundary.centroid = cell.boundary.centroid + s.centroid * s.area;
    cell.boundary.area_vector = cell.boundary.area_vector + s.area_vector;
    facets.push_back(cap);
  }
  Vec3 reference{};
  int count = 0;
  for (const auto& face : facets) {
    for (const auto& point : face) {
      reference = reference + point.x;
      ++count;
    }
  }
  if (count == 0) return;
  reference = reference / static_cast<double>(count);
  for (const auto& face : facets) {
    for (std::size_t k = 1; k + 1 < face.size(); ++k) {
      const double volume =
          std::abs(dot(face[0].x - reference,
                       cross(face[k].x - reference, face[k + 1].x - reference))) /
          6.0;
      const Vec3 c = (reference + face[0].x + face[k].x + face[k + 1].x) / 4.0;
      cell.volume += volume;
      cell.volume_centroid = cell.volume_centroid + c * volume;
    }
  }
}

bool in_domain(const LocalGeometry& geom, std::int64_t i, std::int64_t j,
               std::int64_t k) {
  return i >= 0 && i < geom.domain_cells[0] &&
         j >= 0 && j < geom.domain_cells[1] &&
         k >= 0 && k < geom.domain_cells[2];
}

bool has_cached_vertex(const LocalGeometry& geom, std::int64_t i,
                       std::int64_t j, std::int64_t k) {
  if (geom.empty()) return false;
  return i >= geom.box_lo[0] && i <= geom.box_hi[0] + 1 &&
         j >= geom.box_lo[1] && j <= geom.box_hi[1] + 1 &&
         k >= geom.box_lo[2] && k <= geom.box_hi[2] + 1;
}

double domain_vertex_level(const LocalGeometry& geom, std::int64_t i,
                           std::int64_t j, std::int64_t k) {
  if (has_cached_vertex(geom, i, j, k)) return geom.vertex_level(i, j, k);
  return geom.level_at(vertex(geom, i, j, k));
}

bool cell_near_boundary(const LocalGeometry& geom, std::int64_t i,
                        std::int64_t j, std::int64_t k) {
  if (geom.refinement <= 1 || !in_domain(geom, i, j, k)) return false;
  double min_level = 1e100;
  double max_level = -1e100;
  double nearest = 1e100;
  for (int b = 0; b < 8; ++b) {
    const double level = domain_vertex_level(geom, i + ((b >> 0) & 1),
                                             j + ((b >> 1) & 1),
                                             k + ((b >> 2) & 1));
    min_level = std::min(min_level, level);
    max_level = std::max(max_level, level);
    nearest = std::min(nearest, std::abs(level));
  }
  if (min_level <= 0.0 && max_level >= 0.0) return true;
  const double span = max_level - min_level;
  return span > 0.0 ? nearest <= std::sqrt(3.0) * span
                    : nearest <= std::sqrt(3.0) * geom.h;
}

bool face_needs_refinement(const LocalGeometry& geom, int axis,
                           std::int64_t q, std::int64_t t0_index,
                           std::int64_t t1_index) {
  if (geom.refinement <= 1) return false;
  const int t0 = (axis + 1) % 3;
  const int t1 = (axis + 2) % 3;
  std::array<std::int64_t, 3> b{0, 0, 0};
  b[axis] = q;
  b[t0] = t0_index;
  b[t1] = t1_index;
  std::array<std::int64_t, 3> b10 = b;
  std::array<std::int64_t, 3> b01 = b;
  std::array<std::int64_t, 3> b11 = b;
  b10[t0]++;
  b01[t1]++;
  b11[t0]++;
  b11[t1]++;
  const double l0 = domain_vertex_level(geom, b[0], b[1], b[2]);
  const double l1 = domain_vertex_level(geom, b10[0], b10[1], b10[2]);
  const double l2 = domain_vertex_level(geom, b11[0], b11[1], b11[2]);
  const double l3 = domain_vertex_level(geom, b01[0], b01[1], b01[2]);
  const double fmin = std::min({l0, l1, l2, l3});
  const double fmax = std::max({l0, l1, l2, l3});
  const double nearest = std::min({std::abs(l0), std::abs(l1),
                                   std::abs(l2), std::abs(l3)});
  const double fspan = fmax - fmin;
  if ((fmin <= 0.0 && fmax >= 0.0) ||
      (fspan > 0.0 ? nearest <= std::sqrt(2.0) * fspan
                   : nearest <= std::sqrt(2.0) * geom.h)) {
    return true;
  }
  // Check both global adjacent cells regardless of MPI partition/halo so
  // shared faces refine identically on both ranks and close cut cells.
  std::array<std::int64_t, 3> adj = b;
  if (cell_near_boundary(geom, adj[0], adj[1], adj[2])) return true;
  adj[axis] = q - 1;
  if (cell_near_boundary(geom, adj[0], adj[1], adj[2])) return true;
  return false;
}

bool refined_face_has_opposite_sign(const LocalGeometry& geom, int axis,
                                    std::int64_t q, std::int64_t t0_index,
                                    std::int64_t t1_index,
                                    bool expect_positive) {
  const int refinement = geom.refinement;
  const double fine_h = geom.h / refinement;
  const int t0 = (axis + 1) % 3;
  const int t1 = (axis + 2) % 3;
  std::array<std::int64_t, 3> fb{0, 0, 0};
  fb[axis] = q * refinement;
  for (int sj = 0; sj <= refinement; ++sj) {
    fb[t1] = t1_index * refinement + sj;
    for (int si = 0; si <= refinement; ++si) {
      fb[t0] = t0_index * refinement + si;
      const Vec3 x{geom.origin[0] + static_cast<double>(fb[0]) * fine_h,
                   geom.origin[1] + static_cast<double>(fb[1]) * fine_h,
                   geom.origin[2] + static_cast<double>(fb[2]) * fine_h};
      const double level = geom.level_at(x);
      if (expect_positive ? (level <= 0.0) : (level > 0.0)) return true;
    }
  }
  return false;
}

bool cell_needs_refinement(const LocalGeometry& geom, std::int64_t i,
                           std::int64_t j, std::int64_t k) {
  if (geom.refinement <= 1) return false;
  if (cell_near_boundary(geom, i, j, k)) return true;
  // If any of this cell's faces refines (triggered by the neighbor cell) and
  // actually detects a boundary cut, refine this cell too for Gauss closure.
  const bool expect_positive = domain_vertex_level(geom, i, j, k) > 0.0;
  const std::array<std::int64_t, 3> pos{i, j, k};
  for (int axis = 0; axis < 3; ++axis) {
    const int t0 = (axis + 1) % 3;
    const int t1 = (axis + 2) % 3;
    for (int side = 0; side < 2; ++side) {
      const std::int64_t q = pos[axis] + side;
      if (face_needs_refinement(geom, axis, q, pos[t0], pos[t1]) &&
          refined_face_has_opposite_sign(geom, axis, q, pos[t0], pos[t1],
                                         expect_positive)) {
        return true;
      }
    }
  }
  return false;
}

struct QueryBounds {
  Vec3 lo{-std::numeric_limits<double>::infinity(),
          -std::numeric_limits<double>::infinity(),
          -std::numeric_limits<double>::infinity()};
  Vec3 hi{std::numeric_limits<double>::infinity(),
          std::numeric_limits<double>::infinity(),
          std::numeric_limits<double>::infinity()};
};

Vec3 clamp_to_bounds(const QueryBounds& bounds, Vec3 x) {
  for (int axis = 0; axis < 3; ++axis) {
    x[axis] = std::clamp(x[axis], bounds.lo[axis], bounds.hi[axis]);
  }
  return x;
}

double max_ray_distance_in_bounds(const QueryBounds& bounds, const Vec3& p,
                                  const Vec3& dir) {
  double limit = std::numeric_limits<double>::infinity();
  for (int axis = 0; axis < 3; ++axis) {
    if (dir[axis] > 0.0 && std::isfinite(bounds.hi[axis])) {
      limit = std::min(limit, std::max(0.0, (bounds.hi[axis] - p[axis]) / dir[axis]));
    } else if (dir[axis] < 0.0 && std::isfinite(bounds.lo[axis])) {
      limit = std::min(limit, std::max(0.0, (bounds.lo[axis] - p[axis]) / dir[axis]));
    }
  }
  return limit;
}

void build_cell(LocalGeometry& geom, const QueryBounds& query_bounds,
                std::int64_t i, std::int64_t j, std::int64_t k,
                CellData& cell) {
  const std::array<std::array<int, 3>, 6> permutations{{
      {0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}}};
  std::array<Point, 8> corners;
  int positive = 0;
  double min_seen_level = std::numeric_limits<double>::infinity();
  double max_seen_level = -std::numeric_limits<double>::infinity();
  for (int b = 0; b < 8; ++b) {
    const std::int64_t ii = i + ((b >> 0) & 1);
    const std::int64_t jj = j + ((b >> 1) & 1);
    const std::int64_t kk = k + ((b >> 2) & 1);
    corners[b] = {vertex(geom, ii, jj, kk), geom.vertex_level(ii, jj, kk)};
    positive += corners[b].level > 0.0;
    min_seen_level = std::min(min_seen_level, corners[b].level);
    max_seen_level = std::max(max_seen_level, corners[b].level);
  }
  const bool refine = cell_needs_refinement(geom, i, j, k);
  if (refine) {
    const int refinement = geom.refinement;
    const int nf = refinement + 1;
    const double fine_h = geom.h / refinement;
    std::vector<Point> subvertices(static_cast<std::size_t>(nf) * nf * nf);
    auto subid = [=](int a, int b, int c) { return (c * nf + b) * nf + a; };
    for (int c = 0; c < nf; ++c) {
      for (int b = 0; b < nf; ++b) {
        for (int a = 0; a < nf; ++a) {
          const std::int64_t gi = i * refinement + a;
          const std::int64_t gj = j * refinement + b;
          const std::int64_t gk = k * refinement + c;
          const Vec3 x{geom.origin[0] + static_cast<double>(gi) * fine_h,
                       geom.origin[1] + static_cast<double>(gj) * fine_h,
                       geom.origin[2] + static_cast<double>(gk) * fine_h};
          const double lv = geom.level_at(x);
          min_seen_level = std::min(min_seen_level, lv);
          max_seen_level = std::max(max_seen_level, lv);
          subvertices[static_cast<std::size_t>(subid(a, b, c))] = {x, lv};
        }
      }
    }
    for (int c = 0; c < refinement; ++c) {
      for (int b = 0; b < refinement; ++b) {
        for (int a = 0; a < refinement; ++a) {
          std::array<Point, 8> sub;
          int kept = 0;
          for (int corner = 0; corner < 8; ++corner) {
            sub[corner] =
                subvertices[static_cast<std::size_t>(subid(a + (corner & 1),
                                                           b + ((corner >> 1) & 1),
                                                           c + ((corner >> 2) & 1)))];
            kept += sub[corner].level > 0.0;
          }
          if (kept == 0) continue;
          if (kept == 8) {
            const double volume = fine_h * fine_h * fine_h;
            cell.volume += volume;
            cell.volume_centroid =
                cell.volume_centroid + (sub[0].x + sub[7].x) * (volume / 2.0);
          } else {
            for (const auto& permutation : permutations) {
              const int b1 = 1 << permutation[0];
              const int b2 = b1 | (1 << permutation[1]);
              tetrahedron({sub[0], sub[b1], sub[b2], sub[7]}, cell, fine_h);
            }
          }
        }
      }
    }
  } else if (positive == 8) {
    cell.volume = geom.h * geom.h * geom.h;
    cell.volume_centroid = geom.center(i, j, k) * cell.volume;
  } else if (positive > 0) {
    for (const auto& permutation : permutations) {
      const int b1 = 1 << permutation[0];
      const int b2 = b1 | (1 << permutation[1]);
      tetrahedron({corners[0], corners[b1], corners[b2], corners[7]}, cell, geom.h);
    }
  }
  if (cell.volume <= 0.0) return;
  cell.volume_centroid = cell.volume_centroid / cell.volume;
  if (cell.boundary.area > 0.0) {
    cell.boundary.centroid = cell.boundary.centroid / cell.boundary.area;
    cell.boundary.point = cell.boundary.centroid;
    const double magnitude = norm(cell.boundary.area_vector);
    if (magnitude < cell.boundary.area * 1e-8) {
      throw std::runtime_error("Cancelling EB normals: refine the Cartesian grid");
    }
    const Vec3 normal = cell.boundary.area_vector / magnitude;
    const double step = 1e-4 * geom.h;
    const double cell_grad_ref =
        std::max(0.0, max_seen_level - min_seen_level) / geom.h;
    const double min_valid_grad =
        cell_grad_ref > 0.0 ? 1e-8 * cell_grad_ref : 1e-12;
    double grad_scale = cell_grad_ref > 0.0 ? cell_grad_ref : 1.0;
    for (int iteration = 0; iteration < 12; ++iteration) {
      const Vec3 point = cell.boundary.point;
      const double value = geom.level_at(point);
      if (value == 0.0) break;
      double s_plus = std::min(
          step, max_ray_distance_in_bounds(query_bounds, point, normal));
      double s_minus = std::min(
          step,
          max_ray_distance_in_bounds(query_bounds, point, normal * -1.0));
      if (s_plus < 0.25 * step && s_minus >= step) s_plus = 0.0;
      if (s_minus < 0.25 * step && s_plus >= step) s_minus = 0.0;
      const double span = s_plus + s_minus;
      if (!(span > 1e-15 * geom.h)) {
        throw std::runtime_error("Boundary projection lost its normal direction");
      }
      const double v_plus =
          s_plus > 0.0
              ? geom.level_at(
                    clamp_to_bounds(query_bounds, point + normal * s_plus))
              : value;
      const double v_minus =
          s_minus > 0.0
              ? geom.level_at(
                    clamp_to_bounds(query_bounds, point - normal * s_minus))
              : value;
      const double derivative = (v_plus - v_minus) / span;
      if (!std::isfinite(derivative) || std::abs(derivative) <= min_valid_grad) {
        throw std::runtime_error("Boundary projection lost its normal direction");
      }
      grad_scale = std::abs(derivative);
      const double delta = value / derivative;
      if (std::abs(delta) < 1e-12 * geom.h) break;
      const Vec3 move_dir = delta > 0.0 ? (normal * -1.0) : normal;
      const double max_move =
          max_ray_distance_in_bounds(query_bounds, point, move_dir);
      const double move = std::min(std::abs(delta), max_move);
      if (!(move > 0.0)) break;
      cell.boundary.point = clamp_to_bounds(query_bounds, point + move_dir * move);
    }
    if (std::abs(geom.level_at(cell.boundary.point)) > 1e-10 * geom.h * grad_scale ||
        norm(cell.boundary.point - cell.boundary.centroid) > 0.5 * geom.h) {
      throw std::runtime_error("Boundary projection failed: refine the Cartesian grid");
    }
  }
}

Surface aperture_surface(const LocalGeometry& geom, const Polygon& polygon) {
  (void)geom;
  if (std::none_of(polygon.begin(), polygon.end(),
                   [](const Point& point) { return point.level > 0.0; })) {
    return {};
  }
  return surface(clip(polygon));
}

}  // namespace

CaseDefinition make_case(EBCase kind, const SampledSdfInput* sdf_input,
                         const CaseDefinition* external) {
  CaseDefinition result;
  switch (kind) {
    case EBCase::ExternalAnalytic:
      if (external == nullptr || !external->level) {
        throw std::invalid_argument("ExternalAnalytic requires a level function");
      }
      return *external;
    case EBCase::SampledSdf: {
      if (sdf_input == nullptr || !sdf_input->sdf) {
        throw std::invalid_argument("SampledSdf requires a non-null SDF");
      }
      const auto sdf = sdf_input->sdf;
      sdf->require_coverage({-0.5, -0.5, -0.5}, {0.5, 0.5, 0.5});
      result.name = "sampled-sdf";
      result.level = [sdf](const Vec3& x) { return sdf->level(x[0], x[1], x[2]); };
      break;
    }
    case EBCase::Capacitor: {
      constexpr double inner = 0.17;
      constexpr double outer = 0.392;
      result.name = "capacitor";
      result.inner_radius = inner;
      result.outer_radius = outer;
      result.level = [=](const Vec3& x) {
        const double radius = norm(x);
        return std::min(radius - inner, outer - radius);
      };
      break;
    }
    case EBCase::Paper: {
      constexpr double radius = 0.392;
      result.name = "paper";
      result.outer_radius = radius;
      result.level = [=](const Vec3& x) { return radius - norm(x); };
      break;
    }
    case EBCase::Sphere: {
      constexpr double radius = 0.213;
      result.name = "sphere";
      result.inner_radius = radius;
      result.outer_radius = radius;
      result.level = [=](const Vec3& x) { return norm(x) - radius; };
      break;
    }
    case EBCase::InclinedCaps: {
      const Vec3 normal = Vec3{1.0, 0.375, 0.0625} /
          std::sqrt(1.0 + 0.375 * 0.375 + 0.0625 * 0.0625);
      result.name = "inclined-caps";
      result.level = [normal](const Vec3& x) {
        const double axial = dot(x, normal);
        const double radial = norm(x - normal * axial);
        const double p = std::max(0.0, (std::abs(axial) - 0.12) / 0.18);
        const double q = std::max(0.0, (radial - 0.22) / 0.14);
        return (1.0 - (p * p) * (p * p) - (q * q) * (q * q)) / 32.0;
      };
      break;
    }
    case EBCase::Affine:
      result.name = "all-gas";
      result.level = [](const Vec3&) { return 1.0; };
      break;
    default:
      throw std::invalid_argument("unrecognized embedded geometry case");
  }
  return result;
}

namespace {

std::int64_t floor_div(std::int64_t value, std::int64_t divisor) {
  std::int64_t quotient = value / divisor;
  const std::int64_t remainder = value % divisor;
  if (remainder != 0 && ((remainder < 0) != (divisor < 0))) --quotient;
  return quotient;
}

}  // namespace

AxisBounds aligned_axis_bounds(std::int64_t candidate_lo,
                               std::int64_t candidate_hi, int dims, int coord,
                               int alignment) {
  AxisBounds bounds;
  if (alignment < 1) throw std::invalid_argument("alignment must be positive");
  if (dims < 1 || coord < 0 || coord >= dims) return bounds;
  if (candidate_hi < candidate_lo) {
    bounds.lo = candidate_lo;
    bounds.hi = candidate_lo - 1;
    return bounds;
  }
  const std::int64_t block_lo = floor_div(candidate_lo, alignment);
  const std::int64_t block_hi = floor_div(candidate_hi, alignment);
  const std::int64_t block_extent = block_hi - block_lo + 1;
  const std::int64_t lo_block =
      block_lo + block_extent * static_cast<std::int64_t>(coord) / dims;
  const std::int64_t hi_block =
      block_lo + block_extent * static_cast<std::int64_t>(coord + 1) / dims - 1;
  bounds.lo = std::max(candidate_lo, lo_block * alignment);
  bounds.hi = std::min(candidate_hi, (hi_block + 1) * alignment - 1);
  if (bounds.lo > candidate_hi) bounds.lo = candidate_hi + 1;
  if (bounds.hi < candidate_lo) bounds.hi = candidate_lo - 1;
  if (bounds.hi < bounds.lo) bounds.hi = bounds.lo - 1;
  return bounds;
}

int Partition::owner(std::int64_t i, std::int64_t j, std::int64_t k) const {
  const std::array<std::int64_t, 3> input{i, j, k};
  for (int axis = 0; axis < 3; ++axis) {
    if (input[axis] < 0 || input[axis] >= n ||
        input[axis] < candidate_lo[axis] || input[axis] > candidate_hi[axis]) {
      return -1;
    }
  }
  if (weighted) {
    if (tree.empty()) return -1;
    int node = 0;
    while (tree[static_cast<std::size_t>(node)].axis >= 0) {
      const PartitionCut& cut = tree[static_cast<std::size_t>(node)];
      const int child =
          input[cut.axis] < cut.position ? cut.child[0] : cut.child[1];
      if (child < 0) return -1;
      node = child;
    }
    return tree[static_cast<std::size_t>(node)].rank;
  }
  std::array<int, 3> c{0, 0, 0};
  const std::int64_t align = alignment > 0 ? alignment : 1;
  for (int axis = 0; axis < 3; ++axis) {
    if (candidate_extent[axis] <= 0 || dims[axis] < 1) return -1;
    const std::int64_t block_lo = floor_div(candidate_lo[axis], align);
    const std::int64_t block_hi = floor_div(candidate_hi[axis], align);
    const std::int64_t block_extent = block_hi - block_lo + 1;
    if (block_extent <= 0) return -1;
    const std::int64_t relative =
        floor_div(input[axis], align) - block_lo;
    int coordinate = static_cast<int>(
        ((relative + 1) * static_cast<std::int64_t>(dims[axis]) - 1) /
        block_extent);
    coordinate = std::max(0, std::min(dims[axis] - 1, coordinate));
    c[axis] = coordinate;
  }
  const int owner = (c[2] * dims[1] + c[1]) * dims[0] + c[0];
  return owner;
}

bool Partition::owns(std::int64_t i, std::int64_t j, std::int64_t k) const {
  if (weighted) {
    // Each weighted rank owns one rectangular brick, so a direct local
    // bounding-box test replaces a per-cell tree traversal.
    return i >= candidate_lo[0] && i <= candidate_hi[0] &&
           j >= candidate_lo[1] && j <= candidate_hi[1] &&
           k >= candidate_lo[2] && k <= candidate_hi[2] &&
           i >= lo[0] && i <= hi[0] && j >= lo[1] && j <= hi[1] &&
           k >= lo[2] && k <= hi[2];
  }
  return owner(i, j, k) == (coords[2] * dims[1] + coords[1]) * dims[0] + coords[0];
}

Partition make_partition(int n, const std::array<std::int64_t, 3>& candidate_lo,
                         const std::array<std::int64_t, 3>& candidate_hi,
                         MPI_Comm comm, int alignment) {
  Partition part;
  part.n = n;
  if (alignment < 1) throw std::invalid_argument("alignment must be positive");
  part.alignment = alignment;
  part.candidate_lo = candidate_lo;
  part.candidate_hi = candidate_hi;
  for (int axis = 0; axis < 3; ++axis) {
    part.candidate_extent[axis] =
        part.candidate_hi[axis] - part.candidate_lo[axis] + 1;
    if (part.candidate_lo[axis] < 0 || part.candidate_hi[axis] >= n ||
        part.candidate_extent[axis] <= 0) {
      throw std::invalid_argument("invalid distributed candidate box");
    }
  }
  int rank = 0;
  int size = 1;
  MPI_Comm_rank(comm, &rank);
  MPI_Comm_size(comm, &size);
  int dims[3] = {0, 0, 0};
  MPI_Dims_create(size, 3, dims);
  for (int axis = 0; axis < 3; ++axis) part.dims[axis] = dims[axis];
  part.coords[0] = rank % dims[0];
  part.coords[1] = (rank / dims[0]) % dims[1];
  part.coords[2] = rank / (dims[0] * dims[1]);
  for (int axis = 0; axis < 3; ++axis) {
    const AxisBounds bounds =
        aligned_axis_bounds(part.candidate_lo[axis], part.candidate_hi[axis],
                            part.dims[axis], part.coords[axis], alignment);
    part.lo[axis] = bounds.lo;
    // Empty ranks keep hi = lo - 1 just like the legacy partition.
    part.hi[axis] = bounds.empty() ? bounds.lo - 1 : bounds.hi;
  }
  return part;
}

namespace {

struct CandidateBounds {
  std::array<std::int64_t, 3> lo{0, 0, 0};
  std::array<std::int64_t, 3> hi{-1, -1, -1};
};

CandidateBounds candidate_bounds(int n, EBCase kind, bool trim_covered,
                                 const CaseDefinition& definition,
                                 const std::array<int, 3>& domain_cells) {
  CandidateBounds bounds;
  // SampledSdf always uses the whole unit cube; the built-in spherical trim is
  // never applied to externally supplied geometry.
  const bool trim_case =
      kind != EBCase::SampledSdf && trim_covered &&
      (kind == EBCase::Capacitor || kind == EBCase::Paper);
  const double radius = definition.outer_radius > 0.0 ? definition.outer_radius
                                                      : definition.inner_radius;
  if (trim_case && radius > 0.0) {
    for (int axis = 0; axis < 3; ++axis) {
      bounds.lo[axis] = std::max<std::int64_t>(
          0, static_cast<std::int64_t>(std::floor((0.5 - radius) * n)));
      bounds.hi[axis] = std::min<std::int64_t>(
          domain_cells[axis] - 1,
          static_cast<std::int64_t>(std::ceil((0.5 + radius) * n)) - 1);
    }
  } else {
    for (int axis = 0; axis < 3; ++axis) {
      bounds.lo[axis] = 0;
      bounds.hi[axis] = domain_cells[axis] - 1;
    }
  }
  return bounds;
}

// Optional ExternalAnalytic axis lengths.  Zero keeps the legacy n cells on
// that axis; n stays the global index stride, so lengths must fit inside it.
std::array<int, 3> resolve_domain_cells(int n, const CaseDefinition& definition) {
  std::array<int, 3> cells{n, n, n};
  for (int axis = 0; axis < 3; ++axis) {
    const int value = definition.domain_cells[axis];
    if (value < 0 || value > n) {
      throw std::invalid_argument(
          "domain_cells entries must be 0 (meaning n) or within [1, n]");
    }
    if (value > 0) cells[axis] = value;
  }
  return cells;
}

// Opt-in weighted partitioning.  Rank 0 builds a coarse tile workload from
// case_def.level and recursively cuts it; only the O(ranks) cut tree and rank
// bricks are broadcast.  Any infeasible setup falls back to the uniform path.
constexpr std::int64_t kMaxWeightedTiles = 250000;
constexpr int kMaxTileSamples = 8;

struct TileGrid {
  std::array<std::int64_t, 3> tile_lo{0, 0, 0};
  std::array<int, 3> dims{1, 1, 1};
  std::vector<double> work;

  double at(int x, int y, int z) const {
    return work[(static_cast<std::size_t>(z) * dims[1] + y) * dims[0] + x];
  }
};

std::array<std::int64_t, 6> tile_cell_bounds(
    const std::array<std::int64_t, 3>& candidate_lo,
    const std::array<std::int64_t, 3>& candidate_hi, const TileGrid& grid,
    int alignment, const std::array<int, 3>& lo,
    const std::array<int, 3>& hi) {
  std::array<std::int64_t, 6> bounds{};
  for (int axis = 0; axis < 3; ++axis) {
    bounds[axis] =
        std::max(candidate_lo[axis],
                 (grid.tile_lo[axis] + static_cast<std::int64_t>(lo[axis])) *
                     alignment);
    bounds[3 + axis] =
        std::min(candidate_hi[axis],
                 (grid.tile_lo[axis] + static_cast<std::int64_t>(hi[axis]) + 1) *
                         alignment -
                     1);
  }
  return bounds;
}

std::vector<double> estimate_tile_work(
    int n, const CaseDefinition& case_def,
    const std::array<std::int64_t, 3>& candidate_lo,
    const std::array<std::int64_t, 3>& candidate_hi, const TileGrid& grid,
    int alignment) {
  const double h = 1.0 / static_cast<double>(n);
  std::vector<double> work(
      static_cast<std::size_t>(grid.dims[0]) * grid.dims[1] * grid.dims[2], 0.0);
  for (int tz = 0; tz < grid.dims[2]; ++tz) {
    for (int ty = 0; ty < grid.dims[1]; ++ty) {
      for (int tx = 0; tx < grid.dims[0]; ++tx) {
        const std::array<int, 3> tile{tx, ty, tz};
        std::array<std::int64_t, 3> lo{0, 0, 0};
        std::array<std::int64_t, 3> cells{0, 0, 0};
        std::array<int, 3> samples{1, 1, 1};
        for (int axis = 0; axis < 3; ++axis) {
          lo[axis] =
              std::max(candidate_lo[axis],
                       (grid.tile_lo[axis] + tile[axis]) * alignment);
          const std::int64_t hi =
              std::min(candidate_hi[axis],
                       (grid.tile_lo[axis] + tile[axis] + 1) * alignment - 1);
          cells[axis] = hi - lo[axis] + 1;
          samples[axis] = static_cast<int>(
              std::min<std::int64_t>(cells[axis], kMaxTileSamples));
        }
        double sum = 0.0;
        int count = 0;
        for (int sz = 0; sz < samples[2]; ++sz) {
          const std::int64_t k =
              lo[2] + (2 * sz + 1) * cells[2] / (2 * samples[2]);
          for (int sy = 0; sy < samples[1]; ++sy) {
            const std::int64_t j =
                lo[1] + (2 * sy + 1) * cells[1] / (2 * samples[1]);
            for (int sx = 0; sx < samples[0]; ++sx) {
              const std::int64_t i =
                  lo[0] + (2 * sx + 1) * cells[0] / (2 * samples[0]);
              const Vec3 x{-0.5 + (static_cast<double>(i) + 0.5) * h,
                           -0.5 + (static_cast<double>(j) + 0.5) * h,
                           -0.5 + (static_cast<double>(k) + 0.5) * h};
              const double level = case_def.level(x);
              sum += 0.025 + (level > 0.0 ? 1.0 : 0.0) +
                     (std::abs(level) < 1.5 * h ? 1.0 : 0.0);
              ++count;
            }
          }
        }
        const double volume =
            static_cast<double>(cells[0]) * cells[1] * cells[2] * h * h * h;
        const std::size_t index =
            (static_cast<std::size_t>(tz) * grid.dims[1] + ty) * grid.dims[0] + tx;
        work[index] = sum * volume / static_cast<double>(count);
      }
    }
  }
  return work;
}

struct WeightedTreeBuilder {
  WeightedTreeBuilder(const TileGrid& grid_in,
                      const std::array<std::int64_t, 3>& candidate_lo_in,
                      const std::array<std::int64_t, 3>& candidate_hi_in,
                      int alignment_in)
      : grid(grid_in),
        candidate_lo(candidate_lo_in),
        candidate_hi(candidate_hi_in),
        alignment(alignment_in) {}

  const TileGrid& grid;
  const std::array<std::int64_t, 3>& candidate_lo;
  const std::array<std::int64_t, 3>& candidate_hi;
  int alignment = 1;
  std::vector<PartitionCut> tree;
  std::vector<std::int64_t> bounds;  // six entries per rank
  bool feasible = true;

  int build(const std::array<int, 3>& lo, const std::array<int, 3>& hi,
            int rank_lo, int rank_hi) {
    const int node = static_cast<int>(tree.size());
    tree.push_back(PartitionCut{});
    const int rank_count = rank_hi - rank_lo;
    if (rank_count == 1) {
      tree[node].rank = rank_lo;
      const auto box =
          tile_cell_bounds(candidate_lo, candidate_hi, grid, alignment, lo, hi);
      for (int axis = 0; axis < 3; ++axis) {
        bounds[static_cast<std::size_t>(6 * rank_lo + axis)] = box[axis];
        bounds[static_cast<std::size_t>(6 * rank_lo + 3 + axis)] = box[3 + axis];
      }
      return node;
    }
    const std::array<int, 3> extent{hi[0] - lo[0] + 1, hi[1] - lo[1] + 1,
                                    hi[2] - lo[2] + 1};
    std::array<std::vector<double>, 3> bins{
        std::vector<double>(static_cast<std::size_t>(extent[0])),
        std::vector<double>(static_cast<std::size_t>(extent[1])),
        std::vector<double>(static_cast<std::size_t>(extent[2]))};
    // One pass over the node's tiles feeds all three axis histograms.
    double total = 0.0;
    for (int z = 0; z < extent[2]; ++z) {
      for (int y = 0; y < extent[1]; ++y) {
        for (int x = 0; x < extent[0]; ++x) {
          const double weight = grid.at(lo[0] + x, lo[1] + y, lo[2] + z);
          bins[0][static_cast<std::size_t>(x)] += weight;
          bins[1][static_cast<std::size_t>(y)] += weight;
          bins[2][static_cast<std::size_t>(z)] += weight;
          total += weight;
        }
      }
    }
    if (!(total > 0.0)) {
      feasible = false;
      return -1;
    }
    const int left_ranks = rank_count / 2;
    const int right_ranks = rank_count - left_ranks;
    int best_axis = -1;
    int best_left = 0;
    double best_error = 0.0;
    double best_cross = 0.0;
    for (int axis = 0; axis < 3; ++axis) {
      const int a0 = (axis + 1) % 3;
      const int a1 = (axis + 2) % 3;
      const std::int64_t other =
          static_cast<std::int64_t>(extent[a0]) * extent[a1];
      const std::int64_t min_left = std::max<std::int64_t>(
          1, (left_ranks + other - 1) / other);
      const std::int64_t max_left = std::min<std::int64_t>(
          extent[axis] - 1, extent[axis] - (right_ranks + other - 1) / other);
      if (min_left > max_left) continue;
      std::vector<double> prefix(static_cast<std::size_t>(extent[axis]) + 1, 0.0);
      for (int k = 0; k < extent[axis]; ++k) {
        prefix[static_cast<std::size_t>(k) + 1] =
            prefix[static_cast<std::size_t>(k)] + bins[axis][k];
      }
      const double cross = static_cast<double>(other);
      for (std::int64_t left = min_left; left <= max_left; ++left) {
        const double error =
            std::abs(prefix[static_cast<std::size_t>(left)] / total -
                     static_cast<double>(left_ranks) / rank_count);
        const bool better = best_axis < 0 || error < best_error - 1e-12 ||
                            (std::abs(error - best_error) <= 1e-12 &&
                             cross < best_cross - 1e-12);
        if (better) {
          best_axis = axis;
          best_left = static_cast<int>(left);
          best_error = error;
          best_cross = cross;
        }
      }
    }
    if (best_axis < 0) {
      feasible = false;
      return -1;
    }
    tree[node].axis = best_axis;
    tree[node].position =
        (grid.tile_lo[best_axis] + lo[best_axis] + best_left) * alignment;
    std::array<int, 3> left_hi = hi;
    std::array<int, 3> right_lo = lo;
    left_hi[best_axis] = lo[best_axis] + best_left - 1;
    right_lo[best_axis] = lo[best_axis] + best_left;
    const int left = build(lo, left_hi, rank_lo, rank_lo + left_ranks);
    if (left < 0) return -1;
    const int right = build(right_lo, hi, rank_lo + left_ranks, rank_hi);
    if (right < 0) return -1;
    tree[node].child[0] = left;
    tree[node].child[1] = right;
    return node;
  }
};

Partition make_weighted_partition(
    int n, const std::array<std::int64_t, 3>& candidate_lo,
    const std::array<std::int64_t, 3>& candidate_hi, MPI_Comm comm,
    int alignment, const CaseDefinition& case_def) {
  Partition part = make_partition(n, candidate_lo, candidate_hi, comm, alignment);
  int rank = 0;
  int size = 1;
  MPI_Comm_rank(comm, &rank);
  MPI_Comm_size(comm, &size);
  int header[2] = {0, 0};
  std::vector<PartitionCut> tree;
  std::vector<std::int64_t> bounds;
  if (rank == 0 && alignment > 1 && size > 0) {
    TileGrid grid;
    std::int64_t tiles = 1;
    bool fits = true;
    for (int axis = 0; axis < 3; ++axis) {
      grid.tile_lo[axis] = floor_div(candidate_lo[axis], alignment);
      const std::int64_t tile_hi = floor_div(candidate_hi[axis], alignment);
      const std::int64_t count = tile_hi - grid.tile_lo[axis] + 1;
      if (count <= 0 || count > std::numeric_limits<int>::max()) {
        fits = false;
        break;
      }
      grid.dims[axis] = static_cast<int>(count);
      tiles *= count;
      if (tiles > kMaxWeightedTiles) {
        fits = false;
        break;
      }
    }
    if (fits && tiles >= size) {
      try {
        grid.work = estimate_tile_work(n, case_def, candidate_lo, candidate_hi,
                                       grid, alignment);
        WeightedTreeBuilder builder{grid, candidate_lo, candidate_hi, alignment};
        builder.bounds.assign(static_cast<std::size_t>(6) * size, 0);
        const std::array<int, 3> lo{0, 0, 0};
        const std::array<int, 3> hi{grid.dims[0] - 1, grid.dims[1] - 1,
                                    grid.dims[2] - 1};
        if (builder.build(lo, hi, 0, size) == 0 && builder.feasible) {
          header[0] = 1;
          header[1] = static_cast<int>(builder.tree.size());
          tree = std::move(builder.tree);
          bounds = std::move(builder.bounds);
        }
      } catch (...) {
        // Fall back cleanly so rank 0 never skips MPI_Bcast below; any callback
        // error will be surfaced collectively during local geometry construction.
        header[0] = 0;
        header[1] = 0;
      }
    }
  }
  MPI_Bcast(header, 2, MPI_INT, 0, comm);
  if (!header[0]) return part;
  static_assert(std::is_trivially_copyable<PartitionCut>::value,
                "PartitionCut must be byte-broadcastable");
  tree.resize(static_cast<std::size_t>(header[1]));
  MPI_Bcast(tree.data(), header[1] * static_cast<int>(sizeof(PartitionCut)),
            MPI_BYTE, 0, comm);
  bounds.resize(static_cast<std::size_t>(6) * size);
  MPI_Bcast(bounds.data(), 6 * size, MPI_INT64_T, 0, comm);
  part.weighted = true;
  part.tree = std::move(tree);
  // A weighted partition is a rank-ordered brick list, not a Cartesian grid.
  part.dims = {size, 1, 1};
  part.coords = {rank, 0, 0};
  for (int axis = 0; axis < 3; ++axis) {
    part.lo[axis] = bounds[static_cast<std::size_t>(6 * rank + axis)];
    part.hi[axis] = bounds[static_cast<std::size_t>(6 * rank + 3 + axis)];
  }
  return part;
}

}  // namespace

namespace {

using CebInterval = std::pair<double, double>;

double rounding_tolerance(double scale) {
  return 64.0 * std::numeric_limits<double>::epsilon() * std::abs(scale);
}

double interval_tolerance(double lo, double hi) {
  return rounding_tolerance(std::max({std::abs(lo), std::abs(hi),
                                      std::abs(hi - lo)}));
}

std::vector<CebInterval> merge_ceb_intervals(std::vector<CebInterval> intervals,
                                             double tolerance) {
  std::sort(intervals.begin(), intervals.end());
  std::vector<CebInterval> merged;
  for (const auto& interval : intervals) {
    // Reversed/empty intervals after clipping are not physical openings.  Do
    // not swap them: that would manufacture an interval outside the face.
    if (!(interval.second > interval.first)) continue;
    if (interval.second - interval.first <= tolerance) continue;
    if (merged.empty() || interval.first > merged.back().second + tolerance) {
      merged.push_back(interval);
    } else if (interval.second > merged.back().second) {
      merged.back().second = interval.second;
    }
  }
  return merged;
}

std::vector<CebInterval> clip_ceb_intervals(const std::vector<CebInterval>& intervals,
                                            double lo, double hi,
                                            double tolerance) {
  std::vector<CebInterval> clipped;
  clipped.reserve(intervals.size());
  for (const auto& interval : intervals) {
    const double a = std::max(interval.first, lo);
    const double b = std::min(interval.second, hi);
    if (b > a) clipped.emplace_back(a, b);
  }
  return merge_ceb_intervals(std::move(clipped), tolerance);
}

std::vector<CebInterval> intersect_ceb_intervals(
    const std::vector<CebInterval>& a, const std::vector<CebInterval>& b,
    double tolerance) {
  std::vector<CebInterval> result;
  std::size_t i = 0;
  std::size_t j = 0;
  while (i < a.size() && j < b.size()) {
    const double lo = std::max(a[i].first, b[j].first);
    const double hi = std::min(a[i].second, b[j].second);
    if (hi > lo) result.emplace_back(lo, hi);
    if (a[i].second < b[j].second) {
      ++i;
    } else {
      ++j;
    }
  }
  return merge_ceb_intervals(std::move(result), tolerance);
}

std::vector<CebInterval> subtract_ceb_intervals(
    const std::vector<CebInterval>& here,
    const std::vector<CebInterval>& other, double tolerance) {
  std::vector<CebInterval> result;
  for (const auto& current : here) {
    double cursor = current.first;
    for (const auto& open : other) {
      if (open.second <= cursor + tolerance || open.first >= current.second - tolerance) {
        continue;
      }
      if (open.first > cursor + tolerance) {
        result.emplace_back(cursor, std::min(open.first, current.second));
      }
      cursor = std::max(cursor, open.second);
      if (cursor >= current.second - tolerance) break;
    }
    if (cursor < current.second - tolerance) {
      result.emplace_back(cursor, current.second);
    }
  }
  return merge_ceb_intervals(std::move(result), tolerance);
}

double interval_length(const std::vector<CebInterval>& intervals) {
  double length = 0.0;
  for (const auto& interval : intervals) {
    if (interval.second > interval.first) length += interval.second - interval.first;
  }
  return length;
}

double interval_centroid(const std::vector<CebInterval>& intervals) {
  double length = 0.0;
  double moment = 0.0;
  for (const auto& interval : intervals) {
    if (!(interval.second > interval.first)) continue;
    const double part = interval.second - interval.first;
    length += part;
    moment += 0.5 * (interval.first + interval.second) * part;
  }
  return length > 0.0 ? moment / length : 0.0;
}

std::vector<CebInterval> column_intervals(const CebGeometry& ceb, int ix,
                                          int iz, int side) {
  // side: 0 = xlo, 1 = xhi, 2 = zlo, 3 = zhi.
  const CebColumn& column = ceb.column(ix, iz);
  std::vector<CebInterval> intervals;
  for (const std::uint32_t gid : column.component_ids) {
    const CebComponent& component = ceb.component(gid);
    const std::vector<CebFaceInterval>* source = nullptr;
    if (side == 0) {
      source = &component.xlo;
    } else if (side == 1) {
      source = &component.xhi;
    } else if (side == 2) {
      source = &component.zlo;
    } else {
      source = &component.zhi;
    }
    for (const CebFaceInterval& interval : *source) {
      intervals.emplace_back(interval.s0, interval.s1);
    }
  }
  return intervals;
}

void add_ceb_patch(CellData& cell, double area, const Vec3& centroid,
                   const Vec3& normal, double& representative_area,
                   Vec3& representative_point) {
  if (!(area > 0.0)) return;
  cell.boundary.area += area;
  cell.boundary.centroid = cell.boundary.centroid + centroid * area;
  cell.boundary.area_vector = cell.boundary.area_vector + normal * area;
  if (area > representative_area) {
    representative_area = area;
    representative_point = centroid;
  }
}

CellData ceb_cell_geometry(const CebGeometry& ceb, std::int64_t i,
                           std::int64_t j, std::int64_t k) {
  if (i < 0 || i >= ceb.nx() || j < 0 || j >= ceb.ny() || k < 0 ||
      k >= ceb.nz()) {
    throw std::out_of_range(
        "cell_geometry: CEB cell index is outside the global domain");
  }
  const int ix = static_cast<int>(i);
  const int iy = static_cast<int>(j);
  const int iz = static_cast<int>(k);
  const CebAxes& axes = ceb.axes();
  const double ylo = axes.faces[1][iy];
  const double yhi = axes.faces[1][iy + 1];
  const double dy = yhi - ylo;
  const double yc = 0.5 * (ylo + yhi);
  const double xlo = axes.faces[0][ix];
  const double xhi = axes.faces[0][ix + 1];
  const double zlo = axes.faces[2][iz];
  const double zhi = axes.faces[2][iz + 1];
  const CebColumn& column = ceb.column(ix, iz);

  CellData cell;
  double volume = 0.0;
  double representative_area = 0.0;
  Vec3 representative_point{};
  Vec3 volume_moment{};
  auto add_grid_wall = [&](const std::vector<CebInterval>& wall, int face_axis,
                           double face_coordinate, double sign) {
    for (const auto& interval : wall) {
      if (!(interval.second > interval.first)) continue;
      const double length = interval.second - interval.first;
      const double middle = 0.5 * (interval.first + interval.second);
      Vec3 centroid;
      Vec3 normal;
      if (face_axis == 0) {
        centroid = Vec3{face_coordinate, yc, middle};
        normal = Vec3{sign, 0.0, 0.0};
      } else {
        centroid = Vec3{middle, yc, face_coordinate};
        normal = Vec3{0.0, 0.0, sign};
      }
      add_ceb_patch(cell, length * dy, centroid, normal, representative_area,
                    representative_point);
    }
  };
  for (const std::uint32_t gid : column.component_ids) {
    const CebComponent& component = ceb.component(gid);
    const double component_volume = component.area * dy;
    volume += component_volume;
    volume_moment =
        volume_moment + Vec3{component.cx, yc, component.cz} * component_volume;
    for (const CebSegment& segment : component.eb) {
      const double area = segment.length() * dy;
      const CebVec2 middle = segment.centroid();
      add_ceb_patch(cell, area, Vec3{middle.x, yc, middle.z},
                    Vec3{segment.normal_out.x, 0.0, segment.normal_out.z},
                    representative_area, representative_point);
    }
  }
  cell.volume = volume;
  if (volume > 0.0) cell.volume_centroid = volume_moment / volume;

  // Portions of the one-sided aperture intervals that are not open to a
  // neighbour are Cartesian-aligned solid walls.  Domain faces are exterior
  // boundaries and, as in the analytic CellData, are not embedded-wall area.
  const double x_tolerance = interval_tolerance(xlo, xhi);
  const double z_tolerance = interval_tolerance(zlo, zhi);
  if (ix > 0) {
    const std::vector<CebInterval> here = clip_ceb_intervals(
        column_intervals(ceb, ix, iz, 0), zlo, zhi, z_tolerance);
    const std::vector<CebInterval> other = clip_ceb_intervals(
        column_intervals(ceb, ix - 1, iz, 1), zlo, zhi, z_tolerance);
    add_grid_wall(subtract_ceb_intervals(here, other, z_tolerance), 0, xlo,
                  -1.0);
  }
  if (ix + 1 < ceb.nx()) {
    const std::vector<CebInterval> here = clip_ceb_intervals(
        column_intervals(ceb, ix, iz, 1), zlo, zhi, z_tolerance);
    const std::vector<CebInterval> other = clip_ceb_intervals(
        column_intervals(ceb, ix + 1, iz, 0), zlo, zhi, z_tolerance);
    add_grid_wall(subtract_ceb_intervals(here, other, z_tolerance), 0, xhi,
                  1.0);
  }
  if (iz > 0) {
    const std::vector<CebInterval> here = clip_ceb_intervals(
        column_intervals(ceb, ix, iz, 2), xlo, xhi, x_tolerance);
    const std::vector<CebInterval> other = clip_ceb_intervals(
        column_intervals(ceb, ix, iz - 1, 3), xlo, xhi, x_tolerance);
    add_grid_wall(subtract_ceb_intervals(here, other, x_tolerance), 2, zlo,
                  -1.0);
  }
  if (iz + 1 < ceb.nz()) {
    const std::vector<CebInterval> here = clip_ceb_intervals(
        column_intervals(ceb, ix, iz, 3), xlo, xhi, x_tolerance);
    const std::vector<CebInterval> other = clip_ceb_intervals(
        column_intervals(ceb, ix, iz + 1, 2), xlo, xhi, x_tolerance);
    add_grid_wall(subtract_ceb_intervals(here, other, x_tolerance), 2, zhi,
                  1.0);
  }
  if (cell.boundary.area > 0.0) {
    cell.boundary.centroid = cell.boundary.centroid / cell.boundary.area;
    if (representative_area > 0.0) cell.boundary.point = representative_point;
  }
  return cell;
}

FaceSurface ceb_face_surface(const CebGeometry& ceb, int axis, int q, int t0_index,
                             int t1_index) {
  const CebAxes& axes = ceb.axes();
  if (axis < 0 || axis > 2) {
    throw std::out_of_range("face_surface: axis must be 0, 1 or 2");
  }
  const int t0 = (axis + 1) % 3;
  const int t1 = (axis + 2) % 3;
  if (q < 0 || q > axes.cells[axis] || t0_index < 0 ||
      t0_index >= axes.cells[t0] || t1_index < 0 ||
      t1_index >= axes.cells[t1]) {
    throw std::out_of_range("face_surface: CEB face index is outside the domain");
  }
  FaceSurface result;
  if (axis == 1) {
    // Extruded y faces expose the column's gas cross-section.
    const int ix = t1_index;
    const int iz = t0_index;
    const CebColumn& column = ceb.column(ix, iz);
    double area = 0.0;
    double cx = 0.0;
    double cz = 0.0;
    for (const std::uint32_t gid : column.component_ids) {
      const CebComponent& component = ceb.component(gid);
      area += component.area;
      cx += component.area * component.cx;
      cz += component.area * component.cz;
    }
    result.area = area;
    if (area > 0.0) {
      result.centroid = Vec3{cx / area, axes.faces[1][q], cz / area};
    }
    const double full_area = axes.cell_area_xz(ix, iz);
    const double area_tolerance =
        64.0 * std::numeric_limits<double>::epsilon() *
        std::max(std::abs(full_area), std::abs(area));
    result.full_open =
        area > 0.0 && area >= full_area - area_tolerance;
    return result;
  }

  const int tangential = (axis == 0) ? 2 : 0;
  const int tangential_cell = (axis == 0) ? t1_index : t0_index;
  const double lo = axes.faces[tangential][tangential_cell];
  const double hi = axes.faces[tangential][tangential_cell + 1];
  const double tolerance = interval_tolerance(lo, hi);
  std::vector<CebInterval> open;
  if (axis == 0) {
    const int iz = t1_index;
    if (q == 0) {
      open = clip_ceb_intervals(column_intervals(ceb, 0, iz, 0), lo, hi,
                                tolerance);
    } else if (q == ceb.nx()) {
      open = clip_ceb_intervals(column_intervals(ceb, ceb.nx() - 1, iz, 1), lo,
                                hi, tolerance);
    } else {
      const auto left = clip_ceb_intervals(
          column_intervals(ceb, q - 1, iz, 1), lo, hi, tolerance);
      const auto right = clip_ceb_intervals(
          column_intervals(ceb, q, iz, 0), lo, hi, tolerance);
      open = intersect_ceb_intervals(left, right, tolerance);
    }
  } else {
    const int ix = t0_index;
    if (q == 0) {
      open = clip_ceb_intervals(column_intervals(ceb, ix, 0, 2), lo, hi,
                                tolerance);
    } else if (q == ceb.nz()) {
      open = clip_ceb_intervals(column_intervals(ceb, ix, ceb.nz() - 1, 3), lo,
                                hi, tolerance);
    } else {
      const auto below = clip_ceb_intervals(
          column_intervals(ceb, ix, q - 1, 3), lo, hi, tolerance);
      const auto above = clip_ceb_intervals(
          column_intervals(ceb, ix, q, 2), lo, hi, tolerance);
      open = intersect_ceb_intervals(below, above, tolerance);
    }
  }
  const double length = interval_length(open);
  const int y_index = (axis == 0) ? t0_index : t1_index;
  const double dy = axes.faces[1][y_index + 1] - axes.faces[1][y_index];
  result.area = length * dy;
  if (length > 0.0) {
    const double centre = interval_centroid(open);
    if (axis == 0) {
      result.centroid =
          Vec3{axes.faces[0][q],
               0.5 * (axes.faces[1][y_index] + axes.faces[1][y_index + 1]),
               centre};
    } else {
      result.centroid =
          Vec3{centre,
               0.5 * (axes.faces[1][y_index] + axes.faces[1][y_index + 1]),
               axes.faces[2][q]};
    }
  }
  const double full_area = (hi - lo) * dy;
  const double area_tolerance =
      64.0 * std::numeric_limits<double>::epsilon() *
      std::max(std::abs(full_area), std::abs(result.area));
  result.full_open =
      result.area > 0.0 && result.area >= full_area - area_tolerance;
  return result;
}

}  // namespace

int LocalGeometry::cell_index(std::int64_t i, std::int64_t j, std::int64_t k) const {
  if (ceb_data) {
    throw std::logic_error(
        "cell_index is not available for CEB geometry; use cell_geometry()");
  }
  return static_cast<int>(((k - box_lo[2]) * box_n[1] + (j - box_lo[1])) *
                              box_n[0] +
                          (i - box_lo[0]));
}

bool LocalGeometry::in_box(std::int64_t i, std::int64_t j, std::int64_t k) const {
  if (empty()) return false;
  return i >= box_lo[0] && i <= box_hi[0] && j >= box_lo[1] && j <= box_hi[1] &&
         k >= box_lo[2] && k <= box_hi[2];
}

CellData* LocalGeometry::cell_at(std::int64_t i, std::int64_t j, std::int64_t k) {
  if (ceb_data) {
    throw std::logic_error(
        "cell_at is not available for CEB geometry; use cell_geometry()");
  }
  if (!in_box(i, j, k)) return nullptr;
  return &cells[static_cast<std::size_t>(cell_index(i, j, k))];
}

const CellData* LocalGeometry::cell_at(std::int64_t i, std::int64_t j,
                                       std::int64_t k) const {
  if (ceb_data) {
    throw std::logic_error(
        "cell_at is not available for CEB geometry; use cell_geometry()");
  }
  if (!in_box(i, j, k)) return nullptr;
  return &cells[static_cast<std::size_t>(cell_index(i, j, k))];
}

double LocalGeometry::vertex_level(std::int64_t i, std::int64_t j,
                                   std::int64_t k) const {
  if (ceb_data) {
    throw std::logic_error(
        "vertex_level is not available for CEB geometry (no analytic level)");
  }
  if (!has_cached_vertex(*this, i, j, k)) {
    throw std::out_of_range(
        "vertex_level: vertex index is outside the local geometry box");
  }
  const int nx = box_n[0] + 1;
  const int ny = box_n[1] + 1;
  const std::size_t index =
      static_cast<std::size_t>(((k - box_lo[2]) * ny + (j - box_lo[1])) * nx +
                               (i - box_lo[0]));
  return vertex_levels[index];
}

double LocalGeometry::level_at(const Vec3& x) const {
  if (ceb_data) {
    throw std::logic_error(
        "level_at is not available for CEB geometry (no analytic level)");
  }
  if (!case_def.level) {
    throw std::logic_error("level_at: geometry has no analytic level callback");
  }
  return case_def.level(x);
}

Vec3 LocalGeometry::center(std::int64_t i, std::int64_t j, std::int64_t k) const {
  if (ceb_data) {
    const CebAxes& axes = ceb_data->axes();
    if (i < 0 || i >= axes.cells[0] || j < 0 || j >= axes.cells[1] || k < 0 ||
        k >= axes.cells[2]) {
      throw std::out_of_range(
          "center: CEB cell index is outside the global domain");
    }
    const CebVec3 centre = axes.cell_center(static_cast<int>(i),
                                            static_cast<int>(j),
                                            static_cast<int>(k));
    return Vec3{centre.x, centre.y, centre.z};
  }
  return vertex(*this, i, j, k) + Vec3{0.5 * h, 0.5 * h, 0.5 * h};
}

CellData LocalGeometry::cell_geometry(std::int64_t i, std::int64_t j,
                                      std::int64_t k) const {
  if (ceb_data) return ceb_cell_geometry(*ceb_data, i, j, k);
  if (!in_box(i, j, k)) {
    throw std::out_of_range(
        "cell_geometry: cell index is outside the local geometry box");
  }
  return cells[static_cast<std::size_t>(cell_index(i, j, k))];
}

FaceSurface LocalGeometry::face_surface(int axis, int q, int t0_index,
                                        int t1_index) const {
  if (ceb_data) {
    return ceb_face_surface(*ceb_data, axis, q, t0_index, t1_index);
  }
  if (axis < 0 || axis > 2) {
    throw std::out_of_range("face_surface: axis must be 0, 1 or 2");
  }
  const int t0 = (axis + 1) % 3;
  const int t1 = (axis + 2) % 3;
  if (q < 0 || q > domain_cells[axis] || t0_index < 0 ||
      t0_index >= domain_cells[t0] || t1_index < 0 ||
      t1_index >= domain_cells[t1]) {
    throw std::out_of_range("face_surface: face index is outside the domain");
  }
  std::array<std::int64_t, 3> b{0, 0, 0};
  b[axis] = q;
  b[t0] = t0_index;
  b[t1] = t1_index;
  std::array<std::int64_t, 3> b10 = b;
  std::array<std::int64_t, 3> b01 = b;
  std::array<std::int64_t, 3> b11 = b;
  b10[t0]++;
  b01[t1]++;
  b11[t0]++;
  b11[t1]++;
  const Point p0{vertex(*this, b[0], b[1], b[2]),
                 domain_vertex_level(*this, b[0], b[1], b[2])};
  const Point p1{vertex(*this, b10[0], b10[1], b10[2]),
                 domain_vertex_level(*this, b10[0], b10[1], b10[2])};
  const Point p2{vertex(*this, b11[0], b11[1], b11[2]),
                 domain_vertex_level(*this, b11[0], b11[1], b11[2])};
  const Point p3{vertex(*this, b01[0], b01[1], b01[2]),
                 domain_vertex_level(*this, b01[0], b01[1], b01[2])};
  // Canonical full faces are an internal-face opt-in.  Box faces keep the
  // legacy clipped-surface accumulation.
  const bool canonical =
      canonical_full_faces && q > 0 && q < domain_cells[axis];
  const auto full_face = [&]() {
    FaceSurface full;
    full.area = h * h;
    full.full_open = true;
    full.centroid = vertex(*this, b[0], b[1], b[2]);
    full.centroid[t0] += 0.5 * h;
    full.centroid[t1] += 0.5 * h;
    return full;
  };
  double area = 0.0;
  Vec3 moment{};
  const int refinement = this->refinement;
  const bool refine_face =
      face_needs_refinement(*this, axis, q, t0_index, t1_index);
  if (refine_face) {
    const double fine_h = h / refinement;
    bool all_open = true;
    for (int sj = 0; sj < refinement; ++sj) {
      for (int si = 0; si < refinement; ++si) {
        std::array<std::int64_t, 3> fb = b;
        fb[axis] = b[axis] * refinement;
        fb[t0] = b[t0] * refinement + si;
        fb[t1] = b[t1] * refinement + sj;
        std::array<std::int64_t, 3> f10 = fb;
        std::array<std::int64_t, 3> f01 = fb;
        std::array<std::int64_t, 3> f11 = fb;
        f10[t0]++;
        f01[t1]++;
        f11[t0]++;
        f11[t1]++;
        auto fine_point = [&](const std::array<std::int64_t, 3>& index) {
          const Vec3 x{origin[0] + static_cast<double>(index[0]) * fine_h,
                       origin[1] + static_cast<double>(index[1]) * fine_h,
                       origin[2] + static_cast<double>(index[2]) * fine_h};
          return Point{x, level_at(x)};
        };
        const Point q0 = fine_point(fb);
        const Point q1 = fine_point(f10);
        const Point q2 = fine_point(f11);
        const Point q3 = fine_point(f01);
        all_open = all_open && q0.level > 0.0 && q1.level > 0.0 &&
                   q2.level > 0.0 && q3.level > 0.0;
        const Surface a0 = aperture_surface(*this, {q0, q1, q2});
        const Surface a1 = aperture_surface(*this, {q0, q2, q3});
        area += a0.area + a1.area;
        moment = moment + a0.centroid * a0.area + a1.centroid * a1.area;
      }
    }
    if (canonical && all_open) return full_face();
  } else {
    if (canonical && p0.level > 0.0 && p1.level > 0.0 && p2.level > 0.0 &&
        p3.level > 0.0) {
      return full_face();
    }
    const Surface s0 = aperture_surface(*this, {p0, p1, p2});
    const Surface s1 = aperture_surface(*this, {p0, p2, p3});
    area = s0.area + s1.area;
    moment = s0.centroid * s0.area + s1.centroid * s1.area;
  }
  FaceSurface result;
  result.area = area;
  if (area > 0.0) result.centroid = moment / area;
  return result;
}

namespace {

enum class CollectiveErrorKind : int {
  None = 0,
  InvalidArgument = 1,
  RuntimeError = 2,
};

void check_collective_error(MPI_Comm comm, CollectiveErrorKind local_kind,
                            const std::string& local_message) {
  int rank = 0;
  int size = 1;
  MPI_Comm_rank(comm, &rank);
  MPI_Comm_size(comm, &size);
  const int candidate =
      (local_kind == CollectiveErrorKind::None) ? size : rank;
  int source_rank = size;
  MPI_Allreduce(&candidate, &source_rank, 1, MPI_INT, MPI_MIN, comm);
  if (source_rank >= size) return;

  int meta[2] = {0, 0};
  std::string message;
  if (rank == source_rank) {
    meta[0] = static_cast<int>(local_kind);
    meta[1] = static_cast<int>(local_message.size());
    message = local_message;
  }
  MPI_Bcast(meta, 2, MPI_INT, source_rank, comm);
  if (rank != source_rank) {
    message.resize(static_cast<std::size_t>(meta[1]));
  }
  if (meta[1] > 0) {
    MPI_Bcast(message.data(), meta[1], MPI_CHAR, source_rank, comm);
  }
  if (meta[0] == static_cast<int>(CollectiveErrorKind::InvalidArgument)) {
    throw std::invalid_argument(message);
  }
  throw std::runtime_error(message);
}

}  // namespace

LocalGeometry build_local_geometry(int n, EBCase kind, bool trim_covered, int halo,
                                   MPI_Comm comm, int alignment,
                                   bool weighted_partition,
                                   const SampledSdfInput* sdf_input,
                                   bool canonical_full_faces,
                                   const CaseDefinition* external_case) {
  LocalGeometry geom;
  CandidateBounds bounds;
  QueryBounds query_bounds;
  CollectiveErrorKind setup_error_kind = CollectiveErrorKind::None;
  std::string setup_error;
  int rank = 0;
  MPI_Comm_rank(comm, &rank);
  try {
    if (n < 4) {
      throw std::invalid_argument("distributed geometry requires n >= 4");
    }
    if (halo < 0) {
      throw std::invalid_argument("geometry halo must be nonnegative");
    }
    if (alignment < 1) {
      throw std::invalid_argument("alignment must be positive");
    }
    geom.n = n;
    geom.h = 1.0 / static_cast<double>(n);
    geom.origin = {-0.5, -0.5, -0.5};
    geom.halo = halo;
    geom.canonical_full_faces = canonical_full_faces;
    geom.refinement = std::max(
        1, static_cast<int>(std::ceil(std::sqrt(static_cast<double>(n) / 8.0))));
    geom.case_def = make_case(kind, sdf_input, external_case);
    if (kind == EBCase::SampledSdf) {
      if (rank == 0) sdf_input->sdf->validate_values();
      for (int axis = 0; axis < 3; ++axis) {
        const double dom_lo = geom.origin[axis];
        const double dom_hi =
            geom.origin[axis] + static_cast<double>(n) * geom.h;
        query_bounds.lo[axis] =
            std::min(dom_lo, sdf_input->sdf->origin()[axis]);
        query_bounds.hi[axis] =
            std::max(dom_hi, sdf_input->sdf->upper()[axis]);
      }
    }
    geom.domain_cells = {n, n, n};
    if (kind == EBCase::ExternalAnalytic) {
      // Only ExternalAnalytic consumes the optional axis lengths; every other
      // case keeps the legacy n^3 domain.
      geom.domain_cells = resolve_domain_cells(n, geom.case_def);
    }
    bounds =
        candidate_bounds(n, kind, trim_covered, geom.case_def, geom.domain_cells);
    for (int axis = 0; axis < 3; ++axis) {
      if (bounds.lo[axis] < 0 || bounds.hi[axis] >= n ||
          bounds.hi[axis] < bounds.lo[axis]) {
        throw std::invalid_argument("invalid distributed candidate box");
      }
    }
  } catch (const std::exception& problem) {
    setup_error_kind = CollectiveErrorKind::InvalidArgument;
    setup_error = problem.what();
  }
  check_collective_error(comm, setup_error_kind, setup_error);

  if (weighted_partition) {
    geom.partition = make_weighted_partition(n, bounds.lo, bounds.hi, comm,
                                             alignment, geom.case_def);
  } else {
    geom.partition = make_partition(n, bounds.lo, bounds.hi, comm, alignment);
  }
  geom.candidate_lo = geom.partition.candidate_lo;
  geom.candidate_hi = geom.partition.candidate_hi;

  bool empty_block = false;
  for (int axis = 0; axis < 3; ++axis) {
    if (geom.partition.hi[axis] < geom.partition.lo[axis]) empty_block = true;
  }
  if (!empty_block) {
    for (int axis = 0; axis < 3; ++axis) {
      geom.box_lo[axis] =
          std::max<std::int64_t>(0, geom.partition.lo[axis] - halo);
      // Clip the halo to the active rectangle so no cell outside the requested
      // domain is ever built (which would create spurious solid EB cells).
      geom.box_hi[axis] = std::min<std::int64_t>(
          geom.domain_cells[axis] - 1, geom.partition.hi[axis] + halo);
      if (geom.box_hi[axis] < geom.box_lo[axis]) empty_block = true;
    }
  }

  std::string build_error;
  if (empty_block) {
    geom.box_lo = {0, 0, 0};
    geom.box_hi = {-1, -1, -1};
    geom.box_n = {0, 0, 0};
  } else {
    for (int axis = 0; axis < 3; ++axis) {
      geom.box_n[axis] =
          static_cast<int>(geom.box_hi[axis] - geom.box_lo[axis] + 1);
    }

    const int nx = geom.box_n[0];
    const int ny = geom.box_n[1];
    const int nz = geom.box_n[2];
    geom.vertex_levels.assign(
        static_cast<std::size_t>(nx + 1) * (ny + 1) * (nz + 1), 0.0);
    std::vector<std::string> errors(
        static_cast<std::size_t>(omp_get_max_threads()));
#pragma omp parallel for collapse(3)
    for (int kk = 0; kk <= nz; ++kk) {
      for (int jj = 0; jj <= ny; ++jj) {
        for (int ii = 0; ii <= nx; ++ii) {
          const std::int64_t i = geom.box_lo[0] + ii;
          const std::int64_t j = geom.box_lo[1] + jj;
          const std::int64_t k = geom.box_lo[2] + kk;
          const std::size_t index =
              static_cast<std::size_t>((kk * (ny + 1) + jj) * (nx + 1) + ii);
          try {
            geom.vertex_levels[index] = geom.level_at(vertex(geom, i, j, k));
          } catch (const std::exception& error) {
            const int thread = omp_get_thread_num();
#pragma omp critical
            if (errors[static_cast<std::size_t>(thread)].empty()) {
              errors[static_cast<std::size_t>(thread)] = error.what();
            }
          }
        }
      }
    }
    for (const auto& error : errors) {
      if (!error.empty()) {
        build_error = error;
        break;
      }
    }

    if (build_error.empty()) {
      geom.cells.assign(static_cast<std::size_t>(nx) * ny * nz, CellData{});
#pragma omp parallel for collapse(3)
      for (int kk = 0; kk < nz; ++kk) {
        for (int jj = 0; jj < ny; ++jj) {
          for (int ii = 0; ii < nx; ++ii) {
            const std::int64_t i = geom.box_lo[0] + ii;
            const std::int64_t j = geom.box_lo[1] + jj;
            const std::int64_t k = geom.box_lo[2] + kk;
            if (i < geom.candidate_lo[0] || i > geom.candidate_hi[0] ||
                j < geom.candidate_lo[1] || j > geom.candidate_hi[1] ||
                k < geom.candidate_lo[2] || k > geom.candidate_hi[2]) {
              continue;
            }
            CellData& cell =
                geom.cells[static_cast<std::size_t>(geom.cell_index(i, j, k))];
            try {
              build_cell(geom, query_bounds, i, j, k, cell);
            } catch (const std::exception& error) {
              const int thread = omp_get_thread_num();
#pragma omp critical
              if (errors[static_cast<std::size_t>(thread)].empty()) {
                errors[static_cast<std::size_t>(thread)] = error.what();
              }
            }
          }
        }
      }
      for (const auto& error : errors) {
        if (!error.empty()) {
          build_error = error;
          break;
        }
      }
    }
  }
  check_collective_error(comm,
                         build_error.empty() ? CollectiveErrorKind::None
                                             : CollectiveErrorKind::RuntimeError,
                         build_error);
  return geom;
}

LocalGeometry load_ceb_geometry(const std::string& path) {
  auto data = std::make_shared<CebGeometry>(CebGeometry::load(path));
  LocalGeometry geom;
  geom.ceb_data = std::move(data);
  const CebGeometry& ceb = *geom.ceb_data;
  const std::array<int, 3> cells = ceb.cells();
  geom.n = std::max({cells[0], cells[1], cells[2]});
  // CEB axes are physical and may be nonuniform.  h/origin/n are retained as
  // legacy placeholders; domain_cells, box_n, center() and the detailed CEB
  // axes are authoritative.
  geom.h = 0.0;
  geom.origin = Vec3{ceb.x_min(), ceb.y_min(), ceb.z_min()};
  geom.domain_cells = cells;
  geom.halo = 0;
  geom.refinement = 1;
  geom.canonical_full_faces = false;
  geom.box_lo = {0, 0, 0};
  geom.box_hi = {static_cast<std::int64_t>(cells[0]) - 1,
                 static_cast<std::int64_t>(cells[1]) - 1,
                 static_cast<std::int64_t>(cells[2]) - 1};
  geom.box_n = cells;
  geom.candidate_lo = {0, 0, 0};
  geom.candidate_hi = geom.box_hi;
  geom.partition.n = geom.n;
  geom.partition.alignment = 1;
  geom.partition.dims = {1, 1, 1};
  geom.partition.coords = {0, 0, 0};
  geom.partition.candidate_lo = geom.candidate_lo;
  geom.partition.candidate_hi = geom.candidate_hi;
  geom.partition.candidate_extent = {cells[0], cells[1], cells[2]};
  geom.partition.lo = geom.box_lo;
  geom.partition.hi = geom.box_hi;
  geom.partition.weighted = false;
  geom.case_def.name = "ceb";
  geom.vertex_levels.clear();
  geom.cells.clear();
  return geom;
}

}  // namespace eb::parallel

// M01 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
