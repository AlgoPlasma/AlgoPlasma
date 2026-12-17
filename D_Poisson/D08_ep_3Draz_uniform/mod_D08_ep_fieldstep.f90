!> @file mod_D08_ep_fieldstep.f90
!> @brief Assemble and solve one effective-potential field step using D03 PFMG.
!> @author Zhijun Zhou (Codex-assisted), 2026-12-06 23:09 +08:00
module mod_D08_ep_fieldstep
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    use, intrinsic :: iso_fortran_env, only: error_unit
    use mpi, only: MPI_Allreduce, MPI_Comm_rank, MPI_Barrier, MPI_Abort, MPI_DOUBLE_PRECISION, MPI_SUM
    use mod_D03_hypre_3Draz_uniform, only: sub_D03_hypre_3Draz_uniform
    use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_assemble
    implicit none
    private
    public :: sub_D08_ep_solve

    integer, parameter :: solve_ok = 0, not_converged = 1, hypre_failure = 2
    include "HYPRE_error_f.h"
contains

    !> @brief Advance the electrostatic field after depositing the species densities.
    !> @author Zhijun Zhou (Codex-assisted), 2026-12-06 23:09 +08:00
    !> @note Use 8-byte default REAL and retain all six HYPRE handles between calls.
    !> @note Call collectively on fcomm. Cache D03 vacuum geometry and the RHS
    !> for zero volume charge. Supply the EP kappa including exchanged face halos.
    !> First call with do_init, then call with both flags false on the same grid.
    !> Set do_finalize alone on the last, release-only call and before MPI_Finalize.
    !> phi1d is the initial guess and receives the effective potential in volts.
    !> The optional electrode reference has the same halo layout as kappa_guard.
    !> @param[in]     fcomm            Fortran MPI communicator shared by all participating ranks.
    !> @param[in]     il               Inclusive lower local indices (r, alpha, z).
    !> @param[in]     iu               Inclusive upper local indices. N is the number of owned cells.
    !> @param[in]     rface_lo         Radius of the local inner face (m).
    !> @param[in]     dr               Radial spacing (m).
    !> @param[in]     da               Azimuthal spacing (rad).
    !> @param[in]     dz               Axial spacing (m).
    !> @param[in]     eps0             Vacuum permittivity (F/m).
    !> @param[in]     periodic         Three global period lengths in cells; zero on each nonperiodic axis.
    !> @param[in]     kappa_guard      3D coefficient field on il-1:iu+1 with connected face halos filled.
    !> @param[in]     a_vac            D03 vacuum matrix with seven entries per owned cell.
    !> @param[in]     rhs_bc_vac       D03 boundary load at zero volume charge (N entries).
    !> @param[in]     rho1d            Signed net density (C/m^3), N cells with radius fastest.
    !> @param[in]     tolerance        Residual limit relative to the RHS norm, or absolute for a zero RHS.
    !> @param[in,out] phi1d            N potentials (V); input initial guess, replaced only on successful convergence.
    !> @param[in]     do_init          True on the first solve only.
    !> @param[in]     do_finalize      True on the release-only call before MPI finalization.
    !> @param[in,out] solver           PFMG solver handle.
    !> @param[in,out] grid             HYPRE grid handle.
    !> @param[in,out] stencil          Seven-point stencil handle.
    !> @param[in,out] a                System matrix handle.
    !> @param[in,out] b                Right-hand side vector handle.
    !> @param[in,out] x                Solution vector handle.
    !> @param[in]     phi_ext          Optional vacuum electrode potential (V) on the same guarded box as kappa_guard.
    !> @param[in]     reuse_matrix     Optional collective flag. True updates only the volume charge of an existing solve.
    !> @param[in,out] boundary_rhs     Optional N-cell boundary load. Written during assembly, required as input for reuse.
    !> @param[out]    status           Optional collective code: 0 success, 1 nonconvergence, 2 HYPRE/numerical error.
    !> Either supply status on all ranks or omit it on all ranks to abort collectively on solver failure.
    !> @param[out]    residual         Optional final norm of b-A*x, relative to b unless b is zero.
    !> It is zero on successful finalization and huge if unavailable after a backend error.
    !> @param[in]     max_iterations   Optional positive PFMG iteration limit (default 200 per solve).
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

    subroutine measure_residual(fcomm,il,iu,a,b,x,rhs,candidate,relative_norm,result)
        integer, intent(in) :: fcomm, il(3), iu(3)
        integer(8), intent(in) :: a,b,x
        real, intent(in) :: rhs(:), candidate(:)
        real, intent(out) :: relative_norm
        integer, intent(out) :: result
        integer :: ierr, mpi_err
        real :: defect(size(rhs)), local_squares(3), squares(3)

        ! Use b as workspace and restore its original values for the caller.
        defect = 0.0
        call HYPRE_StructMatrixMatvec(-1.0,a,x,1.0,b,ierr)
        call HYPRE_StructVectorGetBoxValues(b,il,iu,defect,ierr)
        call HYPRE_StructVectorSetBoxValues(b,il,iu,rhs,ierr)
        call HYPRE_StructVectorAssemble(b,ierr)
        local_squares = 0.0
        if (ierr/=0 .or. .not. all(ieee_is_finite(candidate)) .or. .not. all(ieee_is_finite(defect))) then
            local_squares(3) = 1.0
        else
            local_squares(1:2) = [dot_product(defect,defect), dot_product(rhs,rhs)]
        end if
        call MPI_Allreduce(local_squares,squares,size(squares),MPI_DOUBLE_PRECISION,MPI_SUM,fcomm,mpi_err)
        relative_norm = huge(relative_norm)
        result = hypre_failure
        if (squares(3)>0.0 .or. .not. all(ieee_is_finite(squares))) return
        relative_norm = sqrt(squares(1))
        if (squares(2)>0.0) relative_norm = relative_norm/sqrt(squares(2))
        if (ieee_is_finite(relative_norm)) result = solve_ok
    end subroutine measure_residual

    subroutine report_result(fcomm,result,hypre_status,achieved_residual,status,residual)
        integer, intent(in) :: fcomm, result, hypre_status
        real, intent(in) :: achieved_residual
        integer, optional, intent(out) :: status
        real, optional, intent(out) :: residual
        integer :: ierr, rank

        if (present(residual)) residual = achieved_residual
        if (result/=solve_ok) call HYPRE_ClearAllErrors(ierr)
        if (present(status)) then
            status = result
        else if (result/=solve_ok) then
            call MPI_Comm_rank(fcomm,rank,ierr)
            if (rank==0) then
                write(error_unit,'(a,i0,a,i0,a,es12.4)') 'D08 solver failed (status ', result, &
                    ', HYPRE flags ', hypre_status, '), residual norm = ', achieved_residual
                flush(error_unit)
            end if
            call MPI_Barrier(fcomm,ierr)
            call MPI_Abort(fcomm,result,ierr)
        end if
    end subroutine report_result
end module mod_D08_ep_fieldstep
! 2026-12-06 23:22 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! 2026-12-06 23:25 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! 2026-12-06 23:50 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! Contributor: Zhijun Zhou (Codex-assisted), 2026-12-13 19:38 +08:00
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! 2026-12-17 10:39 +08:00 | Zhijun Zhou | edit (Codex-assisted)
