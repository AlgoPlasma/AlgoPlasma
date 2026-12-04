# L01 · EUV-induced hydrogen plasma near a photoemitting mask

[简体中文](README.zh-CN.md) · [Python example](../../examples/L01_euv_mask_plasma/plot_column.py) · [Regression data](../../tests/013_l01_euv/reference/README.md)

Yinjian Zhao and Zhe Liu. *An analytical fluid model and a semi-analytical extension for EUV-induced hydrogen plasma near a photoemitting mask*. arXiv preprint, 1 December 2026. [arXiv:2612.01003v1](https://arxiv.org/abs/2612.01003v1) · [DOI 10.48550/arXiv.2612.01003](https://doi.org/10.48550/arXiv.2612.01003)

AB evaluates the analytical flight and reaction integrals; TS follows sheath-accelerated trajectories and resolves the energy distribution and charged afterglow. Both start from neutral hydrogen under one rectangular EUV pulse. The material tables correspond to 13.5 nm and 300 K.

**L01 supplement contributor** · Yinjian Zhao

```python
from L_Physics_Models.L01_EUV_mask_plasma_1Dz import ModelParams, solve_ab, solve_ts

p = ModelParams(pressure_pa=5.0, pulse_width_s=100e-9, pulse_energy_j=1e-3)
ab = solve_ab(p, [0.001335, 0.009842], [100e-9])
ts = solve_ts(p, [0.001335, 0.009842], [100e-9, 300e-9])
print(ts.fields["phi"][:, 0], ts.units["phi"])
print(ts.diagnostics)
```

Run at the repository or extracted bundle root with Python 3, NumPy and SciPy. Matplotlib is used only for plotting. From that directory run `python examples/L01_euv_mask_plasma/plot_column.py --pressure-pa 7.5` to change one input. To regenerate all web data, run `python examples/L01_euv_mask_plasma/build_presets.py`. For repeated full-period calculations use `OPENBLAS_NUM_THREADS=1` with OpenBLAS. The numerical trajectory and field iteration make TS more expensive than AB.

The independent forward example for the preprint and its regression test require Python 3.10+ and SciPy 1.12+. Run `python -m unittest discover -s tests/013_l01_euv -v` from the repository or extracted bundle root.

| Quantity | Units and convention |
| --- | --- |
| `pressure_pa, pulse_width_s, pulse_energy_j` | Pa, s, J; positive values. Pulse width is shorter than the 20 µs period. Rates, birth populations and switching conditions are recomputed. |
| `z_m, t_s` | Nonempty ascending scalar/1D samples, 0–20 mm and 0–20 µs. At the pulse width, return the illuminated endpoint. |
| `ne, ni, nHp, nH2, nH3` | Number density (m⁻³); `ni` is the sum of the three positive ions. |
| `Ge, GHp, GH2, GH3`; `ue, uHp, uH2, uH3` | Net normal number flux (m⁻² s⁻¹) and drift (m s⁻¹), positive into the gas. |
| `Te, THp, TH2, TH3` | Scalar temperature (eV). Both molecular species lack a scalar-temperature closure. |
| `phi, Ez` | Potential (V) relative to 9.842 mm and normal field (V/m). AB lacks a resolved negative afterglow sheath. |

Arrays in `result.fields` and `result.valid` are indexed `[time, height]`. NaN marks an undefined quantity or an unsampled face. `result.diagnostics` records validity and solver information. The mature TS density and accelerating field use separate positive-sheath closures. The modeled gas source extends to 40 mm. PIC closes the box with a grounded wall at 20 mm. Only the published 5 Pa, 100 ns, 1 mJ case includes matching PIC data.

### Verify the published web presets

From the repository or download root, run `OPENBLAS_NUM_THREADS=1 python examples/L01_euv_mask_plasma/build_presets.py --check`. Add `--case paper` to check only the paper case. The shipped seven-significant-digit curves were generated on Ubuntu 24.04 with Python 3.12.3, NumPy 1.26.4 and SciPy 1.11.4. The checker compares input parameters, coordinates, PIC samples, field names, array shapes, missing-value masks, TS convergence status and iteration counts exactly.

For each model value the limit is `absolute tolerance + relative tolerance × |archived cell value|`. AB uses relative tolerance 2×10⁻⁶ and zero absolute tolerance. TS uses the following limits to accommodate the spread observed when repeating the three cases with different NumPy/SciPy versions. These bounds test reproducibility of the implementation. The separate PIC diagnostics measure physical agreement.

| TS output | Relative tolerance | Absolute tolerance |
| --- | ---: | --- |
| Density | 5×10⁻⁵ | 10⁻¹⁰ m⁻³ |
| Temperature | 5×10⁻⁵ | 10⁻⁸ eV |
| Potential and electric field | 5×10⁻⁵ | 10⁻⁶ V and 10⁻³ V/m, respectively |
| Electron and ion drift | 5×10⁻⁵ | 5 m/s for electrons, 0.05 m/s for ions |
| Net particle flux | 10⁻⁴ | Local archived species density times its drift tolerance, in m⁻² s⁻¹ |
| Maximum relative wall-current residual | 0 | 5×10⁻⁹ (dimensionless) |

Flux uses the two relative error contributions from density and drift in `Γ = nu`. Its absolute tolerance scales with the local species density because the drift can pass through zero when opposing streams nearly cancel.

For the 50 ns pulse, the 70 ns sample lies in the frozen-ion afterglow. The near-wall net electron flux combines the sheath-loss contribution with a residual current from illumination. The sheath barrier follows from the integrated wall charge. TS resolves this charge with relative tolerance 10⁻¹⁰, absolute tolerance 5×10⁻¹⁸ C/m² and a maximum step of one 800th of the ion response time. At this sample, a finer charge integration gives a dimensionless barrier of 4.040617334, which the regression checks to within 2×10⁻⁷.

Once a requested time enters the coupled afterglow, TS iterates the waveform on the model’s fixed ion and field time grids through the end of the 20 µs period. A single feedback sample therefore requires the same full-period convergence as a time series. The requested times select outputs. At 200 ns, for example, adding a 199 ns sample preserves the ion-arrival counting interval and the electric-field difference used in the electron flux. Between two field nodes, the electron flux uses the linearly sampled ion flux plus the displacement-current contribution from that fixed field step. A value reported at a node uses the field difference over the step ending there. The reported one-way wall flux refers to the internal ion time grid in `wall_time_s`.

### Optional isothermal afterglow pressure diagnostic

In a quasineutral, isothermal bulk with negligible electron inertia and friction, the AB density gives a relative potential through `Te * log(ne/ne_ref)`. The example accepts a height only when both `z/lambda_D` and `omega_pe*(t-t_L)` reach 10 there and at the reference. The paper gives asymptotic conditions; the numerical threshold is selected by the caller. The output arrays contain potential in V at the requested heights and mean field in V/m between adjacent accepted heights.

```python
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab import bulk_pressure_diagnostic

p = bulk_pressure_diagnostic(None, [0, 0.004, 0.009842, 0.015], [300e-9],
                             minimum_scale_ratio=10)
print(p["phi_bulk_v"][0], p["Ez_interval_v_m"][0])
```

At 300 ns in the benchmark, the metal sample is undefined and the other three heights pass. Inspect `z_over_debye` and `omega_tau` to see how a different threshold affects the retained region.

<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:01 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:16 +0800 -->
<!-- 2026-12-01 11:26 +0800 | 赵隐剑 / Yinjian Zhao (Codex-assisted) -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800 -->

<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:38 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800 -->
<!-- Contributor: Yinjian Zhao (赵隐剑), Codex-assisted 2026-12-03 16:17 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:41 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:02 +0800 -->
