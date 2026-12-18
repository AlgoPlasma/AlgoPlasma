!> @file test_ep_uniform.f90
!> @author Zhijun ZHOU (2026/12/06)
!> @brief Check the local response and the D03 stencil without a HYPRE solve.

! 2026-12-06 23:09 +08:00 | Zhijun Zhou | edit
! Exercise the production D03 matrix builder without linking the HYPRE solver.
module d03_assembly
    implicit none
contains
#include "sub_D03_hypre_3Draz_uniform_A_mpi.f90"
end module d03_assembly

program test_ep_uniform
    use d03_assembly
    use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa, sub_D08_ep_assemble
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    implicit none

    integer, parameter :: il(3) = [-2,3,7], iu(3) = [0,6,9]
    integer, parameter :: n(3) = iu-il+1, cells = product(n)
    real, parameter :: r0=1.5, dr=0.25, da=2*acos(-1.0)/n(2), dz=0.75, eps0=2.5
    real :: ne(2,1,1), ni(2,1,1), coeff(2,1,1), history(2,1,1)
    real :: guard(il(1)-1:iu(1)+1,il(2)-1:iu(2)+1,il(3)-1:iu(3)+1)
    real :: phi(il(1)-1:iu(1)+1,il(2)-1:iu(2)+1,il(3)-1:iu(3)+1)
    real :: vacuum(7*cells), dressed(7*cells), boundary(cells), rhs(cells)
    real :: zero(cells), rho(cells), charge(cells)
    real :: radii(il(1):iu(1)), rc, rleft, rr, resistance(0:n(1))
    real :: conduct(6), neighbor(6), expected_diag, wall, kc, op_phi
    integer :: i,j,k,row,base
    logical :: connected(6)

    ne(:,1,1)=[0.,3.]
    ni(:,1,1)=[2.,0.]
    history=2.
    call sub_D08_ep_kappa(ne,ni,-2.,2.,1.,4.,2.,1.,1.,coeff,history,0.25,1.)
    call check('filtered response with density floor',coeff(:,1,1),[2.375,3.3125])
    call sub_D08_ep_kappa(ne,ni,-2.,2.,1.,4.,2.,1.,0.,coeff)
    call check('zero EP factor',coeff(:,1,1),[1.,1.])

    ! Radial electrode potentials 1 and 0, periodic theta and z.
    zero=0.
    connected=.false.
    call sub_D03_hypre_3Draz_uniform_A_mpi(il,iu,r0,eps0,dr,da,dz, &
        [0,n(2),n(3)],connected,[2,2,0,0,0,0],[1.,0.,0.,0.,0.,0.],vacuum,zero,boundary)
    row=0
    do k=il(3),iu(3)
        do j=il(2),iu(2)
            do i=il(1),iu(1)
                row=row+1
                rc=r0+(i-il(1)+0.5)*dr
                rho(row)=(-1.)**row*(0.5+row)
                charge(row)=rho(row)*rc*dr*da*dz/eps0
            end do
        end do
    end do
    guard=1.
    call assemble()
    call check('vacuum matrix',dressed,vacuum)
    call check('signed volume charge',rhs,boundary+charge)
    guard=2.5
    call assemble()
    call check('constant coefficient matrix',dressed,2.5*vacuum)
    call check('constant coefficient source',rhs,2.5*boundary+charge)

    ! Nonzero gradients in all three directions, exact periodic halo values.
    do k=il(3)-1,iu(3)+1
        do j=il(2)-1,iu(2)+1
            do i=il(1)-1,iu(1)+1
                guard(i,j,k)=2.+0.1*(i-il(1))+0.2*modulo(j-il(2),n(2))+0.6*modulo(k-il(3),n(3))
            end do
        end do
    end do
    call assemble()
    row=0
    do k=il(3),iu(3)
        do j=il(2),iu(2)
            do i=il(1),iu(1)
                row=row+1
                base=7*(row-1)+1
                rleft=r0+(i-il(1))*dr
                rc=rleft+dr/2
                rr=rleft+dr
                conduct=[rleft*da*dz/dr,rr*da*dz/dr,dr*dz/(rc*da),dr*dz/(rc*da),rc*dr*da/dz,rc*dr*da/dz]
                kc=guard(i,j,k)
                neighbor=[guard(i-1,j,k),guard(i+1,j,k),guard(i,j-1,k),guard(i,j+1,k),guard(i,j,k-1),guard(i,j,k+1)]
                wall=0.
                if (i==il(1)) then
                    wall=2*conduct(1)*kc
                    conduct(1)=0.
                end if
                if (i==iu(1)) then
                    wall=2*conduct(2)*kc
                    conduct(2)=0.
                end if
                conduct=conduct*(kc+neighbor)/2
                expected_diag=sum(conduct)+wall
                call check('face conductances',dressed(base+1:base+6),-conduct)
                call check('diagonal with electrode',dressed(base:base),[expected_diag])
                call check('boundary with signed charge',rhs(row:row),[kc*boundary(row)+charge(row)])
            end do
        end do
    end do

    ! Exact discrete vacuum potential. Sum face resistances from the inner
    ! electrode to each center; the two end segments are half cells.
    do i=0,n(1)
        resistance(i)=dr/((r0+i*dr)*da*dz)
    end do
    resistance(0)=resistance(0)/2
    resistance(n(1))=resistance(n(1))/2
    do i=il(1),iu(1)
        radii(i)=1.-sum(resistance(0:i-il(1)))/sum(resistance)
    end do
    phi=0.
    do i=il(1),iu(1)
        phi(i,:,:)=radii(i)
    end do
    call sub_D08_ep_assemble(il,iu,r0,dr,da,dz,eps0,guard,vacuum,boundary,rho,dressed,rhs,phi)
    row=0
    do k=il(3),iu(3)
        do j=il(2),iu(2)
            do i=il(1),iu(1)
                row=row+1
                base=7*(row-1)+1
                op_phi=dot_product(dressed(base:base+6),[phi(i,j,k),phi(i-1,j,k),phi(i+1,j,k), &
                    phi(i,j-1,k),phi(i,j+1,k),phi(i,j,k-1),phi(i,j,k+1)])
                call check('prescribed electrode solution and signed charge',rhs(row:row),[op_phi+charge(row)])
            end do
        end do
    end do
    print '(a)', 'RESULT: PASS (response, D03 matrix, periodic faces, volume charge, prescribed electrodes)'
contains
    subroutine assemble()
        call sub_D08_ep_assemble(il,iu,r0,dr,da,dz,eps0,guard,vacuum,boundary,rho,dressed,rhs)
    end subroutine assemble

    subroutine check(label,actual,expected)
        character(*), intent(in) :: label
        real, intent(in) :: actual(:),expected(:)
        if (.not.all(ieee_is_finite(actual)) .or. &
            any(abs(actual-expected)>128*epsilon(1.)*max(1.,abs(expected)))) then
            print *,label, ' actual=',actual, ' expected=',expected
            error stop 1
        end if
    end subroutine check
end program test_ep_uniform
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
