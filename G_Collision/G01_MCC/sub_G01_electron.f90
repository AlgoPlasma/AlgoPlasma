!> @file sub_G01_electron.f90
!> @brief Electron collision and post-collision velocity update.

!> @details
!> This subroutine handles electron-neutral collisions, including elastic
!> scattering, excitation, and ionization processes. The post-collision
!> electron velocity is updated according to the selected collision type.
!> For ionization events, a secondary electron and an ion are generated,
!> with their velocities sampled from the corresponding distributions.
!> Ionization splits the excess energy equally. The secondary angle uses its own energy
!> and tends to isotropic scattering just above the ionization threshold.

!> @author Lihuan XIE (2025/12/18)
!> @author Baisheng WANG (2026/12/17)

!> @param[in,out] v: real (1:3), electron velocity.
!> @param[in] me: real, electron mass.
!> @param[in] mn: real, neutral particle mass.
!> @param[in] e: real, unit charge.
!> @param[in] energy_excitation: real, excitation energy, if > 0 then excitation is applied.
!> @param[in] energy_ionization: real, ionization energy, if > 0 then ionization is applied.
!> @param[in] x: real (1:3), electron position.
!> @param[out] par_e: real (1:6), new electron particle array.
!> @param[out] par_i: real (1:6), new ion particle array.
!> @param[in] vti: standard deviation of each velocity component of the newly created ion.
!> @param[in] vd: real (1:3), drift velocity of the newly created ion.
!> @param[in] eV: real, electron volt conversion factor.
!> @param[out] accepted: optional event status for callers that book ionization products.

subroutine sub_G01_electron(v,me,mn,e,energy_excitation,energy_ionization,x,par_e,par_i,vti,vd,eV,accepted)
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    implicit none
    real :: v(3),me,mn,e,energy_excitation,energy_ionization,x(3),par_e(6),par_i(6),vti,vd(3),eV
    logical,optional,intent(out) :: accepted
    real :: energy,primary,secondary,v2,n(3),t(3),b(3),direction(3),mu,rr(6)
    real,parameter :: pi2=6.283185307179586

    if (present(accepted)) accepted=.false.
    par_e=0.0
    par_i=0.0
    if (.not.all(ieee_is_finite([v,me,mn,e,energy_excitation,energy_ionization,eV]))) return
    if (me<=0.0 .or. mn<=0.0 .or. e<=0.0 .or. eV<0.0) return
    if (energy_excitation>0.0 .and. energy_ionization>0.0) return
    if (energy_ionization>0.0) then
        if (.not.all(ieee_is_finite([x,vti,vd]))) return
        if (vti<0.0) return
    end if
    v2=dot_product(v,v)
    energy=0.5*me*v2/e
    if (energy<=max(0.0,energy_excitation,energy_ionization)) return

    n=v/sqrt(v2)
    call g01_scattering_basis(n,t,b)
    call g01_scatter_direction(n,t,b,energy*eV,direction,mu)
    secondary=0.0
    if (energy_excitation>0.0) then
        primary=energy-energy_excitation
    else if (energy_ionization>0.0) then
        secondary=0.5*(energy-energy_ionization)
        primary=secondary
    else
        primary=energy-2.0*me/mn*(1.0-mu)*energy
    end if
    v=direction*sqrt(max(0.0,primary)*e/me*2.0)

    if (energy_ionization>0.0 .and. energy_excitation<=0.0) then
        call g01_scatter_direction(n,t,b,secondary*eV,direction,mu)
        par_e(4:6)=direction*sqrt(secondary*e/me*2.0)
        call random_number(rr)
        rr=max(rr,tiny(1.0))
        par_i(4:6)=vti*sqrt(-2.0*log(rr(1:3)))*cos(pi2*rr(4:6))+vd
        par_e(1:3)=x
        par_i(1:3)=x
    end if
    if (present(accepted)) accepted=.true.
end subroutine sub_G01_electron

! Choose the least aligned coordinate axis. The cross product has norm >= sqrt(2/3).
pure subroutine g01_scattering_basis(n,t,b)
    implicit none
    real,intent(in) :: n(3)
    real,intent(out) :: t(3),b(3)
    select case (minloc(abs(n),dim=1))
    case (1)
        t=[0.0,n(3),-n(2)]
    case (2)
        t=[-n(3),0.0,n(1)]
    case (3)
        t=[n(2),-n(1),0.0]
    end select
    t=t/norm2(t)
    b=[n(2)*t(3)-n(3)*t(2), n(3)*t(1)-n(1)*t(3), n(1)*t(2)-n(2)*t(1)]
end subroutine

subroutine g01_scatter_direction(n,t,b,x,direction,mu)
    implicit none
    real,intent(in) :: n(3),t(3),b(3),x
    real,intent(out) :: direction(3),mu
    real :: u,phi,sine,ratio
    call random_number(u)
    ! ratio = ((1+x)**u-1)/x. Near zero use its binomial expansion.
    if (x < 1.e-3) then
        ratio=u*(1.0+(u-1)*x/2*(1.0+(u-2)*x/3*(1.0+(u-3)*x/4)))
    else
        ratio=((1.0+x)**u-1.0)/x
    end if
    mu=max(-1.0,min(1.0,1.0-2.0*ratio))
    sine=sqrt(max(0.0,(1.0-mu)*(1.0+mu)))
    call random_number(phi)
    phi=(2.0*acos(-1.0))*phi
    direction=mu*n+sine*(cos(phi)*t+sin(phi)*b)
end subroutine

! 2026-12-16 19:15 +08:00 | Baisheng Wang
! 2026-12-16 20:30 +08:00 | Baisheng Wang
! 2026-12-16 21:06 +08:00 | Baisheng Wang
! 2026-12-17 11:05 +08:00 | Baisheng Wang
! 2026-12-17 14:44 +08:00 | Baisheng Wang
