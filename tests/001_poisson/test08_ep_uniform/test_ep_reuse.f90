!> @file test_ep_reuse.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Compare charge-only updates with full matrix assembly.

! Compare a charge-only update to a freshly assembled matrix at every step.
program test_ep_reuse
    use mpi
    use mod_D03_hypre_3Draz_uniform, only: sub_D03_hypre_3Draz_uniform_A_mpi
    use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    implicit none
    type field_state
        integer(8) :: solver, grid, stencil, a, b, x
        real, allocatable :: phi(:), boundary(:)
    end type
    integer, parameter :: nr=16, na=16, nz=32, steps=24, repeats=5
    real, parameter :: pi=acos(-1.0), dr=1./nr, da=2*pi/na, dz=1./nz, tol=1.e-12
    type(field_state) :: full, cached
    integer :: rank, ranks, ierr, lo(3), hi(3), n, local_z, k, j, step, rep, which
    integer :: periodic(3)=[0,na,0], bc(6)=[3,3,0,0,2,2]
    real :: walls(6)=[0.,0.,0.,0.,1.,-2.], elapsed(2), timings(2,repeats), errors(2), start, zc
    real :: c1, c2, middle(2)
    real, allocatable :: av(:), bv(:), rho(:), kg(:,:,:), ext(:,:,:), base(:), exact(:), mode(:,:), load(:,:)
    logical :: neighbor(6)

    call MPI_Init(ierr)
    call MPI_Comm_rank(MPI_COMM_WORLD,rank,ierr)
    call MPI_Comm_size(MPI_COMM_WORLD,ranks,ierr)
    if (mod(nz,ranks)/=0) error stop 'MPI rank count must divide nz'
    call HYPRE_Initialize(ierr)
    local_z=nz/ranks
    n=nr*na*local_z
    lo=[0,0,rank*local_z]
    hi=lo+[nr-1,na-1,local_z-1]
    neighbor=.false.
    neighbor(5)=rank>0
    neighbor(6)=rank<ranks-1
    allocate(av(7*n),bv(n),rho(n),exact(n),base(n),mode(n,2),load(n,2))
    allocate(kg(nr+2,na+2,0:local_z+1),ext(nr+2,na+2,0:local_z+1))
    allocate(full%phi(n),cached%phi(n),cached%boundary(n))
    rho=0.
    call sub_D03_hypre_3Draz_uniform_A_mpi(lo,hi,1.,1.,dr,da,dz,periodic,neighbor,bc,walls,av,rho,bv)
    do k=0,local_z+1
        zc=(lo(3)+k-0.5)*dz
        ext(:,:,k)=1.-3.*zc  ! vacuum electrode potential for 1 V and -2 V plates
    end do
    errors=0.
    do rep=1,repeats
        full%phi=0.
        cached%phi=0.
        call set_coefficient(0.25)
        call set_charge(0)
        call solve(full,.true.,.false.)
        call solve(cached,.true.,.true.)
        call check_potential()
        call set_charge(1)
        call solve(full,.false.,.false.)
        call solve(cached,.false.,.true.,reuse=.true.)
        call check_potential()

        ! Rebuild after changing kappa; this also refreshes the nonzero boundary load.
        call set_coefficient(1.0)
        call set_charge(2)
        call solve(full,.false.,.false.)
        call solve(cached,.false.,.true.)
        call check_potential()
        elapsed=0.
        do step=1,steps
            call set_charge(step+2)
            ! Alternate order to balance warm-up and rank scheduling. Time the D08 calls only.
            do j=0,1
                which=1+mod(j+rep+step,2)
                call MPI_Barrier(MPI_COMM_WORLD,ierr)
                start=MPI_Wtime()
                if (which==1) then
                    call solve(full,.false.,.false.)
                else
                    call solve(cached,.false.,.true.,reuse=.true.)
                end if
                elapsed(which)=elapsed(which)+(MPI_Wtime()-start)
            end do
            call check_potential()
        end do
        call MPI_Allreduce(elapsed,timings(:,rep),2,MPI_DOUBLE_PRECISION,MPI_MAX,MPI_COMM_WORLD,ierr)
        call solve(full,.false.,.false.,finish=.true.)
        call solve(cached,.false.,.true.,finish=.true.)
    end do
    call MPI_Allreduce(MPI_IN_PLACE,errors,2,MPI_DOUBLE_PRECISION,MPI_MAX,MPI_COMM_WORLD,ierr)
    if (maxval(errors)>1.e-8) error stop 'charge-only solution mismatch'
    if (rank==0) then
        do which=1,2
            middle(which)=median(timings(which,:))
        end do
        print '(a,2es14.5)', 'maximum |reuse-rebuild| and |reuse-exact| (V): ',errors
        print '(a,i0,a,i0,a,i0,a)', 'timing: ',ranks,' ranks, 16x16x32 cells, ',steps,' charge updates, ',repeats,' repeats'
        print '(a,5f10.5)','rebuild (s): ',timings(1,:)
        print '(a,5f10.5)','reuse   (s): ',timings(2,:)
        print '(a,2f10.5,a,f7.3)','median rebuild/reuse (s): ',middle,'  ratio: ',middle(1)/middle(2)
        print '(a)', 'RESULT: PASS (charge-only update and coefficient refresh)'
    end if
    call HYPRE_Finalize(ierr)
    call MPI_Finalize(ierr)

contains

    subroutine set_coefficient(slope)
        real, intent(in) :: slope
        integer :: iz, m, first, last, global_k
        real :: center, val, left, right, km, kp, kc
        do iz=0,local_z+1
            kg(:,:,iz)=2.+slope*(lo(3)+iz-0.5)*dz
        end do
        do iz=1,local_z
            global_k=lo(3)+iz
            center=(global_k-0.5)*dz
            first=(iz-1)*nr*na+1
            last=iz*nr*na
            base(first:last)=1.-3.*center
            kc=2.+slope*center
            km=kc-0.5*slope*dz
            kp=kc+0.5*slope*dz
            ! At the grounded ends of the space-charge potential the wall coefficient is kc.
            if (global_k==1) km=kc
            if (global_k==nz) kp=kc
            do m=1,2
                val=sin(m*pi*center)
                left=sin(m*pi*(center-dz))
                right=sin(m*pi*(center+dz))
                mode(first:last,m)=val
                load(first:last,m)=(km*(val-left)+kp*(val-right))/dz**2
            end do
        end do
    end subroutine

    subroutine set_charge(t)
        integer, intent(in) :: t
        c1=sin(0.31*t+0.2)
        c2=0.3*cos(0.16*t)
        rho=c1*load(:,1)+c2*load(:,2)
        exact=base+c1*mode(:,1)+c2*mode(:,2)
    end subroutine

    subroutine solve(state,init,cache, reuse,finish)
        type(field_state), intent(inout) :: state
        logical, intent(in) :: init,cache
        logical, optional, intent(in) :: reuse,finish
        logical :: reuse_now,done
        integer(8) :: old_matrix,old_solver
        reuse_now=.false.
        done=.false.
        if (present(reuse)) reuse_now=reuse
        if (present(finish)) done=finish
        if (reuse_now) then
            old_matrix=state%a
            old_solver=state%solver
        end if
        if (cache) then
            call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,1.,dr,da,dz,1.,periodic,kg,av,bv,rho,tol,state%phi, &
                init,done,state%solver,state%grid,state%stencil,state%a,state%b,state%x,ext, &
                reuse_matrix=reuse_now,boundary_rhs=state%boundary)
        else
            call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,1.,dr,da,dz,1.,periodic,kg,av,bv,rho,tol,state%phi, &
                init,done,state%solver,state%grid,state%stencil,state%a,state%b,state%x,ext)
        end if
        if (reuse_now) then
            if (old_matrix/=state%a .or. old_solver/=state%solver) error stop 'reuse changed a HYPRE handle'
        end if
    end subroutine

    subroutine check_potential()
        if (.not.all(ieee_is_finite(cached%phi)) .or. .not.all(ieee_is_finite(full%phi))) &
            error stop 'nonfinite D08 solution'
        errors(1)=max(errors(1),maxval(abs(cached%phi-full%phi)))
        errors(2)=max(errors(2),maxval(abs(cached%phi-exact)))
    end subroutine

    real function median(values)
        real, intent(in) :: values(:)
        real :: work(size(values))
        integer :: i, low
        work=values
        do i=1,size(work)/2+1
            low=i-1+minloc(work(i:),dim=1)
            median=work(low)
            work(low)=work(i)
        end do
    end function
end program test_ep_reuse
! 2026-12-06 23:49 +08:00 | Zhijun Zhou | edit
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
