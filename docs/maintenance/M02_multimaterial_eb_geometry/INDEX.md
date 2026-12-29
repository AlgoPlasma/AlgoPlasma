# M02 maintenance guide

For agents changing [M02_multimaterial_eb_geometry](../../../M_Boundary/M02_multimaterial_eb_geometry/). Start with the caller and the failing observable. Read one route, then the implicated files. Loading the entire inventory or the public tutorial is usually unnecessary.

**Scope.** The topology baseline for the integration work is `feca995` on `develop`. The [source map](SourceMap.md) groups implementation files and headers by responsibility. Run the check below for current inventory totals. M02 builds static material topology on host grids. It provides finite geometry and selected read-only queries. The optional [moment stage](Contracts.md#consumers) prepares supported physical integrals. WLS, field solves, particle coupling, moving interfaces and CAD are separate. M01 has its own types, build and sign convention.

## First five minutes

1. Read the applicable [repository instructions](../../../AGENTS.md). From the checkout root inspect `git status -sb`, `git rev-parse HEAD` and the changes relevant to the selected route. Treat the commit above as a reference point.
2. Identify the namespace, overload, grid, active domain, input rules, expected physical entities and first failing stage. Keep the smallest witness and original work limits. For a missing connection, name its two endpoint fragments and the finite patch between them.
3. Follow the table below. Use [SourceMap.md](SourceMap.md) for file ownership and [Testing.md](Testing.md) for focused checks. Read [Contracts.md](Contracts.md) before changing shared behavior. Check the actual implementation if this guide and the current tree differ.

```bash
guide=docs/maintenance/M02_multimaterial_eb_geometry
python3 "$guide/source_map.py" check
python3 "$guide/source_map.py" find shared_face
python3 "$guide/source_map.py" file material_connectivity_build.cpp
python3 "$guide/source_map.py" tests mg
```

The tool is read-only and uses the Python 3.7+ standard library. It locates the module relative to this directory. File lookups accept a basename, a module-relative or repository-relative path, or an absolute path. A search key locates a useful identifier. The reported include edges are direct textual dependencies within M02. For callers, search for the symbol in source, tests and examples and check the argument types.

## Route by symptom

| Task or symptom | Start here | Groups for the lookup tool |
| --- | --- | --- |
| Sampled field, motion, missed subgrid cuts, resources or a sign change | [Nodal geometry](Contracts.md#nodal-geometry) | `input`, `compact`, `cylindrical`, `moments` |

| Area, moment, closure, origin, degree, work or lookup error | [Physical moments](Contracts.md#consumers) | `moments`, `queries`, `ml`, `mg` |
| Rank loss, wall crossing or flux mismatch in a downstream stencil | [Consumer checks](Contracts.md#consumers) and [default tests](Testing.md#default-tests) | `moments`, `cylindrical`, `ml`, `mg` |
| Unknown function, wrong sign, missing surface tag, domain error | [Input and evidence](Cartesian.md#input) | `input`, `logic` |
| A shifted wall loses precision, a narrow sector loses an order or a budget changes | [Moment support](Cartesian.md#moment-support) and [consumers](Contracts.md#consumers) | `moments`, `compact`, `cylindrical` |
| Compact construction fails or allocates too much | [Compact routing](Cartesian.md#compact) | `compact`, `quadratic`, `sweep` |
| One-cell snapshot missing or unexpectedly different | [Material dispatch](Cartesian.md#snapshot) | `snapshot`, `piecewise`, `ordered`, `transverse` |
| Shared opening duplicated, missing or bound to the wrong neighbor | [Multicell join](Cartesian.md#multicell) | `snapshot`, `piecewise`, `ordered` |
| A curve ends at an artificial seam, a root or branch disappears | [Single-source path](Cartesian.md#single-source) | `planar`, `cartesian`, `boundary` |
| A temporary subdivision leaks into the graph | [Physical reassembly](Cartesian.md#reassembly) | `adaptive`, `mother`, `sweep` |
| Normals flip, point queries overreach, identity changes | [Ownership and orientation](Contracts.md#geometry) | `queries`, `compact`, `snapshot` |
| Seam, axis, angular sector or cylindrical height error | [Cylindrical construction](Hierarchy.md#cylindrical) | `cylindrical` |
| Incorrect active pair or ancestry at refinement boundaries | [Host mesh levels](Hierarchy.md#ml) | `ml`, `cylindrical` |
| Coarsening connects two separated regions | [Parent aggregation](Hierarchy.md#mg) | `mg`, `ml` |
| Startup changes rounding or failure depends on threads, budget or execution environment | [Work and execution](Contracts.md#execution) | `numeric`, then the producing group |
| A planar v1 job or scoped affine input broke | [Legacy entry](Cartesian.md#legacy) | `legacy` |

## The three kinds of change most likely to cross module boundaries

- **A new mathematical expression** can change evaluation, interval enclosure, proof selection, accepted topology and point queries independently. Reproduce each stage before choosing an edit.
- **A new topological entity or a merge** affects side ownership, low-dimensional contacts, identities, finite support and ML/MG provenance. Compare these in addition to counts.
- **A new fast path** needs its own admission evidence and a negative case. Preserve the original expression domain and account for failed work. Keep Hall and four-ball parameters in examples and tests.

## Keeping the guide current

Keep one English guide to the current implementation. Review the change from the module boundary down to individual files. Update only the affected sections in the same change as the implementation or test registration.

1. **Scope and ownership.** Trace the caller, responsibility, data flow and result. If an entry point or owner changes, revise the scope and task routes here. A private rename usually needs only a map edit and a check for stale references.
2. **Contracts and control flow.** Keep shared invariants in [Contracts.md](Contracts.md). Describe where the implementation makes each decision in [Cartesian.md](Cartesian.md) or [Hierarchy.md](Hierarchy.md). When a branch changes, rewrite the affected decision and follow its callers and consumers. Link to the shared rule from other routes.
3. **Files and tests.** Give each source and header one primary group, one useful search key and a short responsibility in [SourceMap.md](SourceMap.md). Update [Testing.md](Testing.md) for changed registrations, selection criteria or coverage gaps. A new group needs a route here and relevant checks.

Consolidate overlapping explanations and remove superseded claims in place. Preserve required attribution. Add a page only for a distinct responsibility that no existing page can cover clearly, then link it from the entry. Keep dated progress, failure logs and benchmark runs in project records. Leave the guide unchanged when its descriptions, links and inventories remain accurate.

Run `python3 "$guide/source_map.py" check` from the repository root using the variable above. It checks local links, group references, identifiers, the source inventory, the [CMake list](../../../M_Boundary/M02_multimaterial_eb_geometry/cmake/GeometrySources.cmake) and test registrations. Review the parser if CMake syntax changes. Follow one affected route from the entry to the actual caller, implementation and test assertion. The checker cannot establish semantic correctness or runtime coverage.

For user-facing semantics use the [module README](../../../M_Boundary/M02_multimaterial_eb_geometry/README.md) and [API guide](../../source/rst_files/M_Boundary/M02_multimaterial_eb_geometry/reference.rst). This guide is separate from the Sphinx navigation. A handoff should name the tested revision, changed contract, decisive witness, actual commands, remaining risks and the next bounded task.

<!-- 2026-12-27 14:03 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
