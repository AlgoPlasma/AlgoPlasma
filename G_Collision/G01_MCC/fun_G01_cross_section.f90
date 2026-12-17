!> @file fun_G01_cross_section.f90
!> @brief Interpolate a tabulated collision cross section.
!>
!> @details
!> Evaluates the cross section at ``energy`` by linear interpolation on a
!> strictly increasing, possibly nonuniform energy grid. Energies outside the table are clamped to the
!> nearest boundary value.
!>
!> @author Lihuan XIE (2025/12/18)
!> @author Updates: Baisheng Wang (Codex-assisted)
!>
!> @param[in] energy Particle energy at which the cross section is evaluated.
!> @param[in] Nmax Number of tabulated energy points.
!> @param[in] cross_section Tabulated data ``(1:2,1:Nmax)``. Row 1 stores
!>   energy values and row 2 stores cross-section values.
!> @return Interpolated or boundary-clamped cross-section value.

function fun_G01_cross_section(energy,Nmax,cross_section)

    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    implicit none

    real :: fun_G01_cross_section
    integer,intent(in) :: Nmax
    real,intent(in) :: energy,cross_section(2,Nmax)
    integer :: lower,upper,middle
    real :: weight

    if (Nmax < 2) error stop "G01 requires at least two energy points"
    if (.not.ieee_is_finite(energy)) error stop "G01 nonfinite interpolation energy"
    ! Compare energies before converting anything to an integer index.
    if (energy <= cross_section(1,1)) then
        fun_G01_cross_section = cross_section(2,1)
    else if (energy >= cross_section(1,Nmax)) then
        fun_G01_cross_section = cross_section(2,Nmax)
    else
        lower = 1
        upper = Nmax
        do while (upper-lower > 1)
            middle = lower+(upper-lower)/2
            if (energy < cross_section(1,middle)) then
                upper = middle
            else
                lower = middle
            end if
        end do
        weight = (energy-cross_section(1,lower))/(cross_section(1,upper)-cross_section(1,lower))
        fun_G01_cross_section = (1.0-weight)*cross_section(2,lower)+weight*cross_section(2,upper)
    end if
end function fun_G01_cross_section

! 2026-12-16 19:15 +08:00 | Baisheng Wang (Codex-assisted)

! 2026-12-17 11:05 +08:00 | Baisheng Wang (Codex-assisted)
