!> @file mod_D08_ep_fieldstep.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Expose the collective potential solve and keep residual checks private.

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

    include "sub_D08_ep_solve.f90"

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
! 2026-12-06 23:09 +08:00 | Zhijun Zhou | original interface
! 2026-12-06 23:22 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:25 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:50 +08:00 | Zhijun Zhou | edit
! Contributor: Zhijun Zhou, 2026-12-13 19:38 +08:00
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
