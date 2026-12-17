!> @file mod_D08_ep_3Draz_uniform.f90
!> @brief Public interfaces for the D08 response and matrix assembly.
!> @author Zhijun Zhou (Codex-assisted), 2026-12-06 23:09 +08:00

!> @brief Scalar effective-potential (EP) field assembly for the uniform cylindrical D03 mesh.
!> @note Use the same default REAL kind as D03 (8 bytes for double-precision HYPRE).
!> Adapted from pmsl-pic-3d-raz-ep/src/mod_ep_poisson_3draz.f90.
module mod_D08_ep_3Draz_uniform
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    implicit none
    private
    public :: sub_D08_ep_kappa, sub_D08_ep_assemble

contains

    include "sub_D08_ep_kappa.f90"
    include "sub_D08_ep_assemble.f90"

end module mod_D08_ep_3Draz_uniform
! 2026-12-06 23:09 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit (Codex-assisted)
! 2026-12-17 10:39 +08:00 | Zhijun Zhou | edit (Codex-assisted)
