# Ion-acoustic waves · Part 2, lesson 1

Readers enter from the ten introductory lessons with continuity, plane-wave differentiation, and probe measurements. Start by releasing a localized density compression from rest. Use electron pressure balance to obtain the field and ion acceleration. Eliminate the velocity using continuity, derive the sound speed, and then check quasineutrality using Poisson’s equation. The final probe experiment and new-amplitude prediction test different implications of the derivation.

The pulse calculations use a one-dimensional, unmagnetized, singly ionized plasma. The release and probe experiments use a stationary background. Isothermal, inertia-free electrons and cold ions give the acoustic branch. With equilibrium density 10¹⁶ m⁻³ and electron thermal energy 4 eV, the electron Debye length is about 0.149 mm. Only the finite-wavelength plot uses the finite-Debye-length dispersion relation. The release and probe views use its long-wave limit on an unbounded line.

Set f(x) = 0.04 exp[−(x−0.06 m)²/(2σ²)] with σ = 7 mm. For c = cₛ the plotted relative density is [f(x−ct)+f(x+ct)]/2, the ion velocity is c[f(x−ct)−f(x+ct)]/2, and the electric field is minus the spatial derivative of the relative density multiplied by kBTₑ/e. Both traveling parts are initialized simultaneously. The probe is at x = 9 cm. In the release views four seconds of playback represents twelve microseconds. The probe comparison uses the same initial compression for both species.

After the sound-speed derivation, the ω–k plot uses positive k and signed angular frequency to show both acoustic branches in a stationary argon plasma. It uses the same 4 eV electron thermal energy as the release experiment. The density-pulse comparison then varies the initial velocity while holding the density profile fixed. For initial ion velocity α c f(x), continuity gives right and left density profiles (1+α)f/2 and (1−α)f/2, respectively. The comparison uses t = 10 µs. The wavefront sketches extend the isotropic model to three dimensions and compare a symmetric localized source with the one-sided, locally planar limit of a broad driver. For the laboratory plot, let both species share a uniform background velocity U₀. The pulse centers travel at U₀±c relative to the laboratory. Relative electron–ion drift lies outside this frame transformation.

Background reading: [Richard Fitzpatrick, Ion Acoustic Waves](https://farside.ph.utexas.edu/teaching/plasma/lectures/node93.html). Symbols here use Tₑ in kelvins and kBTₑ in energy units. The controls display the latter in electronvolts. The treatment covers the real fluid frequency.

Verify with `node docs/tests/test_wave_ion_acoustic.cjs`. It checks the initial condition, continuity, ion momentum, field gradient and sign, species and temperature scaling, finite-k phase-speed limit, probe peak locations, directional pulse amplitudes, and laboratory velocities under a common flow.

<!-- Plasma-wave contribution history.
2026-12-04 10:14 +08:00 | Yinjian Zhao | edit (Codex-assisted)
2026-12-04 12:37 +08:00 | Yinjian Zhao | edit (Codex-assisted)
2026-12-04 13:04 +08:00 | Yinjian Zhao | edit (Codex-assisted)
-->
