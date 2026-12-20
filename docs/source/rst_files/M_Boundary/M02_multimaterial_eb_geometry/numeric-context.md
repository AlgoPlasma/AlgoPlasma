# Numerical execution environment

<!-- SPDX-License-Identifier: GPL-3.0-only -->

The current adapter is verified on Linux x86_64/SSE2 with GNU C++ 13.3,
IBEX 2.9.1 and GAOL 4.2.3. Dynamic rounding is enabled and fast math is disabled.
Other platforms or interval backend configurations return a
`NUMERIC_ENVIRONMENT_UNSUPPORTED` diagnostic before numerical work.

Each numerical entry saves the calling thread's floating-point environment.
Inside the call, x87 uses 53-bit precision and upward rounding with all traps
masked. SSE also rounds upward with masked traps; FTZ and DAZ are disabled so
subnormal values remain available. Entry exception flags are saved and cleared
for the operation. On return the caller's original flags, masks, precision,
rounding and MXCSR control bits are restored. Internal exception flags are
discarded, rather than merged into the caller's saved flags.

```cpp
// No application rounding-mode change is needed.
auto prepared = prepare(checked_definition);
if (!prepared) return;
auto workspace = prepared.value->make_workspace();
auto point = decimal_point({"0.1", "0", "0"});
if (!point) return;
auto range = workspace.evaluate({"temperature"}, *point.value);
// The calling thread has the same floating-point environment it had on entry.
```

`check`, `prepare`, decimal conversions, public workspace evaluation/query,
source restriction, line partitioning, root location and root comparison use
the same private guard. The internal workspace evaluator is protected too,
because static validation calls it directly. Root location keeps the guard
through the interval Newton contraction after child evaluations return.
Higher dimensional construction and queries inherit it through `AnalysisScope`.
Each nested call saves and restores its immediate caller's environment.

The guard creates no analysis ledger and consumes no geometry budget. It does
not change global GAOL initialization, precision or formatting. Independent
workspaces remain necessary; the existing CORE protection remains in place.
The numerical environment is local to each calling thread and does not make
shared mutable workspaces safe to use concurrently.

If saving, establishing or reading back the required environment fails, the
operation stops with a `NUMERIC_ENVIRONMENT_SAVE` or
`NUMERIC_ENVIRONMENT_SETUP` diagnostic. A partially established environment is
rolled back before reporting failure. Result/Outcome boundaries catch that
failure, including construction paths that previously bound their analysis
scope before entering a `try` block. Analysis TLS binding changes only after
the guard has been constructed successfully.

An inner `NUMERIC_ENVIRONMENT_*` diagnostic stops root, line and higher-level
consumers before they use precision fallback, try another witness or publish a
complete result. Its code, message and location are retained. Ordinary budget
and capability fallback rules are unchanged. Some compatibility queries, such
as scalar-root location, retain a reliable prior coarse enclosure together with
explicit diagnostics; consumers must inspect those diagnostics and stop on an
environment failure rather than treating that payload as a successful analysis.

Destruction never throws. Restoration uses `fesetenv` with the environment
captured by `fegetenv`, then explicitly restores the saved x87 control word and
MXCSR. An unexpected libc failure to restore a captured environment terminates
the process instead of continuing in an unknown numerical environment. No
`feupdateenv` is used. Tests inspect semantic hardware fields and flags, rather
than comparing padding bytes in `fenv_t`.

The [numeric checks](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/numeric_execution_tests.cpp) exercise failed
setup and restoration in `numeric_failures`. The extended suite includes
`numeric_propagation` to check that the failure reaches the caller.
The `cpu4` label identifies tests that reserve all four workers.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
