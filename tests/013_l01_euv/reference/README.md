# First-pulse comparison data

The original profile and plane-cut archives are unchanged numerical supplements to *An analytical fluid model and a semi-analytical extension for EUV-induced hydrogen plasma near a photoemitting mask*, revised JAP manuscript, clean PDF (PDF SHA-256 `a02e3b073cda146a82bd18330411f4109a14eb47407f51d6dad4d5fa4b0ea7e9`). The figure in the PIC setup page is redrawn from the supplied cuts. The box diagram reproduces the corresponding manuscript schematic. We built the three-dimensional PIC simulation on AlgoPlasma. The benchmark uses the `five-cycle-main` run at revision `b5043dbe27bf`.

| File | SHA-256 | Contents |
| --- | --- | --- |
| benchmarks.npz | b03af07aee65bf544e15e159baeabd512101717a3ef40959bfe1e3e30f6c41d0 | 35 times, 64 centers, 65 faces, masks, model references and electrostatic diagnostics. |
| additional-moments.npz | 6332ef34c64da84be9bd814c099723b3de3da2e3f3b14b9a5f4e5bafcdaf1d59 | Four archived PIC moments (electron, proton and H₃⁺ axial velocity in km/s, proton temperature in eV) and their effective-count masks. Extracted from the embedded paper archive, SHA-256 `89375cc349422e94d27d200849cec3b585c00af7eba3dea08dd0cb20560800ad`. |
| pic-slices.npz | d9926cce87fe1f882f6ae6377fb340fdf8964a5c6b705d900d0a2db3c176575c | 10, 100 and 200 ns x–z and y–z densities, x–z potential and mesh faces. |

The embedded `units`, `models`, `diagnostics` and upstream archive hashes identify the original conventions. The cell matrices are indexed [time, z]; archived densities are in 10^15 m^-3, molecular velocity in km/s. A and F′ are the published AB and TS identifiers respectively. PIC effective-count masks and the nonuniform cell faces must accompany aggregate comparisons. PIC and TS potentials are stored in independent gauges.

<!-- Contributor: OpenAI Codex 2026-12-01 08:38 +0800 -->

See [revision diagnostics](revised-checks.md) for the independent force controls, wall-hit counts and native charge-balance inputs. The incident-flux figure on the diagnostic page reproduces the revised manuscript figure `mask-flux.pdf` (SHA-256 `d7211655240932d2084f379bcc249bdd8b0c1127edd904540b4261ea8dcf741d`).

## Binary sources and preparation

The following records identify the contributor who packaged each local supplement. The SHA-256 file manifest in the Python download identifies its precise revision.

| Asset | Source or operation | Recorded by |
| --- | --- | --- |
| ab_inputs.npz | AB birth quadrature and gas reaction/transport tables. See its provenance entry. | OpenAI Codex, 2026-12-01 09:14 +0800 |
| h2_loss.npz | Hydrogen electron loss and collision tables. See its provenance entry. | OpenAI Codex, 2026-12-01 09:14 +0800 |
| electron_material.npz | Optical sources and thermal integral tables. See ts_core/MATERIALS.md. | OpenAI Codex, 2026-12-01 09:14 +0800 |
| geometry.png | PIC and model geometry from the manuscript schematic. | OpenAI Codex, 2026-12-01 09:14 +0800 |
| slices.png | Redrawn from pic-slices.npz by plot_pic_slices.py. | OpenAI Codex, 2026-12-01 09:14 +0800 |
| additional-moments.npz | Frozen manuscript reference data listed above. | OpenAI Codex, 2026-12-01 09:14 +0800 |
| benchmarks.npz | Frozen manuscript reference data listed above. | OpenAI Codex, 2026-12-01 09:14 +0800 |
| pic-slices.npz | Frozen manuscript reference data listed above. | OpenAI Codex, 2026-12-01 09:14 +0800 |

<!-- Contributor: OpenAI Codex 2026-12-01 09:13 +0800 -->
<!-- Contributor: OpenAI Codex 2026-12-01 09:47 +0800 -->
<!-- Contributor: OpenAI Codex 2026-12-01 11:27 +0800 -->
