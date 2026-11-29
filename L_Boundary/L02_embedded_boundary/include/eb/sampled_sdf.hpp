#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>

namespace eb {

// Read-only nodal signed-distance field loaded from the on-disk EB_SDF_V1
// format.  The file is mapped with mmap(PROT_READ, MAP_PRIVATE), so every MPI
// rank can use the same immutable file without copying the whole grid to its
// heap.  All query methods are const and safe to call concurrently from an
// OpenMP parallel loop.
//
// Coordinates and distances use the same physical units as the EB calculation.
// Positive values are gas and negative values are solid.  Queries outside the
// sampled box throw std::out_of_range; they are never silently treated as gas
// or solid.  Only floating-point roundoff just outside a boundary is clamped.
class SampledSdf {
 public:
  using Point = std::array<double, 3>;

  // Parses the four ASCII/LF header lines, validates dimensions/overflow and
  // the exact payload length, then maps the payload.  It does not scan all
  // samples; call validate_values() for that.
  explicit SampledSdf(const std::string& path);
  ~SampledSdf();

  SampledSdf(const SampledSdf&) = delete;
  SampledSdf& operator=(const SampledSdf&) = delete;
  SampledSdf(SampledSdf&&) = delete;
  SampledSdf& operator=(SampledSdf&&) = delete;

  static std::shared_ptr<const SampledSdf> open(const std::string& path);

  std::int64_t nx() const { return nx_; }
  std::int64_t ny() const { return ny_; }
  std::int64_t nz() const { return nz_; }
  const Point& origin() const { return origin_; }
  const Point& spacing() const { return spacing_; }
  // Inclusive upper node coordinate: origin[axis] + (n[axis] - 1) * spacing.
  const Point& upper() const { return upper_; }

  std::uint64_t sample_count() const { return sample_count_; }
  std::uint64_t payload_bytes() const { return payload_bytes_; }
  const std::string& path() const { return path_; }

  // Trilinear interpolation with double-precision weights and accumulation.
  // The index is x-fastest: (k*ny + j)*nx + i.
  double level(double x, double y, double z) const;
  double level(const Point& x) const { return level(x[0], x[1], x[2]); }

  // True when every axis of [lo, hi] lies inside the sampled inclusive box.
  // Uses the same grid-index roundoff tolerance as level().
  bool covers(const Point& lo, const Point& hi) const;
  void require_coverage(const Point& lo, const Point& hi) const;

  // Scans every sample for NaN/Inf and throws std::runtime_error on failure.
  // Intended to run once on rank 0 before distributed geometry starts.
  void validate_values() const;

 private:
  struct MappedFile;

  // Shared axis range check: returns false when outside the sampled grid plus
  // roundoff; otherwise sets `grid` to the clamped [0, last] index.
  bool axis_grid_coordinate(int axis, double coordinate, double& grid) const;
  float raw_sample(std::uint64_t offset) const;
  double sample(std::uint64_t i, std::uint64_t j, std::uint64_t k) const;

  std::unique_ptr<MappedFile> file_;
  const unsigned char* payload_ = nullptr;
  std::int64_t nx_ = 0;
  std::int64_t ny_ = 0;
  std::int64_t nz_ = 0;
  Point origin_{};
  Point spacing_{};
  Point upper_{};
  std::uint64_t sample_count_ = 0;
  std::uint64_t payload_bytes_ = 0;
  std::uint64_t header_bytes_ = 0;
  std::string path_;
};

}  // namespace eb

// L02 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
