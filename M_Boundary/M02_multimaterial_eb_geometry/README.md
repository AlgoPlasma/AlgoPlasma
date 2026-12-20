# M02 Multi-material Embedded Boundary Geometry

[简体中文](README.zh-CN.md)

M02 builds the geometry of embedded boundaries (EBs) for AlgoPlasma. A successful topology build describes the original physical cells, the connected material fragments inside them, and their faces, boundary features and incidences. The snapshot retains the geometric evidence for point, face and normal queries.

## Choose an interface

To embed M02, use the following commands in the host CMake project and replace `my_solver` with your target. The existing `AlgoPlasma::Geometry` alias still resolves to the same library. The header path and the `algoplasma::geometry` namespace are unchanged.

```cmake
add_subdirectory(M_Boundary/M02_multimaterial_eb_geometry)
target_link_libraries(my_solver PRIVATE AlgoPlasma::M02_EB_Geometry)
```

| Input | Coordinates and scope | C++ entry points |
| --- | --- | --- |
| Schema v2 implicit expressions and material rules | Continuous queries in `(x,y,z)` or `(r,phi,z)`. Build a material graph for supported Cartesian grids or explicit cylindrical grids. | `algoplasma::geometry::implicit::check` validates an `Input`. `prepare` and `make_workspace()` enable continuous queries. Pass a grid and `MaterialTopologyOptions` to `build_material_topology`, or use the existing Cartesian `MaterialTopologyRequest`. For a specified source, see `build_implicit_topology` and `ImplicitTopologyRequest`. |
| Schema v1 affine sources and scoped partitions | Affine topology on complete Cartesian2 `(x,y)` or full-revolution RZ `(r,z)` grids at ML0/MG0. | `algoplasma::geometry::load_geometry_file` returns a `Result<PreparedGeometry>`. On success, use the prepared value with `build_topology` for the graph and `subdivide` for local integration geometry. |

For a new single-level, nonperiodic Cartesian3 calculation, start with the **compact graph** if it supports your geometry. The [one-cell example](../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp) reads the materials and visits faces without storing the full edge and point arrays. For an explicit feature inventory or an input that requires it, request the full snapshot. Cylindrical and multilevel grids use their own calls below.

With `CartesianGrid3`, array positions 0, 1 and 2 correspond to x, y and z. `edges[a]` holds strictly increasing physical coordinates as decimal strings in metres, while `CellKey::index[a]` is an integer cell index offset by `first_cell[a]`. With the v1 `Grid2`, the fields `x` and `y` hold the two axes in the displayed order, so in RZ they store r and z. Mesh edges are still in metres. The v1 definition itself accepts `m`, `cm` or `mm` and, for RZ angular declarations, `rad` or `deg`. The graph provides geometry and adjacency for downstream algorithms. Moments, WLS, field solving and multilevel runtime are outside this component's scope.

For a Cartesian four-material example, set `p=z-.5` and `q=x-.5+(y-.5)*(y-.5)/4` on a unit cube. Assign A, B, C and D to the sign pairs `--`, `-+`, `+-` and `++` using the material rules. The four material interfaces meet on the original parabola at z=0.5 m. A and D touch at the curve, as do B and C.

Add `+(z-.5)/8` or `-(z-.5)/8` to `q` to tilt the surface. It meets `p` on the same parabola. The mesh may have nonuniform edges in all three directions. For example, with x edges at 0, 0.25, 0.75 and 1 m, q lies in the middle interval. Where q cuts a grid face at z=0.375 m, A and B each have an opening to the adjacent cell. Their common boundary follows q at that height.

To cut an internal x face with q, use x edges `{"0", ".46875", "1"}` and z edges `{"0", "1"}`. Set `request.grid.edges[1]` to the desired y edges, including 0 and 1 m. Call `build_material_topology(definition, request)` once with the complete grid. These budgets for `request.budget` cover both tilt directions in the example.

| Interior y edges (m) | Fragments / EB faces | x / y openings | `maximum_nodes / maximum_records / maximum_comparisons` |
| --- | ---: | ---: | ---: |
| None | 9 / 10 | 5 / 0 | 16384 / 1048576 / 4096 |
| 0.5 | 16 / 16 | 8 / 7 | 32768 / 1048576 / 4096 |
| 0.25, 0.5, 0.75 | 30 / 28 | 14 / 21 | 65536 / 2097152 / 8192 |

Every opening identifies both adjacent fragments. In the two-cell example with positive tilt, each of the two B fragments in the left cell has its own opening to the same B fragment in the right cell. When updating an existing four-cell cache from the earlier single-partition builder, rebuild the cached entity IDs from the new snapshot.

With y edges `{"0", ".5", "1"}`, the position of the z grid faces determines which materials meet across them.

| Interior z edges (m) | Fragments / EB faces | Same-material openings in x / y / z |
| --- | ---: | ---: |
| 0.5 | 16 / 16 | 8 / 7 / 0 |
| 0.375 | 24 / 20 | 12 / 10 / 8 |
| 0.375, 0.5, 0.625 | 32 / 24 | 16 / 13 / 16 |

At z=0.5 m, each p face carries the actual grid-face key, the two adjacent fragments and the original p reference direction. At z=0.375 m, q cuts the grid face along a parabola. Each side of that curve has an opening to the same material in the next cell. For the last two rows, set the node, record and comparison limits to 65536, 2097152 and 8192.

The tilted q surface can cross several x grid faces. With x edges at 0, 0.4375, 0.5 and 1 m, y edges at 0, 0.5 and 1 m, and one z interval, there are 20 fragments, 16 EB faces and six openings on each interior x face. Set the build limits for nodes, records and comparisons to 32768, 1048576 and 4096. This construction supports up to seven distinct interior x planes that touch or cross q. Additional x planes strictly outside its range keep their own grid faces. On the seven-plane example, a separate point-query budget of 16384 records resolves openings that exhaust the default.

### Read-only material connectivity

For material labels, neighbors, openings and EB faces, include [material_connectivity.hpp](include/algoplasma/geometry/material_connectivity.hpp). Use a checked definition and a Cartesian `MaterialTopologyRequest`. This example assumes the `algoplasma::geometry::implicit` namespace.

```cpp
request.worker_count = 4;  // CPU thread limit, including the caller. The default is 1.
auto result = build_material_topology(definition, request, ConnectivityOnly{});
if (result) {
    const auto& graph = *result.value;
    auto cell = graph.fragments_at(request.grid.first_cell);
    for (std::size_t j = 0; j < cell.size(); ++j) {
        graph.for_each_incident(cell[j].address, [](const auto& face, unsigned side) {
            const auto& neighbor = face.sides[1 - side];
            const int sigma = side == 0 ? 1 : -1;
            // Use face.role, neighbor and sigma here.
        });
    }
}
```

`for_each_face` visits each physical face once, including the exterior. Two fragments may share several separate openings. Grid directions follow increasing coordinates. EB directions follow the source from negative to positive even on aligned walls. Exterior sides have no fragment. Addresses belong to one graph. Face references last for one callback. Keep the original graph alive while using borrowed labels or cell views.

Use a complete, nonperiodic, single-level Cartesian3 grid. Spacing may vary by axis and cell. Supported inputs include

- a block with one proven material throughout its closure,
- a certified separable section, including the Hall channel with an interior axial cut and the independent four-material plane and curve,
- one regular level surface `C + p(x) + q(y) + s(z) = 0` with distinct materials on its two sides. Each term must be a nonconstant linear or quadratic polynomial. Examples include `z-5/32-x/2-y/8` and `(x-.5)^2+(y-.5)^2+(z-.5)^2-.0625`.

The last case accounts for interior extrema even when the eight corners agree. Cross terms such as `x*y` and a stationary point on the zero level are outside this certificate. The original expression must be defined.

Set `request.worker_count` to the maximum number of CPU workers available for construction, including the calling thread. For separable sections, workers can check independent rectangles. The caller resolves any remaining exact intersections and joins the rectangles in grid order. A small section or a tight work budget may run serially. During a build, rectangles on the same section can reuse the polynomial expansion. Each rectangle still checks its own bounds and original divisors and retains the full proof budget.

For exact point queries on supported faces use `graph.locate(cell, point)`. It returns the local fragments whose closures contain the point and the finite faces hit there, with the available reference directions. Contact alone does not establish an opening. Check `result.diagnostics` on failure. The compact call reports unsupported geometry or budget exhaustion directly. Its addresses are local to that graph.

From the repository root, build and run the Hall example in summary mode. It visits all faces, prints only counts and budgets for up to 256 cells on each axis.

```bash
cmake --build .build-m02 --parallel 2 --target hall_channel_case
.build-m02/hall_channel_case 8 8 8 --connectivity
```

### Cylindrical background grid

Pass the radial and axial edges from the simulation and its angular layout to M02. In the following call `r_edges` and `z_edges` are existing SI decimal edge arrays. The mesh covers a full turn with `nphi` equal sectors. `definition` is a checked input and `options` supplies the build versions and analysis budget.

```cpp
CylindricalGridView grid{"pic-grid", "mesh-1", {}, r_edges, z_edges,
                         FullTurnUniformSectors{nphi}};
auto built = build_material_topology(definition, grid, options);
```

For an existing simulation with contiguous `float` or `double` edges, include `<algoplasma/geometry/cylindrical_grid.hpp>` and use `CylindricalBinaryGridView` in the same call. Each axis accepts a vector or a pointer and length. Edge values retain their actual binary values.

On a solid cylinder of radius and height 1 m with four quadrants and one radial and axial cell, `x-0.25` and `r*cos(phi)-0.25` describe the same vertical plane. Each gives six fragments, 25 faces and 32 directed incidences.

Full-turn meshes with equal angular sectors also support a single coaxial wall (e.g. `r-0.5` or `x*x+y*y-0.25`) or axial section (`z-0.5`) with a certified rational cut location. The host can supply several radial and axial intervals. A wall through a cell splits its material, and a wall on an existing mesh face reuses that face. For these three aligned examples on the four-cell mesh, set `options.budget.maximum_records = 32768`. Check that the outcome contains a snapshot before traversal.

For a surface contained in one axial interval, the height can be a supported quadratic in physical x and y. Examples include the paraboloid `z-.25-.25*(x*x+y*y)` and the tilted plane `z-.5-.25*r*cos(phi)`. On a unit cylinder with radial edges `{"0",".5","1"}`, four sectors and axial edges `{"0","1"}`, set `options.budget.maximum_records = 65536`. Each example yields 16 fragments and 8 EB faces.

An axisymmetric paraboloid can also cut internal and physical end faces. With one radial cell from 0 to 1 m, `z-.25-.5*r*r` cuts the grid face at z=0.375 m along the circle r=0.5 m. Each sector has two ordinary openings there, with one true arc shared by the openings and the adjacent EB faces. At z=0.5 m the circle has r²=0.5 m² and can be queried at the exact Cartesian point (0.5, 0.5, 0.5) m. If a physical end cuts the surface, each resulting end patch has one material side and the outward normal of the domain.

A tilted plane can cross a central axial grid face. For example, `z-.5-.25*(x+y)` on two axial intervals meeting at z=0.5 m has the intersection `x+y=0`. With four sectors, the two rays of the diameter each cross the interior of a sector. With eight sectors it coincides with two mesh rays. The mesh and both materials retain the same physical intersection.

On a full turn with four equal sectors, a tilted plane can cut several horizontal grid faces. The host can supply multiple radial cells or a positive inner radius. For the multiple-height case, the plane must lie strictly between the physical axial ends and every interior height must cut the outer disk along an off-center chord of positive length. Each chord belongs to its own height. A vertex at another height requires a physical intersection at that location. For a solid disk with one radial cell and one interior height, a chord ending exactly at a mesh corner gives a located diagnostic.

For example, on the unit cylinder set `r_edges={0,0.625,1}`, `z_edges={0,0.71875,1}` and `p=z-.5-(x+y)/4`. Assign plasma to p<0 and wall to p>0. In the outer ring of the first quadrant, two separate wall openings connect two lower fragments to one upper fragment. The whole mesh has 29 fragments, 13 EB faces and 13 horizontal openings. Build limits of 8192 nodes, 131072 records and 8192 comparisons cover both coordinate spellings of this example.

On the same radial grid, take `p=z-.5-x/4` and axial edges `{0,.5625,.6875,1}`. One EB patch in the outer ring connects the two cuts at x=1/4 m and x=3/4 m. The mesh contains 38 fragments, 14 EB faces and 22 axial openings. Node, record and comparison limits of 16384, 131072 and 8192 cover this example.

On four equal sectors, the parabolic cylinder `z-.25-.5*x*x` crosses the horizontal mesh at two lines per height. With radius 1 m, a single radial cell and axial edges `{0,.375,.53125,1}`, the lines are at x=±0.5 and ±0.75 m. The graph has 24 fragments, 12 curved EB faces and 16 axial openings. Use node, record and comparison limits of 16384, 131072 and 8192 for this example. The same call accepts `r*cos(phi)` in place of `x`. This construction supports centered quadratics in x or y with either curvature. The physical bottom or top can cut the surface into separate materials. An internal face at z=0.5 m cuts at x=±√(1/2) m. When an endpoint has irrational coordinates, request its physical enclosure with `locate_vertex`. Restricting the physical axial extent to [3/8, 17/32] m leaves two disconnected plasma regions on the unit disk. With an inner radius of 7/8 m there are also two separate wall regions. Each actual end patch has one side and the outward normal of the domain.

### Static Cartesian mesh levels

Include `<algoplasma/geometry/hierarchy_topology.hpp>`. The host supplies the coarse and fine grids, a fine index window, integer refinement ratios, covered coarse-cell indices and the remaining direct blocks. Cell ranges use global indices with an exclusive upper bound. Every declared parent needs its complete set of children.

```cpp
StaticMLLayoutView layout{coarse, fine, valid, ratios, covered, direct_blocks};
// For separated patches or holes, set layout.fine_inventory to the host's cell list.
auto ml = build_ml_material_topology(definition, layout, options);
if (ml) {
    const auto& active_faces = ml.value->interface_pieces();
    // mg1 is the solver's target Cartesian grid at the next MG index.
    auto mg = coarsen_material_topology(ml.value->coarse(), mg1, mg_options);
}
```

Each common piece identifies both active fragments. Use `formal_face(piece, 0)` for its coarse face and `formal_face(piece, 1)` for its fine face. A shared grid face can contain an EB and an ordinary opening. Each side's `sigma` gives its outward sign relative to that piece's physical reference normal. `original_face` and `donor_grid_sigma` identify the supplying face and its outward sign relative to the positive grid axis.

By default every fine cell in `valid` is active. With a `std::vector<FineCellPresence>` supplied via `fine_inventory`, only its `effective=true` entries are active. Unlisted cells and ghost entries contribute no coverage. `maximum_cells` still bounds the full tensor allocation. Coarse–fine openings lie on grid faces. Their material outlines can be straight or curved, with a finite support for each connected piece. A complete layer can be coarsened again with the solver's next target grid and integer ratios.

For Cartesian grids, pass the hosts in increasing ML order and one effective-cell inventory per adjacent pair. Each host keeps its own cell indices. With two hosts, the inventory can cover interior blocks, adjacent or separated blocks, or the whole coarse domain. Each covered parent must have all its children. For example, refining the central cell of a 3 × 3 × 1 uniform-material grid by (2, 2, 1) produces eight coarse–fine openings. For a connected, nonrectangular set of active cells, M02 can build piecewise-affine partitions and supported single-source curved surfaces. It constructs faces and edges only where an active cell touches them. For example, refining an interior cell cut by a parabola can leave a hole in the coarse active window. Use `active_sources(ml)` to retrieve all original windows on a level.

With three or more Cartesian hosts, each fine level can occupy a single nested rectangular block. Each block can lie inside its parent or meet several parent faces. Where multiple block boundaries meet, a coarse cell can share an opening directly with a cell several levels finer. `interface_sources(i)` returns the two active cells' original faces. `intermediate_sources(i)` returns the intervening faces in coarse-to-fine order, with the part of each used by that opening. For example, an ML0–ML3 opening passes through one ML1 face and one ML2 face.

A rectangular block may also span two entire tangential axes. Each finer band can cover its parent's effective region or stop at another complete parent-cell face.

```cpp
std::vector<CartesianGrid3> grids{ml0, ml1, ml2, ml3};
std::vector<CartesianMLCoverageView> coverage{
    {ratio01, cells1}, {ratio12, cells2}, {ratio23, cells3}};
auto result = build_ml_material_topology(definition, grids, coverage, options);
if (result) {
    const auto& h = *result.value;
    const ExactPhysicalPoint point{Coordinates::XYZ, {"1/2", "1/2", "7/16"}};
    for (std::size_t i = 0; i < h.interface_pieces().size(); ++i) {
        const auto& patch = h.interface_pieces()[i]; // One flux between patch.sides[0] and [1].
        auto location = patch.geometry.query(point, options.budget);
        auto steps = h.intermediate_sources(i);      // Covered levels between the active endpoints.
        if (steps && !steps.value->empty()) {
            const auto& side = steps.value->front().sides[1];
            auto original = side.snapshot.incidence(side.occurrence);
        }
    }
}
```

`patch.geometry.query(point, budget)` classifies a point against the bounded patch. Call `exact_polygon()` or `exact_polygon_area()` on the geometry when you need certified straight-edge data and check the returned pointer. For a curved outline the geometry retains the original trace. For example, the surface `z - 1/4 - y*y/2 = 0` has a curved outline on an x-face and a straight cut at z = 9/32 m on the y = 1/4 m face. Both signs can occupy that face. Use `interface_sources(i)` for the two active endpoints and `side.snapshot.incidence(side.occurrence)` for the original directed face. In a retained intermediate step, `step.geometry` is the full face at that host and `step.scope` owns the final patch used on it. Both can be queried after the input grids and the hierarchy are released.

For example, let ML1, ML2 and ML3 cover the upper x-bands starting at 0.5, 0.75 and 0.75 m. At x = 0.5 m the active cells belong to ML0 and ML1, so the intermediate list is empty. At x = 0.75 m they belong to ML1 and ML3, and the list contains ML2. Both contacts use the same original ML1 fragments in the intervening band. A flux calculation visits each active patch once.

On a shared Cartesian grid plane, one checked implicit source may divide each host rectangle along a curve. This applies to adjacent levels and to nested fine bands that end on the same plane. At each refinement step, each face rectangle must have a complete partition into connected openings of the original source, with different materials for its negative and positive signs. The child rectangles must tile their parent. For example, on the unit face at x = 0.5 m, `z-.25-.5*y*y` cuts the opening along the original parabola. At y = 0.25 m the boundary is at z = 9/32 m. The same call also accepts the certified sine trace `z-.25-sin(y)/4` on this face. With four host levels and 1, 2, 4 and 8 tiles along y, this parabola gives 16 active patches. Each has two intermediate records. A single sign may have several disconnected openings on the same face. For example, `z-(1.25-4*(y-.5)*(y-.5))` has two separate positive openings on the unit face. The hierarchy follows each opening to its own parent face, even when two openings lead to the same material volume.

### Static cylindrical mesh levels

Use `<algoplasma/geometry/cylindrical_ml.hpp>` with the host's full-turn grid views. To build two material levels directly, pass the checked definition, both grids, the integer ratios in `(r, phi, z)` order and the effective fine cells. A two-level fine region may adjoin either axial end or run the full height and adjoin the inner or outer radius. It spans the full turn. Full and empty coverage are also supported. At a Hall channel outlet, a radial fine cell can straddle the wall radius. Its axial face then contributes separate patches to the wall cap and the plasma opening. Each patch retains both active sides. Every covered parent inherits its complete set of children.

For a Hall outlet on the z=25 mm grid face, put the coarse/fine boundary on the inner wall at r=35 mm or the outer wall at r=50 mm. Starting with two radial cells, four sectors and two axial cells, refine by two in each direction. There are 16 cross-level EB patches below the outlet and 16 ordinary openings above it. Moving the boundary into the channel at r=42.5 mm gives 32 ordinary openings. For this setup use `maximum_nodes=65536`, `maximum_records=1048576` and `maximum_comparisons=65536` with the other analysis limits at their defaults.

```cpp
auto ml = build_ml_material_topology(definition, coarse_grid, fine_grid,
                                     CylindricalMLCoverageView{ratios, fine_inventory}, options);
if (ml) {
    std::cout << ml.value->coarse().cells().size() << " coarse cells, "
              << ml.value->fine().cells().size() << " effective fine cells\n";
}
```

In the layout result, `fine().faces()` holds the continuous fine-level openings. When the levels meet, `connection()->interface_pieces()` gives their common subfaces, each with the exact supplying piece on both sides. Several subfaces can belong to one opening.

If both full-turn snapshots already exist, use the same coverage data with `connect_cylindrical_ml_faces`. The snapshots must share the checked definition and versions at consecutive ML levels. The returned pieces connect direct coarse fragments to active fine fragments, including across the angular seam.

```cpp
CylindricalMLCoverageView coverage{ratios, fine_inventory};
auto joined = connect_cylindrical_ml_faces(coarse, fine, coverage, options.budget);
if (joined) {
    for (const auto& piece : joined.value->interface_pieces()) {
        std::cout << piece.sides[0].fragment.ordinal() << " -> "
                  << piece.sides[1].fragment.ordinal() << '\n';
    }
}
```

At a fitted Hall outlet the cached join returns each plasma opening or wall cap, its role and both outward directions. This entry requires each common piece to coincide with one complete fine donor piece. When it reports `CYLINDRICAL_ML_FINE_CLIP_REQUIRED`, use the layout builder above for supported cuts. A binary host edge and a decimal source threshold retain their exact positions. [Cylindrical interface API](include/algoplasma/geometry/cylindrical_ml.hpp)

For an axisymmetric interface such as `z-.25-.5*r*r`, the cached join uses the two snapshots’ finite openings. An axial grid face can meet the surface along a circle inside a cell. A radial grid face splits at its actual intersection height. Both material openings keep their original coarse and fine fragments. The join can use a zero function-evaluation budget after the snapshots have been built.

The cached call also accepts two graphs whose tilted wall crosses the central horizontal grid face along a diameter. With radius and height 1 m, use axial edges `{0,.5,1}` m on both grids, four coarse sectors and eight fine sectors. Split one coarse radial cell into two and select the lower slab on the fine level. The plane `z-.5-(x+y)/8` produces 16 coarse–fine openings. Rotating it to `z-.5-(x+2*y)/8` gives 20. You can query either side on the original face. With the same grids, `build_ml_material_topology(definition, grids, coverage, options)` builds the lower or upper fine slab directly. For the 20-opening case, taking the lower slab as the fine region gives 3 original coarse wall faces and 10 fine wall faces. Coarsening that fine slab retains 16 fragments below the wall and 10 above it.

With four sectors on each grid, the cached call can also join offset cuts from a tilted plane or a centered parabolic cylinder. For the plane `z=.5+(x+y)/4` at z=23/32 m, split the coarse radial intervals `{0,.625,1}` m in two. The 23 fine openings map to 13 coarse openings. Two disconnected openings in the outer ring retain distinct face IDs even when they reach the same fragment on one side. The same two grids also work with the host-list and two-host overloads of `build_ml_material_topology`. With `z=.25+x*x/2` and the fine region above z=17/32 m, coarsening that region preserves two disconnected fragments below the wall. They connect through the lower slab in the composite domain.

For an axial end band in two full-turn grids, you can pass the host grids and coverage directly with the same axisymmetric height law. With four coarse sectors, radial edges `{0,.5,1}`, axial edges `{0,.375,1}` m and a twofold refinement of the lower band, `z-.25-.5*r*r` gives 32 coarse–fine openings and 20 active curved wall faces. Moving the middle radial edge to .375 m gives 40 openings and 28 wall faces. You can also refine the inner or outer radial band over the full height. At a radius of .5 m the two materials meet at a height of .375 m. With the same coarse mesh the inner band has 32 coarse–fine openings. Moving the middle axial grid edge to .5 m gives 40 openings.

You can refine a rectangle in both radius and height with the same grid-list call. For example, use coarse radial edges `{0,.25,.75,1}` and axial edges `{0,.25,.5,1}` m. With four sectors, refine the middle radial and axial interval by two in each direction. The paraboloid `z-.25-.5*r*r` gives 40 radial and 40 axial coarse–fine openings. Coarsening just this fine block retains 24 original fragments below the surface and 24 above it. Each opening at the edge of the block retains its actual coarse-level neighbor.

For two or three full-turn grids, select the fine cells along one common radial or axial direction. A selected radial shell spans all heights and angles; a selected axial slab spans all radii and angles. Each level may occupy several disjoint bands within its parent. For example, on the Hall mesh choose 0–17.5, 25–50 and 60–70 mm on ML1, then 25–35 and 60–70 mm on ML2. Each occupied coarse cell is covered by all its immediate children. If every effective ML1 cell is covered by ML2, ML1 still has formal fragments and faces and its active source list is empty. Pass the grids in increasing host level order with one coverage inventory per adjacent pair. A finest level with no effective cells is valid.

On three levels, the direction of refinement may also change once. Select one end band in r or z on ML1 and refine one end of that band along the other axis on ML2. Each active region is one full-turn rectangle in r and z. For example, refine r ≥ 35 mm on the Hall mesh and then z ≤ 25 mm within that region. The same layout works with one material. A change in resolution inside a coarse opening preserves the opening and the finite finer faces covering its two parts.

```cpp
std::vector<CylindricalBinaryGridView> grids{ml0, ml1, ml2};
std::vector<CylindricalMLCoverageView> coverage{cover01, cover12};
auto result = build_ml_material_topology(definition, grids, coverage, options);
if (result) {
    for (const auto& piece : result.value->interface_pieces()) {
        std::cout << piece.sides[0].active.layer.ml << " -> "
                  << piece.sides[1].active.layer.ml << '\n';
    }
}
```

For a two-level call use `grids{ml0, ml1}` and `coverage{cover01}`. Use `level(ml)` to look up a formal layer by its host level number. If two refined bands end at the same radius or height, a physical piece can connect ML0 directly to ML2. Its intermediate record identifies the ML1 source used to establish the connection. The result owns the geometry required for subsequent queries. A vector of `CylindricalGridView` accepts decimal grid edges through the same call.

With two full-turn hosts, the grid-list call accepts a fine block bounded in both radius and height. The block can touch the axis or a physical end. For a single material, refining the central radial and axial intervals of a 3 × 4 × 3 mesh by (2, 2, 2) yields 64 coarse–fine openings. The same call supports certified radial and axial material boundaries. For example, placing a cylindrical material wall on the inner radius of this block gives 16 coarse–fine wall faces, 48 coarse–fine ordinary openings and 8 coarse-level wall faces. Use `interface_pieces()` for coarse–fine faces and the active material-interface index for all 24 wall faces.

On three full-turn grids, each refined level may occupy one rectangle in radius and height within its parent. The grid-list call supports one material and certified radial and axial interfaces, including a cylindrical wall cutting through cell interiors. A finest block in a corner can touch the coarse level on two faces. Read `intermediate_sources(i)` to find the middle-level face behind each such opening. It remains available when the finest block covers the whole middle block.

An axisymmetric height surface can cross the same three-level rectangular layout. For the paraboloid `z-.25-.5*r*r`, let ML1 refine [0,.5] × [0,.375] m in radius and height, and let ML2 refine [.25,.5] × [.1875,.375] m. With four coarse sectors and twofold refinement, there are 16 ML0–ML1 openings, 64 ML0–ML2 openings and 64 ML1–ML2 openings. Each ML0–ML2 opening has one oriented ML1 source. Use IDs from the matching coverage layout when reading formal fragments.

Use `active_sources(ml)` to read the owned, read-only original geometry on a host level. A band is ordered along its axis. Single-material windows around a rectangular block are ordered by radius, then by height. For an orthogonal material block the coarse source can contain only the active coarse cells. Its original faces and both material sides are accessible by ID. A known level with no active cells returns an empty list. For repeated particle or boundary queries, build a material-interface index once for this geometry. The material pair can be supplied in either order. Add a surface tag such as `"outlet"` when the input declares it.

```cpp
// Include <algoplasma/geometry/active_material_interface_index.hpp>.
using algoplasma::geometry::MaterialId;
auto originals = hierarchy.active_sources(ml);
if (originals) std::cout << originals.value->size() << " active original windows\n";
auto walls = build_active_material_interface_index(hierarchy, options.budget);
if (walls) {
    const auto& index = *walls.value;
    for (auto row : index.select(MaterialId{"plasma"}, MaterialId{"wall"}, "outlet")) {
        const auto& face = index.faces()[row];
        std::cout << face.sides[0].active.layer.ml << " -> "
                  << face.sides[1].active.layer.ml << '\n';
    }
}
```

A finest band may also end where the middle and coarse active regions meet. The physical piece then connects ML0 directly to ML2. To trace a **formal** coarse face one level down, use `immediate_face_sources(face_row)`. A single coarse opening can have several contributions. Each gives the actual row in `source()->faces()`, its bounded overlap and the sign converting the fine face reference normal to the coarse reference normal. Direct original faces return an empty list. The geometry is a `GeometricFaceRef` for an existing finite support or an ordered polygon of exact physical points for a Cartesian overlap. Retain the immediately finer level if you keep its row numbers. A returned bounded geometry can be kept separately. After changing the host coverage, obtain new row numbers and geometry handles from the rebuilt hierarchy.

```cpp
auto parts = coarse.immediate_face_sources(face_row);
if (parts) {
    for (const auto& part : *parts.value) {
        std::cout << "ML " << coarse.source()->layer().ml << ", face " << part.face_row
                  << ", sign " << part.source_to_face_sign << '\n';
    }
}
```

On an **active cross-level patch**, `hierarchy.interface_pieces()[i].sides` identifies the two fragments used for computation. Call `hierarchy.intermediate_sources(i)` to follow that bounded patch through covered layers. Adjacent levels return an empty list. A direct ML0-to-ML2 patch returns its inherited ML1 fragment and the paired face incidences on the original geometry. Cartesian hierarchies use the same query for each intervening level.

For a longer full-turn hierarchy, choose a common radial or axial direction. Each fine region occupies one complete band extending to an end of its parent's effective region. Refinement boundaries can coincide or lie at different positions along that axis. For example, three consecutive rings may use ML0, ML1 and ML4. The first contact has no intermediate source. The second returns ML2 and ML3 in order. Each patch has two active ends and carries one face flux.

For an axisymmetric cylindrical material boundary, the definition-and-hosts call also accepts a certified radial quadratic such as `r*r-.390625` or `x*x+y*y-.390625`. Both have radius 5/8 m. An original-gradient query returns the derivative of the supplied expression, so its radial component on this surface is 5/4. An interior positive cut radius currently needs an exact rational representation.

### Coarsen a cylindrical layer for Poisson

For a published four-sector snapshot, the solver can supply two sectors at MG1 with the same radial and axial edges. This example sets the budget for original-expression evaluations to zero.

```cpp
MGCoarseningOptions step{{1, 2, 1}, "mg-1", options.budget, {}};
step.budget.maximum_evaluations = 0;
CylindricalGridView target{"poisson", "mesh-mg1", {0, 1}, r_edges, z_edges,
                           FullTurnUniformSectors{2}};
auto base = make_mg_base(snapshot, step.budget);
if (base) {
    auto mg1 = coarsen_material_topology(*base.value, target, step);
}
```

The next call takes the preceding level. At one full-turn sector, each periodic opening retains its two opposite outward incidences on the same fragment. Radial and axial coarsening also accept exact integer nesting on nonuniform edges, including edges supplied as native floating-point arrays. [Hierarchy API](include/algoplasma/geometry/hierarchy_topology.hpp)

## Choose a runnable example

Run [the one-cell C++ example](../../examples/M02_multimaterial_eb_geometry/material_topology_getting_started.cpp) from the repository root after configuring the build. Both commands use the same material rules.

```bash
cmake --build .build-m02 --target material_topology_getting_started --parallel 2
.build-m02/material_topology_getting_started
.build-m02/material_topology_getting_started double-cap
```

The default uses a compact graph for one octant of a sphere. The plasma and wall touch 4 and 7 faces respectively. Their shared EB counts once among 10 faces and twice among 11 incidences. `double-cap` uses the full snapshot to expose an exponential surface crossing both z caps (11 faces, 12 incidences).

### Hall levels and four-material figures

The [Hall example](../../examples/M02_multimaterial_eb_geometry/topology_gallery/hall_levels.cpp) passes the original level set and three full-turn grids to M02. At the 25 mm outlet, ML0 meets ML2 across 32 wall caps and 16 plasma openings. A subsequent MG step coarsens the whole domain into one cell with one plasma fragment and separate inner and outer wall fragments. The [four-material example](../../examples/M02_multimaterial_eb_geometry/topology_gallery/four_materials.cpp) cuts two Cartesian cells with a plane and a curved sheet. Two of its five shared openings lead from separate material B fragments in the left cell to the same fragment in the right cell.

From the repository root, use the configured M02 build and a Python environment with NumPy and Matplotlib. The viewer writes six figures and three C++ exports to the chosen output directory. The Cartesian Hall image covers the original square cross-section. The three-level example covers a cylinder of radius 70 mm. The four-material cross-section uses 65 lines sampled by M02.

```bash
cmake -S M_Boundary/M02_multimaterial_eb_geometry -B .build-m02
cmake --build .build-m02 --parallel 2 --target hall_channel_case hall_levels_example four_materials_example
python examples/M02_multimaterial_eb_geometry/topology_gallery/plot.py .build-m02 ../algoplasma-figures
```

### Hall thruster channel

The [C++ example](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_channel_case.cpp) builds material topology for a Cartesian box spanning −70 to 70 mm in x and y and 0 to 70 mm in z. With `r = sqrt(x*x + y*y)`, the level set is

```text
f = (max(abs(z/c), abs(r/b)) - 1)
  * (-max(abs(z/c), abs((r-R)/(R-a))) + 1)
```

The [shared level set](../../examples/M02_multimaterial_eb_geometry/hall_channel/hall_geometry.hpp) uses metres. In mm, `a = 50`, `b = 35`, `c = 25` and `R = 75`. The outer wall is centred at radius `R` and spans `a` to `2R − a = 100 mm`. This covers all four corners of the square mesh, at `70√2 ≈ 98.995 mm`.

Negative values denote plasma, positive values denote wall, and zero defines the EB. Below the outlet, plasma occupies only the annulus `35 < r < 50 mm` within this box. Above the outlet, the entire section is plasma.

The same checked XYZ expression also works on a cylindrical mesh of radius and height 70 mm. For four angular sectors, the following call builds 12 fragments and eight EB faces. Following the ordinary openings gives one plasma component and two separate wall components. To place the host mesh on the walls and outlet, use radial edges `{"0",".035",".050",".070"}` and axial edges `{"0",".025",".070"}`. That layout has 24 fragments and 16 EB faces.

```cpp
const std::vector<std::string> r_edges{"0", ".070"}, z_edges{"0", ".070"};
CylindricalGridView grid{"channel", "mesh-1", {}, r_edges, z_edges, FullTurnUniformSectors{4}};
options.budget.maximum_nodes = 8192;
options.budget.maximum_records = 131072;
options.budget.maximum_comparisons = 8192;
auto built = build_material_topology(definition, grid, options);
```

With the M02 build dependencies, NumPy and Matplotlib installed, run from the repository root. The first three arguments set the mesh dimensions. An optional zero-based cell index selects a cut cell. Mesh edges use SI decimals. Repeating coordinates are rounded to the nearest multiple of 10⁻¹⁸ m.

```bash
bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh 4 4 4
bash examples/M02_multimaterial_eb_geometry/hall_channel/run.sh 4 4 4 3 3 0
```

The first run publishes the full 4³ graph with 96 fragments, 188 ordinary openings and 32 EB faces. The graph panel places fragments by cell index and offsets nodes that share a cell. Each line represents a two-sided face returned by C++. The material sections use 100 sampling columns. The second run shows a bottom corner cell whose minimum radius is about 49.50 mm. A sliver of channel plasma shares one EB face with the wall. On an 8³ mesh the bottom corner cells lie entirely in the outer wall.

The example also publishes the full 2³ and 8³ graphs. A single cell spanning this entire channel currently reports an unresolved face with multiple boundary loops. The [runner](../../examples/M02_multimaterial_eb_geometry/hall_channel/run.sh) writes JSON and PNG under `hall_channel_results/` in the calling directory, grouped by mesh and selected cell. Set `ALGOPLASMA_EB_OUTPUT_DIR` to choose another output root. [Python renderer](../../examples/M02_multimaterial_eb_geometry/hall_channel/plot.py)

## Schema v2 input

`read_json_file` or `parse_json` returns a `Result<Input>`. Pass its value to `check` after checking for success. C++ callers can also populate `Input` directly. This example declares the source and materials for the double-cap test. The grid and analysis budget are supplied separately in the topology request.

```json
{
  "schema_version": 2,
  "coordinates": {"kind": "xyz", "length_unit": "m", "angle_unit": "rad"},
  "functions": [{"id": "f", "expression": "z+exp(x*x+y*y)-5/4"}],
  "materials": ["plasma", "wall"],
  "rules": [
    {"region": "inside", "material": "plasma", "expression": "f < 0"},
    {"region": "outside", "material": "wall", "expression": "f > 0"}
  ]
}
```

Use SI coordinate values in metres and radians. Use `r_phi_z` with variables `r, phi, z` and `r >= 0`. Existing `r_theta_z` inputs retain their original `theta` coordinate and any user-defined symbol named `phi`. Cylindrical derivatives are partials in the input coordinates. Express any length scales in SI and make the arguments of functions such as `exp` dimensionless when modeling a dimensional system. The test formula uses numerical coordinates measured in metres.

Expressions support `+ - * / ^`, parentheses, named parameters and functions, and `sin cos tan exp log sqrt abs min max pow`. Parameter values are decimal strings. Material rules combine strict sign tests with `and`, `or` and `not`. Zero is separate from the two strict signs, and overlapping rules have no first-match priority. [Complete expression syntax and domain rules](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/implicit-input.md)

## Read a graph

The two-argument full builder `build_material_topology(definition, request)` returns `Result<ImplicitTopologyOutcome>`. Check both the result and `outcome.snapshot`. If evidence is insufficient or a budget is exhausted, the outcome preserves failure diagnostics and omits the snapshot. A valid expression and the signs at the cell corners alone are insufficient to certify topology.

For a published cylindrical graph, separate threads may query point membership, source values and normals using their own query budgets. A single worker builds the graph.

In a published snapshot, use `cells()`, `fragments()`, `faces()`, `features()` and `incidences()` to traverse the geometry. `reference_normals` takes a face ID and an `ExactPhysicalPoint`. `outward_normals` takes an incidence ID so it can apply the correct side sign `sigma`. An ordinary grid face has the positive coordinate-axis reference normal. At a regular EB point the original source normal points from `f < 0` to `f > 0`. When needed, the recorded orientation `tau` maps it to the face reference direction, and `sigma` maps that direction outward from the incident fragment. A crease can have several incident directions. [Topology API](include/algoplasma/geometry/implicit_topology.hpp) · [Finite support and normal queries](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/finite-geometry.md)

## Build and test independently

Use a C++17 toolchain, CMake 3.20 or later, CGAL 5.6 with Core, Boost, GMP/GMPXX, MPFR, nlohmann JSON 3.11 or later, and IBEX 2.9.1 with GAOL as in the reference build. CMake verifies the audited CGAL 5.6 headers. The reference build used GCC 13.3, CMake 3.28.3, Ubuntu CGAL package `5.6-1build3`, Boost 1.83, GMP 6.3, MPFR 4.2.1 and nlohmann JSON 3.11.3. [Dependency and license notices](notices/THIRD_PARTY_NOTICES.md)

Run the following script from the repository root to test the two double-cap cases and the public examples. The script uses `python3` (standard library only) to check the Hall output. For nonstandard installations, set `GEOMETRY_DEPS` and `IBEX_PREFIX` to the native dependency and IBEX installation prefixes. The reference IBEX build used `-DINTERVAL_LIB=gaol -DLP_LIB=none`.

```bash
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh
# If dependencies are installed in separate prefixes:
bash tests/014_boundary/M02_multimaterial_eb_geometry/run.sh "-DCMAKE_PREFIX_PATH=$GEOMETRY_DEPS;$IBEX_PREFIX"
```

The runner uses `.build-m02` at the repository root, compiles with up to two jobs, runs the two double-cap checks serially and validates the Hall export. The **21 default regressions** cover both input schemas, compact connectivity, full snapshots, face directions, grid transfers, cylindrical coordinates and failure handling. CTest accounts for four-worker cases through `PROCESSORS`. Use up to four CPUs for the full run.

```bash
cmake --build .build-m02 --config Release --parallel 2
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1 NUMEXPR_NUM_THREADS=1
ctest --test-dir .build-m02 -C Release --parallel 4 --output-on-failure --no-tests=error
```

For pre-merge validation, add **33 extended regressions** for exact predicates, near roots, contacts, budget and thread controls, and deeper ML/MG cases. Configure with `cmake -S M_Boundary/M02_multimaterial_eb_geometry -B .build-m02 -DALGOPLASMA_EB_EXTENDED_TESTS=ON` and repeat the build and CTest commands to run all 54. Restore `OFF` for the default suite.

[C++ interface walkthroughs](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/examples.rst) · [Independent case and expected output](../../tests/014_boundary/M02_multimaterial_eb_geometry/README.md) · [Affine v1 guide](../../docs/source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/affine-v1.md)

Find the public API in `include/algoplasma/geometry/`. The [source list](cmake/GeometrySources.cmake) groups implementation files by responsibility. The [regression list](../../tests/014_boundary/M02_multimaterial_eb_geometry/Regression.cmake) gives each CTest name, executable and arguments. The [test targets](../../tests/014_boundary/M02_multimaterial_eb_geometry/Targets.cmake) specify their build dependencies.

M02 is distributed under [GPL-3.0-only](LICENSE). See the [third-party notices](notices/THIRD_PARTY_NOTICES.md) for dependency attribution. [File history](notices/FILE_HISTORY.md) records contributions to strict JSON and files with fixed contents.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-11-29 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 16:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 19:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 22:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 23:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 20:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 20:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 23:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 23:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 00:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 00:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 00:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 01:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 11:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 11:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 12:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 12:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 12:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 13:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 13:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 13:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 14:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 14:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-03 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 16:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 17:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 17:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 18:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 18:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 19:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 20:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
-->
2026-12-04 21:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 21:48 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 22:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 22:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-04 22:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-04 23:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-04 23:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-04 23:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 00:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 15:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 15:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 15:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 15:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 16:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 16:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 17:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 19:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-05 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-06 15:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

2026-12-06 16:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

<!-- 2026-12-06 16:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-06 17:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-06 17:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-07 12:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-07 12:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-11 17:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-11 18:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-11 18:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 12:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 12:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 12:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

2026-12-13 13:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

<!-- 2026-12-13 13:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 14:04 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 14:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 14:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 14:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 15:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 15:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 15:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 15:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 16:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-13 16:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-17 11:17 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 14:00 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-17 16:00 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 16:37 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 17:27 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 17:29 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 17:45 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
<!-- 2026-12-17 18:14 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-20 14:38 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->

<!-- 2026-12-20 17:41 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
