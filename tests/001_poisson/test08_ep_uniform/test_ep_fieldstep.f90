!> @file test_ep_fieldstep.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Verify the annular potential and the fixed-charge response.

! Contributor: Zhijun Zhou, 2026-12-06 23:11 +08:00
program test_ep_fieldstep
    use mpi
    use mod_D03_hypre_3Draz_uniform, only: sub_D03_hypre_3Draz_uniform_A_mpi
    use mod_D08_ep_fieldstep
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    implicit none
    integer, parameter :: nr=4, na=8, nz=16
    real, parameter :: dr=0.25, dz=1.0/nz, pi=acos(-1.0), da=2*pi/na, eps0=1.0
    integer :: rank, nproc, ierr, il(3), iu(3), periodic(3), bc(6), nloc, nzloc
    integer :: step, k, i, j, row
    real :: bc_value(6), eigenvalue, error_max, error_global, material
    real, allocatable :: phi(:), target(:), rho(:), a0(:), b0(:), kg(:,:,:)
    logical :: neighbor(6)
    integer(8) :: solver, grid, stencil, a, b, x

    call MPI_Init(ierr)
    call MPI_Comm_rank(MPI_COMM_WORLD,rank,ierr)
    call MPI_Comm_size(MPI_COMM_WORLD,nproc,ierr)
    if (mod(nz,nproc)/=0) error stop 'MPI rank count must divide nz'
    call HYPRE_Initialize(ierr)
    nzloc = nz/nproc
    nloc = nr*na*nzloc
    il = [0,0,rank*nzloc]
    iu = il+[nr-1,na-1,nzloc-1]
    periodic = [0,na,0]
    bc = [3,3,0,0,2,2]  ! insulated radial walls, periodic angle, grounded end plates
    bc_value = 0.0
    neighbor = .false.
    neighbor(5) = rank>0
    neighbor(6) = rank<nproc-1
    allocate(phi(nloc), target(nloc), rho(nloc), a0(7*nloc), b0(nloc), kg(nr+2,na+2,nzloc+2))
    rho = 0.0
    call sub_D03_hypre_3Draz_uniform_A_mpi(il,iu,1.0,eps0,dr,da,dz,periodic,neighbor,bc,bc_value,a0,rho,b0)

    ! This cell-centred sine is a discrete eigenfunction even at the grounded end plates.
    eigenvalue = (2*sin(pi*dz/2)/dz)**2
    row = 0
    do k=il(3),iu(3)
        do j=il(2),iu(2)
            do i=il(1),iu(1)
                row = row+1
                target(row) = sin(pi*(k+0.5)*dz)
            end do
        end do
    end do
    rho = eps0*eigenvalue*target
    phi = 0.0
    do step=1,2
        material = real(step**2)
        kg = material
        call sub_D08_ep_solve(MPI_COMM_WORLD,il,iu,1.0,dr,da,dz,eps0,periodic,kg,a0,b0,rho, &
             1.e-12,phi,step==1,.false.,solver,grid,stencil,a,b,x)
        if (.not. all(ieee_is_finite(phi))) error stop 'nonfinite potential'
        error_max = maxval(abs(phi-target/material))
        call MPI_Allreduce(error_max,error_global,1,MPI_DOUBLE_PRECISION,MPI_MAX,MPI_COMM_WORLD,ierr)
        if (rank==0) print '(a,f4.1,a,es12.4)', 'kappa=', material, ' maximum potential error=', error_global
        if (error_global>1.e-9) error stop 'EP field step failed discrete sine check'
    end do
    call sub_D08_ep_solve(MPI_COMM_WORLD,il,iu,1.0,dr,da,dz,eps0,periodic,kg,a0,b0,rho, &
         1.e-12,phi,.false.,.true.,solver,grid,stencil,a,b,x)
    call check_annulus()
    call HYPRE_Finalize(ierr)
    if (rank==0) print '(a)', 'D08 HYPRE field step: PASS'
    call MPI_Finalize(ierr)
contains

    ! Axisymmetric total-potential problem in normalized units: r in [1,2],
    ! kappa=r, rho=0, inner/outer potentials 1/0. Then r*kappa*dphi/dr
    ! is constant, giving phi=2/r-1. Refine r at fixed angular/axial size.
    subroutine check_annulus()
        use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
        integer, parameter :: levels(3)=[32,64,128], nt=8, nz_ann=4
        integer :: l, nr_global, nr_local, cell, lo(3), hi(3), idx, nrows
        real :: h, rlo, rc, err, prev, order
        real, allocatable :: density(:,:,:), guard(:,:,:)
        real, allocatable :: sol(:), geom(:), boundary(:), zero(:), exact(:), slice(:)
        logical :: peers(6)

        prev=0.
        do l=1,size(levels)
            nr_global=levels(l)
            nr_local=nr_global/nproc
            nrows=nr_local*nt*nz_ann
            h=1./nr_global
            lo=[rank*nr_local,0,0]
            hi=lo+[nr_local-1,nt-1,nz_ann-1]
            rlo=1.+lo(1)*h
            peers=.false.
            peers(1)=rank>0
            peers(2)=rank<nproc-1
            allocate(density(0:nr_local+1,0:nt+1,0:nz_ann+1),guard(0:nr_local+1,0:nt+1,0:nz_ann+1))
            allocate(exact(nrows),sol(nrows),zero(nrows))
            allocate(geom(7*nrows),boundary(nrows),slice(nr_global))
            do cell=0,nr_local+1
                rc=rlo+(cell-0.5)*h
                ! Equal species densities cancel the volume charge; normalized
                ! me=1, mi=16, |q|=eps0=dt=1, C_EP=4 give kappa=r.
                density(cell,:,:)=max(rc-1.,0.)/(1.+1./16.)
            end do
            call sub_D08_ep_kappa(density,density,-1.,1.,1.,16.,1.,1.,4.,guard)
            do idx=1,nrows
                rc=rlo+(mod(idx-1,nr_local)+0.5)*h
                exact(idx)=2./rc-1.
            end do
            sol=0.
            zero=0.
            call sub_D03_hypre_3Draz_uniform_A_mpi(lo,hi,rlo,1.,h,2*pi/nt,1./nz_ann, &
                [0,nt,nz_ann],peers,[2,2,0,0,0,0],[1.,0.,0.,0.,0.,0.],geom,zero,boundary)
            call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,rlo,h,2*pi/nt,1./nz_ann,1.,[0,nt,nz_ann], &
                guard,geom,boundary,zero,1.e-12,sol,.true.,.false.,solver,grid,stencil,a,b,x)
            if (.not.all(ieee_is_finite(sol))) error stop 'nonfinite annular potential'
            err=maxval(abs(sol-exact))
            call MPI_Allreduce(MPI_IN_PLACE,err,1,MPI_DOUBLE_PRECISION,MPI_MAX,MPI_COMM_WORLD,ierr)
            if (rank==0) print '(a,i3,a,es14.6)', 'annulus cells=',nr_global,' max_error=',err
            if (err<=0. .or. err>0.5*h**2) error stop 'annular potential exceeds error bound'
            if (l>1) then
                order=log(prev/err)/log(2.)
                if (rank==0) print '(a,f7.4)', 'annulus observed order=',order
                if (order<1.8) error stop 'annular refinement order is too low'
            end if
            if (l==1) then
                call MPI_Gather(sol(1:nr_local),nr_local,MPI_DOUBLE_PRECISION,slice,nr_local, &
                    MPI_DOUBLE_PRECISION,0,MPI_COMM_WORLD,ierr)
                if (rank==0) then
                    do cell=1,nr_global
                        rc=1.+(cell-0.5)*h
                        print '(a,3(1x,es17.9))','annulus profile',rc,slice(cell),2./rc-1.
                    end do
                end if
            end if
            prev=err
            call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,rlo,h,2*pi/nt,1./nz_ann,1.,[0,nt,nz_ann], &
                guard,geom,boundary,zero,1.e-12,sol,.false.,.true.,solver,grid,stencil,a,b,x)
            deallocate(density,guard,sol,geom,boundary,zero,exact,slice)
        end do
    end subroutine check_annulus
end program test_ep_fieldstep
! 2026-12-06 23:21 +08:00 | Zhijun Zhou | edit
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
