!> @file test_ep_nonconvergence.f90
!> @author Zhijun ZHOU (2026/12/13)
!> @brief Reject an unconverged potential and check both restart paths.

! Force a failed PFMG solve, then verify that D08 can retry on the same grid.
program test_ep_nonconvergence
    use mpi
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    use mod_D03_hypre_3Draz_uniform, only: sub_D03_hypre_3Draz_uniform_A_mpi
    use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
    implicit none

    integer, parameter :: nr=32, na=16, nz=16
    real, parameter :: rlo=1., dr=1./nr, pi=acos(-1.), da=2*pi/na, dz=1./nz
    real, parameter :: tolerance=1.e-8, recovery_tolerance=1.e-10
    integer, parameter :: periodic(3)=[0,na,0], bc(6)=[3,3,0,0,2,2]
    real, parameter :: walls(6)=0.
    integer :: rank, ranks, ierr, local_nz, n, lo(3), hi(3), i,j,k,gz,row,status
    integer(8) :: solver, grid, stencil, matrix, b, x
    real, allocatable :: a0(:), bc0(:), rho(:), phi(:), kappa(:,:,:), boundary(:), reference(:)
    real :: residual, eigenvalue, local_error, global_error
    logical :: neighbor(6)

    call MPI_Init(ierr)
    call MPI_Comm_rank(MPI_COMM_WORLD,rank,ierr)
    call MPI_Comm_size(MPI_COMM_WORLD,ranks,ierr)
    if (mod(nz,ranks)/=0) error stop 'MPI rank count must divide nz'
    call HYPRE_Initialize(ierr)

    local_nz=nz/ranks
    n=nr*na*local_nz
    lo=[1,1,1+rank*local_nz]
    hi=[nr,na,lo(3)+local_nz-1]
    neighbor=[.false.,.false.,.false.,.false.,rank>0,rank<ranks-1]
    allocate(a0(7*n),bc0(n),rho(n),phi(n),kappa(0:nr+1,0:na+1,0:local_nz+1),boundary(n),reference(n))
    rho=0.
    call sub_D03_hypre_3Draz_uniform_A_mpi(lo,hi,rlo,1.,dr,da,dz,periodic,neighbor,bc,walls,a0,rho,bc0)

    ! A high-coefficient block exercises the variable-coefficient operator.
    ! The one-iteration cap makes failure reproducible.
    do k=0,local_nz+1
        gz=max(0,min(nz-1,lo(3)+k-2))
        do j=0,na+1
            do i=0,nr+1
                kappa(i,j,k)=merge(1000.,1.,i>=9 .and. i<=24 .and. j>=5 .and. j<=12 .and. gz>=4 .and. gz<12)
            end do
        end do
    end do
    row=0
    do k=lo(3),hi(3)
        do j=1,na
            do i=1,nr
                row=row+1
                reference(row)=sin(pi*(k-0.5)*dz)
                rho(row)=reference(row)*(1.+0.1*cos(2*pi*(j-0.5)/na))
            end do
        end do
    end do
    phi=0.01*reference
    call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,rlo,dr,da,dz,1.,periodic,kappa,a0,bc0,rho, &
        tolerance,phi,.true.,.false.,solver,grid,stencil,matrix,b,x, &
        boundary_rhs=boundary,status=status,residual=residual,max_iterations=1)
    if (status/=1 .or. .not.ieee_is_finite(residual) .or. residual<=tolerance) &
        error stop 'D08 did not report an out-of-tolerance PFMG solve'
    if (rank==0) print '(a,es12.4)', 'D08 failed solve relative residual: ',residual

    ! The rejected field remains the initial guess on the caller's side.
    if (any(phi/=0.01*reference)) error stop 'D08 overwrote the initial guess after failure'
    phi=0.
    rho=0.
    call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,rlo,dr,da,dz,1.,periodic,kappa,a0,bc0,rho, &
        tolerance,phi,.false.,.false.,solver,grid,stencil,matrix,b,x,reuse_matrix=.true., &
        boundary_rhs=boundary,status=status,residual=residual)
    if (status/=0 .or. any(phi/=0.)) error stop 'D08 could not reuse the matrix after failure'

    ! Switching back to a uniform coefficient gives a known nonzero solution.
    ! This exercises a matrix refresh and checks that the failure did not
    ! leave an error flag or iteration cap on the next solve.
    kappa=1.
    eigenvalue=(2*sin(pi*dz/2)/dz)**2
    rho=eigenvalue*reference
    call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,rlo,dr,da,dz,1.,periodic,kappa,a0,bc0,rho, &
        recovery_tolerance,phi,.false.,.false.,solver,grid,stencil,matrix,b,x,status=status,residual=residual)
    if (status/=0 .or. .not.ieee_is_finite(residual) .or. residual>recovery_tolerance) &
        error stop 'D08 did not converge after refreshing the matrix'
    local_error=maxval(abs(phi-reference))
    call MPI_Allreduce(local_error,global_error,1,MPI_DOUBLE_PRECISION,MPI_MAX,MPI_COMM_WORLD,ierr)
    if (.not.ieee_is_finite(global_error) .or. global_error>1.e-8) &
        error stop 'D08 retry differs from the discrete exact solution'

    call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,rlo,dr,da,dz,1.,periodic,kappa,a0,bc0,rho, &
        tolerance,phi,.false.,.true.,solver,grid,stencil,matrix,b,x)
    if (rank==0) print '(a)', 'RESULT: PASS (reject nonconvergence and retry)'
    call HYPRE_Finalize(ierr)
    call MPI_Finalize(ierr)
end program test_ep_nonconvergence
! Contributor: Zhijun Zhou, 2026-12-13 19:37 +08:00
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
