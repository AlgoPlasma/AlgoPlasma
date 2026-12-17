!> @file sub_D08_ep_kappa.f90
!> @brief Species-density response for the uniform cylindrical EP model.
!> @author Zhijun Zhou (Codex-assisted), 2026-12-06 23:09 +08:00

!> @brief Compute the dimensionless WarpX electrostatic effective-potential coefficient.
!> @note Use the same default REAL kind as D03 (8 bytes for double-precision HYPRE).
!> ne, ni are cell-centred physical number densities (m^-3); q (C), m (kg), dt (s),
!> and eps0 (F/m) use SI. The caller passes c_ep=4 for the standard WarpX setting.
!> Optional history is the previous accepted coefficient, stored separately from the output.
!> @param[in]     ne               Cell-centred electron number density including macro weights (m^-3).
!> @param[in]     ni               Ion number density on the same cells including macro weights (m^-3).
!> @param[in]     qe               Electron charge (C).
!> @param[in]     qi               Ion charge (C).
!> @param[in]     me               Positive electron mass (kg).
!> @param[in]     mi               Positive ion mass (kg).
!> @param[in]     dt               Field time step (s).
!> @param[in]     eps0             Positive vacuum permittivity (F/m).
!> @param[in]     c_ep             Dimensionless scalar response factor.
!> @param[out]    kappa            Dimensionless response, same shape as ne.
!> @param[in]     previous_kappa   Optional previous accepted response, same shape as ne.
!> @param[in]     filter_alpha     Optional new-sample weight in [0,1] for history filtering.
!> @param[in]     density_floor    Optional lower bound (m^-3) used for each species response.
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
! 2026-12-06 23:09 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! 2026-12-06 23:25 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! 2026-12-17 10:39 +08:00 | Zhijun Zhou | edit (Codex-assisted)
