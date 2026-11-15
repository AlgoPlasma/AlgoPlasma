#pragma once

#include "eb/eb_geometry.hpp"

#include <cstdint>
#include <utility>
#include <vector>

namespace eb::parallel {

// One local embedded-wall derivative stencil.  Columns are global Cartesian
// cell IDs, (k*n+j)*n+i.  The stencil approximates the outward normal
// derivative at `point`:
//
//   sum(cell_coefficients[i].second * u[cell_coefficients[i].first])
//       + wall_coefficient * u_wall
//
// where coordinates and cell values are relative to this geometry.  Only cells
// owned by the current rank are exported; halo cells may appear as columns.
struct WallStencil {
  std::int64_t cell_id = -1;
  Vec3 point{};
  Vec3 outward_normal{};
  double normal_area = 0.0;
  double wall_coefficient = 0.0;
  std::vector<std::pair<std::int64_t, double>> cell_coefficients;
  bool quadratic = false;
};

// Builds the embedded-wall stencils for active owned cells that have a nonzero
// wall surface.  The two-point normal interpolation is used when all required
// halo samples are active; otherwise the reduced least-squares fallback is
// used.  The operation is local and performs no MPI collective.
std::vector<WallStencil> build_wall_stencils(const LocalGeometry& geom);

}  // namespace eb::parallel
