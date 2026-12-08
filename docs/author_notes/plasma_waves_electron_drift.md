# Electron drift and measured frequency · Part 2, lesson 4

Slides 1–3 use the local ion rest frame with the background electric field along +y and the magnetic field along +z. The electron guiding centre drifts towards +x. Ion motion along x is neglected on the illustrated time scale. The orbit uses a perpendicular speed equal to the one-component thermal speed, so its radius is the thermal gyroradius.

Slides 4–5 sample a prescribed, fixed-amplitude cosine at a stationary probe and a moving probe. The probe speed is varied independently of the wave. Two real time traces alone cannot determine a signed frequency. The spatial panel supplies the missing direction.

Slides 6–9 instead change the plasma’s relative drift. At fixed positive perpendicular wavenumber, both signs of the electron-frame Bernstein root are transformed to the ion frame. The roots and frequency ratio come from the lesson 13 Maxwellian model. The blue marker is the cold-argon, finite-Debye-length reference from lesson 11, evaluated at q = 1. It is a frequency scale for comparison across models. The crossing is not a solution of the coupled electron–ion dispersion equation.

Run `node docs/tests/test_wave_drift.cjs` for the orbit, probe and branch checks.

<!-- Plasma-wave contribution history.
2026-12-08 19:31 +08:00 | Yinjian Zhao | edit (Codex-assisted)
-->
