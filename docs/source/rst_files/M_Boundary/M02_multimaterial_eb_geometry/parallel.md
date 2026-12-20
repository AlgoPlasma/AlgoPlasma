# Bounded parallel construction

<!-- SPDX-License-Identifier: GPL-3.0-only -->

`FaceAssemblyRequest::worker_count` defaults to 1. It includes the calling
thread; 0 is invalid. Each stage uses at most its task count. The library does
not inspect machine CPU counts or start nested pools. The caller supplies the
resource allocation. The nested `faces` request in boundary preparation,
common boundary and formal topology constructors uses the same option.

```cpp
request.worker_count = 2;
auto result = assemble_cartesian_faces(definition, request);
if (result && result.value->assembly) {
    const auto& report = *result.value->execution_report;
    const auto& cell_stage = report.cell_stage();
    const auto& face_stage = report.face_stage();
    // worker_tasks[0] is the caller; other slots are actual noncaller workers.
    // Inspect actual_workers and worker_tasks to distinguish real execution.
}
```

Enable `ALGOPLASMA_EB_EXTENDED_TESTS` for the parallel checks. The
[thread-order test](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/topology_tests.cpp) compares a fixed affine
partition at 1, 2 and 4 workers in both traversal orders. For the compact
Cartesian3 graph, the [connectivity tests](../../../../../tests/014_boundary/M02_multimaterial_eb_geometry/regular_cell_section_tests.cpp)
include the four-ball intersection and union.

```bash
ctest --test-dir .build-m02 -j4 --no-tests=error -R '^(topology_threads|material_connectivity)$' --output-on-failure
```

Cell tasks own their requests, numerical environments, mutable workspaces,
work ledgers and output slots. A barrier precedes face tasks, which read only
the completed cell table and own their contexts, analyses and associations.
A second barrier precedes canonical numbering and validation. Shared mutable
state is limited to the task queue, cancellation and hard resource gate.
CORE's existing recursive mutex still serializes exact algebraic operations.
I/II common-boundary matching and formal material-graph publication remain
sequential. Thread count does not participate in geometric identities or
signatures. Parallel execution does not promise a speedup for every geometry.

Each hard charge first reserves the entire amount in the shared gate and then
updates its task-local ledger. No worker receives an averaged subquota. The
parent ledger remains frozen until all task threads join, after which local
increments are checked against the gate and merged once. Failed work is never
refunded. Line/fiber limits retain their local meaning; global remaining work
comes from the gate. Cache hits have checked overflow but no new hard quota.
Strict patches reserve a shared assembly-wide patch slot before expansion.

Actual geometry slots reuse the original output-record charges before
allocation: one per cell output, face seed and canonical face output. Original
context, neighbor, patch, reference and zero-face charges remain. Pure executor
metadata (state, worker counters, exception slots and compressed failure
metadata) is bounded by validated task and worker counts and is not geometry.

An owning `FaceExecutionReport` remains readable after input and assembly
destruction. It contains canonical task ranges with `Succeeded`, `Failed`,
`NotStarted` or `DependencyBlocked`, requested/effective/actual worker counts,
and fixed-length `worker_tasks` arrays of length `effective_workers`. Slot 0 is
the caller. An entered worker that claimed no task has count 0; a startup
failure may leave slots uncreated and `actual_workers < effective_workers`.
Completed cell tasks are retained when faces cannot start. Faces blocked by
cell failure have `DependencyBlocked` status. Started tasks finish and all
threads join on task, environment or startup failure; no serial replay occurs.

For all eight counters, report consumption equals cell stage plus face stage
plus serial consumption. It is the faces-call increment and excludes any
preexisting parent prefix. Serial consumption includes grid validation,
geometry precharges, seeds and final validation. Reports exist on checked
failures after grid validation, including setup precharge failures. Input
validation can still return the original failed `Result`, and an exhausted
grid quota can return the original outcome before a report is available.
Complete reports are not promised if the process cannot allocate metadata.

Boundary preparation, common-boundary and formal-topology outcomes forward
the same owned metadata, including failures occurring after successful faces
or successful common boundary. Such a later failure does not imply a failed
face stage or an existing topology `boundary_failure`. The report has no
reverse ownership link to geometry and creates no ownership cycle.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-20 14:37 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
