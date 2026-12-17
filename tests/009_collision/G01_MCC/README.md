# G01 MCC cross-section and collision tests

[简体中文](README.zh-CN.md)

The default run provides a focused regression test for
`G_Collision/G01_MCC/sub_G01_load_cross_section.f90`. It checks the array-bound
behavior of the two-column cross-section loader. Optional tests check electron and
ion collisions with synthetic data. The tables do not represent a specific gas.

## Test cases

- `cross_section_exact_nmax.dat` contains exactly `Nmax` rows. The test verifies
  that all values are loaded without probing `cross_section(:, Nmax + 1)`.
- `cross_section_too_many_rows.dat` contains `Nmax + 1` rows. The test verifies
  that the loader prints its size diagnostic and exits with a nonzero status
  without an AddressSanitizer error.
- [`test_mcc.f90`](source_f90/test_mcc.f90) optionally checks nonuniform interpolation,
  zero rates, table updates, ionization thresholds, particle counts, the weighted
  source, charge exchange and equal-mass elastic scattering.

## Requirements

- Bash
- GNU Fortran with AddressSanitizer support
- Only the optional test requires MPI Fortran (`mpifort`) and `mpirun`

On Ubuntu/Debian, use the following commands for the default tests.

```bash
sudo apt update
sudo apt install -y gfortran
```

## Run

Run from the repository root.

```bash
bash tests/009_collision/G01_MCC/clean.sh
bash tests/009_collision/G01_MCC/run.sh
```

The oversized table intentionally triggers `ERROR: i > Nmax`. Both tests should print their success messages.

```text
PASS: exact-length cross-section table loaded.
PASS: oversized cross-section table rejected without an out-of-bounds access.
```

The test executables are written under `build/`.

## Optional collision regression

On Ubuntu/Debian, install MPI with `sudo apt install libopenmpi-dev openmpi-bin`.
Run the following command from the repository root to include both default tests.

```bash
G01_MPI_TEST=1 bash tests/009_collision/G01_MCC/run.sh
```

The full module runs in single and double precision on one and two MPI ranks.
The two-rank case places the highest density on an empty rank to check the global rate bound.

- An explicit `nu_max=0` preserves both particle states. Omitting it lets a stationary cold target stop the ion by charge exchange.
- For each of four energies, 100000 secondary electrons are sampled. Probabilities at
  seven polar cosine cutoffs must agree with the analytic values within 0.01.
  Just above the ionization threshold the forward probability approaches 1/2.
- Ionization fractions for one and 100 substeps must agree with their discrete predictions
  within 0.005. For events at one position, the relative error of `sum(S)` against
  the ionization count times particle weight must not exceed `1e-6`.
- The first two moments of the final-to-initial ion kinetic energy ratio in the cold
  target frame must agree with 1/2 and 1/3 respectively within 0.01.

Expect four `PASS: G01 MCC` lines. The script also checks the nonzero exits and diagnostics
for insufficient energy coverage, exhausted ion storage and overflow of the frequency bound
or its product with the time step. After an automatic zero, the same `nu_max` must allow
energy checks and cache updates on the next call. A successful run returns zero.

## Clean

```bash
bash tests/009_collision/G01_MCC/clean.sh
```

This removes the local `build/` directory.

<!--
2026-12-16 16:56 +08:00 | Baisheng Wang
2026-12-16 19:04 +08:00 | Baisheng Wang
2026-12-16 20:35 +08:00 | Baisheng Wang
2026-12-16 21:06 +08:00 | Baisheng Wang
2026-12-16 21:43 +08:00 | Baisheng Wang
2026-12-16 22:02 +08:00 | Baisheng Wang
2026-12-16 22:14 +08:00 | Baisheng Wang
2026-12-17 11:05 +08:00 | Baisheng Wang
2026-12-17 14:44 +08:00 | Baisheng Wang
-->
