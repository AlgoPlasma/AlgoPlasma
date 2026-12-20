# CGAL 5.6 native Boolean and spherical self-edge corrections

`PrepareCgalNef.cmake` generates a separate build-only `private-cgal-nef`
include overlay. The shared installation and algebraic overlay are unchanged.
CGAL version, original header SHA, exactly two replacements and final candidate
SHA are checked before writing a candidate. The original header is a CMake
configuration dependency; header lookup is repeated instead of trusting a
cached path. These gates also apply independently to the spherical simplifier
header. Reconfiguration preserves already-correct generated headers.

The audited `CGAL/Nef_3/SNC_constructor.h` SHA is
`e33653b3a3821c16427ff8ce5eadd81402379832d6b017e672470a963f8cf873`.
Passing `inv` to the two edge/facet center vertex Boolean selections gives
`3f0b9f6528de0eed931359f6bee898f923981d7d55cdef5a409246cb3ad17fe2`.
The complete original copyright and license notices remain in the generated
header: GPL-3.0-or-later OR LicenseRef-Commercial.

For a noncommutative difference, a second-operand edge intersecting a
first-operand facet needs the reversed selection order. The original center
selection ignored `inv`, while its neighboring spherical cells already used
it. This can either discard a retained vertex or insert an excluded vertex.
Structural validity alone does not detect that set-semantics error.

The opaque native TU explicitly depends on both generated headers, including
when a new overlay has not yet appeared in its previous compiler depfile.
The core links the overlay through a build-only PUBLIC usage requirement.
All build consumers linking that core therefore see the same native template
definition, without exposing a machine-specific build path in an installation
interface. Rebuild the core and its native-instantiating consumers together;
adding a patched include to a consumer cannot fix an old core.

`native_difference_regression_tests` uses only opaque bounded set operations.
It checks the closed-sheet/open-column and open-lower-box/closed-column
differences, their operand swaps, exact point marks, exported finite vertices
and owner-local native identities. The same source exposes the original
sealed core's error. Direct-native diagnostic execution covered the actual
default `SNC_items` branch; the analogous indexed branch has source review,
without a claim of runtime coverage.

The second audited input is `CGAL/Nef_3/SNC_SM_overlayer.h`, SHA
`67ab7b58bc5fbd68b7f4bec225cb5665e32e6eb9c1e1b20d7e8091689563cba6`.
Both default and indexed simplifiers now cache the two endpoint UF faces
unconditionally before deleting an eligible edge pair. The generated SHA is
`145463cc1f4e50bd80ea0b016f4c3a8e64aa30a5c730b57db354e1c175dad9e0`.
Boolean selection, deletion eligibility, face union and all marks are unchanged.
A last self-edge can have two outgoing halfedges before deletion, so neither
old `is_closed_at_source` test saves its incident face. Removing both
adjacencies then leaves an isolated marked spherical vertex with no face.
Its subsequent lookup dereferences the null default UF entry. Caching the
original registered face before deletion preserves the merged face association;
only vertices which actually become isolated use this cache.

The actual default-items failure was a finite half-open line intersection:
`([-1,1]^3 AND x<0 AND y=0) intersection ([-1,1]^3 AND z=0)`.
The expected set is `[-1,0) x {0} x {0}`. The source-only regression lives
in the existing `piecewise_support_features` group and checks selected points,
the excluded origin's finite closure/incidence, operand swaps, signs and
open/closed endpoints. The identical opaque path fails in the sealed old core.
The indexed branch has the same reviewed change; no indexed runtime coverage
is claimed.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
-->
