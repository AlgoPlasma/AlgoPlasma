# Continuous implicit geometry, schema v2

<!-- SPDX-License-Identifier: GPL-3.0-only -->

Use [implicit.hpp](../../../../../M_Boundary/M02_multimaterial_eb_geometry/include/algoplasma/geometry/implicit.hpp) and namespace `algoplasma::geometry::implicit`. The [input tests](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/implicit_tests.cpp) exercise a [three-dimensional trigonometric source](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/implicit_w1.json) and a [three-material partition](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/fixtures/implicit_three_materials.json) defined by a cylinder and a plane.

This slice supplies continuous source evidence for later geometry/topology work. A boundary candidate is not an effective interface, a branch derivative hull is not a unique normal, and source coordinates do not imply a supported mesh topology. No fragments, graph identities, moments, ML/MG mapping, field unknowns or physics state are created.

## Build and run

Dependencies are external: C++17, CGAL 5.6, Boost, nlohmann JSON 3.11, IBEX 2.9.1 and MPFR/GMP. The tested IBEX build uses GAOL/Ultim. Pass the independently installed prefixes using `CMAKE_PREFIX_PATH`; no bundled dependency source is modified. The v2 translation units explicitly disable fast math and enable rounding math.

```sh
cmake -S M_Boundary/M02_multimaterial_eb_geometry -B build/geometry \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="<native-prefix>;<ibex-prefix>"
cmake --build build/geometry --parallel 2 --target implicit_tests
ctest --test-dir build/geometry --no-tests=error -R '^implicit_input$' --output-on-failure
```

Keep `BUILD_TESTING` enabled for the input checks. The [one-cell example](examples.rst) shows how to use a checked input for material connectivity.

Numerical calls establish the verified interval execution environment on the calling
thread and restore its previous rounding, control state and exception flags on
return, including failures. Independent workspaces are still required for concurrent
queries. See [the execution environment notes](numeric-context.md) for the
supported backend, nested calls and failure policy.

## Input and provenance

Set `schema_version` to the integer 2 and supply `coordinates.kind`, `length_unit: "m"` and `angle_unit: "rad"`. Use `xyz` for `(x,y,z)` or `r_phi_z` for `(r,phi,z)`, with a nonnegative radius. For example, `r*cos(phi)-0.25` describes the same physical plane as `x-0.25`. The legacy kind `r_theta_z` keeps its original angle variable `theta` and its existing user-defined symbols. Continuous queries report derivatives in the declared source coordinates. The topology builder checks physical compatibility at the axis and periodic seam for supported cylindrical geometries. Arbitrary expressions have no automatic dimensional analysis.

`parameters` is an optional array of `{name,value}`, where `value` is an original decimal string. `functions` is a nonempty array of `{id,expression}`. Parameters and functions share a mathematical symbol namespace; reserved coordinate/function names and `pi` cannot be redeclared. Forward function references are supported; undefined symbols, conflicts and cycles fail with a location. Programmatic `Input` uses the same `check` and `prepare` chain as JSON. JSON rejects unknown fields, duplicate keys and incorrect types.

`CheckedDefinition` owns its input, source token strings and byte offsets, declaration order, expression/rule ASTs and dependency DAG. Public `sources()` provides function tokens and first-use dependencies; the complete AST is private. Source and branch node identities are local to the immutable snapshot. They are not persistent cross-run hashes. New parameter values require a new checked/prepared snapshot; old workspaces retain their old meaning.

All original decimal tokens are converted using MPFR directed rounding before IBEX arithmetic. `pi` has independent MPFR constant provenance. No user expression is reparsed by the IBEX string parser, and `log` keeps its public spelling. `decimal_point` encloses the original decimal real coordinates; its box may have nonzero binary64 width. `binary_point` denotes exactly its binary64 arguments. Public `Bounds` are finite closed enclosures, with no epsilon boundary band. `decimal_box` checks original endpoint order before widening.

## Expressions and domains

Supported syntax is `+ - * / ^`, unary signs, parentheses, parameter/function references and `sin cos tan exp log sqrt abs min max pow`. Unary functions take one argument; `min`, `max` and `pow` take two. Powers associate right and bind more tightly than unary minus: `-x^2` means `-(x^2)`, `2^3^2` means `2^(3^2)`, and `x^-2` is accepted. There are no scripts, discontinuous conditionals or arbitrary function calls.

Constant integer powers from -1024 through 1024 accept negative bases; exact singleton integer exponents from parameters/constant arithmetic are recognized. With a provably positive base, other exponent enclosures use `exp(exponent*log(base))`. For a nonpositive base, an exponent enclosure that still contains an integer but cannot certify a constant integer produces `Unresolved/POWER_CAPABILITY`, not proof of an illegal input. For example, `x^(0.1/0.1)` at x=-2 remains unresolved without a constant-identity proof. An enclosure excluding all integers establishes nonintegrality; `x^0.5` on a negative box remains `Invalid/POWER_DOMAIN`. The convention is `a^0=1` for a defined base, including `0^0`. A proven zero power returns a smooth constant with zero derivatives, without inherited base derivative warnings or branch candidates; the original operand AST and domain checks remain. Thus `(1/x)^0` remains invalid at zero and `sqrt(x)^0` does not accept an invalid square-root domain.

Every function query separates:

- `Domain::Valid`: the whole requested box is valid and a finite value enclosure is available.
- `Domain::Invalid`: evidence confirms illegal input; for example an exactly zero divisor or a wholly nonpositive logarithm argument.
- `Domain::Unresolved`: whole-domain validity or a finite enclosure cannot be proved. Crossing a possible zero divisor, logarithm/square-root domain edge, tangent pole or power restriction remains unresolved, without silently clipping the box.

Point/box enclosure dependence is conservative. `x-x` over a wide box may still contain zero. An enclosure strictly below/above zero proves its sign; a singleton `[0,0]` confirms zero; a wider interval containing zero remains unresolved. Transcendental identities such as `sin(pi)=0` are not forced by an epsilon or an unproved simplification.

Reliable first-order forward AD encloses smooth partial derivatives. Derivative availability is separate from value validity: `sqrt(x)` on `[0,1]` has a valid finite value range while finite derivatives at zero are unavailable. `abs/min/max` retain candidate branch locations and operand identities. When branches overlap, derivative bounds enclose the candidate derivatives and smoothness is `NonsmoothCandidate`; this does not prove a classical derivative, an effective face or a unique normal. A strictly selected branch discards inactive branch nonsmoothness. Cubic and squared zero-gradient functions keep their original values/signs and are not replaced by a plane.

## Material rules

`materials` lists declared material IDs. `rules` is a nonempty array of `{region,material,expression}`. Several disjoint regions may use one material. Rule atoms are named-function `< 0` or `> 0`; combine them with `and`, `or`, `not` and parentheses (`&&`, `||`, `!` are equivalent). `not` binds before `and`, which binds before `or`. Equality is not a body-material predicate.

All rules participate; there is no first-match priority. Strict atoms at a confirmed zero stay unknown under `not`. A false `and` branch or true `or` branch removes irrelevant unknown/zero evidence, so the plane zero in cylinder material A does not become a material-boundary candidate. Material results distinguish unique `Interior`, `BoundaryCandidate` caused by confirmed zero, `InsufficientEvidence`, confirmed `RuleOverlap`, confirmed `RuleGap`, and relevant invalid-domain `IllegalQuery`. A valid query may therefore have no confirmed material. A confirmed material is returned only when all competing rules are false. A wide unresolved box is not evidence that geometry is absent.

Optional `surfaces` contains `{tag,source,negative_material?,positive_material?}`. Both sides must be supplied together and name distinct declared materials. These are selectors/provenance only: actual effective interfaces and dual-sided neighborhoods require later geometric evidence.

## Ownership, budgets and limits

`Prepared` shares only immutable definitions/constants. Each `make_workspace()` creates an independent move-only numerical context; calls mutate that workspace's scratch values. Do not call one workspace concurrently. Results own their enclosures/diagnostics and survive the workspace's next query. The 1/2-thread test uses independent contexts; shared-context concurrent mutation and four-thread execution are not claimed.

Limits are public in `Limits`: 1 MiB JSON, JSON nesting 32, 16384 bytes and 4096 tokens per expression, expression/dependency/AST depth 128, at most 256 simultaneously active parser/source-expansion frames shared across a compile call, 32768 aggregate math/rule nodes, 1024 declarations per array, 256 bytes per decimal/name and decimal exponent magnitude 100000. The shared activity guard rejects excessive combinations with `AST_BUDGET` before per-expression nesting and dependency limits can multiply; it also covers rule parsing. A plain 128-source chain and one expression with 127 nested parentheses remain supported. Mathematical names use ASCII letters/underscores followed by letters/digits/underscores. Finite binary64 enclosures are required; overflow is rejected/unresolved, while tiny source decimals may conservatively widen to `[0, smallest_positive_double]`. These limits are input protections, unrelated to future topology refinement depths.

The tests use runtime checks that remain enabled in Release. They cover independent high-precision decimal/pi references, analytic values/derivatives, W1 general phases and monotonicity, material order/scaling, strict zeros and hidden sources, domain failures, branch candidates, input budgets, snapshot lifetime and independent 1/2-thread workspaces. Setup/repeated-query timings describe continuous evaluation only; they do not measure graph construction or promise a speedup.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-02 20:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
