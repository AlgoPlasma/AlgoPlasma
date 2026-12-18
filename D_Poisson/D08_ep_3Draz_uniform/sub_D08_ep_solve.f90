!> @file sub_D08_ep_solve.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Solve the effective-potential equation collectively with D03 and HYPRE PFMG.
!> @details
!>   - Initialize once, retain all six handles and finalize collectively before MPI shutdown.
!>   - Reuse the matrix only if the response, boundary data and layout are unchanged on every rank.
!>   - Pass status on all ranks to handle failure. If omitted, a failed solve aborts the communicator.
!>   - Check status before gathering the field. An unavailable residual is reported as huge.
!>   - N = nr * na * nz counts owned cells, with radius varying fastest.
!>   - Guarded arrays extend from il(d)-1 to iu(d)+1 along each axis.
!>   - Use the same default REAL kind as D03 (8 bytes for double-precision HYPRE).

!> @param[in]     fcomm            integer, Fortran MPI communicator for the solve.
!> @param[in]     il               integer(3), Inclusive lower indices in (r, alpha, z).
!> @param[in]     iu               integer(3), Inclusive upper indices in (r, alpha, z).
!> @param[in]     rface_lo         real, Inner face radius of the local domain (m).
!> @param[in]     dr               real, Radial spacing (m).
!> @param[in]     da               real, Azimuthal spacing (rad).
!> @param[in]     dz               real, Axial spacing (m).
!> @param[in]     eps0             real, Positive vacuum permittivity (F/m).
!> @param[in]     periodic         integer(3), Global periods in cells, zero for radial and nonperiodic axes.
!> @param[in]     kappa_guard      real(nr+2,na+2,nz+2), Dimensionless response with connected face halos filled.
!> @param[in]     a_vac            real(7*N), D03 vacuum matrix (m), seven entries per row.
!> @param[in]     rhs_bc_vac       real(N), D03 boundary load at zero volume charge (V·m).
!> @param[in]     rho1d            real(N), Signed net charge density (C/m³).
!> @param[in]     tolerance        real, Positive residual tolerance, absolute for a zero RHS.
!> @param[inout]  phi1d            real(N), Potential guess (V), replaced only on convergence.
!> @param[in]     do_init          logical, True only for the initial solve.
!> @param[in]     do_finalize      logical, True for release without solving.
!> @param[inout]  solver           integer(8), PFMG solver handle.
!> @param[inout]  grid             integer(8), Structured grid handle.
!> @param[inout]  stencil          integer(8), Seven-point stencil handle.
!> @param[inout]  a                integer(8), System matrix handle.
!> @param[inout]  b                integer(8), Right-hand side handle.
!> @param[inout]  x                integer(8), Solution vector handle.
!> @param[in]     phi_ext          real(nr+2,na+2,nz+2), Optional. Vacuum electrode potential (V) with matching
!>                                 halos.
!> @param[in]     reuse_matrix     logical, Optional. Reuse the matrix for charge-only updates, default false.
!> @param[inout]  boundary_rhs     real(N), Optional. Boundary load (V·m), required for reuse.
!> @param[out]    status           integer, Optional. 0 success, 1 nonconvergence, 2 solver or numerical error.
!> @param[out]    residual         real, Optional. Global residual, zero after successful release.
!> @param[in]     max_iterations   integer, Optional. Positive iteration limit, default 200.
subroutine sub_D08_ep_solve(fcomm, il, iu, rface_lo, dr, da, dz, eps0, periodic, &
        kappa_guard, a_vac, rhs_bc_vac, rho1d, tolerance, phi1d, do_init, do_finalize, &
        solver, grid, stencil, a, b, x, phi_ext, reuse_matrix, boundary_rhs, status, residual, max_iterations)
    integer, intent(in) :: fcomm, il(3), iu(3), periodic(3)
    real, intent(in) :: rface_lo, dr, da, dz, eps0, tolerance
    real, intent(in) :: kappa_guard(il(1)-1:, il(2)-1:, il(3)-1:)
    real, intent(in) :: a_vac(:), rhs_bc_vac(:), rho1d(:)
    real, intent(inout) :: phi1d(:)
    logical, intent(in) :: do_init, do_finalize
    integer(8), intent(inout) :: solver, grid, stencil, a, b, x
    real, optional, intent(in) :: phi_ext(il(1)-1:, il(2)-1:, il(3)-1:)
    logical, optional, intent(in) :: reuse_matrix
    real, optional, intent(inout) :: boundary_rhs(:)
    integer, optional, intent(out) :: status
    real, optional, intent(out) :: residual
    integer, optional, intent(in) :: max_iterations
    real, allocatable :: a_ep(:), rhs_ep(:), candidate(:)
    integer :: ierr, hypre_status, result, iteration_limit, i, j, k, row
    real :: volume, achieved_residual
    logical :: reuse
    real :: unused_rhs(1), unused_matrix(1)

    if (do_finalize) then
        ! D03 destroys only the handles in this branch.
        call sub_D03_hypre_3Draz_uniform(fcomm, il, iu, phi1d, unused_rhs, tolerance, &
            unused_matrix, periodic, .false., .false., .true., solver, grid, stencil, a, b, x, &
            hypre_status=hypre_status)
        result = solve_ok
        achieved_residual = 0.0
        if (hypre_status/=0) then
            result = hypre_failure
            achieved_residual = huge(achieved_residual)
        end if
        call report_result(fcomm,result,hypre_status,achieved_residual,status,residual)
        return
    end if

    if (size(phi1d) /= size(rho1d)) error stop 'D08: potential and charge sizes differ'
    if (.not. ieee_is_finite(tolerance) .or. tolerance <= 0.0) error stop 'D08: invalid solve tolerance'
    reuse = .false.
    if (present(reuse_matrix)) reuse = reuse_matrix
    iteration_limit = 200
    if (present(max_iterations)) iteration_limit = max_iterations
    if (iteration_limit<1) error stop 'D08: iteration limit must be positive'
    allocate(rhs_ep(size(rho1d)), candidate(size(phi1d)))
    candidate = phi1d
    if (reuse) then
        if (do_init) error stop 'D08: initialize before requesting matrix reuse'
        if (.not. present(boundary_rhs)) error stop 'D08: reuse needs the saved boundary load'
        if (any(iu < il) .or. product(iu-il+1) /= size(rho1d) .or. size(boundary_rhs) /= size(rho1d)) &
            error stop 'D08: invalid fixed-matrix local box or boundary load size'
        ! All ranks retain the initialized operator and its hierarchy. The saved
        ! load includes the electrode correction when phi_ext was supplied.
        row = 0
        do k = il(3), iu(3)
            do j = il(2), iu(2)
                do i = il(1), iu(1)
                    row = row + 1
                    volume = (rface_lo + (real(i-il(1)) + 0.5)*dr)*dr*da*dz
                    rhs_ep(row) = boundary_rhs(row) + rho1d(row)*volume/eps0
                end do
            end do
        end do
        allocate(a_ep(0))
    else
        allocate(a_ep(size(a_vac)))
        call sub_D08_ep_assemble(il, iu, rface_lo, dr, da, dz, eps0, kappa_guard, &
            a_vac, rhs_bc_vac, rho1d, a_ep, rhs_ep, phi_ext, boundary_rhs)
        ! PFMG owns a multigrid hierarchy for its current matrix. Destroy the
        ! hierarchy before D03 replaces that matrix; retain grid, stencil and
        ! vectors. Repeated setup on the old solver corrupts multi-step solves
        ! with HYPRE 2.31. Match D03 initialization settings for its new solver.
        if (.not. do_init) then
            call HYPRE_StructPFMGDestroy(solver,ierr)
            call HYPRE_StructPFMGCreate(fcomm,solver,ierr)
            call HYPRE_StructPFMGSetNonZeroGuess(solver,ierr)
            call HYPRE_StructPFMGSetPrintLevel(solver,0,ierr)
            call HYPRE_StructPFMGSetRelaxType(solver,2,ierr)
        end if
    end if

    call sub_D03_hypre_3Draz_uniform(fcomm, il, iu, candidate, rhs_ep, tolerance, a_ep, periodic, &
        do_init, .not. (do_init .or. reuse), .false., solver, grid, stencil, a, b, x, hypre_status, iteration_limit)

    result = hypre_failure
    achieved_residual = huge(achieved_residual)
    if (hypre_status==0 .or. hypre_status==HYPRE_ERROR_CONV) then
        ! Some PFMG versions return zero after reaching the iteration cap.
        ! Check the actual returned iterate, including its last correction.
        if (hypre_status/=0) call HYPRE_ClearError(HYPRE_ERROR_CONV,ierr)
        call measure_residual(fcomm,il,iu,a,b,x,rhs_ep,candidate,achieved_residual,result)
        if (result==solve_ok) then
            if (hypre_status==HYPRE_ERROR_CONV .or. achieved_residual>tolerance) result = not_converged
        end if
    end if
    if (result==solve_ok) phi1d = candidate
    call report_result(fcomm,result,hypre_status,achieved_residual,status,residual)
end subroutine sub_D08_ep_solve


! 2026-12-06 23:22 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:25 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:50 +08:00 | Zhijun Zhou | edit
! Contributor: Zhijun Zhou, 2026-12-13 19:38 +08:00
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:09 +08:00 | Zhijun Zhou | original interface
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
