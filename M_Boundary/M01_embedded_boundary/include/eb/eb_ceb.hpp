#pragma once

// Read-only CEB (CARTEB01/02/03) compressed x-z geometry.
//
// The packet stores the complete global face axes and one gas cross-section
// per (x,z) column.  Gas is extruded in y, so a cell volume is
// `component.area * dy` and a vertical wall patch is `segment.length() * dy`.
// Nothing in this API materialises an nx*ny*nz cell array, and there is no
// analytic level, uniform h = 1/n or triangle/tetrahedron representation.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace eb::parallel {

struct CebVec2 {
  double x = 0.0;
  double z = 0.0;
};

struct CebVec3 {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};

// One half-open gas interval on a cell face.  s is z for x faces and x for
// z faces; s0 < s1 is enforced by the loader.
struct CebFaceInterval {
  double s0 = 0.0;
  double s1 = 0.0;
  double length() const { return s1 - s0; }
};

// One non-cell-aligned embedded-wall segment in the x-z plane.  normal_out is
// a unit normal pointing out of the gas (into the solid).
struct CebSegment {
  CebVec2 a{};
  CebVec2 b{};
  CebVec2 normal_out{};
  int surface_id = 0;
  double length() const;
  CebVec2 centroid() const;
};

// One connected gas component in one x-z column.  All original packet fields
// are retained; regular full-cell components receive the full-cell synthetic
// ring and face intervals used by CARTEB02/03.
struct CebComponent {
  int column = -1;
  int local_id = -1;
  double area = 0.0;  // m^2 in the x-z plane
  double cx = 0.0;
  double cz = 0.0;
  std::vector<CebVec2> outer;                 // CCW, no repeated closing point
  std::vector<std::vector<CebVec2>> holes;    // CW
  std::vector<CebSegment> eb;
  std::vector<CebFaceInterval> xlo;
  std::vector<CebFaceInterval> xhi;
  std::vector<CebFaceInterval> zlo;
  std::vector<CebFaceInterval> zhi;
  bool regular_full_cell = false;
  bool has_holes = false;
};

// One x-z column.  Component data stays in CebGeometry's global component
// vector; component_ids preserves the packet's global component identity.
struct CebColumn {
  int ix = -1;
  int iz = -1;
  double cell_area = 0.0;
  double gas_area = 0.0;
  double cx = 0.0;
  double cz = 0.0;
  bool covered = false;
  bool cut = false;
  bool regular = false;
  bool multi_component = false;
  std::vector<std::uint32_t> component_ids;
  std::size_t component_count() const { return component_ids.size(); }
};

struct CebSurfaceInfo {
  int id = 0;
  std::string label;
};

// Complete physical solid-boundary catalogue (v2/v3).  This includes
// Cartesian-aligned faces as well as non-cell-aligned EB segments.
struct CebPhysicalSegment {
  CebVec2 a{};
  CebVec2 b{};
  CebVec2 normal_out{};
  int surface_id = 0;
  double length() const;
  CebVec2 centroid() const;
};

enum class CebMaskMode : std::uint32_t {
  None = 0,
  Fixed = 1,
  Floating = 2,
  Grounded = 3,
};

struct CebMaskSpec {
  CebMaskMode mode = CebMaskMode::None;
  double x0 = 0.0, x1 = 0.0;
  double y0 = 0.0, y1 = 0.0;
  double plane_z = 0.0;
  int embedded_surface_id = 0;
  bool embedded() const { return embedded_surface_id > 0; }
  bool has_electrode() const {
    return mode != CebMaskMode::None && x1 > x0 && y1 > y0;
  }
  // Historical finite planar footprint, including its Neumann ring.
  bool finite() const { return has_electrode() && !embedded(); }
  bool contains_xy(double x, double y) const {
    return x >= x0 && x <= x1 && y >= y0 && y <= y1;
  }
};

// Physical (metre) face coordinates.  faces[a].size() == cells[a] + 1 and
// every axis is finite and strictly increasing.
struct CebAxes {
  std::array<std::vector<double>, 3> faces;
  std::array<int, 3> cells{0, 0, 0};
  void validate() const;
  int locate_axis(int axis, double value) const;
  std::array<int, 3> locate(const CebVec3& p) const;
  CebVec3 cell_lower(int ix, int iy, int iz) const;
  CebVec3 cell_upper(int ix, int iy, int iz) const;
  CebVec3 cell_center(int ix, int iy, int iz) const;
  double cell_volume(int ix, int iy, int iz) const;
  double cell_area_xz(int ix, int iz) const;
  bool contains(const CebVec3& p, double tol = 0.0) const;
};

class CebGeometry {
 public:
  CebGeometry() = default;

  // Reads and validates one complete packet.  This function performs no MPI
  // call and returns a whole-domain view: every rank that calls it sees the
  // same global axes and columns.
  static CebGeometry load(const std::string& path);

  const CebAxes& axes() const { return axes_; }
  int nx() const { return axes_.cells[0]; }
  int ny() const { return axes_.cells[1]; }
  int nz() const { return axes_.cells[2]; }
  std::array<int, 3> cells() const { return axes_.cells; }
  std::size_t column_count() const { return columns_.size(); }
  std::size_t component_count() const { return components_.size(); }
  std::size_t physical_boundary_count() const {
    return physical_boundary_.size();
  }

  const std::vector<CebColumn>& columns() const { return columns_; }
  const CebColumn& column(int ix, int iz) const;
  const CebColumn& column_linear(std::size_t index) const;

  const std::vector<CebComponent>& components() const { return components_; }
  const CebComponent& component(std::uint32_t gid) const;
  const CebComponent& component(int ix, int iz, int local_id) const;

  const std::vector<CebSurfaceInfo>& surfaces() const { return surfaces_; }
  const std::vector<CebPhysicalSegment>& physical_boundary() const {
    return physical_boundary_;
  }
  const CebMaskSpec& mask() const { return mask_; }
  bool is_embedded_mask_surface(int surface_id) const {
    return mask_.embedded() && surface_id == mask_.embedded_surface_id;
  }

  // Provenance and audit metadata copied from the packet.
  std::uint32_t packet_version() const { return packet_version_; }
  std::uint64_t packet_bytes() const { return packet_bytes_; }
  std::uint64_t body_fingerprint() const { return body_fingerprint_; }
  bool has_stored_body_fingerprint() const {
    return has_stored_body_fingerprint_;
  }
  std::uint64_t stored_body_fingerprint() const {
    return stored_body_fingerprint_;
  }
  const std::string& source_path() const { return source_path_; }
  const std::string& source_sha256() const { return source_sha256_; }
  const std::string& axes_sha256() const { return axes_sha256_; }
  const std::string& script_version() const { return script_version_; }
  double x_min() const { return axes_.faces[0].front(); }
  double x_max() const { return axes_.faces[0].back(); }
  double y_min() const { return axes_.faces[1].front(); }
  double y_max() const { return axes_.faces[1].back(); }
  double z_min() const { return axes_.faces[2].front(); }
  double z_max() const { return axes_.faces[2].back(); }

  double union_area_2d() const { return union_area_2d_; }
  double union_perimeter() const { return union_perimeter_; }
  double gas_area_2d() const { return gas_area_2d_; }
  double gas_volume() const { return gas_volume_; }
  double domain_area_2d() const { return domain_area_2d_; }
  double domain_volume() const { return domain_volume_; }
  double target_gas_area_2d() const { return target_gas_area_2d_; }
  double target_gas_volume() const { return target_gas_volume_; }

 private:
  CebAxes axes_;
  std::uint32_t packet_version_ = 0;
  std::uint64_t packet_bytes_ = 0;
  std::uint64_t body_fingerprint_ = 0;
  bool has_stored_body_fingerprint_ = false;
  std::uint64_t stored_body_fingerprint_ = 0;
  std::string source_path_;
  std::string source_sha256_;
  std::string axes_sha256_;
  std::string script_version_;

  CebMaskSpec mask_;
  std::vector<CebSurfaceInfo> surfaces_;
  std::vector<CebColumn> columns_;
  std::vector<CebComponent> components_;
  std::vector<CebPhysicalSegment> physical_boundary_;

  double union_area_2d_ = 0.0;
  double union_perimeter_ = 0.0;
  double gas_area_2d_ = 0.0;
  double gas_volume_ = 0.0;
  double domain_area_2d_ = 0.0;
  double domain_volume_ = 0.0;
  double target_gas_area_2d_ = 0.0;
  double target_gas_volume_ = 0.0;
};

}  // namespace eb::parallel

// M01 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
