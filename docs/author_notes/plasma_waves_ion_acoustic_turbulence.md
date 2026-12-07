# Ion-acoustic turbulence · Part 2, lesson 2

Slides 1–2 contrast the preceding Gaussian release with a finite sum of long ion-acoustic waves. The Gaussian uses the lesson 11 pulse function, 4 eV argon and α = 1.5. The synthetic periodic example uses L = 0.12 m, kⱼ = 2πj/L, alternating propagation directions, aⱼ = 0.01/√j and fixed phases. The code returns percentage points when drawing density. Both white markers represent the same 9 cm probe at the selected instant. Slide 3 translates a Maxwellian on a velocity axis normalized to the electron thermal speed. The selected positive phase speed illustrates the electron contribution to growth. The plot does not compute a net instability threshold. Slide 4 uses a prescribed, constant growth rate in SI units.

Slides 5–8 reproduce figures from [Liu, White, Francisquez, Milanese and Loureiro, J. Plasma Phys. 90, 965900101 (2024)](https://doi.org/10.1017/S0022377824000060). © The authors 2024, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The local files liu2024-fig1.png through liu2024-fig5.png are unmodified publisher images. The lesson displays selected panels and places an HTML time marker over figure 1. Attribution and a link to the licence appear in the lesson. All five publisher files were added by Yinjian Zhao (Codex-assisted) with the timestamp below.

Figures 1–4 refer to Main. Slide 5 compares ωₚₑt = 500, 750 and 1600 with matching colored electron distributions. The two approximate early readings at 350 and 450 are digitized from the red curve of figure 1 (log axis); dividing the natural log ratio by twice the interval measures an effective field-amplitude growth rate averaged over time and all modes. The simulation's external drive evolves with time. Slide 6 uses a one-direction variance to illustrate what a temperature moment measures. The paper's full temperature histories are shown directly.

Both panels of figure 5 are from M25E10, chosen by the authors for its output cadence. The red reference is their linear acoustic prediction (Appendix A). Both panels preserve their original axes and colors. An absolute calibrated color scale is not published. Slide 8 uses figure 4(a) for a quantitative wavenumber-strength comparison. These published plots and approximate manual readings are distinct from the analytic teaching controls. Slide 9 introduces the next topic with [Bernstein, Phys. Rev. 109, 10 (1958)](https://doi.org/10.1103/PhysRev.109.10).

Run `node docs/tests/test_wave_turbulence.cjs` to check propagation direction, wavelength, superposition and the factor of two between amplitude and power growth rates. Check both languages and eq-ref preview/jump behavior using the HTML entry point.

<!-- Plasma-wave contribution history.
2026-12-07 10:22 +08:00 | Yinjian Zhao | edit (Codex-assisted)
-->
