#pragma once

#include "eb/sampled_sdf.hpp"

#include <mpi.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace eb::parallel {

class CebGeometry;

struct Vec3 {
  double v[3] = {0.0, 0.0, 0.0};
  double& operator[](int i) { return v[i]; }
  double operator[](int i) const { return v[i]; }
};

inline Vec3 operator+(Vec3 a, const Vec3& b) {
  for (int d = 0; d < 3; ++d) a[d] += b[d];
  return a;
}
inline Vec3 operator-(Vec3 a, const Vec3& b) {
  for (int d = 0; d < 3; ++d) a[d] -= b[d];
  return a;
}
inline Vec3 operator*(Vec3 a, double b) {
  for (int d = 0; d < 3; ++d) a[d] *= b;
  return a;
}
inline Vec3 operator/(Vec3 a, double b) { return a * (1.0 / b); }
inline double dot(const Vec3& a, const Vec3& b) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
inline Vec3 cross(const Vec3& a, const Vec3& b) {
  return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
          a[0] * b[1] - a[1] * b[0]};
}
inline double norm(const Vec3& a) { return std::sqrt(dot(a, a)); }

enum class EBCase {
  Capacitor,
  Paper,
  Affine,
  Sphere,
  InclinedCaps,
  SampledSdf,
  ExternalAnalytic
};

struct CaseDefinition {
  std::string name;
  double inner_radius = 0.0;
  double outer_radius = 0.0;
  // Positive in gas, negative in solid, zero on the embedded wall.
  std::function<double(const Vec3&)> level;
  // For ExternalAnalytic, zero means n on an axis. All cells share h = 1/n.
  std::array<int, 3> domain_cells{0, 0, 0};
};

struct SampledSdfInput {
  std::shared_ptr<const SampledSdf> sdf;
};

CaseDefinition make_case(EBCase kind, const SampledSdfInput* sdf_input = nullptr,
                         const CaseDefinition* external = nullptr);

struct AxisBounds {
  std::int64_t lo = 0;
  std::int64_t hi = -1;
  bool empty() const { return hi < lo; }
};

// One-dimensional aligned block bounds for rank coordinate `coord` along an
// axis with `dims` ranks.  Candidate cells are grouped into blocks of
// `alignment`; whole blocks are distributed with the same integer floor rule
// as the legacy partition, then clipped back to the candidate interval.
AxisBounds aligned_axis_bounds(std::int64_t candidate_lo,
                               std::int64_t candidate_hi, int dims, int coord,
                               int alignment);

// One node of a deterministic binary cut tree over alignment-sized tiles.
// Internal nodes split at a global cell coordinate that is a multiple of the
// partition alignment; leaf nodes name the owning rank.
struct PartitionCut {
  int axis = -1;              // -1 = leaf, otherwise the split axis
  int child[2] = {-1, -1};    // subtree indices for internal nodes
  int rank = -1;              // owning rank for leaves
  std::int64_t position = 0;  // split cell coordinate along `axis`
};

struct Partition {
  int n = 0;
  int alignment = 1;
  std::array<int, 3> dims{1, 1, 1};
  std::array<int, 3> coords{0, 0, 0};
  // Global candidate bounds.  Only cells inside [candidate_lo, candidate_hi]
  // can contain active gas in trim mode; outside candidates owner() is -1.
  std::array<std::int64_t, 3> candidate_lo{0, 0, 0};
  std::array<std::int64_t, 3> candidate_hi{-1, -1, -1};
  std::array<std::int64_t, 3> candidate_extent{0, 0, 0};
  // Owned Cartesian block, expressed in global cell indices and contained in
  // the candidate box.  For an empty block hi < lo.
  std::array<std::int64_t, 3> lo{0, 0, 0};
  std::array<std::int64_t, 3> hi{-1, -1, -1};
  // Opt-in weighted path.  When true, `tree` maps a candidate cell to its
  // owner in O(log ranks); the uniform fields above remain valid so geometry
  // bounding and halo clipping are unchanged.
  bool weighted = false;
  std::vector<PartitionCut> tree;
  int owner(std::int64_t i, std::int64_t j, std::int64_t k) const;
  bool owns(std::int64_t i, std::int64_t j, std::int64_t k) const;
};

// Partition the global candidate box [candidate_lo, candidate_hi] itself with
// integer floor boundaries.  It does not partition the full [0,n)^3 box.
Partition make_partition(int n, const std::array<std::int64_t, 3>& candidate_lo,
                         const std::array<std::int64_t, 3>& candidate_hi,
                         MPI_Comm comm, int alignment = 1);

struct Surface {
  // area is the total wall area. area_vector points out of the gas.
  // point is the representative wall point projected onto level == 0.
  double area = 0.0;
  Vec3 centroid{};
  Vec3 area_vector{};
  Vec3 point{};
};

struct CellData {
  double volume = 0.0;
  Vec3 volume_centroid{};
  Surface boundary;
  bool active() const { return volume > 0.0; }
};

struct FaceSurface {
  double area = 0.0;
  Vec3 centroid{};
  bool full_open = false;
};

struct LocalGeometry {
  int n = 0;
  // Resolved per-axis domain length: the optional CaseDefinition domain_cells
  // for ExternalAnalytic, otherwise n.  n remains the global ID stride and
  // h = 1/n, so the geometry occupies [0,domain_cells) per axis.
  std::array<int, 3> domain_cells{0, 0, 0};
  double h = 0.0;
  Vec3 origin{-0.5, -0.5, -0.5};
  Partition partition;
  int halo = 4;
  int refinement = 1;
  bool canonical_full_faces = false;
  std::array<std::int64_t, 3> box_lo{0, 0, 0};
  std::array<std::int64_t, 3> box_hi{-1, -1, -1};
  std::array<int, 3> box_n{0, 0, 0};
  std::array<std::int64_t, 3> candidate_lo{0, 0, 0};
  std::array<std::int64_t, 3> candidate_hi{-1, -1, -1};
  CaseDefinition case_def;
  std::vector<double> vertex_levels;
  std::vector<CellData> cells;
  // Non-null only for a packet geometry loaded by load_ceb_geometry().  The
  // legacy n/h/origin/cells/vertex_levels fields are then placeholders: the
  // physical axes and compressed columns in this object are authoritative.
  std::shared_ptr<const CebGeometry> ceb_data;

  bool empty() const { return box_n[0] <= 0 || box_n[1] <= 0 || box_n[2] <= 0; }
  bool is_ceb() const { return static_cast<bool>(ceb_data); }
  const CebGeometry* ceb_geometry() const { return ceb_data.get(); }
  int cell_index(std::int64_t i, std::int64_t j, std::int64_t k) const;
  bool in_box(std::int64_t i, std::int64_t j, std::int64_t k) const;
  // Legacy per-cell storage.  CEB geometry has no dense cell array, so these
  // accessors throw std::logic_error for CEB; use cell_geometry() instead.
  CellData* cell_at(std::int64_t i, std::int64_t j, std::int64_t k);
  const CellData* cell_at(std::int64_t i, std::int64_t j, std::int64_t k) const;
  double vertex_level(std::int64_t i, std::int64_t j, std::int64_t k) const;
  Vec3 center(std::int64_t i, std::int64_t j, std::int64_t k) const;
  double level_at(const Vec3& x) const;
  // Common by-value query for legacy and CEB geometry.  For CEB this
  // aggregates all gas components in the column and reports the total gas
  // volume, volume centroid and embedded-wall area/vector/representative
  // point.  A covered CEB cell returns volume 0.  Out-of-domain indices throw
  // std::out_of_range.
  CellData cell_geometry(std::int64_t i, std::int64_t j, std::int64_t k) const;
  // Legacy face query for analytic/SDF geometry.  CEB returns the physical
  // shared open area: one-sided intervals at the domain faces and the
  // intersection of both sides on interior x/z faces; y faces report the gas
  // cross-section.  q uses the existing face-index convention.
  FaceSurface face_surface(int axis, int q, int t0_index, int t1_index) const;
};

// Collective on comm. Analytic level callbacks must be safe for concurrent reads.
// The origin is (-0.5,-0.5,-0.5), with cell width 1/n in these coordinates.
LocalGeometry build_local_geometry(int n, EBCase kind, bool trim_covered, int halo,
                                   MPI_Comm comm, int alignment = 1,
                                   bool weighted_partition = false,
                                   const SampledSdfInput* sdf_input = nullptr,
                                   bool canonical_full_faces = false,
                                   const CaseDefinition* external_case = nullptr);

// Reads one complete CARTEB01/02/03 packet.  No MPI call is made and the
// returned geometry is a whole-domain view on every calling rank: box_lo is
// zero, box_n/domain_cells are the global axes, and the single-rank-style
// partition owns the whole domain.  Use cell_geometry() and face_surface();
// cell_at(), vertex_level(), level_at() and build_wall_stencils() reject CEB
// because they depend on the legacy uniform-cell model.  The detailed
// compressed data is available through ceb_geometry() after including
// "eb/eb_ceb.hpp".
LocalGeometry load_ceb_geometry(const std::string& path);

}  // namespace eb::parallel

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
