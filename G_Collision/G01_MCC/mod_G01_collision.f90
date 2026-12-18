!> @file mod_G01_collision.f90
!> @brief MPI null-collision routines for electron-neutral and equal-mass ion-neutral collisions.
!> @details Compile this module with preprocessing enabled. All MPI ranks participate in the rate reduction.
!> @author Lihuan XIE (2025/12/18)
!> @author Baisheng WANG (2026/12/17)

module mod_G01_collision

    implicit none
    private :: g01_bound, g01_setup, g01_candidates, g01_channel, g01_fail, g01_weights, g01_update_bound
    private :: g01_check_table, g01_check_zero
    private :: g01_scattering_basis, g01_scatter_direction

    ! Optional caller-owned cache. Separate instances are safe for interleaved species.
    type :: g01_rate_cache
        private
        real,allocatable :: table(:,:,:)
        real :: limits(3),bound
    end type

    contains

#   include "sub_G01_load_cross_section.f90"
#   include "sub_G01_collision1.f90"
#   include "sub_G01_collision2.f90"
#   include "sub_G01_electron.f90"
#   include "fun_G01_cross_section.f90"

    subroutine g01_update_bound(table,emin,emax,scale,rate,cache,nu_max,disabled)
        use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
        real,intent(in) :: table(:,:,:),emin,emax,scale
        real,intent(out) :: rate
        logical,intent(out) :: disabled
        real,optional,intent(inout) :: nu_max
        type(g01_rate_cache),optional,intent(inout) :: cache
        real :: key(3)
        logical :: cache_hit

        ! Only an explicit input zero disables collisions. A computed zero still needs
        ! the energy coverage check. Do not overwrite the caller's cache while disabled.
        disabled=.false.
        if (present(nu_max)) then
            if (.not.ieee_is_finite(nu_max)) call g01_fail("nonfinite nu_max")
            ! Exact zero only. Very small positive bounds remain valid overrides.
            disabled=abs(nu_max)<=0.0
            if (disabled.or.(nu_max>0.0.and..not.present(cache))) then
                if (.not.disabled) call g01_check_table(table)
                rate=nu_max
                return
            end if
        end if
        cache_hit=.false.
        if (present(cache)) then
            key=[emin,emax,scale]
            if (allocated(cache%table)) then
                if (all(shape(table)==shape(cache%table))) then
                    ! Exact comparison is intentional: no tolerance for a changed peak.
                    cache_hit=all(abs(key-cache%limits)<=0.0) .and. all(abs(table-cache%table)<=0.0)
                end if
            end if
        end if
        if (cache_hit) then
            rate=cache%bound
        else
            rate=g01_bound(size(table,2),size(table,3),table,emin,emax,scale)
            if (.not.ieee_is_finite(rate)) call g01_fail("nonfinite rate bound")
            if (present(cache)) then
                cache%limits=key
                cache%table=table
                cache%bound=rate
            end if
        end if
        ! Keep a computed zero in the cache, but never turn it into a disable request.
        if (present(nu_max)) nu_max=merge(rate,-1.0,rate>0.0)
    end subroutine

    subroutine g01_check_table(cross_section)
        use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
        real,intent(in) :: cross_section(:,:,:)
        integer :: Nmax
        Nmax=size(cross_section,2)
        if (.not.all(ieee_is_finite(cross_section))) call g01_fail("nonfinite cross section table")
        if (any(cross_section(2,:,:) < 0.0)) call g01_fail("negative cross section")
        if (any(cross_section(1,2:,:) <= cross_section(1,:Nmax-1,:))) call g01_fail("unordered energies")
        if (any(cross_section(1,1,:) < 0.0)) call g01_fail("negative cross section energy")
    end subroutine

    real function g01_bound(Nmax,Ntype,cross_section,energy_min,energy_max,speed_scale)
        integer,intent(in) :: Nmax,Ntype
        real,intent(in) :: cross_section(2,Nmax,Ntype),energy_min,energy_max,speed_scale
        ! Merge the channel knots. Between knots the total cross section
        ! is linear. Check both ends and the interior maximum of sigma*sqrt(E).
        integer :: next(Ntype),ch
        real :: lo,hi,left,right,delta,frac,mid
        call g01_check_table(cross_section)
        lo = energy_min
        next = 1
        left = 0.0
        do ch=1,Ntype
            left = left+fun_G01_cross_section(lo,Nmax,cross_section(:,:,ch))
        end do
        g01_bound = left*sqrt(lo)
        do while (lo < energy_max)
            hi = energy_max
            do ch=1,Ntype
                do while (next(ch) <= Nmax)
                    if (cross_section(1,next(ch),ch) > lo) exit
                    next(ch) = next(ch)+1
                end do
                if (next(ch) <= Nmax) hi = min(hi,cross_section(1,next(ch),ch))
            end do
            right = 0.0
            do ch=1,Ntype
                right = right+fun_G01_cross_section(hi,Nmax,cross_section(:,:,ch))
            end do
            g01_bound = max(g01_bound,right*sqrt(hi))
            delta = right-left
            if (delta < 0.0) then
                frac = -(left/delta + 2.0*lo/(hi-lo))/3.0
                if (frac > 0.0 .and. frac < 1.0) then
                    mid = lo+frac*(hi-lo)
                    g01_bound = max(g01_bound,(left+frac*delta)*sqrt(mid))
                end if
            end if
            lo = hi
            left = right
        end do
        g01_bound = g01_bound*speed_scale
    end function

    ! A zero bound gives no candidates, so the usual per-candidate check cannot run.
    ! Check coverage before accepting a collision-free interval in a nonzero table.
    subroutine g01_check_zero(table,par,emin,emax,m,e,vd,vti)
        use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
        real,intent(in) :: table(:,:,:),par(:,:),emin,emax,m,e
        real,optional,intent(in) :: vd(3),vti
        real :: energy,speed,thermal
        integer :: i
        if (.not.any(table(2,:,:)>0.0)) return
        thermal=0.0
        if (present(vti)) then
            ! Bound the norm of the three sampled Box-Muller components.
            thermal=vti*sqrt(-6.0*log(tiny(1.0)))
        end if
        do i=1,size(par,2)
            if (.not.all(ieee_is_finite(par(4:6,i)))) call g01_fail("nonfinite particle velocity")
            if (present(vd)) then
                speed=norm2(par(4:6,i)-vd)
                energy=(0.25*(m/e)*max(0.0,speed-thermal))*max(0.0,speed-thermal)
                if (energy<emin) call g01_fail("zero rate bound: extend ion energy range")
                speed=speed+thermal
                energy=(0.25*(m/e)*speed)*speed
            else
                energy=0.5*m*dot_product(par(4:6,i),par(4:6,i))/e
            end if
            if (energy<emin.or.energy>emax) call g01_fail("zero rate bound: extend energy range")
        end do
    end subroutine

    subroutine g01_fail(message)
        use mpi
        use, intrinsic :: iso_fortran_env, only: error_unit
        character(*),intent(in) :: message
        integer :: status
        write(error_unit,'(a)') "G01: "//message
        flush(error_unit)
        call MPI_Abort(MPI_COMM_WORLD,1,status)
        error stop 1
    end subroutine

    subroutine g01_setup(dt,den,nu_max,max_tau,nu_p,nsteps,prob)
        use mpi
        use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
        real,intent(in) :: dt,den(:,:,:),nu_max
        real,optional,intent(in) :: max_tau
        real,intent(out) :: nu_p,prob
        integer,intent(out) :: nsteps
        integer :: mpi_scalar,ierr
        real :: local_max,peak_density
        double precision :: tau
        if (.not.all(ieee_is_finite(den)) .or. minval(den)<0.0) call g01_fail("invalid neutral density")
        ! Guard before multiplying as well, for builds that trap floating-point overflow.
        peak_density=maxval(den)
        if (nu_max>1.0) then
            if (peak_density>huge(local_max)/nu_max) call g01_fail("collision frequency overflow")
        end if
        local_max=nu_max*peak_density
        if (.not.ieee_is_finite(local_max)) call g01_fail("collision frequency overflow")
        call MPI_Type_match_size(MPI_TYPECLASS_REAL,storage_size(local_max)/8,mpi_scalar,ierr)
        if (ierr /= MPI_SUCCESS) call g01_fail("no matching MPI real datatype")
        call MPI_Allreduce(local_max,nu_p,1,mpi_scalar,MPI_MAX,MPI_COMM_WORLD,ierr)
        if (ierr /= MPI_SUCCESS) call g01_fail("collision frequency reduction failed")
        nsteps=1
        if (dt>1.0) then
            if (dble(nu_p)>huge(tau)/dble(dt)) call g01_fail("collision optical depth overflow")
        end if
        tau=dble(nu_p)*dble(dt)
        if (.not.ieee_is_finite(tau)) call g01_fail("collision optical depth overflow")
        if (present(max_tau)) then
            if (.not.ieee_is_finite(max_tau)) call g01_fail("nonfinite max_tau")
            if (max_tau<=0.0) call g01_fail("max_tau must be positive")
            if (tau/dble(huge(nsteps)) >= dble(max_tau)) call g01_fail("too many collision substeps")
            nsteps=max(1,ceiling(tau/dble(max_tau)))
            tau=tau/nsteps
        end if
        if (tau < sqrt(epsilon(tau))) then
            prob=real(tau*(1.d0-0.5d0*tau))
        else
            prob=real(1.d0-exp(-tau))
        end if
    end subroutine

    subroutine g01_candidates(np,prob,pool,nc,candidate_count)
        integer,intent(in) :: np
        real,intent(in) :: prob
        integer,allocatable,intent(inout) :: pool(:)
        integer,intent(out) :: nc
        integer,optional,intent(inout) :: candidate_count
        integer :: i,j,tmp
        double precision :: pick,expected
        real :: u
        expected=dble(prob)*np
        nc=floor(expected)
        call random_number(u)
        if (u<expected-nc) nc=nc+1
        if (nc==0) return
        if (present(candidate_count)) then
            if (candidate_count>huge(nc)-nc) call g01_fail("candidate count overflow")
            candidate_count=candidate_count+nc
        end if
        if (allocated(pool)) then
            if (size(pool)<np) deallocate(pool)
        end if
        if (.not.allocated(pool)) allocate(pool(np))
        do i=1,np
            pool(i)=i
        end do
        ! Uniform partial shuffle of the population at the start of this substep.
        do i=1,nc
            call random_number(pick)
            j=i+min(np-i,floor(pick*(np-i+1)))
            tmp=pool(j)
            pool(j)=pool(i)
            pool(i)=tmp
        end do
    end subroutine

    integer function g01_channel(energy,vm,nn,Nmax,Ntype,cross_section,collision_type,nu_p)
        use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
        use, intrinsic :: iso_fortran_env, only: error_unit
        integer,intent(in) :: Nmax,Ntype,collision_type(Ntype)
        real,intent(in) :: energy,vm,nn,cross_section(2,Nmax,Ntype),nu_p
        integer :: j
        real :: nu(Ntype),total,draw
        do j=1,Ntype
            nu(j)=fun_G01_cross_section(energy,Nmax,cross_section(:,:,j))*vm*nn
        end do
        total=sum(nu)
        if (.not.ieee_is_finite(total) .or. any(nu<0.0)) call g01_fail("invalid collision rate")
        if (total>nu_p*(1.0+32.0*epsilon(nu_p))) then
            write(error_unit,*) "energy, actual rate, bound:",energy,total,nu_p
            call g01_fail("collision bound exceeded; extend energy range and reset nu_max")
        end if
        g01_channel=0
        call random_number(draw)
        draw=draw*nu_p
        do j=1,Ntype
            if (draw<nu(j)) then
                g01_channel=collision_type(j)
                return
            end if
            draw=draw-nu(j)
        end do
    end function

    subroutine g01_weights(x,il,iu,cell,w)
        integer,intent(in) :: il(3),iu(3)
        real,intent(in) :: x(3)
        integer,intent(out) :: cell(3)
        real,intent(out) :: w(0:1,0:1,0:1)
        real :: f(3)
        integer :: i,j,k
        if (any(x<il-1) .or. any(x>iu)) call g01_fail("particle outside density grid")
        cell=min(floor(x),iu-1)
        f=x-real(cell)
        do k=0,1
            do j=0,1
                do i=0,1
                    w(i,j,k)=merge(f(1),1-f(1),i==1)*merge(f(2),1-f(2),j==1)*merge(f(3),1-f(3),k==1)
                end do
            end do
        end do
    end subroutine

end module mod_G01_collision

! 2026-12-16 19:15 +08:00 | Baisheng Wang
! 2026-12-16 20:30 +08:00 | Baisheng Wang
! 2026-12-16 20:59 +08:00 | Baisheng Wang
! 2026-12-16 21:43 +08:00 | Baisheng Wang
! 2026-12-17 11:05 +08:00 | Baisheng Wang
! 2026-12-17 14:44 +08:00 | Baisheng Wang
