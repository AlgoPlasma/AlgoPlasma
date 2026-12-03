# First-pulse comparison data

The central-column profiles and three-dimensional plane cuts accompany *An analytical fluid model and a semi-analytical extension for EUV-induced hydrogen plasma near a photoemitting mask*, by Yinjian Zhao and Zhe Liu ([arXiv:2612.01003v1](https://arxiv.org/abs/2612.01003v1)). The archived author PDF used when packaging these data has SHA-256 `a02e3b073cda146a82bd18330411f4109a14eb47407f51d6dad4d5fa4b0ea7e9`. The figure in the PIC setup page is redrawn from the supplied cuts. The box diagram reproduces the corresponding manuscript schematic. We built the three-dimensional PIC simulation on AlgoPlasma. The benchmark uses the `five-cycle-main` run at revision `b5043dbe27bf`.

| Distributed file | SHA-256 | Contents |
| --- | --- | --- |
| benchmarks.npz | 7cc5c30b9637016747daae4212b687815714244e47292e23829db5c0532827ec | 35 times, 64 centers, 65 faces, masks, model references and electrostatic diagnostics. |
| additional-moments.npz | 69e2d69820cc6e0bd840dd07d758840a64c1e15ebcf919db6db2ead582176388 | Four archived PIC moments (electron, proton and H₃⁺ axial velocity in km/s, proton temperature in eV), PIC effective-count masks, and their AB and TS references and validity masks. Extracted from the embedded paper archive, SHA-256 `89375cc349422e94d27d200849cec3b585c00af7eba3dea08dd0cb20560800ad`. |
| pic-slices.npz | d9926cce87fe1f882f6ae6377fb340fdf8964a5c6b705d900d0a2db3c176575c | 10, 100 and 200 ns x–z and y–z densities, x–z potential and mesh faces. |

The distributed profile and moment archives use AB and TS in their array names and descriptions. Each numerical array and status mask has the same NPY payload as the corresponding upstream member. The manuscript profile archive has SHA-256 `b03af07aee65bf544e15e159baeabd512101717a3ef40959bfe1e3e30f6c41d0`. The source moment subset has SHA-256 `6332ef34c64da84be9bd814c099723b3de3da2e3f3b14b9a5f4e5bafcdaf1d59`. The plane-cut file is byte-identical to the manuscript file. The cell matrices are indexed [time, z]; archived densities are in 10^15 m^-3, molecular velocity in km/s. For example, `full_ni_AB` and `full_ni_TS` contain the total-ion densities; the corresponding `_status` arrays describe their support. PIC effective-count masks and the nonuniform cell faces must accompany aggregate comparisons. PIC and TS potentials are stored in independent gauges.

<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:38 +0800 -->

See [inputs for model and PIC checks](revised-checks.md) for the independent force controls, wall-hit counts and native charge-balance inputs. The incident-flux figure on the diagnostic page reproduces the archived source figure `mask-flux.pdf` (SHA-256 `d7211655240932d2084f379bcc249bdd8b0c1127edd904540b4261ea8dcf741d`).

## Binary sources and preparation

The following records identify the contributor who packaged each local supplement. The SHA-256 file manifest in the Python download identifies its precise revision.

| Asset | Source or operation | Recorded by |
| --- | --- | --- |
| ab_inputs.npz | AB birth quadrature and gas reaction/transport tables. See its provenance entry. | Yinjian Zhao (Codex-assisted), 2026-12-01 09:14 +0800 |
| h2_loss.npz | Hydrogen electron loss and collision tables. See its provenance entry. | Yinjian Zhao (Codex-assisted), 2026-12-01 09:14 +0800 |
| electron_material.npz | Optical sources and thermal integral tables. See ts_core/MATERIALS.md. | Yinjian Zhao (Codex-assisted), 2026-12-01 09:14 +0800 |
| geometry.png | PIC and model geometry from the manuscript schematic. | Yinjian Zhao (Codex-assisted), 2026-12-01 09:14 +0800 |
| slices.png | Redrawn from pic-slices.npz by plot_pic_slices.py. | Yinjian Zhao (Codex-assisted), 2026-12-01 09:14 +0800 |
| additional-moments.npz | Manuscript moment arrays with published model identifiers. | Yinjian Zhao (Codex-assisted), 2026-12-01 09:14 +0800 |
| benchmarks.npz | Manuscript profile arrays with published model identifiers. | Yinjian Zhao (Codex-assisted), 2026-12-01 09:14 +0800 |
| pic-slices.npz | Frozen manuscript reference data listed above. | Yinjian Zhao (Codex-assisted), 2026-12-01 09:14 +0800 |

<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:13 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:47 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:41 +0800 -->
<!-- Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800 -->
