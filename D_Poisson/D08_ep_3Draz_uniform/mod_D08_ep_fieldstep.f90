!> @file mod_D08_ep_fieldstep.f90
!> @brief Assemble and solve one effective-potential field step using D03 PFMG.
!> @author OpenAI Codex (2026-12-06 23:09 +08:00)
module mod_D08_ep_fieldstep
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    use mod_D03_hypre_3Draz_uniform, only: sub_D03_hypre_3Draz_uniform
    use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_assemble
    implicit none
    private
    public :: sub_D08_ep_solve
contains

    !> @brief Advance the electrostatic field after depositing the species densities.
    !> @details Call collectively on fcomm. Cache D03 vacuum geometry and the RHS
    !> for zero volume charge. Supply the EP kappa including exchanged face halos.
    !> First call with do_init, then call with both flags false on the same grid.
    !> Set do_finalize alone on the last, release-only call and before MPI_Finalize.
    !> phi1d is the initial guess and receives the effective potential in volts.
    !> The optional electrode reference has the same halo layout as kappa_guard.
    !> @param[in] fcomm Fortran MPI communicator shared by all participating ranks.
    !> @param[in] il,iu Inclusive local index bounds (r,alpha,z); N is the local cell count.
    !> @param[in] rface_lo,dr,da,dz Local inner radius (m) and uniform widths (m, rad, m).
    !> @param[in] eps0 Vacuum permittivity (F/m).
    !> @param[in] periodic Three global period lengths in cells; zero on each nonperiodic axis.
    !> @param[in] kappa_guard 3D coefficient field on il-1:iu+1 with connected face halos filled.
    !> @param[in] a_vac,rhs_bc_vac D03 matrix (7*N entries) and load (N entries) assembled at zero volume charge.
    !> @param[in] rho1d Signed net density (C/m^3), N cells with radius fastest.
    !> @param[in] tolerance Relative HYPRE solver tolerance.
    !> @param[in,out] phi1d N potentials (V); input initial guess and output local solution.
    !> @param[in] do_init,do_finalize Initialize on first solve, finalize on release-only call, both false on updates.
    !> @param[in,out] solver,grid,stencil,a,b,x Caller-owned HYPRE handles; pass current values through all calls.
    !> @param[in] phi_ext Optional vacuum electrode potential (V) on the same guarded box as kappa_guard.
    !> @param[in] reuse_matrix Optional collective flag. True updates only the volume charge of an existing solve.
    !> @param[in,out] boundary_rhs Optional N-cell boundary load. Written during assembly, required as input for reuse.
    subroutine sub_D08_ep_solve(fcomm, il, iu, rface_lo, dr, da, dz, eps0, periodic, &
            kappa_guard, a_vac, rhs_bc_vac, rho1d, tolerance, phi1d, do_init, do_finalize, &
            solver, grid, stencil, a, b, x, phi_ext, reuse_matrix, boundary_rhs)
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
        real, allocatable :: a_ep(:), rhs_ep(:)
        integer :: ierr, i, j, k, row
        real :: volume
        logical :: reuse
        real :: unused_rhs(1), unused_matrix(1)

        if (do_finalize) then
            ! D03 destroys only the handles in this branch.
            call sub_D03_hypre_3Draz_uniform(fcomm, il, iu, phi1d, unused_rhs, tolerance, &
                unused_matrix, periodic, .false., .false., .true., solver, grid, stencil, a, b, x)
            return
        end if

        if (size(phi1d) /= size(rho1d)) error stop 'D08: potential and charge sizes differ'
        if (.not. ieee_is_finite(tolerance) .or. tolerance <= 0.0) error stop 'D08: invalid solve tolerance'
        reuse = .false.
        if (present(reuse_matrix)) reuse = reuse_matrix
        allocate(rhs_ep(size(rho1d)))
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
            call sub_D03_hypre_3Draz_uniform(fcomm, il, iu, phi1d, rhs_ep, tolerance, unused_matrix, &
                periodic, .false., .false., .false., solver, grid, stencil, a, b, x)
            return
        end if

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
        call sub_D03_hypre_3Draz_uniform(fcomm, il, iu, phi1d, rhs_ep, tolerance, a_ep, periodic, &
            do_init, .not. do_init, .false., solver, grid, stencil, a, b, x)
    end subroutine sub_D08_ep_solve
end module mod_D08_ep_fieldstep
! Contributor: OpenAI Codex, 2026-12-06 23:22 +08:00
! Contributor: OpenAI Codex, 2026-12-06 23:25 +08:00
! Contributor: OpenAI Codex, 2026-12-06 23:50 +08:00
