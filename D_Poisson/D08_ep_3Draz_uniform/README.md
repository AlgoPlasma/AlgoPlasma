# D08 · Effective potential on a uniform cylindrical mesh

[简体中文](README.zh-CN.md)

D08 advances the electrostatic field on a cell-centred uniform `(r, alpha, z)` mesh. After charge deposition, the electron and ion densities determine a local coefficient `kappa`. The D03 Poisson solver uses this coefficient to find the effective potential. The particle mover uses the resulting electric field and the prescribed static magnetic field. [WarpX effective-potential model](https://warpx.readthedocs.io/en/26.01/theory/models_algorithms/electrostatic_pic.html#effective-potential)

| Entry | Purpose |
|---|---|
| `sub_D08_ep_kappa` | Compute the dimensionless response from number densities, species charges and masses, and the field time step. |
| `sub_D08_ep_assemble` | Assemble the seven-point matrix and the complete right-hand side, including boundary and volume charge terms. |
| `sub_D08_ep_solve` | Assemble and solve collectively with D03/HYPRE. On convergence, return the local cell potentials in `phi1d`. |

```fortran
use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
call sub_D08_ep_kappa(ne, ni, qe, me, qi, mi, dt, eps0, 4.0, kappa)
! Copy kappa into owned cells of kappa_guard and fill connected face halos.
call sub_D08_ep_solve(fcomm, il, iu, rface_lo, dr, da, dz, eps0, periodic, &
    kappa_guard, a_vac, rhs_bc_vac, rho1d, tol, phi1d, do_init, do_finalize, &
    solver, grid, stencil, a, b, x, boundary_rhs=bc_cache, &
    status=solve_status, residual=relative_residual)
```

Cache D03's `a_vac` and `rhs_bc_vac` from an assembly with zero volume charge. Supply the actual net density in `rho1d` (C/m³). Use `do_init` for the first solve, both flags false for subsequent steps on the same grid, and `do_finalize` for the final release-only call. The optional `phi_ext` preserves the prescribed vacuum electrode field.

Check `solve_status` before using the field. A zero status accepts the solution. A nonzero status leaves the previous potential in `phi1d`. If `status` is omitted, D08 aborts the communicator on failure.

Allocate `bc_cache(size(rho1d))` before the first call. On a fixed grid, if the net charge alone changes, retain the returned boundary load and append `reuse_matrix=.true., boundary_rhs=bc_cache` on the next solve. All ranks must agree that the coefficients, including connected halos, and boundary data (including any `phi_ext`) are unchanged. The caller makes this decision. When coefficients or boundary data change, omit `reuse_matrix` and return the refreshed load in `bc_cache`. Changes to the grid or decomposition require finalizing and reinitializing the solver.

The modules include the three `sub_*.f90` files. Compile each module once. In particular, `mod_D08_ep_fieldstep.f90` includes `sub_D08_ep_solve.f90`.

Build `mod_D08_ep_3Draz_uniform.f90` for the two Fortran kernels. For a field solve also compile D03 and `mod_D08_ep_fieldstep.f90`, link MPI and double-precision HYPRE, and use the same default real kind throughout (GNU Fortran: `-cpp -fdefault-real-8`).

[Algorithm and API](../../docs/source/rst_files/D_Poisson/D08_ep_3Draz_uniform.rst) · [Regression cases and commands](../../tests/001_poisson/test08_ep_uniform/README.md)

<!-- 2026-12-06 23:10 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-06 23:12 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-06 23:22 +08:00 | Zhijun Zhou | edit -->

<!-- 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit -->
<!-- 2026-12-17 13:23 +08:00 | Zhijun Zhou -->
