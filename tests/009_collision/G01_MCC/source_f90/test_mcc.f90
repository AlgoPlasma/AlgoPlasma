!> @file test_mcc.f90
!> @brief G01 electron and ion regression tests with one and two MPI ranks.
!> @author Baisheng WANG (2026/12/17)

program test_mcc
    use mpi
    use ieee_arithmetic, only: ieee_is_finite
    use mod_G01_collision
    use iso_fortran_env, only: real64
    implicit none
    integer, parameter :: n=100000, cell(3)=[1,1,1]
    real, parameter :: zero(3)=[0.,0.,0.], tol=100*epsilon(1.)
    integer :: rank,nr,ierr,ns
    integer, allocatable :: seed(:)
    real, allocatable :: p(:,:),q(:,:)
    real :: den(0:1,0:1,0:1),table(2,3,1)
    character(20) :: mode

    call MPI_Init(ierr)
    call MPI_Comm_rank(MPI_COMM_WORLD,rank,ierr)
    call MPI_Comm_size(MPI_COMM_WORLD,nr,ierr)
    call get_command_argument(1,mode)
    call random_seed(size=ns)
    allocate(seed(ns),p(6,2*n),q(6,n))
    seed=1729+rank
    call random_seed(put=seed)
    den=1.
    table(1,:,1)=[0.,1.,3.]
    table(2,:,1)=[0.,0.,1.]
    if (abs(fun_G01_cross_section(2.,3,table(:,:,1))-0.5)>tol) error stop 'nonuniform interpolation'
    if (abs(fun_G01_cross_section(5.,3,table(:,:,1))-1.)>tol) error stop 'endpoint clamp'

    if (mode=='overflow_dt0'.or.mode=='overflow_dt1'.or.mode=='overflow_tau') call check_overflow()
    call check_zero_override()
    call check_electrons()
    if (len_trim(mode)>0) error stop 'missing expected rejection'
    call check_ions()
    call check_angles(1.,nearest(1.,-1.))
    call check_angles(1.,1.-2.**(-11))
    call check_angles(1.,0.75)
    call check_angles(2.,2.)
    if (rank==0) print '(a,i0,a,i0)', 'PASS: G01 MCC, real bytes=',storage_size(den)/8,', ranks=',nr
    call MPI_Finalize(ierr)

contains

    subroutine check_overflow()
        integer :: np
        real :: rate,dt
        np=1
        p(:,1)=[0.5,0.5,0.5,1.,0.,0.]
        rate=huge(1.)
        den=2.
        dt=merge(0.,1.,mode=='overflow_dt0')
        if (mode=='overflow_tau') then
            den=1.
            dt=2.
        end if
        call sub_G01_collision2(np,1,p(:,:1),dt,1.,4.,3,1,table,[1],0.,zero,cell,cell,den,0.,1.,rate)
        error stop 'overflow was not rejected'
    end subroutine

    subroutine check_zero_override()
        real :: particle(6,1),products(6,1),initial(6),tab(2,3,1),source(0:1,0:1,0:1),rate
        integer :: np,ni,nc,events(1),totals(3)
        type(g01_rate_cache) :: cache

        ! A cold stationary target and unit rate guarantee exchange when enabled.
        initial=[0.5,0.5,0.5,1.,0.,0.]
        particle(:,1)=initial
        tab(1,:,1)=[0.,1.,2.]
        tab(2,:,1)=1.
        np=1
        ni=0
        rate=0.
        call sub_G01_collision2(np,1,particle,100.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,1., &
            rate,events,nc,event_counts=totals(:2))
        if (abs(rate)>0.or.nc/=0.or.events(1)/=0.or.any(totals(:2)/=0)) error stop 'disabled ion counters'
        if (maxval(abs(particle(:,1)-initial))>0.) error stop 'zero bound changed ion'

        ! The full electron array must not trigger a capacity error on a disabled call.
        source=1.
        call sub_G01_collision1(np,ni,1,1,particle,products,100.,1.,2.,1.e6,3,1,tab,[3],0.,zero, &
            0.,0.5,cell,cell,den,source,0.,1.,1.,3.,rate,events,nc,event_counts=totals)
        if (np/=1.or.ni/=0.or.nc/=0.or.events(1)/=0.or.any(totals/=0)) error stop 'disabled electron counters'
        if (any(abs(source)>0.).or.any(abs(particle(:,1)-initial)>0.)) error stop 'disabled electron state'

        ! The same call without nu_max must allow charge exchange.
        call sub_G01_collision2(np,1,particle,100.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,1., &
            candidate_count=nc,event_counts=totals(:2))
        if (nc/=1.or.totals(1)/=1.or.any(abs(particle(4:6,1))>tol)) error stop 'omitted bound'

        ! Reuse a zero bound without a cache. An energy change must still be checked.
        particle(:,1)=initial
        tab(2,:,1)=[0.,0.,1.]
        rate=-1.
        call sub_G01_collision2(np,1,particle,100.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,1.,rate)
        if (mode=='outside_next') then
            particle(4,1)=2.
            call sub_G01_collision2(np,1,particle,100.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,1.,rate)
            error stop 'missing second-step energy check'
        end if
        if (rate>=0.) error stop 'computed zero disabled ions'

        ! A cache hit at zero must not prevent the next energy-range update.
        call sub_G01_collision2(np,1,particle,100.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,1.,rate,rate_cache=cache)
        call sub_G01_collision2(np,1,particle,100.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,1.,rate,rate_cache=cache)
        if (rate>=0.) error stop 'cached zero disabled ions'
        call sub_G01_collision2(np,1,particle,0.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,2.,rate,rate_cache=cache)
        if (abs(rate-sqrt(2.))>tol) error stop 'stale energy range'

        ! Populate the cache, then disable it on rank zero only.
        tab(2,:,1)=1.
        particle(:,1)=initial
        call sub_G01_collision2(np,1,particle,100.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,1., &
            rate_cache=cache,event_counts=totals(:2))
        if (totals(1)/=1.or.any(abs(particle(4:6,1))>tol)) error stop 'automatic charge exchange'
        particle(:,1)=initial
        rate=merge(0.,-1.,rank==0)
        call sub_G01_collision2(np,1,particle,100.,1.,4.,3,1,tab,[1],0.,zero,cell,cell,den,0.,1., &
            rate,events,nc,rate_cache=cache)
        if (nc/=merge(0,1,rank==0).or.events(1)/=nc) error stop 'mixed MPI zero override'
        if (abs(particle(4,1)-real(1-nc))>tol) error stop 'mixed MPI exchange'
    end subroutine

    subroutine check_electrons()
        integer, parameter :: steps(2)=[1,100]
        integer :: ne,ni,nc,counts(3),i,nsplit
        real :: source(0:1,0:1,0:1),rate,threshold,prob
        type(g01_rate_cache) :: cache

        ! Unit speed gives E=1. No events are possible on [0,1] until the table changes.
        p=0.
        p(1,:n)=0.1
        p(2,:n)=0.3
        p(3,:n)=0.7
        p(4,:n)=-1.
        ne=n
        ni=0
        rate=-1.
        if (mode=='outside') p(4,1)=2.
        call sub_G01_collision1(ne,ni,2*n,n,p,q,100.,1.,2.,1.e6,3,1,table,[3],0.,zero, &
            0.,0.5,cell,cell,den,source,0.,1.,1.,3.,rate,candidate_count=nc,rate_cache=cache)
        if (nc/=0.or.ni/=0.or.rate>=0.0.or.any(abs(source)>0.)) error stop 'zero rate'

        ! Force every electron to be selected, first at threshold, then above it.
        table(2,:,1)=[0.,1.,0.]
        ! Reuse the returned value without resetting it after the change.
        do i=1,2
            threshold=1./i
            if (i==2.and.mode=='full') ni=n
            call sub_G01_collision1(ne,ni,2*n,n,p,q,100.,1.,2.,1.e6,3,1,table,[3],0.,zero, &
                0.,threshold,cell,cell,den,source,0.,1.,1.,3.,rate,candidate_count=nc,rate_cache=cache,event_counts=counts)
            if (nc/=n.or.abs(rate-1.)>tol) error stop 'stale bound'
            if (i==1.and.(ne/=n.or.ni/=0.or.any(counts/=0))) error stop 'threshold equality'
        end do
        if (ni<n-2.or.ne/=n+ni.or.any(counts/=[0,0,ni])) error stop 'ionization products'
        if (.not.all(ieee_is_finite(source))) error stop 'nonfinite source'
        if (abs(sum(real(source,real64))/(3*ni)-1)>1.e-6_real64) error stop 'weighted source'
        if (maxval(abs(sum(p(4:6,n+1:ne)**2,dim=1)-0.25))>tol) error stop 'secondary energy'

        ! A bound ten times the actual rate. Products are below threshold.
        rate=10.
        table(2,:,1)=1.
        do i=1,size(steps)
            nsplit=steps(i)
            ne=n
            ni=0
            p(1:3,:n)=1.
            p(4,:n)=-1.
            p(5:6,:n)=0.
            call sub_G01_collision1(ne,ni,2*n,n,p,q,0.1,1.,2.,1.e6,3,1,table,[3],0.,zero, &
                0.,0.5,cell,cell,den,source,0.,1.,1.,3.,rate,max_tau=1.0001/nsplit,event_counts=counts)
            prob=1.-(1.-(1.-exp(-1./nsplit))/10.)**nsplit
            if (abs(real(ni)/n-prob)>0.005) error stop 'substep probability'
            if (ne/=n+ni.or.counts(3)/=ni.or.abs(source(1,1,1)-3*ni)>tol) error stop 'substep counts'
        end do
    end subroutine

    subroutine check_ions()
        real, parameter :: drift(3)=[2.,-1.,0.5],g(3)=[0.,0.6,0.8]
        real :: w(3),rate,x
        real(real64) :: moments(2)
        integer :: np,i,nc,counts(2)

        ! The maximum of sqrt(E)*(1-E/2) on [0,1] is at E=2/3.
        table(2,:,1)=[1.,0.5,0.]
        rate=-1.
        np=0
        call sub_G01_collision2(np,n,q,0.,1.,4.,3,1,table,[1],0.,drift,cell,cell,den,0.,1.,rate)
        if (abs(rate-(2./3.)**1.5)>tol) error stop 'interior maximum'

        ! Equal masses, cold drifting target. In the target frame |w|^2 is uniform on [0,1].
        np=n
        q(1:3,:)=1.
        q(4:6,:)=spread(drift+g,2,n)
        table(2,:,1)=[0.,1.,0.]
        call sub_G01_collision2(np,n,q,100.,1.,4.,3,1,table,[2],0.,drift,cell,cell,den,0.,1.,event_counts=counts)
        if (any(counts/=[0,n])) error stop 'ion elastic channel'
        moments=0
        do i=1,n
            w=q(4:6,i)-drift
            if (.not.all(ieee_is_finite(w))) error stop 'invalid ion velocity'
            x=dot_product(w,w)
            if (abs(norm2(2*w-g)-1.)>tol) error stop 'relative speed in CM'
            moments=moments+[x,x*x]
        end do
        if (any(abs(moments/n-[0.5,1./3.])>0.01)) error stop 'elastic energy moments'
        q(4:6,:)=spread(drift+g,2,n)
        call sub_G01_collision2(np,n,q,100.,1.,4.,3,1,table,[1],0.,drift,cell,cell,den,0.,1.,event_counts=counts)
        if (any(counts/=[n,0]).or.maxval(abs(q(4:6,:)-spread(drift,2,n)))>tol) error stop 'charge exchange'

        ! In the two-rank run the empty rank sets the global frequency bound.
        np=merge(n,0,rank==0)
        den=0.
        den(1,1,1)=rank+1
        q(4:6,:)=spread(drift+g,2,n)
        call sub_G01_collision2(np,n,q,0.1,1.,4.,3,1,table,[1],0.,drift,cell,cell,den,0.,1., &
            candidate_count=nc,event_counts=counts)
        if (abs(nc-np*(1.-exp(-0.1*nr)))>1.01) error stop 'MPI frequency bound'
        if (abs(counts(1)-real(nc)/nr)>0.01*n) error stop 'upper grid node'
    end subroutine

    subroutine check_angles(speed,threshold)
        real, intent(in) :: speed,threshold
        real, parameter :: cuts(7)=[-0.75,-0.5,-0.25,0.0,0.25,0.5,0.75]
        real :: v(3),pe(6),ion(6),x,y(7),expected(7)
        integer :: i,hits(7)
        logical :: accepted

        hits=0
        x=0.5*(speed**2-threshold)
        do i=1,n
            v=[-speed,0.,0.]
            call sub_G01_electron(v,2.,1.e6,1.,-1.,threshold,zero,pe,ion,0.,zero,1.,accepted)
            if (.not.accepted.or..not.all(ieee_is_finite(pe))) error stop 'invalid secondary'
            if (abs(sum(pe(4:6)**2)/x-1.)>tol) error stop 'secondary energy split'
            where (-pe(4)/sqrt(x)>=cuts) hits=hits+1
        end do
        ! log(1+y)/log(1+x) evaluated without losing small x near threshold.
        y=x*(1.-cuts)/2.
        expected=atanh(y/(2.+y))/atanh(x/(2.+x))
        if (maxval(abs(real(hits)/n-expected))>0.01) error stop 'secondary polar distribution'
    end subroutine
end program test_mcc

! 2026-12-16 22:10 +08:00 | Baisheng Wang
! 2026-12-17 11:05 +08:00 | Baisheng Wang
! 2026-12-17 14:44 +08:00 | Baisheng Wang
