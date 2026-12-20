# M02 Geometry — affine G.I / G.B / G.T

<!-- SPDX-License-Identifier: GPL-3.0-only -->

This independent C++17 library implements the first affine G.I/G.B/G.T geometry slice. It accepts strict JSON or a `DefinitionInput`, validates both through the same gate, prepares owned exact data, and builds two-dimensional topology and integration-only local subdivisions. Moments, field operators and a Poisson solver remain outside the implemented scope.

## Build and run

Follow the [shared build instructions and sample commands](examples.rst) for both schemas. The examples below use `.build-m02` as the build directory. For original-expression Cartesian3 geometry, see the [v2 input reference](implicit-input.md). The remaining sections describe the affine v1 interface.

## Input contract

After configuring M02 with testing enabled, run the input and topology checks.

```bash
cmake --build .build-m02 --target geometry_tests topology_tests --parallel 2
ctest --test-dir .build-m02 --no-tests=error --output-on-failure -R '^(geometry_input|topology_connectivity)$'
```

In [normal.json](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/normal.json), `psi=x-1/3` divides the unit square into fluid and solid fragments. Six exterior segments and one interface give seven faces and eight incidences.

See [input and metric checks](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/geometry_tests.cpp) for file validation and corner normals, and [topology checks](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/topology_tests.cpp) for the three-material partition, face orientations and component queries.

**Affine v1 input.** JSON and programmatic `DefinitionInput` both accept only an `affine/min/max/neg` source DAG. An affine source is `a.q+b`; composite operations refer to source IDs. There is no parser for strings such as `"max(x,y)"`, general C++ callback, `x*x`, circle/sphere, `sin`, or CAD input. Users do not provide polygon vertices: piecewise linear 2D zero sets are a limitation of this first affine backend.

**Dependencies:** CGAL EPECK and segment arrangements are required for exact intersections, partitioning and supports. Boost computes components only after AlgoPlasma proves the connections valid; the JSON library parses input, and GMP/MPFR support exact arithmetic. AlgoPlasma owns material/scope semantics, valid channels, entity identities, orientation and parent mappings. Ordinary `topology.hpp` does not expose CGAL types, but the explicit exact/support adapters still depend on CGAL; arbitrary backend replacement is not implemented. The v2 interface accepts continuous expressions and publishes qualified original curved geometry. The bilingual Sphinx M02 page explains the distinction and references.

[schema-v1.json](../../../../../M_Boundary/M02_multimaterial_eb_geometry/schemas/schema-v1.json) describes the JSON shape. The C++ parser also rejects duplicate object keys before they can be overwritten, unknown fields and wrong types. `parse_json()` parses structure; `normalize_validate()` checks semantics and units; `prepare()` builds the exact context. `load_geometry_file()` and `prepare_geometry()` compose those stages. A failed `Result<T>` has no value and contains code/message/location diagnostics. Allocation failures and unexpected system/backend exceptions retain normal C++ exception behavior.

| Declaration | Meaning |
| --- | --- |
| `Cartesian2` | Coordinates `(x,y)`, with physical vectors embedded in Cartesian 3-space |
| `Cartesian3` | Coordinates `(x,y,z)`; affine evaluation/classification/ranges only, no 3D topology |
| `CylindricalRZ` | Axisymmetric source coordinates `(r,z)`, `r>=0`, with an explicitly declared actual angular domain |
| `length_unit` | `m`, `cm`, or `mm`; query coordinates are always SI metres |
| RZ `angle_unit` | `rad` or `deg`; physical API theta arguments and getters use radians |
| RZ `angular_domain` | Explicit `full_circle` and `theta_start`; `theta_width` is required only when `full_circle=false` |

For full-circle RZ input omit `theta_width`; the physical width is `2*pi`. A sector width must be positive, no wider than a revolution, finite and representably positive as a double after angle conversion. A missing angular declaration never implies a full revolution. The geometry is axisymmetric even when the metric domain is a sector: this does not provide theta-varying sources or sector topology with theta side faces.

An affine declaration is `psi(q)=a.q+b`: coefficients `a` are dimensionless and `b` has the declared length unit. Normalization converts `b` exactly to metres and keeps `a` unchanged. The checked definition retains both the normalized declaration and the original strings/units via `declared_input()`. Negative/positive partition children use the sign of this normalized expression. A nonzero constant affine source may classify and supply a range but has no regular line/normal support. An all-zero affine source is rejected. A uniform material may use no sources and a single root leaf.

All geometry numbers are strings: integer, decimal, scientific notation or `integer/integer`. Conversion never passes through double. NaN/Inf, whitespace and malformed values fail. Budgets are 8192 input characters, 4096 decimal mantissa digits, exponent magnitude <=4096, and at most 4096 digits each in the canonical numerator and denominator (canonical total <=8192). The canonical result is checked after unit conversion too. Thus `1e4095` roundtrips; `1e4096` and a unit conversion that exceeds the canonical budget return `EXACT_NUMBER`. Arbitrary computed `Exact` results may be larger; `exact_string()` does not make them valid input automatically.

Source declarations form an acyclic DAG of `affine`, `min`, `max`, and unary `neg`. `min/max` require at least two operands; point-value ties retain every candidate affine source with its effective sign orientation. Up to 1024 sources, 4096 partition nodes, DAG/tree depth 256 and JSON nesting 256 are supported. A partition is a reachable complete binary tree: a leaf names a region, and each split-use names a source and both child IDs. IDs are nonempty strings, separated by C++ types; characters such as `|` are legal and are not treated as separators. Each region names a declared material. Selectors attach a SurfaceTag to a split-use and optional negative/positive region/material pairs. Undeclared, out-of-scope or conflicting selections fail explicitly.

## Query semantics and physical coordinates

`evaluate()` returns an exact sign and point-value active affine candidates. `classify()` traverses only applicable scoped uses. It returns candidate regions, their root-to-leaf split-use paths and active zero evidence. At a zero set these are candidates, not a proof that all candidate regions have nonempty adjacent neighborhoods. Same-material alternatives return that material with `UniformMaterialOnZeroSet`; auxiliary cuts do not make holes.

`normal()` requires a point exactly on the chosen source zero set and returns unit Cartesian normals of its point-value candidate branches, oriented by each branch's effective sign. Negation reverses orientation; min/max corners retain separate normals. These candidates are not certified exposed face normals. No averaging takes place. For RZ a nonzero radial derivative requires the actual theta position, even if the radial component would underflow when represented as double. At `r=0` a radial normal is explicitly indeterminate. A purely axial direction does not need theta.

`physical_point()` maps `(r,z,theta)` to `(r*cos(theta),r*sin(theta),z)`. RZ `physical_gradient()` accepts derivatives in order `(df/dr,df/dtheta,df/dz)` and uses the physical azimuthal derivative `(df/dtheta)/r`. At the axis only a purely axial gradient is accepted; other limits need an explicit future regular-limit interface. Finite inputs/outputs and correct dimensions are required. These routines do not restrict query theta to the declared domain; callers select actual locations within their physical domain.

`grid_face_normal()` returns ordinary coordinate-positive directions. In RZ these are `e_r`, `e_theta`, `e_z`; radial/azimuthal directions need actual theta at `r>0` and are indeterminate at the axis. `metric(radius_si)` requires an explicit radius, including when it is zero. RZ pointwise factors are volume `r`, radial face `r`, theta face `1`, axial face `r`; Cartesian factors are one. These are coordinate densities, not integrated fragment moments. The actual angular domain participates in physical integration: a shell has volume `delta_theta*(r1*r1-r0*r0)/2*delta_z`. There is no per-radian mode.

## Exact topology handoff and ownership

`PreparedGeometry` owns its checked definition and backend state independently of caller/JSON storage. A copy shares backend objects. **Only sequential read reuse is promised.** CGAL exact numbers can contain lazy state, so const access is not a thread-safety guarantee. Create `independent_context()` sequentially for each worker, then let each worker construct and own its exact query operands. Do not share borrowed supports, exact points or lazy intermediate values between workers. The G.B query tests and `geometry_benchmark` use one thread. G.T separately tests construction with independent 1/2/4 workers; this does not certify concurrent access to a shared exact context.

`ExactAccess::affine_supports()` borrows exact SI supports while the owning prepared handle survives. `classify(g, Point2)` uses exact coordinates directly and provides the same material/path/evidence as the string API. `affine_range()` computes exact affine extrema on a closed box. `intersect_line_box()` returns empty, point or segment for a nonconstant affine line and a nondegenerate closed 2D box, preserving its source ID and exact lexicographically sorted endpoints. These are supporting primitives; G.T must still build fragments/connectivity and prove adjacency.

After G.T has proved a face's two region/material sides and supporting affine sources, call the common `resolve_interface()` with two `InterfaceSideEvidence` values. Each contains its `RegionSide` and an exact `interior_point` q of the actual adjacent convex fragment. G.T proves adjacency to the face point p, so `p+t(q-p)` remains in that side for sufficiently small positive t. G.B checks unique strict classification with no visited zero split, side agreement, compatibility with p's closure paths, and the local ray signs along each actual path. Only the common split where those paths first diverge participates. A strict point alone cannot prove convex-fragment adjacency; that remains G.T's responsibility. Bad strict/closure witnesses fail `SIDE_INTERIOR` or `SIDE_SCOPE`; incompatible local ray signs return `Unresolved`.

G.B evaluates each affine leaf on that ray as the exact pair `(value at p, derivative toward q)`. `min/max` compare these pairs lexicographically; `neg` flips both entries and branch orientation; only identical pairs keep all ties. For a finite affine DAG this is its exact activity for all sufficiently small positive t, without choosing an epsilon. The union of both sides' final branches is filtered by the supplied zero supports and by exact negative-to-positive direction on both rays. Thus `min(x,max(x,-x))` and `min(x,max(x,2x))` publish only x, while `min(x,2x)` retains both actual one-sided sources. Proportional sources and genuine tied corner branches are preserved. The existing point-value `evaluate()/normal()` candidates remain conservative: a tie at p alone is not an effective face branch. These two witness rays do not enumerate all directions at an arbitrary singular point. SurfaceTag selection remains in the same G.B interpreter.

It returns the negative/positive explanation and `first_is_negative`; the caller need not reread the partition or duplicate selector logic. Same-material sides return `OrdinarySameMaterial`; lack of sufficient scoped evidence returns `Unresolved`; conflicting matching tags fail. Reusing one RegionTag in different leaves is legal. The older `RegionSide` overload is a conservative compatibility entry: it requires exactly one candidate path per side and one distinct active point branch at the first divergent split. A single branch proves local affine activity by continuity of the finite DAG; multiple point candidates or ambiguous paths return `Unresolved`. Topology should use actual interior witnesses so an empty coincident branch cannot introduce a selector or hide a valid interface. Merely enumerating zero-set candidates is insufficient to establish those sides.

Use the prepared geometry for exact queries. The following snippet assumes the repository root as the working directory.

```cpp
auto loaded = load_geometry_file("tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/normal.json");
if (!loaded) { /* inspect loaded.diagnostics */ return; }
auto& g = *loaded.value;
auto one_third = exact_number("1/3");
if (!one_third) return;
Point2 p(*one_third.value, 0); // no double conversion
auto evidence = ExactAccess::classify(g, p);
// For this analytically known x=1/3 plane, G.T supplies its proved sides:
auto face = ExactAccess::resolve_interface(g, p, {SourceId{"wall"}},
    InterfaceSideEvidence{RegionSide{{"A"},{"fluid"}}, Point2(0,0)},
    InterfaceSideEvidence{RegionSide{{"B"},{"solid"}}, Point2(1,0)});
```

Capabilities distinguish Cartesian2 support and full-revolution RZ support from actual topology construction. Sector metrics are supported, while the first topology slice accepts only an explicitly full-revolution RZ graph. General curves, callbacks, CAD, theta-varying geometry and Cartesian3 topology are not implemented.

## Validation and license

The default tests cover both input paths, metric factors, corner normals, separated apertures and local subdivision. The extended suite adds a thread-order check.

New component code is **GPL-3.0-only**; see [LICENSE](../../../../../M_Boundary/M02_multimaterial_eb_geometry/LICENSE) and {download}`THIRD_PARTY_NOTICES.md <../../../../../M_Boundary/M02_multimaterial_eb_geometry/notices/THIRD_PARTY_NOTICES.md>`. The repository root license is unchanged. A wider repository license unification remains outside this component.

## G.T exact topology and local subdivision

`topology.hpp` adds `build_topology(PreparedGeometry, BuildRequest)` and immutable `TopologySnapshot` views. `Grid2` supplies strictly increasing exact SI edge strings and an explicit grid version. The builder accepts a complete, nonperiodic Cartesian2 grid or an explicitly full-revolution RZ grid, with formal layer identity ML0/MG0. Periodic grids, halo/partial coverage, sector RZ graphs without theta faces, Cartesian3 topology, membranes and other formal layers fail with diagnostics. This implementation does not provide Moments, WLS, field equations or ML/MG runtime.

The backend inserts the box and every intersecting affine primitive into a CGAL EPECK segment arrangement. Each bounded region is verified convex; the equal positive-weight mean of all corner vertices is proved strictly inside every edge. All affine signs are fixed in that region, and the shared G.B classifier supplies its material/region. Only positive-length common edges with opposite open neighborhoods establish same-material channels; Boost connected components organize those proved channels within each cell. An exact polygon determinant coverage check is an internal partition invariant, not a published moment or an integration service.

Shared grid supports are reconciled before publication. `FaceRecord` owns two ordered side slots; `IncidenceRecord` and fragment access indices are derived from them. Independent openings remain separate faces. Compatible physical corner segments may form one logical face with several `FaceSupport2` pieces and distinct effective normals. Face merging requires matching role, tags, ordered sides and sigma, plus regular continuation in the complete arrangement. Branch contacts and third-material meetings remain vertex features. A material interface on a grid face is registered once. Ordinary faces use coordinate-positive direction; material interfaces use the common G.B evidence overload with both adjacent convex interior points. No selector or partition-tree interpretation is duplicated in G.T. In RZ, r=0 is an axis feature rather than a finite ordinary/exterior face.

Entity records contain IDs, materials, region origins and incidence/support indices. Exact polygons, proven interior points, segments, effective branch directions and feature positions live separately behind the opt-in `topology_support.hpp` adapter. They survive for the lifetime of the snapshot. Exact support access is sequential; graph IDs and associations are immutable. Parallel construction creates each worker's `independent_context()` before dispatch, and each worker reconstructs its grid numbers/boxes from immutable input strings. No lazy Exact operands are shared among workers. IDs and semantic serialization exclude thread completion order. The caller controls CPU allocation through `BuildRequest::threads`; this library does not allocate MPI/GPU work.

`material_components(view, material, std::nullopt)` requests global connectivity in the available view. An engaged cell vector restricts every path to those cells; an explicit empty `std::vector<std::size_t>{}` returns zero components. A cell outside the view reports `NEED_SOURCE_DATA`.

`subdivide(formal, cell, SubdivisionRequest)` and `subdivide(local, block, SubdivisionRequest)` return independent `LocalDecomposition` objects for integration support. Ratios are positive integers, with at least one refined direction; recursive paths and formal roots remain explicit. The service restricts complete parent convex supports with a fresh arrangement, verifies convex containment, independently proves child channels, and only then checks unique parent/root membership. Reaggregation through artificial channels must recover the parent partition. Local shell faces inherit existing parent faces: their other side references an existing entity or the true physical exterior. Artificial seams have no invented formal FaceId. Every physical support piece has parent/root face and support references plus direction conversions. Ancestor artificial seams retain their provenance. A local block edge is never treated as a new physical domain boundary. Formal snapshots remain unchanged on success or failure.

With `ALGOPLASMA_EB_EXTENDED_TESTS=ON`, `topology_threads` compares forward and reverse task order at 1, 2 and 4 workers.

```bash
ctest --test-dir .build-m02 -j4 --no-tests=error --output-on-failure -R '^topology_threads$'
```

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
