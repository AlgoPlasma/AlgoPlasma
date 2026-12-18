# D08 electrostatic effective-potential tests

[简体中文](README.zh-CN.md)

[Cold oscillation and rotating xenon ECDI particle tests](particle/README.md)

Run in this directory with GNU Fortran. The MPI tests use a Fortran MPI compiler, double-precision HYPRE and two ranks by default. Set `HYPRE_INC` and `HYPRE_LIB` for a custom installation. Each script returns a nonzero exit status on failure.

```bash
bash run.sh
bash run_hypre.sh
bash run_pic_smoke.sh
```

| Script | What it checks |
|---|---|
| `run.sh` | Local plasma response, face and charge terms, periodic seams and fixed-electrode contributions. |
| `run_hypre.sh` | Annular potential against `2/r-1` (observed orders 1.8792 and 1.9396), voltage at two uniform coefficients, 96-step linear cold oscillations (frequency ratios 0.982159 and 0.329477), charge-only matrix reuse, and rejection of an unconverged solve on a 32×16×16 grid. |
| `run_pic_smoke.sh` | Explicit and EP particle runs at two steps check charge deposition, field oscillation and large-step behaviour. Passed on 1, 2 and 4 ranks (`NPROC`). |

[Case setups, acceptance limits, results and figure](../../../docs/source/tests/001_poisson/D08_ep_3Draz_uniform.rst) · [Algorithm and API](../../../D_Poisson/D08_ep_3Draz_uniform/README.md)

<!-- 2026-12-06 23:24 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-06 23:52 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-07 00:14 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit -->
