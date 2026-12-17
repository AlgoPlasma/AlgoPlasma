!> @file test_ep_oscillation.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Compare the cold-electron mode with its discrete frequency.

! Longitudinal, linear cold-electron oscillation. The fixed ions neutralize
! the equilibrium; normalized n0 = |qe| = me = eps0 = omega_pe = Lz = 1.
program test_ep_oscillation
    use mpi
    use mod_D03_hypre_3Draz_uniform, only: sub_D03_hypre_3Draz_uniform_A_mpi
    use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
    use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    implicit none
    integer, parameter :: nr=4, na=8, nz=16, nsteps=96
    real, parameter :: pi=acos(-1.0), dr=0.25, da=2*pi/na, dz=1.0/nz
    real, parameter :: kh=2*sin(pi*dz)/dz, amplitude=1.e-5, cep=4.0
    integer :: rank, nproc, ierr, il(3), iu(3), nzloc, nloc, k, row
    integer :: periodic(3)=[0,na,0], bc(6)=[3,3,0,0,2,2]
    real :: bc_value(6)=0.0
    logical :: neighbor(6)
    real, allocatable :: phi(:), rho(:), mode(:), a0(:), b0(:)
    real, allocatable :: ne(:,:,:), ni(:,:,:), kg(:,:,:)
    integer(8) :: solver, grid, stencil, a, b, x

    call MPI_Init(ierr)
    call MPI_Comm_rank(MPI_COMM_WORLD,rank,ierr)
    call MPI_Comm_size(MPI_COMM_WORLD,nproc,ierr)
    if (mod(nz,nproc)/=0) error stop 'The number of ranks must divide nz'
    call HYPRE_Initialize(ierr)
    nzloc=nz/nproc
    nloc=nr*na*nzloc
    il=[0,0,rank*nzloc]
    iu=il+[nr-1,na-1,nzloc-1]
    neighbor=.false.
    neighbor(5)=rank>0
    neighbor(6)=rank<nproc-1
    allocate(phi(nloc),rho(nloc),mode(nloc),a0(7*nloc),b0(nloc))
    allocate(ne(nr+2,na+2,nzloc+2),ni(nr+2,na+2,nzloc+2),kg(nr+2,na+2,nzloc+2))
    rho=0.0
    call sub_D03_hypre_3Draz_uniform_A_mpi(il,iu,1.0,1.0,dr,da,dz,periodic,neighbor,bc,bc_value,a0,rho,b0)
    do k=il(3),iu(3)
        row=(k-il(3))*nr*na
        mode(row+1:row+nr*na)=cos(2*pi*(k+0.5)*dz)
    end do
    ! A uniform background makes all coefficient halos known analytically.
    ! Only mobile species contribute to susceptibility.
    ne=1.0
    ni=0.0
    call oscillate(0.2, reuse_fixed_matrix=.true.)
    call oscillate(3.0, reuse_fixed_matrix=.false.)
    call HYPRE_Finalize(ierr)
    if (rank==0) print '(a)', 'RESULT: PASS (linear cold-electron oscillation)'
    call MPI_Finalize(ierr)

contains
    subroutine oscillate(dt, reuse_fixed_matrix)
        logical, intent(in) :: reuse_fixed_matrix
        real, intent(in) :: dt
        real :: boundary_load(nloc)
        real :: history(0:nsteps), displacement, velocity, lhs, rhs, electric
        real :: measured, expected, relative_error, peak, local_sum, global_sum
        integer :: step

        call sub_D08_ep_kappa(ne,ni,-1.0,1.0,1.0,1.0,dt,1.0,cep,kg)
        phi=0.0
        displacement=amplitude
        velocity=0.0
        peak=0.0
        do step=0,nsteps
            ! Face displacement X*sin(2*pi*z) vanishes at both grounded plates.
            ! Linear charge perturbation is +div(xi) at cell centres.
            rho=kh*displacement*mode
            call sub_D08_ep_solve(MPI_COMM_WORLD,il,iu,1.0,dr,da,dz,1.0,periodic,kg,a0,b0,rho, &
                1.e-12,phi,step==0,.false.,solver,grid,stencil,a,b,x, &
                reuse_matrix=(step>0 .and. reuse_fixed_matrix),boundary_rhs=boundary_load)
            if (.not.all(ieee_is_finite(phi))) then
                print *, 'Nonfinite potential at step, dt, X',step,dt,displacement
                error stop 'Nonfinite cold-plasma potential'
            end if

            ! Extract the cosine potential amplitude (mean cos^2 = 1/2).
            ! Its negative face gradient has sine amplitude +kh*phi_cosine.
            local_sum=dot_product(phi,mode)
            call MPI_Allreduce(local_sum,global_sum,1,MPI_DOUBLE_PRECISION,MPI_SUM,MPI_COMM_WORLD,ierr)
            electric=2*kh*global_sum/(nr*na*nz)
            history(step)=electric
            peak=max(peak,abs(displacement)/amplitude)
            if (step==nsteps) exit
            ! Initial integer-time velocity is zero. Use the measured field
            ! for the first half kick, then ordinary leapfrog kicks and drifts.
            if (step==0) then
                velocity=-dt*electric/2
            else
                velocity=velocity-dt*electric
            end if
            displacement=displacement+dt*velocity
        end do
        call sub_D08_ep_solve(MPI_COMM_WORLD,il,iu,1.0,dr,da,dz,1.0,periodic,kg,a0,b0,rho, &
            1.e-12,phi,.false.,.true.,solver,grid,stencil,a,b,x)

        ! Fit E(n+1)+E(n-1) = 2*cos(omega*dt)*E(n) to the computed signal.
        lhs=dot_product(history(1:nsteps-1),history(2:nsteps)+history(0:nsteps-2))
        rhs=2*sum(history(1:nsteps-1)**2)
        if (rhs<=0 .or. abs(lhs)>rhs) error stop 'Missing oscillatory field signal'
        measured=acos(lhs/rhs)/dt
        expected=2*asin(dt/(2*sqrt(1+cep*dt**2/4)))/dt
        relative_error=abs(measured/expected-1)
        if (rank==0) print '(a,f4.1,4(a,es12.5))', 'omega_pe*dt=',dt,' measured=',measured, &
                ' expected=',expected,' relative error=',relative_error,' peak displacement ratio=',peak
        if (.not.ieee_is_finite(relative_error) .or. relative_error>1.e-6) error stop 'Incorrect EP frequency'
        if (.not.ieee_is_finite(peak) .or. peak>1+1.e-6) error stop 'Growing displacement'
    end subroutine oscillate
end program test_ep_oscillation
! 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:51 +08:00 | Zhijun Zhou | edit
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
