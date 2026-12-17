!> @file sub_G01_collision2.f90
!> @brief Ion-neutral collision process based on Vahedi's MCC algorithm.

!> @details
!> This subroutine implements a null-collision Monte Carlo algorithm
!> based on the classic work of V. Vahedi and M. Surendra, CPC 87 (1995) 179-198.
!> It handles charge-exchange and ion-neutral collisions using
!> energy-dependent cross sections and spatially varying neutral density.

!> @author Lihuan XIE (2025/12/18)
!> @author Baisheng WANG (2026/12/17)

!> @param[in] np: integer, number of ions. The population stays fixed.
!> @param[in] npmax: integer, maximum number of ions.
!> @param[in,out] par: real (1:6,1:npmax), particle array containing position and velocity.
!> @param[in] dt: real, time step.
!> @param[in] e: real, elementary charge.
!> @param[in] m: real, particle mass.
!> @param[in] Nmax: integer, maximum number of cross section data points.
!> @param[in] Ntype: integer, number of collision types.
!> @param[in] cross_section: piecewise linear tables vs equal-mass CM energy m*|vi-vn|^2/(4*e).
!>   Convert target-rest projectile energy axes to this convention before use.
!> @param[in] collision_type: integer (1:Ntype), collision type identifiers.
!> @param[in] vti: neutral thermal velocity standard deviation per component.
!> @param[in] vd: real (1:3), neutral drift velocity.
!> @param[in] il: integer (1:3), cell-center lower indices in x,y,z.
!> @param[in] iu: integer (1:3), cell-center upper indices in x,y,z.
!> @param[in] den: real (il(1)-1:iu(1),il(2)-1:iu(2),il(3)-1:iu(3)), neutral density.
!> @param[in] energy_min: real, minimum energy for collision frequency evaluation.
!> @param[in] energy_max: real, maximum energy for collision frequency evaluation.
!> @param[in,out] nu_max: optional bound on total cross section times speed, excluding density.
!>   Omit or pass a negative value for automatic evaluation. An explicit zero skips collisions
!>   even with rate_cache. A positive value overrides the bound only without rate_cache.
!>   A computed zero returns -1.0 in nu_max to keep automatic evaluation active on the next call.
!> @param[out] event_channel: optional last real event per ion (0 none, 1 exchange, 2 elastic).
!> @param[out] candidate_count: optional sum of candidates over all substeps, including nulls.
!> @param[in] max_tau: optional positive limit on global frequency times substep. Default is one step.
!> @param[in,out] rate_cache: optional validated bound cache, owned by this caller.
!> @param[out] event_counts: optional local counts of all accepted events by channel over all substeps.

subroutine sub_G01_collision2(np,npmax,par,dt,e,m,Nmax,Ntype,cross_section,&
    collision_type,vti,vd,il,iu,den,energy_min,energy_max,nu_max,event_channel,candidate_count,max_tau,rate_cache,event_counts)

    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite

    implicit none

    integer :: np,npmax
    real :: par(1:6,1:npmax)
    real :: dt,e,m
    integer :: Nmax,Ntype
    real :: cross_section(1:2,1:Nmax,1:Ntype)
    integer :: collision_type(1:Ntype)
    real :: vti,vd(1:3)
    integer :: il(1:3),iu(1:3)
    real :: den(il(1)-1:iu(1),il(2)-1:iu(2),il(3)-1:iu(3))
    real :: energy_min,energy_max
    real,optional,intent(inout) :: nu_max
    integer,optional,intent(out) :: event_channel(npmax),candidate_count
    real,optional,intent(in) :: max_tau
    type(g01_rate_cache),optional,intent(inout) :: rate_cache
    integer,optional,intent(out) :: event_counts(2)

    integer :: i,ip,ii,jj,kk,cell(3),nc,nsteps,step,ch
    integer,allocatable :: pool(:)
    logical :: disabled
    real :: w(2,2,2),nu_p,prob,nn,vm,energy,rate

    real :: rr(6),vn(3),vr(3),mu,phi,sint
    real,parameter :: pi2=6.283185307179586

    if (present(event_channel)) event_channel=0
    if (present(candidate_count)) candidate_count=0
    if (present(event_counts)) event_counts=0

    if (np<0 .or. np>npmax) call g01_fail("invalid ion count")
    if (any(collision_type<1 .or. collision_type>2)) call g01_fail("unknown ion channel")
    if (.not.ieee_is_finite(m) .or. m<=0.0) call g01_fail("invalid ion mass")
    if (Nmax<2 .or. Ntype<1) call g01_fail("invalid table dimensions")
    if (any(iu<il)) call g01_fail("invalid grid bounds")
    if (.not.all(ieee_is_finite([dt,e,vti,vd,energy_min,energy_max]))) call g01_fail("nonfinite input")
    if (dt<0.0 .or. e<=0.0 .or. vti<0.0) call g01_fail("invalid physical parameters")
    if (energy_min<0.0 .or. energy_max<energy_min) call g01_fail("invalid energy interval")

    ! Vahedi and Surendra (5)-(6). Use the same speed-energy law as the event lookup.
    call g01_update_bound(cross_section,energy_min,energy_max,2.0*sqrt(e/m),rate,rate_cache,nu_max,disabled)
    if (.not.disabled.and.rate<=0.0.and.dt>0.0) then
        if (any(den>0.0)) call g01_check_zero(cross_section,par(:,:np),energy_min,energy_max,m,e,vd,vti)
    end if
    ! Disabled ranks still contribute zero to the collective bound.
    call g01_setup(dt,den,rate,max_tau,nu_p,nsteps,prob)
    if (disabled.or.np==0 .or. prob<=0.0) return
    do step=1,nsteps
        call g01_candidates(np,prob,pool,nc,candidate_count)
        do i=1,nc
            ip=pool(i)
            if (.not.all(ieee_is_finite(par(:,ip)))) call g01_fail("nonfinite particle state")
            call g01_weights(par(1:3,ip),il,iu,cell,w)
            ii=cell(1)
            jj=cell(2)
            kk=cell(3)
            nn=sum(den(ii:ii+1,jj:jj+1,kk:kk+1)*w)

            ! One Maxwellian target per candidate, including null events.
            call random_number(rr)
            rr=max(rr,tiny(1.0))
            vn=vti*sqrt(-2.0*log(rr(1:3)))*cos(pi2*rr(4:6))+vd
            vr=par(4:6,ip)-vn
            vm=norm2(vr)
            energy=(0.25*(m/e)*vm)*vm
            ch=g01_channel(energy,vm,nn,Nmax,Ntype,cross_section,collision_type,nu_p)
            if (ch==0) cycle
            if (present(event_channel)) event_channel(ip)=ch
            if (present(event_counts)) then
                if (event_counts(ch)==huge(ch)) call g01_fail("event count overflow")
                event_counts(ch)=event_counts(ch)+1
            end if
            select case (ch)
            case (1)
                par(4:6,ip)=vn
            case (2)
                ! Eqs. (22)-(27). Isotropic CM scattering, with one boost back to the lab.
                call random_number(rr(1:2))
                mu=2.0*rr(1)-1.0
                phi=pi2*rr(2)
                sint=sqrt(max(0.0,1.0-mu*mu))
                rr(1:3)=[sint*cos(phi),sint*sin(phi),mu]
                par(4:6,ip)=vn+0.5*(vr+vm*rr(1:3))
            end select
        end do
    end do
end subroutine sub_G01_collision2

! 2026-12-16 18:59 +08:00 | Baisheng Wang
! 2026-12-16 19:15 +08:00 | Baisheng Wang
! 2026-12-16 20:30 +08:00 | Baisheng Wang
! 2026-12-16 20:59 +08:00 | Baisheng Wang
! 2026-12-16 21:06 +08:00 | Baisheng Wang
! 2026-12-17 11:05 +08:00 | Baisheng Wang
! 2026-12-17 14:44 +08:00 | Baisheng Wang
