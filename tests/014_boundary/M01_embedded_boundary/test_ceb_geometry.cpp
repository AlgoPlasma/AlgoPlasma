#include "eb/eb_boundary.hpp"
#include "eb/eb_ceb.hpp"
#include "eb/eb_geometry.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace eb::parallel;

namespace {

void check(bool ok, const std::string& message) {
  if (!ok) throw std::runtime_error(message);
}

void near(double actual, double expected, double relative,
          const std::string& message) {
  const double scale = std::max(std::abs(actual), std::abs(expected));
  const double tolerance = relative * std::max(scale, 1.0e-300);
  if (!(std::abs(actual - expected) <= tolerance)) {
    throw std::runtime_error(message + ": actual " + std::to_string(actual) +
                             ", expected " + std::to_string(expected));
  }
}

const CebGeometry& require_ceb(const LocalGeometry& geometry) {
  check(geometry.is_ceb(), "geometry is not marked as CEB");
  check(geometry.ceb_geometry() != nullptr, "missing detailed CEB accessor");
  return *geometry.ceb_geometry();
}

std::string join(const std::string& directory, const std::string& name) {
  return directory + "/" + name;
}

void check_closure(const LocalGeometry& geometry, int i, int j, int k,
                   double relative) {
  const CellData cell = geometry.cell_geometry(i, j, k);
  const std::array<int, 3> position{i, j, k};
  Vec3 closure = cell.boundary.area_vector;
  for (int axis = 0; axis < 3; ++axis) {
    const int t0 = (axis + 1) % 3;
    const int t1 = (axis + 2) % 3;
    const FaceSurface low = geometry.face_surface(
        axis, position[axis], position[t0], position[t1]);
    const FaceSurface high = geometry.face_surface(
        axis, position[axis] + 1, position[t0], position[t1]);
    closure[axis] += high.area - low.area;
  }
  const double scale = std::max(cell.boundary.area, 1.0e-30);
  check(norm(closure) <= relative * scale, "CEB wall/open-face closure failed");
}

void test_versions(const std::string& directory) {
  const LocalGeometry v3 = load_ceb_geometry(join(directory, "ceb_v3.ceb"));
  const CebGeometry& ceb = require_ceb(v3);
  check(ceb.packet_version() == 3, "v3 packet version lost");
  check(ceb.nx() == 4 && ceb.ny() == 3 && ceb.nz() == 5,
        "v3 dimensions incorrect");
  check(ceb.column_count() == 20, "v3 column count incorrect");
  check(ceb.component_count() == 19, "v3 component count incorrect");
  check(ceb.physical_boundary_count() == 8,
        "v3 physical boundary catalogue incorrect");
  check(ceb.has_stored_body_fingerprint(), "v3 body fingerprint missing");
  check(ceb.stored_body_fingerprint() == ceb.body_fingerprint(),
        "v3 body fingerprint not preserved");
  check(!ceb.source_sha256().empty() && !ceb.axes_sha256().empty() &&
            !ceb.script_version().empty(),
        "v3 provenance strings missing");
  check(ceb.packet_bytes() > 0, "v3 packet size missing");

  const CebAxes& axes = ceb.axes();
  check(axes.cells == std::array<int, 3>{4, 3, 5}, "v3 axes cells lost");
  for (int axis = 0; axis < 3; ++axis) {
    check(static_cast<int>(axes.faces[axis].size()) == axes.cells[axis] + 1,
          "v3 axis face count incorrect");
    for (std::size_t i = 1; i < axes.faces[axis].size(); ++i) {
      check(axes.faces[axis][i] > axes.faces[axis][i - 1],
            "v3 axis is not strictly increasing");
    }
  }
  check(axes.faces[0][2] - axes.faces[0][1] !=
            axes.faces[0][3] - axes.faces[0][2],
        "v3 fixture should exercise nonuniform x spacing");

  check(ceb.mask().mode == CebMaskMode::Floating, "v3 mask mode lost");
  check(ceb.mask().embedded_surface_id == 13,
        "v3 embedded mask surface id lost");
  check(ceb.mask().embedded() && !ceb.mask().finite(),
        "v3 embedded mask classification incorrect");
  check(ceb.surfaces().size() == 3, "v3 surface catalogue count incorrect");
  check(std::any_of(ceb.surfaces().begin(), ceb.surfaces().end(),
                    [](const CebSurfaceInfo& surface) {
                      return surface.id == 10 &&
                             surface.label == "M01:test_embedded_wall";
                    }),
        "v3 surface label not preserved");
  check(std::any_of(ceb.physical_boundary().begin(),
                    ceb.physical_boundary().end(),
                    [](const CebPhysicalSegment& segment) {
                      return segment.surface_id == 13;
                    }),
        "v3 physical catalogue lacks the embedded mask");
  for (const CebPhysicalSegment& segment : ceb.physical_boundary()) {
    check(segment.length() > 0.0, "physical segment has no length");
    near(std::hypot(segment.normal_out.x, segment.normal_out.z), 1.0, 1.0e-12,
         "physical segment normal is not unit length");
  }

  // Column flags and component identity.
  check(ceb.column(0, 0).regular, "regular column flag lost");
  check(ceb.column(1, 1).cut, "cut column flag lost");
  check(ceb.column(2, 2).multi_component, "multi-component flag lost");
  check(ceb.column(3, 4).covered && ceb.column(3, 4).component_count() == 0,
        "covered column flag/content lost");
  for (std::size_t column_index = 0; column_index < ceb.column_count();
       ++column_index) {
    const CebColumn& column = ceb.column_linear(column_index);
    check(column.ix == static_cast<int>(column_index % ceb.nx()) &&
              column.iz == static_cast<int>(column_index / ceb.nx()),
          "column order does not match the x-fastest layout");
    for (std::size_t local = 0; local < column.component_ids.size(); ++local) {
      const CebComponent& component = ceb.component(column.component_ids[local]);
      check(component.column == static_cast<int>(column_index),
            "component global column identity lost");
      check(component.local_id == static_cast<int>(local),
            "component local id lost");
      check(&ceb.component(column.ix, column.iz, static_cast<int>(local)) ==
                &component,
            "detailed component accessor lost identity");
    }
  }

  const CebComponent& cut = ceb.component(1, 1, 0);
  check(!cut.regular_full_cell && cut.has_holes, "cut component flags lost");
  check(cut.outer.size() == 5, "cut component outer ring lost");
  check(cut.holes.size() == 1, "cut component hole lost");
  check(cut.eb.size() == 5, "cut component EB segments lost");
  check(cut.xlo.size() == 1 && cut.xhi.size() == 1 && cut.zlo.size() == 1 &&
            cut.zhi.size() == 1,
        "cut component one-sided intervals lost");
  for (const CebSegment& segment : cut.eb) {
    check(segment.surface_id == 10, "cut EB surface id lost");
    check(segment.length() > 0.0, "cut EB segment has no length");
    near(std::hypot(segment.normal_out.x, segment.normal_out.z), 1.0, 1.0e-12,
         "cut EB normal is not unit length");
  }

  const CebColumn& multi = ceb.column(2, 2);
  check(multi.component_count() == 2, "multi column component count lost");
  check(ceb.component(multi.component_ids[0]).eb.size() == 1 &&
            ceb.component(multi.component_ids[1]).eb.size() == 1,
        "multi column component EB data lost");

  // Common by-value cell query.
  const CebColumn& gas_column = ceb.column(0, 0);
  const double dy = axes.faces[1][1] - axes.faces[1][0];
  const double dx = axes.faces[0][1] - axes.faces[0][0];
  const double dz = axes.faces[2][1] - axes.faces[2][0];
  const CellData gas_cell = v3.cell_geometry(0, 0, 0);
  near(gas_cell.volume, dx * dy * dz, 1.0e-14, "regular CEB volume incorrect");
  const Vec3 gas_center = v3.center(0, 0, 0);
  near(gas_cell.volume_centroid[0], gas_center[0], 1.0e-14,
       "regular CEB centroid x incorrect");
  near(gas_cell.volume_centroid[1], gas_center[1], 1.0e-14,
       "regular CEB centroid y incorrect");
  near(gas_cell.volume_centroid[2], gas_center[2], 1.0e-14,
       "regular CEB centroid z incorrect");
  check(gas_cell.boundary.area == 0.0 && gas_column.regular,
        "regular CEB cell reports a wall");

  const CellData covered = v3.cell_geometry(3, 0, 4);
  check(covered.volume == 0.0 && !covered.active() &&
            covered.boundary.area == 0.0,
        "covered CEB cell must report zero positive volume");

  const double cut_dy = axes.faces[1][2] - axes.faces[1][1];
  const CellData cut_cell = v3.cell_geometry(1, 1, 1);
  near(cut_cell.volume, cut.area * cut_dy, 1.0e-14,
       "cut CEB volume is not area*dy");
  near(cut_cell.volume_centroid[0], cut.cx, 1.0e-14,
       "cut CEB centroid x incorrect");
  near(cut_cell.volume_centroid[1], 0.5 * (axes.faces[1][1] + axes.faces[1][2]),
       1.0e-14, "cut CEB centroid y incorrect");
  near(cut_cell.volume_centroid[2], cut.cz, 1.0e-14,
       "cut CEB centroid z incorrect");
  check(cut_cell.boundary.area > 0.0, "cut CEB wall area missing");
  const double cut_yc = 0.5 * (axes.faces[1][1] + axes.faces[1][2]);
  const double cut_xlo = axes.faces[0][1];
  const double cut_xhi = axes.faces[0][2];
  const double cut_zlo = axes.faces[2][1];
  const double cut_zhi = axes.faces[2][2];
  const Vec3 wall_point = cut_cell.boundary.point;
  bool on_wall = false;
  const double wall_tolerance = 1.0e-14;
  for (const std::uint32_t gid : ceb.column(1, 1).component_ids) {
    for (const CebSegment& segment : ceb.component(gid).eb) {
      const double ex = segment.b.x - segment.a.x;
      const double ez = segment.b.z - segment.a.z;
      const double den = ex * ex + ez * ez;
      double t = ((wall_point[0] - segment.a.x) * ex +
                  (wall_point[2] - segment.a.z) * ez) / den;
      t = std::max(0.0, std::min(1.0, t));
      const double dx = wall_point[0] - (segment.a.x + t * ex);
      const double dz = wall_point[2] - (segment.a.z + t * ez);
      if (std::hypot(dx, dz) <= wall_tolerance &&
          std::abs(wall_point[1] - cut_yc) <= wall_tolerance) {
        on_wall = true;
      }
    }
  }
  const bool on_x_face =
      std::abs(wall_point[1] - cut_yc) <= wall_tolerance &&
      ((std::abs(wall_point[0] - cut_xlo) <= wall_tolerance ||
        std::abs(wall_point[0] - cut_xhi) <= wall_tolerance) &&
       wall_point[2] >= cut_zlo - wall_tolerance &&
       wall_point[2] <= cut_zhi + wall_tolerance);
  const bool on_z_face =
      std::abs(wall_point[1] - cut_yc) <= wall_tolerance &&
      ((std::abs(wall_point[2] - cut_zlo) <= wall_tolerance ||
        std::abs(wall_point[2] - cut_zhi) <= wall_tolerance) &&
       wall_point[0] >= cut_xlo - wall_tolerance &&
       wall_point[0] <= cut_xhi + wall_tolerance);
  check(on_wall || on_x_face || on_z_face,
        "cut CEB representative point is not on an actual wall patch");
  check_closure(v3, 1, 1, 1, 1.0e-12);

  double multi_area = 0.0;
  double multi_cx = 0.0;
  double multi_cz = 0.0;
  double expected_multi_wall = 0.0;
  for (const std::uint32_t gid : multi.component_ids) {
    const CebComponent& component = ceb.component(gid);
    multi_area += component.area;
    multi_cx += component.area * component.cx;
    multi_cz += component.area * component.cz;
    for (const CebSegment& segment : component.eb) {
      expected_multi_wall += segment.length() * cut_dy;
    }
  }
  multi_cx /= multi_area;
  multi_cz /= multi_area;
  const CellData multi_cell = v3.cell_geometry(2, 1, 2);
  near(multi_cell.volume, multi_area * cut_dy, 1.0e-14,
       "multi-component volume incorrect");
  near(multi_cell.volume_centroid[0], multi_cx, 1.0e-14,
       "multi-component centroid x incorrect");
  near(multi_cell.volume_centroid[2], multi_cz, 1.0e-14,
       "multi-component centroid z incorrect");
  near(multi_cell.boundary.area, expected_multi_wall, 1.0e-14,
       "multi-component EB wall aggregate incorrect");
  check_closure(v3, 2, 1, 2, 1.0e-12);

  // Face surfaces use physical shared apertures.
  const FaceSurface xlo = v3.face_surface(0, 1, 1, 1);
  const double expected_xlo =
      (axes.faces[2][2] - (axes.faces[2][1] +
                           0.10 * (axes.faces[2][2] - axes.faces[2][1]))) *
      cut_dy;
  near(xlo.area, expected_xlo, 1.0e-14, "CEB xlo aperture incorrect");
  check(!xlo.full_open, "partial xlo aperture marked full");
  near(xlo.centroid[0], axes.faces[0][1], 1.0e-14,
       "CEB xlo centroid x incorrect");
  near(xlo.centroid[1], 0.5 * (axes.faces[1][1] + axes.faces[1][2]), 1.0e-14,
       "CEB xlo centroid y incorrect");

  const FaceSurface xhi = v3.face_surface(0, 2, 1, 1);
  const double expected_xhi =
      (axes.faces[2][2] - (axes.faces[2][1] +
                           0.22 * (axes.faces[2][2] - axes.faces[2][1]))) *
      cut_dy;
  near(xhi.area, expected_xhi, 1.0e-14, "CEB xhi aperture incorrect");
  check(!xhi.full_open, "partial xhi aperture marked full");

  const double cut_dx = axes.faces[0][2] - axes.faces[0][1];
  const FaceSurface zlo = v3.face_surface(2, 1, 1, 1);
  near(zlo.area, 0.02 * cut_dx * cut_dy, 1.0e-14,
       "CEB zlo aperture incorrect");
  const FaceSurface zhi = v3.face_surface(2, 2, 1, 1);
  near(zhi.area, cut_dx * cut_dy, 1.0e-14, "CEB zhi aperture incorrect");
  check(zhi.full_open, "full zhi aperture not marked open");

  const FaceSurface yface = v3.face_surface(1, 1, 1, 1);
  near(yface.area, cut.area, 1.0e-14, "CEB y aperture is not gas area");
  check(!yface.full_open, "partial y aperture marked full");

  const FaceSurface outer = v3.face_surface(0, 0, 1, 1);
  near(outer.area, (axes.faces[2][2] - axes.faces[2][1]) *
                       (axes.faces[1][2] - axes.faces[1][1]),
       1.0e-14, "CEB one-sided outer aperture incorrect");
  check(outer.full_open, "full outer aperture not marked open");

  const FaceSurface regular_face = v3.face_surface(1, 1, 0, 0);
  near(regular_face.area, dx * dz, 1.0e-14,
       "CEB regular y aperture incorrect");
  check(regular_face.full_open, "regular full face not marked open");

  // Container/partition metadata is a coherent whole-domain view.
  check(v3.cells.empty() && v3.vertex_levels.empty(),
        "CEB geometry must not allocate dense cells or vertex levels");
  check(v3.box_n == std::array<int, 3>{4, 3, 5} &&
            v3.domain_cells == std::array<int, 3>{4, 3, 5},
        "CEB box/domain sizes lost");
  check(v3.box_lo == std::array<std::int64_t, 3>{0, 0, 0} &&
            v3.box_hi == std::array<std::int64_t, 3>{3, 2, 4},
        "CEB box bounds incorrect");
  check(v3.n == 5 && v3.h == 0.0, "CEB legacy stride/spacing placeholder wrong");
  check(v3.origin[0] == axes.faces[0][0] && v3.origin[1] == axes.faces[1][0] &&
            v3.origin[2] == axes.faces[2][0],
        "CEB origin is not the physical lower corner");
  check(v3.partition.owns(0, 0, 0) && v3.partition.owns(3, 2, 4) &&
            !v3.partition.owns(4, 0, 0),
        "CEB whole-domain partition incorrect");
  check(v3.partition.owner(0, 0, 0) == 0, "CEB partition owner is not rank 0");

  // Misuse of the legacy uniform-cell API must be explicit.
  auto expect_logic_error = [](auto&& operation, const std::string& message) {
    try {
      operation();
    } catch (const std::logic_error&) {
      return;
    }
    throw std::runtime_error(message);
  };
  expect_logic_error([&] { (void)v3.cell_at(0, 0, 0); },
                     "CEB cell_at did not reject the dense-cell API");
  expect_logic_error([&] { (void)v3.vertex_level(0, 0, 0); },
                     "CEB vertex_level did not reject the analytic API");
  expect_logic_error([&] { (void)v3.level_at(Vec3{}); },
                     "CEB level_at did not reject the analytic API");
  expect_logic_error([&] { (void)build_wall_stencils(v3); },
                     "CEB build_wall_stencils did not reject the uniform stencil");

  auto expect_out_of_range = [](auto&& operation, const std::string& message) {
    try {
      operation();
    } catch (const std::out_of_range&) {
      return;
    }
    throw std::runtime_error(message);
  };
  expect_out_of_range([&] { (void)v3.cell_geometry(-1, 0, 0); },
                      "negative CEB cell index was accepted");
  expect_out_of_range([&] { (void)v3.cell_geometry(4, 0, 0); },
                      "out-of-domain CEB cell index was accepted");
  expect_out_of_range([&] { (void)v3.center(0, 3, 0); },
                      "out-of-domain CEB center was accepted");
  expect_out_of_range([&] { (void)v3.face_surface(0, 5, 0, 0); },
                      "out-of-domain CEB face was accepted");

  // Same layout without the v3 extension, and the v1 legacy body.
  const LocalGeometry v2 = load_ceb_geometry(join(directory, "ceb_v2.ceb"));
  const CebGeometry& ceb2 = require_ceb(v2);
  check(ceb2.packet_version() == 2 && ceb2.has_stored_body_fingerprint(),
        "v2 fingerprint/version lost");
  check(ceb2.physical_boundary_count() == 8, "v2 physical catalogue lost");
  check(!ceb2.mask().embedded(), "v2 must not invent a v3 embedded mask");
  near(v2.cell_geometry(1, 1, 1).volume, cut.area * cut_dy, 1.0e-14,
       "v2 cell query changed");

  const LocalGeometry v1 = load_ceb_geometry(join(directory, "ceb_v1.ceb"));
  const CebGeometry& ceb1 = require_ceb(v1);
  check(ceb1.packet_version() == 1 && !ceb1.has_stored_body_fingerprint(),
        "v1 version/provenance incorrect");
  check(ceb1.physical_boundary_count() == 0,
        "v1 must not read a physical boundary catalogue");
  check(ceb1.body_fingerprint() != 0, "v1 computed body fingerprint missing");
  near(v1.cell_geometry(1, 1, 1).volume, cut.area * cut_dy, 1.0e-14,
       "v1 cell query changed");

  const FaceSurface covered_y = v3.face_surface(1, 0, 4, 3);
  check(covered_y.area == 0.0 && !covered_y.full_open,
        "covered CEB y face must not be full open");

  // A nanometre-scale full face must use a relative open-area test rather than
  // an absolute m^2 tolerance.  The covered face has exactly zero open area.
  const LocalGeometry nano =
      load_ceb_geometry(join(directory, "ceb_nanoscale_v3.ceb"));
  const CebGeometry& nano_ceb = require_ceb(nano);
  check(nano_ceb.nx() == 4 && nano_ceb.ny() == 4 && nano_ceb.nz() == 4,
        "nanoscale fixture dimensions incorrect");
  const double nano_full = 1.0e-16;
  const FaceSurface nano_full_y = nano.face_surface(1, 0, 0, 0);
  near(nano_full_y.area, nano_full, 1.0e-14,
       "nanoscale full y aperture lost");
  check(nano_full_y.full_open, "nanoscale full y aperture not full");
  const FaceSurface nano_full_x = nano.face_surface(0, 0, 0, 0);
  near(nano_full_x.area, nano_full, 1.0e-14,
       "nanoscale full x aperture lost");
  check(nano_full_x.full_open, "nanoscale full x aperture not full");
  const FaceSurface nano_covered_y = nano.face_surface(1, 0, 3, 3);
  check(nano_covered_y.area == 0.0 && !nano_covered_y.full_open,
        "nanoscale covered y face incorrectly marked full");
  const FaceSurface nano_covered_x = nano.face_surface(0, 0, 0, 3);
  check(nano_covered_x.area == 0.0 && !nano_covered_x.full_open,
        "nanoscale covered x face incorrectly marked full");
}

void test_common_query(MPI_Comm comm, const std::string& directory) {
  const LocalGeometry ceb =
      load_ceb_geometry(join(directory, "ceb_uniform_v3.ceb"));
  const LocalGeometry analytic =
      build_local_geometry(4, EBCase::Affine, false, 0, comm, 1, false, nullptr,
                           false, nullptr);
  const CebGeometry& details = require_ceb(ceb);
  check(details.nx() == 4 && details.ny() == 4 && details.nz() == 4,
        "uniform CEB fixture dimensions incorrect");

  for (int k = 0; k < 4; ++k) {
    for (int j = 0; j < 4; ++j) {
      for (int i = 0; i < 4; ++i) {
        if (i == 3 && k == 3) {
          check(ceb.cell_geometry(i, j, k).volume == 0.0,
                "covered uniform CEB cell is not empty");
          continue;
        }
        const CellData a = analytic.cell_geometry(i, j, k);
        const CellData c = ceb.cell_geometry(i, j, k);
        near(c.volume, a.volume, 1.0e-14, "analytic/CEB common volume differs");
        near(c.volume_centroid[0], a.volume_centroid[0], 1.0e-14,
             "analytic/CEB common centroid x differs");
        near(c.volume_centroid[1], a.volume_centroid[1], 1.0e-14,
             "analytic/CEB common centroid y differs");
        near(c.volume_centroid[2], a.volume_centroid[2], 1.0e-14,
             "analytic/CEB common centroid z differs");
        const Vec3 ac = analytic.center(i, j, k);
        const Vec3 cc = ceb.center(i, j, k);
        near(cc[0], ac[0], 1.0e-14, "analytic/CEB center x differs");
        near(cc[1], ac[1], 1.0e-14, "analytic/CEB center y differs");
        near(cc[2], ac[2], 1.0e-14, "analytic/CEB center z differs");
      }
    }
  }
  const CellData legacy_out = analytic.cell_geometry(0, 0, 0);
  check(legacy_out.active(), "legacy cell_geometry returned an inactive cell");
  try {
    (void)analytic.cell_geometry(4, 0, 0);
    throw std::runtime_error("legacy cell_geometry accepted an out-of-box cell");
  } catch (const std::out_of_range&) {
  }
}

void test_corrupt(const std::string& directory) {
  auto expect_failure = [&](const std::string& name,
                            const std::string& expected_text) {
    try {
      (void)load_ceb_geometry(join(directory, name));
    } catch (const std::exception& error) {
      const std::string what = error.what();
      check(what.find(expected_text) != std::string::npos,
            name + " failed for an unexpected reason: " + what);
      return;
    }
    throw std::runtime_error(name + " was accepted");
  };
  expect_failure("bad_magic.ceb", "magic");
  expect_failure("truncated.ceb", "too short");
  expect_failure("bad_body_fnv.ceb", "fingerprint");
  expect_failure("bad_count.ceb", "column count");
  expect_failure("bad_offset.ceb", "range");
  expect_failure("bad_axes.ceb", "increasing");
}

void test_real_packet(const std::string& path) {
  const LocalGeometry geometry = load_ceb_geometry(path);
  const CebGeometry& ceb = require_ceb(geometry);
  check(ceb.packet_version() == 3, "real packet is not CARTEB03");
  check(ceb.nx() == 1159 && ceb.ny() == 2400 && ceb.nz() == 251,
        "real packet dimensions incorrect");
  check(ceb.column_count() == static_cast<std::size_t>(1159) * 251,
        "real packet column count incorrect");
  check(ceb.mask().mode == CebMaskMode::Floating &&
            ceb.mask().embedded_surface_id == 13,
        "real packet floating mask lost");
  check(ceb.has_stored_body_fingerprint() &&
            ceb.stored_body_fingerprint() == ceb.body_fingerprint(),
        "real packet body fingerprint mismatch");

  const int i = 935, j = 1200, k = 181;
  const CebColumn& column = ceb.column(i, k);
  check(column.component_count() == 1, "real target column component count");
  const CebComponent& component = ceb.component(column.component_ids[0]);
  check(component.eb.size() == 1, "real target EB segment count");
  const CebSegment& segment = component.eb[0];
  check(segment.surface_id == 10, "real target wall surface id");
  near(segment.length() * 1.0e3, 0.2579843987, 1.0e-9,
       "real target wall length in mm");

  const double dy = ceb.axes().faces[1][j + 1] - ceb.axes().faces[1][j];
  const CellData cell = geometry.cell_geometry(i, j, k);
  near(cell.volume * 1.0e9, 0.0024099355110675453, 1.0e-12,
       "real target gas volume in mm^3");
  near(cell.boundary.area, segment.length() * dy, 1.0e-12,
       "real target wall area");
  near(cell.boundary.area_vector[0],
       segment.normal_out.x * segment.length() * dy, 1.0e-12,
       "real target wall vector x");
  near(cell.boundary.area_vector[2],
       segment.normal_out.z * segment.length() * dy, 1.0e-12,
       "real target wall vector z");
  const Vec3 center = geometry.center(i, j, k);
  near(center[0], 0.5 * (ceb.axes().faces[0][i] + ceb.axes().faces[0][i + 1]),
       1.0e-14, "real target center x");
  near(center[1], 0.5 * (ceb.axes().faces[1][j] + ceb.axes().faces[1][j + 1]),
       1.0e-14, "real target center y");
  near(center[2], 0.5 * (ceb.axes().faces[2][k] + ceb.axes().faces[2][k + 1]),
       1.0e-14, "real target center z");
  check_closure(geometry, i, j, k, 1.0e-10);

  const FaceSurface xlo = geometry.face_surface(0, i, j, k);
  near(xlo.area,
       (ceb.axes().faces[2][k + 1] - ceb.axes().faces[2][k]) * dy, 1.0e-12,
       "real target xlo aperture");
  check(xlo.full_open, "real target xlo should be full open");
  const FaceSurface xhi = geometry.face_surface(0, i + 1, j, k);
  check(!xhi.full_open && xhi.area > 0.0,
        "real target xhi should be a partial aperture");
  const FaceSurface yface = geometry.face_surface(1, j, k, i);
  near(yface.area, component.area, 1.0e-12, "real target y gas cross-section");
  check(!yface.full_open, "real target y cross-section should be partial");
}

}  // namespace

int main(int argc, char** argv) {
  int support = 0;
  int rank = 0;
  MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &support);
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  try {
    check(support >= MPI_THREAD_FUNNELED, "MPI_THREAD_FUNNELED required");
    if (argc == 3 && std::string(argv[1]) == "--dir") {
      test_versions(argv[2]);
      test_common_query(MPI_COMM_WORLD, argv[2]);
      test_corrupt(argv[2]);
    } else if (argc == 3 && std::string(argv[1]) == "--packet") {
      test_real_packet(argv[2]);
    } else {
      throw std::runtime_error(
          "usage: test_ceb_geometry --dir <fixtures> | --packet <geometry.ceb>");
    }
    if (rank == 0) std::cout << "CEB geometry checks passed\n";
  } catch (const std::exception& error) {
    std::cerr << "rank " << rank << " " << error.what() << '\n';
    MPI_Abort(MPI_COMM_WORLD, 1);
  }
  MPI_Finalize();
  return 0;
}

// M01 contribution history (Git author dates; edit times include timezone).
// 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
// 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
