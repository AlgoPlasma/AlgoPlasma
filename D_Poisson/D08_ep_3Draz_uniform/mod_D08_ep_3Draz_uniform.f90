!> @file mod_D08_ep_3Draz_uniform.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Include the local density response and seven-point assembly kernels without MPI or HYPRE.
!> @details Adapted from pmsl-pic-3d-raz-ep/src/mod_ep_poisson_3draz.f90.

module mod_D08_ep_3Draz_uniform
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    implicit none
    private
    public :: sub_D08_ep_kappa, sub_D08_ep_assemble

contains

    include "sub_D08_ep_kappa.f90"
    include "sub_D08_ep_assemble.f90"

end module mod_D08_ep_3Draz_uniform
! 2026-12-06 23:09 +08:00 | Zhijun Zhou | edit
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
