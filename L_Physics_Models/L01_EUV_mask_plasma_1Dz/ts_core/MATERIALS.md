# Inputs to the TS electron energy integral

The optical birth nodes and the five Maxwellian loss integrals in `electron_material.npz` originate in the manuscript's `electron_thermal_inputs.npz`. The event rates, BED energy split and neutral fragment distribution are from the first-pulse optical source's `electron/tables.py` and its hydrogen cross-section input files. These are material and source quadratures at 5 Pa and 300 K. Rates and birth strengths are rescaled at the requested pressure. They contain no PIC observations, precomputed plasma profiles or fitted corrections.

The calculation implements the gas path expansion through seven collisions, finite lateral beam and metal apertures, retarded work on passing electrons, and transport of the initial scalar pressure residual. The port integrates ordered birth and collision times with a fixed scrambled Sobol sequence (`gas_moments.py`). The switch-off spectrum transfers the local wall and gas energy histograms to the 192-bin dimensionless reservoir using their local scalar-temperature budget. The illuminated temperature regression compares fresh results with the frozen TS reference, allowing the numerical integration uncertainty reported in the original convergence study.

<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:55 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800 -->
