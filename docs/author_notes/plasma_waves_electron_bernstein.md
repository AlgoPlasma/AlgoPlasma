# Electron Bernstein waves · Part 2, lesson 3

The reader has seen electron plasma waves, ion-acoustic waves, Euler’s formula and a frequency–wavenumber spectrum. Slides 1–4 connect the orbit to a periodic field record before naming its Fourier coefficients. Students can first predict the half-turn reading, then identify which harmonics gain weight as the wavelength shortens. Slide 4 groups the squared coefficients of the complex phase at ±n. Slide 6 plots each signed Maxwellian coefficient separately.

Slides 5–8 introduce the retarded response on an unperturbed orbit and point to [Zhao, §§3.2–3.6](https://doi.org/10.1088/1361-6404/aea041) for the velocity integration. The electron density includes the sign of the electron charge through the Poisson closure. Here the gyrofrequency is positive, the Fourier phase is kx − ωt, and the thermal speed is the standard deviation of one velocity component. The population weight is exp(−b) Iₙ(b), with b = (k v_T/Ωₑ)². For a source using v_th = √(2 k_B Tₑ/mₑ), the same b is k²v_th²/(2Ωₑ²). The orbit radius on slides 1–4 belongs to one electron and the field stripes are frozen to illustrate spatial sampling.

Slides 9–11 distinguish the poles, zeros and measured spectral intensity. The demonstration takes ω_pe/Ωₑ = 1.5. It evaluates the bounded Bessel series for 0 ≤ kρ ≤ 4 and 0.3 ≤ kρ_T ≤ 3, retaining n = 1 through 32 in the dispersion relation. Each plotted point is bisected inside one open pole interval. The cold check applies away from harmonic poles and yields the upper hybrid root. No measured spectra are used. The transfer question asks the student to test a candidate spectral ridge at adjacent wavenumbers, then propose a separate growth diagnostic. The final Doppler shift motivates the next lesson.

Slide 12 animates the first positive mode at q = 1 with a prescribed sinusoidal density perturbation of amplitude 0.03 n₀. The shading and density trace use the same phase. Poisson’s equation gives the electric field and a few test electrons follow the Lorentz force in that field and the uniform magnetic field. Two half electric impulses bracket an exact magnetic rotation and displacement. The tagged electron starts at the crest, with its field-free orbit shown for comparison. The particle positions are illustrative samples of motion, while the density comes from the linear mode.

Run `node docs/tests/test_wave_bernstein.cjs` for independent angular-quadrature checks, resonance intervals, residuals and the limiting root.

<!-- Plasma-wave contribution history.
2026-12-08 09:40 +08:00 | Yinjian Zhao | edit (Codex-assisted)
2026-12-08 18:30 +08:00 | Yinjian Zhao | edit (Codex-assisted)
-->
