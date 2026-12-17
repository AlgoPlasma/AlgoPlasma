!> @file sub_G01_collision1.f90
!> @brief Electron-neutral collision process based on Vahedi's MCC algorithm.

!> @details
!> This subroutine implements a Monte Carlo collision (MCC) model for
!> electron-neutral interactions following the classic algorithm proposed
!> by V. Vahedi and M. Surendra (CPC 87, 1995, 179-198). Elastic scattering, excitation, and
!> ionization processes are handled using the null-collision method.
!> The bound ``nu_max`` excludes density. Use a negative value to recompute after table changes.
!> Particle collisions are sampled statistically,
!> and ionization events generate new electron and ion particles while
!> accumulating the ionization source term ``S`` on the grid.

!> @author Lihuan XIE (2025/12/18)
!> @author Baisheng WANG (2026/12/17)

!> @param[in,out] np1: integer, number of electron particles.
!> @param[in,out] np2: integer, number of ion particles.
!> @param[in] npmax1: integer, maximum number of electron particles.
!> @param[in] npmax2: integer, maximum number of ion particles.
!> @param[in,out] par1: real (1:6,1:npmax1), electron particle array.
!> @param[in,out] par2: real (1:6,1:npmax2), ion particle array.
!> @param[in] dt: real, simulation time step.
!> @param[in] e: real, unit charge.
!> @param[in] m1: real, electron mass.
!> @param[in] m2: real, neutral particle mass.
!> @param[in] Nmax: integer, maximum number of energy grid points.
!> @param[in] Ntype: integer, number of collision types.
!> @param[in] cross_section: real (1:2,1:Nmax,1:Ntype), cross-section tables.
!> @param[in] collision_type: integer (1:Ntype), collision type identifiers.
!> @param[in] vti: standard deviation of each velocity component of the newly created ion.
!> @param[in] vd: real (1:3), drift velocity of the newly created ion.
!> @param[in] energy_excitation: real, excitation energy threshold.
!> @param[in] energy_ionization: real, ionization energy threshold.
!> @param[in] il: integer (1:3), cell-center lower indices in x,y,z.
!> @param[in] iu: integer (1:3), cell-center upper indices in x,y,z.
!> @param[in] den: real, neutral density defined on grid points.
!> @param[out] S: weighted ionization count on each node, summed over all substeps of this call.
!> @param[in] energy_min: real, minimum energy (eV) for nu_prime evaluation.
!> @param[in] energy_max: real, maximum energy (eV) for nu_prime evaluation.
!> @param[in] eV: real, electron volt conversion factor.
!> @param[in] wei: real, particle weight.
!> @param[in,out] nu_max: optional bound on total cross section times speed, excluding density.
!>   Omit or pass a negative value for automatic evaluation. An explicit zero skips collisions
!>   even with rate_cache. A positive value overrides the bound only without rate_cache.
!>   A computed zero returns -1.0 in nu_max to keep automatic evaluation active on the next call.
!> @param[out] event_channel: optional last real event per electron (0 none, 1 elastic, 2 excitation, 3 ionization).
!> @param[out] candidate_count: optional sum of candidate counts over all substeps.
!> @param[in] max_tau: optional positive limit on global frequency times substep. Default is one step.
!> @param[in,out] rate_cache: optional validated bound cache, owned by this caller.
!> @param[out] event_counts: optional local counts of all accepted events by channel over all substeps.

subroutine sub_G01_collision1(np1,np2,npmax1,npmax2,par1,par2,&
    dt,e,m1,m2,Nmax,Ntype,cross_section,collision_type,vti,vd,&
    energy_excitation,energy_ionization,il,iu,den,S,&
    energy_min,energy_max,eV,wei,nu_max,event_channel,candidate_count,max_tau,rate_cache,event_counts)


    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    use, intrinsic :: iso_fortran_env, only: real64
    implicit none

    integer :: np1,np2,npmax1,npmax2
    real,dimension(1:6,1:npmax1) :: par1
    real,dimension(1:6,1:npmax2) :: par2
    real :: dt,e,m1,m2
    integer :: Nmax,Ntype
    real,dimension(1:2,1:Nmax,1:Ntype) :: cross_section
    integer :: collision_type(1:Ntype)
    real :: vti,vd(1:3)
    real :: energy_excitation,energy_ionization
    integer,dimension(1:3) :: il,iu
    real,dimension(il(1)-1:iu(1),il(2)-1:iu(2),il(3)-1:iu(3)) :: den,S
    real :: energy_min,energy_max
    real :: eV,wei
    real,optional,intent(inout) :: nu_max
    integer,optional,intent(out) :: event_channel(npmax1),candidate_count
    real,optional,intent(in) :: max_tau
    type(g01_rate_cache),optional,intent(inout) :: rate_cache
    integer,optional,intent(out) :: event_counts(3)

    integer :: i,ip,ii,jj,kk,cell(3),nc,nsteps,step,ch
    integer,allocatable :: pool(:)
    logical :: disabled
    real :: w(2,2,2),nu_p,prob,nn,vm,energy,rate

    real :: pe(6),pi_new(6),ex,ion
    logical :: accepted
    real(real64),allocatable :: source64(:,:,:)

    if (present(event_channel)) event_channel=0
    if (present(candidate_count)) candidate_count=0
    if (present(event_counts)) event_counts=0

    S=0.0
    if (np1<0 .or. np1>npmax1 .or. np2<0 .or. np2>npmax2) call g01_fail("invalid particle count")
    if (any(collision_type<1 .or. collision_type>3)) call g01_fail("unknown electron channel")
    if (.not.all(ieee_is_finite([m1,m2,wei,eV,energy_excitation,energy_ionization]))) call g01_fail("invalid electron input")
    if (m1<=0.0 .or. m2<=0.0 .or. wei<0.0 .or. eV<0.0) call g01_fail("invalid particle parameters")
    if (any(collision_type==2) .and. energy_excitation<=0.0) call g01_fail("invalid excitation threshold")
    if (any(collision_type==3) .and. energy_ionization<=0.0) call g01_fail("invalid ionization threshold")
    if (Nmax<2 .or. Ntype<1) call g01_fail("invalid table dimensions")
    if (any(iu<il)) call g01_fail("invalid grid bounds")
    if (.not.all(ieee_is_finite([dt,e,vti,vd,energy_min,energy_max]))) call g01_fail("nonfinite input")
    if (dt<0.0 .or. e<=0.0 .or. vti<0.0) call g01_fail("invalid physical parameters")
    if (energy_min<0.0 .or. energy_max<energy_min) call g01_fail("invalid energy interval")

    ! Vahedi and Surendra (5)-(6). Use the same speed-energy law as the event lookup.
    call g01_update_bound(cross_section,energy_min,energy_max,sqrt(2.0*(e/m1)),rate,rate_cache,nu_max,disabled)
    if (.not.disabled.and.rate<=0.0.and.dt>0.0) then
        if (any(den>0.0)) call g01_check_zero(cross_section,par1(:,:np1),energy_min,energy_max,m1,e)
    end if
    ! Disabled ranks still contribute zero to the collective bound.
    call g01_setup(dt,den,rate,max_tau,nu_p,nsteps,prob)
    if (disabled.or.np1==0 .or. prob<=0.0) return
    ! Start with an empty descriptor. Allocate the full grid only if a pair is created.
    if (storage_size(wei)<64) allocate(source64(0,0,0))
    do step=1,nsteps
        call g01_candidates(np1,prob,pool,nc,candidate_count)
        do i=1,nc
            ip=pool(i)
            if (.not.all(ieee_is_finite(par1(:,ip)))) call g01_fail("nonfinite particle state")
            call g01_weights(par1(1:3,ip),il,iu,cell,w)
            ii=cell(1)
            jj=cell(2)
            kk=cell(3)
            nn=sum(den(ii:ii+1,jj:jj+1,kk:kk+1)*w)

            vm=norm2(par1(4:6,ip))
            energy=0.5*m1*dot_product(par1(4:6,ip),par1(4:6,ip))/e
            ch=g01_channel(energy,vm,nn,Nmax,Ntype,cross_section,collision_type,nu_p)
            if (ch==0) cycle
            ex=merge(energy_excitation,-1.0,ch==2)
            ion=merge(energy_ionization,-1.0,ch==3)
            if (energy<=max(ex,ion)) cycle
            ! Reserve both product slots before touching the primary electron.
            if (ch==3 .and. (np1>=npmax1 .or. np2>=npmax2)) call g01_fail("insufficient ionization capacity")
            call sub_G01_electron(par1(4:6,ip),m1,m2,e,ex,ion,par1(1:3,ip),pe,pi_new,vti,vd,eV,accepted)
            if (.not.accepted) cycle
            if (present(event_channel)) event_channel(ip)=ch
            if (present(event_counts)) then
                if (event_counts(ch)==huge(ch)) call g01_fail("event count overflow")
                event_counts(ch)=event_counts(ch)+1
            end if
            if (ch==3) then
                np1=np1+1
                np2=np2+1
                par1(:,np1)=pe
                par2(:,np2)=pi_new
                ! Allocate extra storage only on the first ionization in a single-precision call.
                if (storage_size(wei)<64) then
                    if (size(source64,1)==0) then
                        deallocate(source64)
                        allocate(source64(il(1)-1:iu(1),il(2)-1:iu(2),il(3)-1:iu(3)))
                        source64=0.0_real64
                    end if
                    source64(ii:ii+1,jj:jj+1,kk:kk+1)=source64(ii:ii+1,jj:jj+1,kk:kk+1)+real(w,real64)
                else
                    S(ii:ii+1,jj:jj+1,kk:kk+1)=S(ii:ii+1,jj:jj+1,kk:kk+1)+w
                end if
            end if
        end do
    end do
    if (storage_size(wei)<64) then
        if (size(source64,1)==0) return
        S=real(source64*real(wei,real64),kind(wei))
    else
        S=S*wei
    end if
end subroutine sub_G01_collision1

! 2026-12-16 19:15 +08:00 | Baisheng Wang
! 2026-12-16 20:30 +08:00 | Baisheng Wang
! 2026-12-16 20:59 +08:00 | Baisheng Wang
! 2026-12-16 21:06 +08:00 | Baisheng Wang
! 2026-12-17 11:05 +08:00 | Baisheng Wang
! 2026-12-17 14:44 +08:00 | Baisheng Wang
