# License and third-party notices

New M02_multimaterial_eb_geometry source is distributed under GNU GPL version 3 only (`GPL-3.0-only`); see [LICENSE](../LICENSE). The [root NOTICE](../../../NOTICE) identifies this component license and preserves Apache-2.0 and HYPRE attribution for the existing repository code.

The CMake library uses CGAL 5.6 headers and exact arithmetic, Boost 1.83 headers, GMP 6.3 and MPFR 4.2 through CGAL, and nlohmann JSON 3.11.3. Dependencies remain external. Their own copyright, license and applicable notices must accompany distributions as required. CGAL has package-specific LGPL/GPL/commercial licensing; the selected open-source combination is intended for GPLv3 distribution, consistent with the project decision. The [build guide](../README.md#build-and-test-independently) lists the tested package versions. Both CGAL recipes below record the input and generated header hashes.

The schema-v2 implicit source implementation also links external IBEX 2.9.1 interval arithmetic and MPFR directly. The verified IBEX installation uses GAOL and Ultim. IBEX interval headers identify IMT Atlantique copyright and GNU LGPL terms (see its `COPYING.LESSER`); GAOL/Ultim and MPFR/GMP retain their own notices and license files. These installed dependencies are read-only.

The one-dimensional v2 root adapter additionally links CGAL Core and uses the external `Algebraic_kernel_d` headers with CORE BigInt/BigRat. CGAL Core headers identify the Exact Computation Project and LGPL-3.0-or-later terms; algebraic-kernel headers carry their package-specific GPL/commercial notices. The installed upstream sources are read-only. The build requires CGAL thread support so CORE memory pools are thread-local, and keeps all reference-counted CORE objects within an individual execution context.

The build generates private copies of selected CGAL 5.6 headers in its build directory. The [algebraic recipe](../cmake/PrepareCgalAlgebraic.cmake) verifies the installed and generated SHA-256 values. It corrects event initialization and shear construction in `Curve_analysis_2.h`, normalizes selected arcs during intersection, and adds [native analysis lifetime hooks](../cmake/NativeAnalysisLifetime.md) for curve and curve-pair ownership. The private `Shear_controller.h` gives each controller a fixed initial seed and removes the thread-wide candidate list. Rejected factors and range expansion remain local. In the private `Algebraic_curve_kernel_2.h`, exact polynomial ordering replaces address ordering for the curve-pair cache. The cache still tests identity using both native handles. Algebraic workspaces also save and restore the caller’s CGAL random stream around root isolation. The installed `Curve_analysis_2.h` has SHA-256 `3ffafc837ffc2f5032320e7b113f9bdcdc10914cf3cfc89a525c8bc6540ec9d5` and the generated header has SHA-256 `a78fb3fbe2ed8f2fd51960f282c7bc378a8ea5cd97c5229767eadbcc93130fa8`. Its original copyright (Max-Planck-Institute Saarbruecken, author Michael Kerber) and `LGPL-3.0-or-later OR LicenseRef-Commercial` notice are retained.

The [Nef overlay](../cmake/CgalNefOverlay.md) separately verifies and adjusts two native Boolean construction/simplification headers. Each generated header retains its original attribution and license. Both overlays record their inputs and digests in their build-local provenance files. A combined distribution must retain the applicable notices and identify the modifications.

CGAL source header notices include GeometryFactory and individual authors; Boost uses the Boost Software License; nlohmann JSON uses MIT; GMP and MPFR retain their respective upstream GNU library licenses. No complete third-party source header is copied into this source directory. Inspect the actual dependency distribution notices before distributing a combined binary.

<!-- Contribution history (edit times include timezone).
2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-11-29 14:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-01 15:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
2026-12-16 16:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)
-->

<!-- 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted) -->
