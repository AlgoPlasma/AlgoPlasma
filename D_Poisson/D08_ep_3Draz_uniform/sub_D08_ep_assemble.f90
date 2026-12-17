!> @file sub_D08_ep_assemble.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Assemble the effective-potential matrix and right-hand side on the D03 mesh.
!> @details
!>   - Use D03 vacuum rows ordered as centre, r-, r+, alpha-, alpha+, z-, z+.
!>   - Average the cell responses across connected faces. Use the local response at a fixed wall.
!>   - Supply phi_ext to preserve the vacuum electrode solution at zero charge.
!>   - N = nr * na * nz counts owned cells, with radius varying fastest.
!>   - Guarded arrays extend from il(d)-1 to iu(d)+1 along each axis.
!>   - Use the same default REAL kind as D03 (8 bytes for double-precision HYPRE).

!> @param[in]     il               integer(3), Inclusive lower indices in (r, alpha, z).
!> @param[in]     iu               integer(3), Inclusive upper indices in (r, alpha, z).
!> @param[in]     rface_lo         real, Inner face radius of the local domain (m).
!> @param[in]     dr               real, Radial spacing (m).
!> @param[in]     da               real, Azimuthal spacing (rad).
!> @param[in]     dz               real, Axial spacing (m).
!> @param[in]     eps0             real, Positive vacuum permittivity (F/m).
!> @param[in]     kappa_guard      real(nr+2,na+2,nz+2), Dimensionless response with connected face halos filled.
!> @param[in]     a_vac            real(7*N), D03 vacuum matrix (m), seven entries per row.
!> @param[in]     rhs_bc_vac       real(N), D03 boundary load at zero volume charge (V·m).
!> @param[in]     rho1d            real(N), Signed net charge density (C/m³).
!> @param[out]    a_ep             real(7*N), Weighted seven-point matrix (m).
!> @param[out]    rhs_ep           real(N), Combined boundary and volume load (V·m).
!> @param[in]     phi_ext          real(nr+2,na+2,nz+2), Optional. Vacuum electrode potential (V) with matching
!>                                 halos.
!> @param[out]    boundary_rhs     real(N), Optional. Boundary load (V·m), required for reuse.
subroutine sub_D08_ep_assemble(il, iu, rface_lo, dr, da, dz, eps0, kappa_guard, &
                               a_vac, rhs_bc_vac, rho1d, a_ep, rhs_ep, phi_ext, boundary_rhs)
    integer, intent(in) :: il(3), iu(3)
    real, intent(in) :: rface_lo, dr, da, dz, eps0
    real, intent(in) :: kappa_guard(il(1)-1:,il(2)-1:,il(3)-1:)
    real, intent(in) :: a_vac(:), rhs_bc_vac(:), rho1d(:)
    real, intent(out) :: a_ep(:), rhs_ep(:)
    real, intent(in), optional :: phi_ext(il(1)-1:,il(2)-1:,il(3)-1:)
    real, intent(out), optional :: boundary_rhs(:)
    integer, parameter :: offset(3,6) = reshape([-1,0,0, 1,0,0, 0,-1,0, 0,1,0, 0,0,-1, 0,0,1], [3,6])
    integer :: n(3), nrow, i, j, k, row, m, f, nb(3)
    real :: kc, kn, kf, rc, volume, wall, correction
    logical :: constant_faces

    n = iu - il + 1
    nrow = product(n)
    if (any(n < 1) .or. any(shape(kappa_guard) /= n+2)) error stop 'D08: invalid local box or coefficient halo'
    if (present(boundary_rhs)) then
        if (size(boundary_rhs) /= nrow) error stop 'D08: invalid boundary load size'
    end if
    if (present(phi_ext)) then
        if (any(shape(phi_ext) /= n+2)) error stop 'D08: invalid electrode potential halo'
    end if
    if (size(a_vac) /= 7*nrow .or. size(a_ep) /= 7*nrow .or. &
        any([size(rhs_bc_vac),size(rho1d),size(rhs_ep)] /= nrow)) error stop 'D08: incompatible D03 storage'
    if (.not. all(ieee_is_finite([rface_lo, dr, da, dz, eps0])) .or. &
        rface_lo < 0.0 .or. min(dr,da,dz,eps0) <= 0.0) error stop 'D08: invalid local geometry or permittivity'

    row = 0
    do k = il(3), iu(3)
        do j = il(2), iu(2)
            do i = il(1), iu(1)
                row = row + 1
                m = 7*(row-1) + 1
                kc = kappa_guard(i,j,k)
                if (.not. ieee_is_finite(kc) .or. kc < 1.0) error stop 'D08: invalid cell coefficient'
                constant_faces = .true.
                correction = 0.0
                do f = 1, 6
                    a_ep(m+f) = 0.0
                    if (a_vac(m+f) == 0.0) cycle
                    nb = [i,j,k] + offset(:,f)
                    kn = kappa_guard(nb(1),nb(2),nb(3))
                    if (.not. ieee_is_finite(kn) .or. kn < 1.0) error stop 'D08: invalid connected face halo'
                    kf = 0.5*kc + 0.5*kn
                    constant_faces = constant_faces .and. kf == kc
                    a_ep(m+f) = kf*a_vac(m+f)
                    if (present(phi_ext)) correction = correction + (a_ep(m+f)-a_vac(m+f))*phi_ext(nb(1),nb(2),nb(3))
                end do

                ! A row sum contains only conductance to eliminated Dirichlet walls.
                if (constant_faces) then
                    a_ep(m) = kc*a_vac(m)
                else
                    wall = 0.0
                    if (any(a_vac(m+1:m+6) == 0.0)) wall = max(0.0, a_vac(m) + sum(a_vac(m+1:m+6)))
                    a_ep(m) = kc*wall - sum(a_ep(m+1:m+6))
                end if

                rhs_ep(row) = kc*rhs_bc_vac(row)
                if (present(phi_ext)) then
                    rhs_ep(row) = rhs_bc_vac(row) + (a_ep(m)-a_vac(m))*phi_ext(i,j,k) + correction
                end if
                if (present(boundary_rhs)) boundary_rhs(row) = rhs_ep(row)
                rc = rface_lo + (real(i-il(1)) + 0.5)*dr
                volume = rc*dr*da*dz
                rhs_ep(row) = rhs_ep(row) + rho1d(row)*volume/eps0
            end do
        end do
    end do
end subroutine sub_D08_ep_assemble
! 2026-12-06 23:10 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:25 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:50 +08:00 | Zhijun Zhou | edit
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
