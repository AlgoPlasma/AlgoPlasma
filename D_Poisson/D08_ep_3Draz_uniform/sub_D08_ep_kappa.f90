!> @file sub_D08_ep_kappa.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Compute the effective-potential coefficient from electron and ion number densities.
!> @details
!>   - Use nonnegative physical densities on the same local mesh.
!>   - Apply the density floor before computing the response.
!>   - Filter only when a previous coefficient is supplied.
!>   - Use the same default REAL kind as D03 (8 bytes for double-precision HYPRE).

!> @param[in]     ne               real(nr,na,nz), Weighted electron number density (m⁻³).
!> @param[in]     ni               real(nr,na,nz), Weighted ion number density (m⁻³).
!> @param[in]     qe               real, Electron charge (C).
!> @param[in]     me               real, Positive electron mass (kg).
!> @param[in]     qi               real, Ion charge (C).
!> @param[in]     mi               real, Positive ion mass (kg).
!> @param[in]     dt               real, Nonnegative field step (s).
!> @param[in]     eps0             real, Positive vacuum permittivity (F/m).
!> @param[in]     c_ep             real, Nonnegative response factor, 4 in the reference tests.
!> @param[out]    kappa            real(nr,na,nz), Dimensionless cell response.
!> @param[in]     previous_kappa   real(nr,na,nz), Optional. Previous coefficient, at least 1, stored separately.
!> @param[in]     filter_alpha     real, Optional. New sample weight in [0,1], default 0.1.
!> @param[in]     density_floor    real, Optional. Density floor per species (m⁻³), default 0.
subroutine sub_D08_ep_kappa(ne, ni, qe, me, qi, mi, dt, eps0, c_ep, kappa, &
                            previous_kappa, filter_alpha, density_floor)
    real, intent(in) :: ne(:,:,:), ni(:,:,:), qe, me, qi, mi, dt, eps0, c_ep
    real, intent(out) :: kappa(:,:,:)
    real, intent(in), optional :: previous_kappa(:,:,:), filter_alpha, density_floor
    real :: alpha, floor_n, scale, response_e, response_i

    if (any(shape(ne) /= shape(ni)) .or. any(shape(ne) /= shape(kappa))) &
        error stop 'D08: density and coefficient array shapes must match'
    alpha = 0.1
    floor_n = 0.0
    if (present(filter_alpha)) alpha = filter_alpha
    if (present(density_floor)) floor_n = density_floor
    if (.not. all(ieee_is_finite([qe, me, qi, mi, dt, eps0, c_ep, alpha, floor_n]))) &
        error stop 'D08: nonfinite EP input parameter'
    if (min(me, mi, eps0) <= 0.0 .or. min(dt, c_ep, floor_n, alpha) < 0.0 .or. alpha > 1.0) &
        error stop 'D08: invalid mass, permittivity, step, factor, floor or filter weight'
    if (.not. all(ieee_is_finite(ne)) .or. .not. all(ieee_is_finite(ni))) &
        error stop 'D08: nonfinite density'
    if (any(ne < 0.0) .or. any(ni < 0.0)) error stop 'D08: negative number density'

    scale = 0.25 * c_ep * dt**2 / eps0
    response_e = scale * (qe**2 / me)
    response_i = scale * (qi**2 / mi)
    kappa = 1.0 + response_e * max(ne, floor_n) + response_i * max(ni, floor_n)
    if (present(previous_kappa)) then
        if (any(shape(previous_kappa) /= shape(kappa))) error stop 'D08: invalid history shape'
        if (.not. all(ieee_is_finite(previous_kappa)) .or. any(previous_kappa < 1.0)) &
            error stop 'D08: invalid coefficient history'
        kappa = 1.0 + ((1.0-alpha)*(previous_kappa-1.0) + alpha*(kappa-1.0))
    end if
    if (.not. all(ieee_is_finite(kappa))) error stop 'D08: EP coefficient overflow'
end subroutine sub_D08_ep_kappa
! 2026-12-06 23:09 +08:00 | Zhijun Zhou | edit
! 2026-12-06 23:25 +08:00 | Zhijun Zhou | edit
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
