# Illuminated ion profiles at 100 ns

This example computes the analytical baseline (AB) and trajectory-corrected model (TS) for the first illuminated pulse. The forward program uses the two local input archives, the physical constants in `inputs.py`, and the equations in `transport.py`. The calculation starts at zero plasma density. It reads no PIC densities, velocities, fields, model outputs, or fitted profiles. It is limited to illumination; the feedback solve after switch-off is documented in the paper.

## Run

Use Python 3.10 or later with NumPy and SciPy. The uniform-grid cumulative Simpson integral is evaluated explicitly in this version. From this directory:

```sh
python run.py --output pulse.csv
python score.py pulse.csv --verify-published
```

The first command writes a CSV containing all 64 mask-normal samples. Columns identify the height (mm), TS densities of H⁺, H₂⁺ and H₃⁺, their sum (m⁻³), the signed TS H₂⁺ drift (m/s), and the corresponding AB total density and H₂⁺ drift. Positive drift points away from the mask. A 100 ns publication-resolution calculation returns a near-mask peak in the cell at 1.335183 mm, with TS density 1.224844 × 10¹⁵ m⁻³ and TS H₂⁺ drift +4278.72 m/s at that height. The cell center locates the discrete peak.

The second command loads `../../../tests/013_l01_euv/reference/benchmarks.npz` only after prediction. It checks all 64 AB and TS samples against the published series and scores the predicted density against PIC, weighting by the overlap of each finite cell with the observation window. The TS errors are 5.570745% over 0–3 mm and 6.661977% over 0–20 mm. Use `--reference PATH` to score the same CSV against the original manuscript archive. The scorer reads its embedded model mapping. A standalone copy without the benchmark archive still generates predictions.

## Physical and geometrical inputs

- `inputs.py` specifies the 1 mJ, 13.5 nm, rectangular 100 ns pulse, illuminated strip and mask geometry, gas at 5 Pa and 300 K, optical reflection and emission yields, cross sections, ion reaction rate and thermal scale. The wall photon flux follows from beam integration and absorption. The first-impact source follows the isotropic finite-path kernel of Eq. (2). The background density at 10 mm is recomputed from AB photoion birth and impact histories.
- `birth-speeds.npz` supplies the normal birth velocities in m/s for molecular-ion, single-dissociation proton and double-dissociation proton channels. These are fixed quadrature samples of the collision-model inputs. The original kinematic quadrature used 4096 scrambled Sobol draws per reaction channel (seeds 177, 178 and 179), a 300 K neutral gas, photon momentum, product recoil directions, and the tabulated energy distributions of the optical reactions. There is one molecular-ion or single-proton velocity per draw and two proton velocities per double-dissociation draw. The samples preserve those tables and angular conventions at this wavelength; changing the photon wavelength or gas temperature calls for corresponding new birth spectra.
- `mesh.npz` contains 65 physical cell faces and 64 cell centers (m) and the interpolation time nodes (ns) for the theoretical background density. These coordinates match the archived comparison. The optical source extends to 40 mm. The observed central column ends at 20 mm.
- TS redistributes the speed samples in equal-count bins and retains their conditional means. It integrates ion birth times, chemical conversion times and product angles with Gauss–Legendre quadrature, advances the endpoints of source slabs with the ion-driving sheath force, and removes the fraction intercepted by the mask. Face-defined inventories are projected onto center deposition weights; the plotted velocity is the deposited flux divided by the deposited density. AB uses each original birth-speed sample directly.

## Controlled variants

Use the same refined quadrature for the first three commands. Only the force history changes.

```sh
python run.py --fine --mode off --output off.csv
python run.py --fine --mode frozen --output frozen.csv
python run.py --fine --mode pulse --output refined.csv
python score.py frozen.csv
```

| Force used for ions | 0–3 mm density error | 0–20 mm density error | H₂⁺ drift at 1.335183 mm |
|---|---:|---:|---:|
| Zero force | 24.9810% | 9.7238% | −3.25 m/s |
| Field frozen at the midpoint of each flight segment | 7.8947% | 7.0567% | +4002.29 m/s |
| Time-dependent field | 5.5516% | 6.6606% | +4336.95 m/s |

The field-free control uses TS births, reactions and deposition. The `frozen` mode freezes the potential in time for each flight segment while retaining its spatial gradient. The refined numerical parameters are a maximum 1 ns flight timestep, 0.125 ns field interpolation spacing, 22 birth ages, 27 fast and 10 molecular velocity bins per channel, and three conversion and three product-angle nodes. The publication-resolution run uses 1.8 ns, 0.25 ns, 15 ages, 19 fast and seven molecular bins, and two nodes each for conversion and angle.

### Early force sensitivity

```sh
python run.py --fine --mode matched --output matched.csv
python run.py --fine --mode ballistic --output ballistic.csv
```

Both controls split the birth integration at 0.2004 ns after turn-on (22 ages on each side), split crossing orbit steps at that time, add 33 startup field time nodes including both ends, and use orbit steps of at most one twenty-fourth of the free-flight time within that interval. The `matched` control uses Eq. (8*) throughout. The `ballistic` control uses the planar field of the free-flight electrons through the cutoff and Eq. (8*) afterwards. With η = z/(√2 v_T t), the former field is eΓ₀t/ε₀ times [exp(−η²) − √π η erfc(η)]. At the cutoff the control changes to the same subsequent field without smoothing. It tests the integrated effect on ions of this early force choice. Comparing two runs with the same refined integration matters because changing the birth quadrature alone also changes the end profile. At 100 ns the normalized integrated density difference, ΣΔz |n_ballistic − n_matched| / ΣΔz n_matched over the full column, is 2.92 × 10⁻⁹. The largest change in the H₂⁺ drift over the 64 cells is 0.0021 m/s. This endpoint test does not establish the accuracy of the electron dynamics during startup.

<!-- Manuscript source: supplement/forward/README.md; Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:57 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800 -->
