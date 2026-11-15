# L02 embedded-boundary geometry and local reconstruction

[中文](README.md)

L02 computes cut-cell volumes, apertures and embedded-wall geometry on a uniform Cartesian grid. It supplies local normal-derivative coefficients and virtual interpolation weights. The host assembles and solves its equations from these geometric and boundary data.

## Build and link

Use CMake 3.20, C++17, MPI and OpenMP. The tests also use Python 3 to generate an SDF fixture. Run from the AlgoPlasma root.

```bash
cmake -S L_Boundary/L02_embedded_boundary -B build-l02-eb -DCMAKE_BUILD_TYPE=Release
cmake --build build-l02-eb -j
cmake -S tests/013_boundary/L02_embedded_boundary -B build-l02-eb-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build-l02-eb-tests -j
ctest --test-dir build-l02-eb-tests --output-on-failure
```

A host can instead add the source with `add_subdirectory(L_Boundary/L02_embedded_boundary)` and link `AlgoPlasma::L02_EB`.

## Read the geometry and wall stencils

All ranks call `build_local_geometry()` with the same communicator, grid and geometry. This example supplies a continuous analytic level function for a slanted wall. The positive side is gas. Analytic callbacks must support concurrent reads.

```cpp
using namespace eb::parallel;
CaseDefinition plane;
plane.name = "slanted-wall";
plane.level = [](const Vec3& p) { return p[2] - 0.17 * p[0] + 0.08; };
auto geometry = build_local_geometry(64, EBCase::ExternalAnalytic,
    false, 4, MPI_COMM_WORLD, 1, false, nullptr, true, &plane);
```

The origin is `(-0.5,-0.5,-0.5)`, with uniform spacing `1/n`. An analytic case can set `domain_cells` for a rectangular domain. A zero extent uses `n` on that axis. Convert lengths, areas and volumes using the same scale when the host works in physical units.

- `geometry.cell_at(i,j,k)` returns the gas volume, volume centroid and embedded-wall geometry. `partition.owns(i,j,k)` distinguishes owned and halo cells.
- `geometry.face_surface(axis,q,t0,t1)` returns the open area and centroid. The tangential axes follow `(axis+1)%3` and `(axis+2)%3`. Query faces in the local geometry.
- `build_wall_stencils()` in `eb/eb_boundary.hpp` returns outward-normal derivative coefficients for owned embedded-wall cells. Columns use global cell IDs `(k*n+j)*n+i` and may reference active halo cells. Evaluate the derivative by summing the cell coefficients times their values and adding `wall_coefficient * wall_value`. Multiply by `normal_area` to obtain the local integrated derivative.

## CEB packet geometry

`load_ceb_geometry(path)` reads a complete `CARTEB01/02/03` packet without an MPI call and returns the same whole-domain view on every calling rank. It never allocates `nx*ny*nz` cells: the physical, possibly nonuniform axes and the x-z columns stay compressed. Gas volume is derived as `A_xz*dy`, and wall patches as `length*dy`, only when queried.

```cpp
#include "eb/eb_ceb.hpp"
auto geometry = load_ceb_geometry("geometry.ceb");
CellData cell = geometry.cell_geometry(i, j, k);  // aggregate volume/centroid/wall
const CebGeometry& ceb = *geometry.ceb_geometry();
const CebColumn& column = ceb.column(ix, iz);
for (std::uint32_t gid : column.component_ids) {
    const CebComponent& component = ceb.component(gid);
    // outer ring, holes, one-sided aperture intervals, component.eb segments
}
```

`cell_geometry()` also works for analytic and SDF geometry. `center()` and `face_surface()` use physical coordinates and shared open area for CEB. CEB axes and derived areas/volumes are in metres, m² and m³. `cell_at()`, `vertex_level()`, `level_at()` and `build_wall_stencils()` explicitly reject CEB because they assume the legacy uniform-cell model; `build_wall_stencils()` remains the uniform-grid stencil only. For CEB, `n` and `h` are placeholders; use `domain_cells`, `box_n`, `center()` or `ceb.axes()`.

The load is deliberately local and makes no MPI call: every calling rank receives the same full-domain copy, so callers must not sum the same CEB cells across ranks. Run the focused tests with `ctest --test-dir build-l02-ceb-tests --output-on-failure`. The optional `L02_EB_ceb_real_packet` test is configured only with `-DL02_EB_REAL_CEB_PACKET=<path>` and checks the exact archived Kerkhof packet counts and target values; it is not a general packet-schema test.

## Virtual interpolation

`eb/virtual_interpolation.hpp` precomputes weights from a selected wall, a target point, up to eight existing cell centers and the grid spacing. It fits a linearly varying local slope using signed distances to the wall. A rank-deficient stencil falls back to a constant normal slope. The host may supply a new wall value at each evaluation.

```cpp
const auto interpolation = make_virtual_interpolation(
    cut_cell.boundary, target, centers, count, geometry.h);
if (interpolation.valid()) {
    const double reconstructed = interpolation.apply(cell_values, wall_value);
    // Supply reconstructed to the host field or ghost-cell operator.
}
```

Select a local wall patch for each interpolation. At wall intersections, the host chooses the patch or its corner rule. Each background cell has one gas-volume record. The resolution determines which thin features the geometry can resolve.

## EB_SDF_V1 files

Open the file with `eb::SampledSdf::open(path)`, wrap the shared pointer in `SampledSdfInput` and call the geometry entry point with `EBCase::SampledSdf`. Four LF-terminated ASCII lines precede a little-endian IEEE 754 `float32` array of distances. The x index varies fastest, with offset `(k*ny+j)*nx+i`.

```text
EB_SDF_V1
nx ny nz
ox oy oz
dx dy dz
```

Each axis has at least two nodes and positive spacing. Positive distances indicate gas. Cover at least `[-0.5,0.5]^3`, with a margin for projection when a wall touches the box. Ranks map the same read-only file on little-endian Linux/WSL. Keep it stable while the geometry uses its SDF. [Synthetic sphere fixture](../../tests/013_boundary/L02_embedded_boundary/make_sphere_sdf.py)
