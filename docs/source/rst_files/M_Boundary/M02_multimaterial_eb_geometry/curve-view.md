# Complete owning curve views

<!-- SPDX-License-Identifier: GPL-3.0-only -->

Include `algoplasma/geometry/curve_view.hpp` together with the header exposing
the original feature. Call `FeatureGeometryRef::curve_view(budget)`,
`FiniteFeatureRef::curve_view(budget)`, or `BoundaryCurveRef::curve_view(budget)`.
The explicit factory charges complete-chain discovery and source mapping once.
Retain the returned `CurveView` for repeated queries of fixed geometry.

`Complete` guarantees the entire curve is covered exactly once by the traversal.
`Unavailable` identifies an object without curve capability, such as a point.
`Unresolved` identifies an unproved or stopped construction. Neither latter
state exposes a partial chart chain as a complete curve. Read the diagnostics
and construction consumption separately from query results.

Discover every chart with `chart_count()` and `chart(i)`. A chart reports the
actual source coordinate convention, a physical parameter axis, and direction
`+1` or `-1` relative to the complete traversal. Parameter values have that
coordinate's units; an affine segment's internal `[0,1]` parameter is converted
exactly and is not presented as a physical coordinate. Direction does not
replace a source gradient or a fragment's outward normal.

Each ascending domain contains two owning `CurveEndpointView` handles. An
optional `rational_parameter()` is an exact value, never an approximation to an
irrational limit. Use `locate()` or `locate_end()` to locate the actual endpoint
support directly. The underlying preparation, grid carrier or original chart
type is not a public prerequisite for an endpoint.

The common query-token guarantee is a finite decimal, including exponent
notation. PWA and ordered adapters additionally accept bounded canonical
rationals. Legacy queries retain their original finite-decimal input gate and
reject unsupported encodings; no rational is silently rounded or classified
as Outside because its encoding is unavailable. Exact domain endpoints should
be located directly, irrespective of whether a rational token is available.

`CurveChartLocation::membership` distinguishes local Interior/LowerLimit/
UpperLimit/Outside. `CurveView::query(chart,...)` and `locate_chart_end(chart,...)`
add complete-curve membership. An artificial chart seam is Interior to the
whole curve. Open curves have two formal end occurrences; these can be at the
same geometric point. Closed curves have none. Membership evidence survives a
positioning failure; inspect `target_reached` independently. When a position is
present, `exact_bounds` contains reliable rational bounds on all three physical
coordinates. The binary64 enclosure does not represent arbitrary precision.

The legacy branch preserves its actual complete chart order and provenance.
PWA and assembled branches verify a connected chain of the original exact
segments. Ordered branches use the already-proved common feature identity,
source and physical carrier; they preserve every original donor domain while
traversing overlapping coverage once. A new chart's `backing_piece_count()`
counts its retained original coverage, not extra curve visits. No Snapshot,
mutable analysis ledger or thread state is stored by the view.

Curve, chart and endpoint handles can each survive destruction of all parent
handles. `same_owner` refers to one view instance; separate factory calls need
not share an instance. A whole-curve query rejects another view's chart even
when its local ordinal happens to agree. New chart and backing indices are
local to the new view; legacy APIs retain their original index domains.

Use the [public curve view interface](../../../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/curve_view.hpp) to traverse a complete curve. A chart boundary alone does not identify a physical corner.

Current adapters cover actual legacy complete curves, PWA features, assembled
features, and ordered root features. A finite boundary occurrence that does not
yet expose a complete feature retains that honest limitation. This view does
not construct fiber-clipped topology, general space intersections, RZ–theta or
ML/MG geometry, and does not alter existing formal graph identities.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
