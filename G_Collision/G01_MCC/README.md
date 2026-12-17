# G01_MCC

[简体中文](README.zh-CN.md)

`G01_MCC` is a null-collision Monte Carlo Collision module.

Compile `mod_G01_collision.f90` with `mpifort -cpp`. It includes the other five sources.
Use `mod_G01_collision` and call the collision routines between `MPI_Init` and `MPI_Finalize`.
Single-rank and multi-rank runs use the same build.

## Files

- `mod_G01_collision.f90`: module wrapper including the G01 routines in this directory.
- `sub_G01_load_cross_section.f90`: reads two-column energy/cross-section tables.
- `fun_G01_cross_section.f90`: interpolates linearly between strictly increasing energy nodes.
- `sub_G01_collision1.f90`: electron-neutral MCC for elastic scattering, excitation, and ionization.
- `sub_G01_collision2.f90`: ion-neutral MCC for charge exchange and ion-neutral scattering.
- `sub_G01_electron.f90`: samples electron scattering, energy loss, and secondary-particle velocities.

## Main Interfaces

- `sub_G01_load_cross_section(Nmax,cross_section,path)`
- `fun_G01_cross_section(energy,Nmax,cross_section)`
- `sub_G01_collision1(...)`
- `sub_G01_collision2(...)`
- `sub_G01_electron(...)`

## Tables and calling convention

Use two finite, nonnegative numbers per row (energy and cross section) and at least two
strictly increasing energy nodes. Nonuniform spacing, blank lines, spaces, tabs, commas
and comments starting with `#` or `!` are supported. Outside the table use the nearest
endpoint value. Short tables extend the last spacing with the last cross section.

Recompile callers after updating the module. Original calls ending at `nu_max` remain valid.
All ranks, including empty ones, must participate with the same step and substep limit.
Grid coordinates must lie in `[il-1,iu]`. The upper node uses the last cell. Invalid collision
parameters, an observed rate above the bound or insufficient ionization capacity terminate the MPI job.

### Bounds and substeps

- `nu_max` bounds total cross section times speed before multiplying by density. The calculation
  checks segment endpoints and interior maxima in the requested energy interval. Each call
  uses the local density maximum to obtain `nu_p`, followed by a maximum reduction over MPI ranks.
  Cover relevant particle energies including thermal tails. For a positive bound only sampled candidates are checked.
  If the computed bound is zero but other parts of the table are positive, G01 checks active particle energies
  before accepting zero rates. The ion check includes a conservative thermal range derived from
  the lower cutoff of the random draws.
- Omit `nu_max` or pass a negative value for automatic evaluation. An explicit zero skips collisions
  on that rank even with `rate_cache`. The rank still participates in the MPI reduction.
  Particle states stay unchanged. Counters and the electron ionization source are cleared.
  A computed zero remains the rate bound, but `nu_max` returns `-1.0` so the next call
  still checks energy coverage and the cache. Overflow of the frequency bound or its
  product with the time step aborts the run with a diagnostic.
- Without a cache, a positive value supplies the bound. Reset it to a negative value after
  changing tables, energy limits, mass or charge.
  With a positive override G01 still validates table format. The caller must ensure the bound
  is sufficient. A stale underestimate may produce no candidates and miss events.
  For automatic validation, declare
  `type(g01_rate_cache) :: cache`, pass `rate_cache=cache` and omit `nu_max`.
  This mode ignores positive overrides. The object stores one table copy, compares its
  contents and energy parameters on each call and rebuilds the bound after changes.
  Prefer a separate object per species.
- Omitting `max_tau` keeps one step. A positive limit gives `max(1,ceiling(nu_p*dt/max_tau))`
  substeps. For a convergence check try `max_tau=0.01` and smaller limits. Positions and
  backgrounds remain frozen. Each particle can be selected once per substep.
  New electrons become eligible at the next substep. Verify convergence for each application.

### Electron collisions and diagnostics

Electron channels 1, 2 and 3 denote elastic scattering, excitation and ionization.
Enabled inelastic thresholds must be positive and the incoming energy must exceed the
threshold. Ionization requires room for both products and splits the excess energy equally.
Each call clears `S`, accumulates eight-node weights over substeps and multiplies by `wei`.
Its sum is the local weighted ionization count, without volume or time normalization.
  On the first ionization a single-precision build allocates a double-precision accumulator
  (8 extra bytes per node). It converts the result and frees the buffer on return.

All optional outputs are local to one rank and one call. `event_channel` stores the last real
event per particle (0 for none). `candidate_count` sums candidates including nulls over all
substeps. For repeated collisions use `event_counts`, which sums every real event by channel
(three entries for electrons, two for ions).

## Ion-neutral collisions

`sub_G01_collision2` accepts the original positional arguments through `nu_max`.
Optional outputs are `event_channel(npmax)` (0 none, 1 charge exchange, 2 elastic)
and `candidate_count`, including null events.

The equal-mass hard-sphere model follows Section 3.1.2 of
[Vahedi and Surendra (1995)](https://doi.org/10.1016/0010-4655(94)00171-W).
Each candidate samples one neutral velocity `vn` with component standard deviation
`vti` and mean `vd`. With `g = vi - vn`, charge exchange returns `vn`. Elastic
scattering returns `vn + (g + |g| u)/2` for an isotropic CM unit vector `u`.

- The ion table axis remains the CM energy `m |g|² / (4 e)`. For equal masses,
  halve target-rest projectile energies and corresponding lookup limits when
  converting such tables. Keep the cross sections unchanged.

<!--
2026-12-16 19:04 +08:00 | Baisheng Wang
2026-12-16 20:35 +08:00 | Baisheng Wang
2026-12-16 21:06 +08:00 | Baisheng Wang
2026-12-16 21:43 +08:00 | Baisheng Wang
2026-12-17 11:05 +08:00 | Baisheng Wang
2026-12-17 14:44 +08:00 | Baisheng Wang
-->
