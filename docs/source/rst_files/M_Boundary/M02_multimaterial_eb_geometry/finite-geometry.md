# Unified finite-face geometry views

<!-- SPDX-License-Identifier: GPL-3.0-only -->

`GeometricFaceRef::finite_support()` returns a constant-size owning view of the
complete original face. `query(ExactPhysicalPoint, budget)` keeps exact rational
coordinates. It does not query the first piece, infinite carrier or scope box.
This interface adapts the existing five geometry kinds; it does not add the later
ordered multi-source nonlinear material builder.

```cpp
auto support = face.geometry.finite_support();
auto hit = support.query(exact_point, budget);
// Check the outer Result, state and optional location before reading hits.
auto direction = snapshot.finite_direction(face.id);
// Check Result, then keep this owning direction independently of the Snapshot.
auto normals = direction.value->reference_normals(exact_point, normal_request);
```

The [finite-geometry tests](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/test_finite_geometry.cpp) check the exact point `(1/3,0,1/9)` in metres on the parabolic cylinder `z=x*x`, including the original source value. Run `finite_geometry_exact` in the extended suite.

## Existing backends

| Kind | Finite membership and sources | Boundary provenance |
| --- | --- | --- |
| GridPatch | Actual rectangle and selected original area | Partial: original area-boundary refs, not invented physical cycles/atoms |
| WholeZero | Actual finite rectangle, original source/FaceAnalysis | Partial: original rectangle boundary |
| CellRoot | Original source zero and actual projection trim | Partial: original projection boundary and complete root handle |
| Piecewise | Complete existing PWA logical face, all pieces/facts | Complete existing ordered cycles, slit banks, isolated and internal features |
| Shared | Complete selected real shared group and paired facts | Complete existing shared occurrences and donor provenance |

Partial counts describe only exposed inventory. Empty physical cycles under
Partial do not mean that the face has no boundary. The original owning reference
remains available. No opaque derived joint point is identified by equal printed
coordinates or overlapping boxes. A future general provenance backend can extend
private storage without changing the unified result's owner/index domains.

`piece_count()/piece(i)` and `source_count()/source(i)` preserve actual table order
and fact multiplicity. Repeated SourceId values are legal. The index of a generic
view is its local view position, not an original C4 ordinal. Optional old fact,
piece and occurrence accessors retain their actual original owner and index.
`FiniteFeatureRef` is the common internal-feature view; its current private branch
wraps the original PWA feature and offers that optional downcast.

## Membership, source evaluation and normals

Complete Outside/Interior/Boundary, Unresolved and Stopped are distinct. Outside
keeps the owning support. Stopped has no partial successful hit or normal list.
The original root trim and finite grid rectangle always apply. A PWA internal
crease or artificial seam is not the logical face's physical boundary.

The new exact-point adapter evaluates supported rational operations on the
already checked original expression DAG and retains operand-domain checks.
It does not parse a replacement expression or rebuild an arrangement. When an
old area query only accepts decimal coordinates, an exact terminating decimal
is used; a non-terminating rational is never rounded. Cached complete-rectangle
selection evidence or an existing exact area backend can certify such points.
For a complete ordinary area, an exact opposite source sign proves Outside;
a matching strict sign identifies the region only when its actual complete
owner has one region of that sign. A whole-parameter strictly monotone zero
graph can likewise certify closure membership. Ambiguous components remain
unresolved; no representative point labels a complete region.
An unsupported remaining case reports Unresolved. An interval source evaluation
uses an outward box containing the exact point, never treats its midpoint as an
exact source point, and does not claim zero from a merely zero-containing range.

`SourceSupportRef::query` evaluates the original source and derivative at the
requested exact point. It does not establish finite-face membership or exposure.
Its original proof scopes are readable through the actual source support.
Finite-face normal queries establish complete face membership first. An off-face
point inside a source cell therefore has no applicable finite-face normal.

`FiniteNormalValue::exact_ray` is optional. Unit component bounds, a precision
result and exact rational-ray evidence are separate facts. A general derivative
interval is not converted into a fabricated rational ray. Non-smooth piece
occurrences retain all effective normals; no average is returned.

G.B original normals retain source negative-to-positive direction. G.T's owning
`FiniteFaceDirectionRef` records actual face-side mappings. The returned reference
normal is `tau * original_normal`; outward normal additionally uses the actual
incidence `sigma`. Ordinary GridAxis uses have no applicable source or tau;
source facts remain independently readable. A shared opening at x=0 for f=y
therefore has reference normal e_x, not the surrounding source gradient e_y.
Aligned material interfaces use their actual source direction and FaceRole.

Old PWA/shared normal fields and their original index domains remain intact.
The appended `finite_owner` and `finite_normals` are the common owning projection.
`finite_consumption` reports additional common-view work and is included in total
consumption. Internal queries share the same cumulative budget; no allowance is
reset per piece, source or backend.

Pure reference/index access does not reconstruct native geometry. Explicit
queries meter traversal, exact arithmetic and result materialization. Objects
point only toward original immutable geometry, without Snapshot, builder, mutable
work ledger or a strong face/cache ownership cycle.

For a complete one-dimensional `FiniteFeatureRef`, include `curve_view.hpp` and
call `curve_view(budget)` to discover all owning charts and exact endpoints.
See [complete curve views](curve-view.md). An original finite occurrence
without a complete feature retains its existing capability boundary.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
