# Annular Xe cold-flow validation at 300 K

[简体中文](README.zh-CN.md)

Start with an empty domain and test G03 with injection, axisymmetric transport, diffuse reflection
and open boundaries. Geometry follows Fig. 2 of [Boccelli et al. (2021)](https://doi.org/10.2514/1.B38346).
The two CSVs in `reference/` contain density contours and mid-radius curves digitized from the first
row of Fig. 3. Their accuracy is limited by the resolution of the figure.

## Running

Use Bash, C++20 and MPI from the repository root. Plotting also needs Python 3, NumPy and Matplotlib 3.6+.
Set `MPICXX`, `MPIEXEC` and `PYTHON` to select the compiler, launcher and interpreter.

```bash
case_dir=tests/009_collision/G03_DSMC/application_reference
bash "$case_dir/run.sh" smoke
bash "$case_dir/run.sh"
```

Either command runs independently. Run FM, HS, VHS and VSS at 0.5 mm, then FM and VSS at 0.25 mm,
one case at a time with eight MPI ranks and one thread per rank. `smoke` checks band crossings and visit times across adjoining steps, then runs 1,000 steps, sampling
the last 500 without plotting. The full run takes 25,000 steps (5 ms) and samples (4, 5] ms.
Every run creates a fresh directory under `../results/`. To check and redraw an existing full run,
replace `RESULT_DIR` with the directory printed by the runner.

```bash
bash "$case_dir/run.sh" plots RESULT_DIR
```

## Setup and checks

- `source_cpp/transport.cpp` extracts the neutral transport from the original cold-flow solver.
  The 25 mm channel spans radii 35–50 mm. The full anode supplies 5 mg/s at 300 K and zero drift.
  All solid surfaces reflect diffusely at 300 K. Particles cross the axis naturally and can escape
  through the downstream, outer radial and upstream annular boundaries. The location spacing is
  0.05 mm, timestep 0.2 µs, particle weight 10¹¹ and seed 341291.
- Each rank owns a rectangle of whole collision cells. After transport, particles migrate before
  injection and collisions. No guard cells are needed. `collisions.hpp` passes radial, azimuthal and
  axial velocities to G03's `detail::collide_cell`. FM skips gas collisions. HS and VHS diameters
  match the VSS shear viscosity at 273.15 K.
- Every 250 steps `main.cpp` checks inventory change against injection minus escapes and accepted
  pairs against candidates. FM requires zero candidates and collisional runs need accepted events.
  Both plume bands must balance over the sampling window and the absolute axial impulse residual
  must be below 10⁻⁷ nN·s. Failures return a nonzero exit status.
- `plot_application.py` also checks all 100 windows, total injection within one macroparticle,
  grid counts for 20 snapshots, solid cells and pre/post histogram totals. Mean absolute deviations
  from the paper are reported for comparison.

## Outputs

Each `metrics.csv` contains window counts and solver seconds on the slowest rank. `walls.csv` groups
impacts by surface and incident axial velocity sign. In `budget.csv`, source plus wall impulse minus
the change in stored axial momentum equals signed axial momentum leaving through all three openings.
`bands.csv` covers z ∈ [35, 40) mm and r ∈ [25, 35) or [50, 60) mm. Each entry and departure counts
at the instant it occurs. The departure window receives the entire visit duration, including time
spent inside the band before the window began.

The four main `grid.csv` files contain pooled counts and axial velocity sums per cell.
`VSS_fine/` also contains three collision diagnostics.

- `vdf_pairs.csv` records independent G03 accepted pair counts. Regions 0–3 are the channel, exit plume,
  inner plume and outer plume. Region 4 is the upstream exterior passage, included only for the count
  check. All five must sum to the domain-wide accepted count over the same interval.
- `vdf.csv` counts both atoms in each collision in regions 0–3. Each pre/post component histogram
  must contain exactly twice the accepted pair count in its region.
- `vdf_moments.csv` contains sums of velocities and squared velocities before binning to check
  momentum and energy. In the last two files stages 0 and 1 are before and after, and components
  0, 1 and 2 are axial, radial and azimuthal.

`figures/` contains density contours, mid-radius density and velocity profiles, and velocity distributions.
Only displayed density contours use a Gaussian filter (σ=1 mm) normalized by the gas mask.

The [validation page](../../../../docs/source/tests/009_collision/G03_DSMC.rst) uses images from
the original 5 ms runs with periodic checkpoints. This test advances continuously and includes online
diagnostics in its timings. To update the page, check the new figures and numbers against the text
before copying selected images into the [documentation directory](../../../../docs/source/images/tests/009_collision/G03_DSMC/).

<!-- 2026-12-17 02:03 +08:00 | Yingjie Chen | Codex-assisted -->
<!-- 2026-12-17 02:19 +08:00 | Yingjie Chen | Codex-assisted -->
