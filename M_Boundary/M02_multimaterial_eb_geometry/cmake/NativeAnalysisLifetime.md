# Private native analysis epochs

The generated CGAL 5.6 overlay preserves the dependency's original license and
layout. Audited input SHA, unique replacements, and generated SHA gates bind
four modified native headers. No CORE macros or installed headers change.

The two CA-status constructors and the CPA-status constructor call one external
project template bridge. Its only explicit owner types are the production
CORE::BigInt kernel's CA and CPA. One out-of-line TLS stack matches owner.kernel()
to the current or an active ancestor workspace. Typed strong list entries are
deduplicated by owner.id(); numeric IDs are never cast to objects. Cost follows
the currently effective AnalysisScope, independently of which ancestor owns the
keeper. A stopped local/shared work is checked before any charge or allocation.

Each entry and its copied handle are charged before materialization; a first
State is published only after its typed insertion succeeds. A failed status
constructor unwinds its own newly copied backedge before a forward cache can
publish it. Earlier successful entries remain registered for teardown.

Member order is CORE scope, stable kernel, lifetime epoch, CKvA binding, traits.
Native handles declared after Context die first. Binding restores its parent and
destroys retired caches while all registered owners remain alive. Then lifetime
teardown clears CPA status/intersection caches, clears CA status maps/event
stacks/sheared handles, and only afterwards releases every keeper. The kernel
and CORE gateway still live. Teardown only clears existing structures, releases
handles, and restores the parent TLS link: no default owner construction, new
allocation, geometry, budget charge or exception. Missing kernel matches are
explicit failures rather than silent unregistered backedges.

Registration is triggered by the actual backedge, not by cache insertion, so
non-cache, sheared, evicted, nested and exceptional native objects use the same
route. No mutable native handle may escape a workspace as persistent geometry.

Owner-ID scans are private container bookkeeping, not logical root comparisons.
They update only NativeLifetimeProfile::comparisons and never consume the public
AnalysisConsumption::comparisons allowance. Each scan traverses a finite typed
list; every new entry and copied handle was charged to records before insertion.
Registration attempts occur within the existing native calls and their degree,
bit and entity limits. The scan complexity is the number of registration
attempts times the maximum retained list length, not constant-time lookup.
An ancestor registry can accumulate keepers paid by several active child
ledgers, so its size is not bounded by only the current child's record limit.
These bounds do not promise a strict execution-time limit. The stopped-work
check and each new entry's active-ledger record charge still apply in nested
scopes; no comparison quota is repurposed to pay for container management.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
-->
