!> @file pic_particles.f90
!> @author Zhijun ZHOU (2026/12/07)
!> @brief Load particles, deposit densities, gather fields and apply the Boris push.

! Particle loading, cell-centred CIC, and the Boris step for a cylindrical annulus.
module pic_particles
    use, intrinsic :: iso_fortran_env, only: int64, real64, file_storage_size
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    use mod_A01_Boris_3Dxyz, only: sub_A01_Boris_3Dxyz
    implicit none
    private

    public :: pic_mesh, particle_species, load_cold_species, deposit_species, kick_species, push_species

    public :: load_archived_species

    real, parameter :: pi = acos(-1.0)

    type :: pic_mesh
        integer :: nr, na, nz
        real :: rlo, rhi, theta_span, lz
        logical :: z_periodic = .true.
    end type

    type :: particle_species
        real :: charge, mass
        real, allocatable :: pos(:,:), vel(:,:), weight(:)
    end type

contains

    ! Load cold particles at cell centres. The ordering gives each rank the
    ! same pairs as the original cold case for a given mesh and MPI size.
    subroutine load_cold_species(mesh,sp,density,ppc,axial_displacement,rank,ranks)
        type(pic_mesh), intent(in) :: mesh
        type(particle_species), intent(inout) :: sp
        real, intent(in) :: density, axial_displacement
        integer, intent(in) :: ppc, rank, ranks
        integer :: i,j,k,p,q,pairs,total_pairs,local_pairs,cell_pair
        real :: dr,da,dz,left,right,radius,theta,z,weight

        if (ppc<2 .or. mod(ppc,2)/=0) error stop 'Cold PIC loading requires an even particle count per cell'
        if (abs(axial_displacement)*2*pi>=mesh%lz) error stop 'Cold PIC initial displacement must preserve ordering'
        dr=(mesh%rhi-mesh%rlo)/mesh%nr
        da=mesh%theta_span/mesh%na
        dz=mesh%lz/mesh%nz
        pairs=ppc/2
        total_pairs=pairs*mesh%nr*mesh%na*mesh%nz
        local_pairs=(total_pairs+ranks-1-rank)/ranks
        allocate(sp%pos(3,2*local_pairs),sp%vel(3,2*local_pairs),sp%weight(2*local_pairs))
        sp%vel=0.
        cell_pair=0
        p=1
        do k=1,mesh%nz
            z=(k-0.5)*dz
            z=z+axial_displacement*sin(2*pi*z/mesh%lz)
            do i=1,mesh%nr
                left=mesh%rlo+(i-1)*dr
                right=left+dr
                radius=0.5*(left+right)
                weight=density*0.5*(left+right)*dr*da*dz/ppc
                do q=1,pairs
                    do j=1,mesh%na
                        if (mod(cell_pair,ranks)==rank) then
                            theta=(j-0.5)*da
                            sp%pos(:,p)=[radius*cos(theta),radius*sin(theta),z]
                            sp%pos(:,p+1)=sp%pos(:,p)
                            sp%weight(p:p+1)=weight
                            p=p+2
                        end if
                        cell_pair=cell_pair+1
                    end do
                end do
            end do
        end do
    end subroutine load_cold_species

    ! Read a four-part rotating ECDI archive in its original per-rank order.
    ! Each record contains (r,theta,z,vr,vtheta,vz), with lengths in metres,
    ! theta in radians, and velocities in m/s. Use native binary64 on the
    ! little-endian host that created the archive. Weight is per macroparticle.
    subroutine load_archived_species(mesh,sp,directory,particle_prefix,weight,rank,ranks)
        type(pic_mesh), intent(in) :: mesh
        type(particle_species), intent(inout) :: sp
        character(*), intent(in) :: directory, particle_prefix
        real, intent(in) :: weight
        integer, intent(in) :: rank, ranks
        integer(int64), parameter :: record_size = 6*(storage_size(0.0_real64)/file_storage_size)
        integer(int64) :: file_size
        integer :: unit, ios, count, p
        character(4) :: rank_id
        character(:), allocatable :: path
        real(real64), allocatable :: record(:,:)
        real :: c,s

        if (ranks/=4 .or. rank<0 .or. rank>=ranks) error stop 'The archived PIC input requires four ranks'
        if (particle_prefix/='ele' .and. particle_prefix/='ion') error stop 'Unknown archived particle species'
        if (.not.ieee_is_finite(weight) .or. weight<=0.) error stop 'Invalid archived macroparticle weight'
        write(rank_id,'(i4.4)') rank
        path=trim(directory)//'/par_'//trim(particle_prefix)//'_init.rank'//rank_id//'.bin'
        open(newunit=unit,file=path,access='stream',form='unformatted',status='old',action='read', &
            convert='little_endian',iostat=ios)
        if (ios/=0) error stop 'Could not open an archived PIC particle file'
        inquire(unit=unit,size=file_size,iostat=ios)
        if (ios/=0) error stop 'Could not measure the archived PIC particle file'
        if (file_size<=0 .or. mod(file_size,record_size)/=0 .or. file_size/record_size>huge(count)) &
            error stop 'Invalid archived PIC particle record count'
        count=int(file_size/record_size)
        allocate(record(6,count))
        read(unit,iostat=ios) record
        close(unit)
        if (ios/=0) error stop 'Could not read all archived PIC particle records'
        if (.not.all(ieee_is_finite(record))) error stop 'Archived PIC input contains a nonfinite particle'
        if (any(record(1,:)<mesh%rlo) .or. any(record(1,:)>mesh%rhi) .or. &
            any(record(2,:)<0.) .or. any(record(2,:)>=mesh%theta_span) .or. &
            any(record(3,:)<0.) .or. any(record(3,:)>mesh%lz)) error stop 'Archived PIC position is outside the mesh'

        if (allocated(sp%pos)) deallocate(sp%pos,sp%vel,sp%weight)
        allocate(sp%pos(3,count),sp%vel(3,count),sp%weight(count))
        do p=1,count
            c=cos(record(2,p))
            s=sin(record(2,p))
            sp%pos(:,p)=[record(1,p)*c,record(1,p)*s,record(3,p)]
            sp%vel(:,p)=[record(4,p)*c-record(5,p)*s,record(4,p)*s+record(5,p)*c,record(6,p)]
        end do
        sp%weight=weight
    end subroutine load_archived_species

    subroutine deposit_species(mesh,sp,density)
        type(pic_mesh), intent(in) :: mesh
        type(particle_species), intent(in) :: sp
        real, intent(out) :: density(mesh%nr,mesh%na,mesh%nz)
        integer :: p, i, j, k, ir(2), ia(2), iz(2)
        real :: dr, da, dz, weights(2,3), radius, theta, number, inv_step(3)

        dr = (mesh%rhi-mesh%rlo)/mesh%nr
        da = mesh%theta_span/mesh%na
        dz = mesh%lz/mesh%nz
        inv_step = 1.0/[dr,da,dz]
        density = 0.0
        do p=1,size(sp%weight)
            radius = sqrt(sum(sp%pos(1:2,p)**2))
            theta = modulo(atan2(sp%pos(2,p),sp%pos(1,p)),2*pi)
            if (theta > mesh%theta_span) theta = modulo(atan2(sp%pos(2,p),sp%pos(1,p)),mesh%theta_span)
            call stencil(mesh,radius,theta,sp%pos(3,p),inv_step,ir,ia,iz,weights)
            do k=1,2
                do j=1,2
                    number = weights(k,3)*weights(j,2)*sp%weight(p)
                    do i=1,2
                        density(ir(i),ia(j),iz(k)) = density(ir(i),ia(j),iz(k))+weights(i,1)*number
                    end do
                end do
            end do
        end do
        do i=1,mesh%nr
            radius = mesh%rlo+(i-0.5)*dr
            density(i,:,:) = density(i,:,:)/(radius*dr*da*dz)
        end do
    end subroutine deposit_species

    subroutine stencil(mesh,radius,theta,z,inv_step,ir,ia,iz,weights)
        type(pic_mesh), intent(in) :: mesh
        real, intent(in) :: radius, theta, z, inv_step(3)
        integer, intent(out) :: ir(2), ia(2), iz(2)
        real, intent(out) :: weights(2,3)
        real :: cell(3), fraction(3)
        integer :: lower(3)

        cell = [radius-mesh%rlo,theta,z]*inv_step+0.5
        lower = floor(cell)
        fraction = cell-real(lower)
        weights(1,:) = 1.0-fraction
        weights(2,:) = fraction

        ! Reflecting directions fold the centre ghost into its adjacent owned cell.
        ir = max(1,min(mesh%nr,[lower(1),lower(1)+1]))
        ia = 1+modulo([lower(2)-1,lower(2)],mesh%na)
        if (mesh%z_periodic) then
            iz = 1+modulo([lower(3)-1,lower(3)],mesh%nz)
        else
            iz = max(1,min(mesh%nz,[lower(3),lower(3)+1]))
        end if
    end subroutine stencil

    ! Kick the velocities in place at fixed positions. A signed dt permits the
    ! initial backward half-step for leapfrog.
    subroutine kick_species(mesh,sp,efield,bz,dt)
        type(pic_mesh), intent(in) :: mesh
        type(particle_species), intent(inout) :: sp
        real, intent(in) :: efield(3,mesh%nr,mesh%na,mesh%nz), bz, dt

        call move_species(mesh,sp,efield,bz,dt,.false.)
    end subroutine kick_species

    ! Boris updates velocities at the old positions, then drift with specular walls.
    subroutine push_species(mesh,sp,efield,bz,dt)
        type(pic_mesh), intent(in) :: mesh
        type(particle_species), intent(inout) :: sp
        real, intent(in) :: efield(3,mesh%nr,mesh%na,mesh%nz), bz, dt

        if (dt <= 0.0) error stop 'PIC drift step must be positive'
        call move_species(mesh,sp,efield,bz,dt,.true.)
    end subroutine push_species

    subroutine move_species(mesh,sp,efield,bz,dt,drift)
        type(pic_mesh), intent(in) :: mesh
        type(particle_species), intent(inout) :: sp
        real, intent(in) :: efield(3,mesh%nr,mesh%na,mesh%nz), bz, dt
        logical, intent(in) :: drift
        integer :: p, i, j, k, ir(2), ia(2), iz(2)
        real :: radius, theta, c, s, weights(2,3), e_cyl(3), e_cart(3), magnetic(3), kick, inv_step(3)

        inv_step = real([mesh%nr,mesh%na,mesh%nz])/[mesh%rhi-mesh%rlo,mesh%theta_span,mesh%lz]
        kick = sp%charge*dt/(2*sp%mass)
        magnetic = [0.0,0.0,bz]
        do p=1,size(sp%weight)
            radius = sqrt(sum(sp%pos(1:2,p)**2))
            c = sp%pos(1,p)/radius
            s = sp%pos(2,p)/radius
            theta = modulo(atan2(s,c),2*pi)
            if (theta > mesh%theta_span) theta = modulo(atan2(s,c),mesh%theta_span)
            call stencil(mesh,radius,theta,sp%pos(3,p),inv_step,ir,ia,iz,weights)
            e_cyl = 0.0
            do k=1,2
                do j=1,2
                    do i=1,2
                        e_cyl = e_cyl+weights(i,1)*weights(j,2)*weights(k,3)*efield(:,ir(i),ia(j),iz(k))
                    end do
                end do
            end do
            e_cart = [c*e_cyl(1)-s*e_cyl(2),s*e_cyl(1)+c*e_cyl(2),e_cyl(3)]
            call sub_A01_Boris_3Dxyz(sp%vel(:,p),e_cart,magnetic,kick)
            if (drift) call drift_particle(mesh,sp%pos(:,p),sp%vel(:,p),dt)
        end do
    end subroutine move_species

    subroutine drift_particle(mesh,pos,vel,dt)
        type(pic_mesh), intent(in) :: mesh
        real, intent(inout) :: pos(3), vel(3)
        real, intent(in) :: dt
        real :: remain, speed2, radius2, radial_dot, inner2, outer2
        real :: root, discriminant, distance, end_radius2, end_xy(2), normal(2), theta, shift, c, s
        integer :: bounce

        remain = dt
        speed2 = sum(vel(1:2)**2)
        inner2 = mesh%rlo**2
        outer2 = mesh%rhi**2
        do bounce=1,128
            end_xy = pos(1:2)+remain*vel(1:2)
            end_radius2 = sum(end_xy**2)
            if (speed2 == 0.0) exit

            ! A chord can hit the inner wall even when its two endpoints are in the annulus.
            radius2 = sum(pos(1:2)**2)
            radial_dot = dot_product(pos(1:2),vel(1:2))
            discriminant = radial_dot**2-speed2*(radius2-inner2)
            distance = huge(1.0)
            if (radial_dot < 0.0 .and. discriminant > 0.0) then
                root = sqrt(discriminant)
                distance = max(0.0,(radius2-inner2)/(root-radial_dot))
            end if
            if (distance > remain) then
                if (end_radius2 <= outer2) exit
                root = sqrt(max(0.0,radial_dot**2+speed2*(outer2-radius2)))
                if (radial_dot > 0.0) then
                    distance = max(0.0,(outer2-radius2)/(root+radial_dot))
                else
                    distance = (root-radial_dot)/speed2
                end if
            end if
            pos(1:2) = pos(1:2)+distance*vel(1:2)
            normal = pos(1:2)/sqrt(sum(pos(1:2)**2))
            vel(1:2) = vel(1:2)-2*dot_product(vel(1:2),normal)*normal
            remain = max(0.0,remain-distance)
        end do
        if (bounce > 128) error stop 'PIC step exceeded 128 radial wall crossings'
        pos(1:2) = end_xy
        theta = modulo(atan2(pos(2),pos(1)),2*pi)
        if (theta >= mesh%theta_span) then
            shift = modulo(atan2(pos(2),pos(1)),mesh%theta_span)-atan2(pos(2),pos(1))
            c = cos(shift)
            s = sin(shift)
            pos(1:2) = [c*pos(1)-s*pos(2),s*pos(1)+c*pos(2)]
            vel(1:2) = [c*vel(1)-s*vel(2),s*vel(1)+c*vel(2)]
        end if

        pos(3) = pos(3)+dt*vel(3)
        if (mesh%z_periodic) then
            pos(3) = modulo(pos(3),mesh%lz)
        else
            pos(3) = modulo(pos(3),2*mesh%lz)
            if (pos(3) >= mesh%lz) then
                pos(3) = 2*mesh%lz-pos(3)
                vel(3) = -vel(3)
            end if
        end if
    end subroutine drift_particle

    subroutine ion_rotation(sp,weighted_omega,weight_total)
        type(particle_species), intent(in) :: sp
        real, intent(out) :: weighted_omega, weight_total
        integer :: p

        weighted_omega = 0.0
        do p=1,size(sp%weight)
            weighted_omega = weighted_omega+sp%weight(p)* &
                (sp%pos(1,p)*sp%vel(2,p)-sp%pos(2,p)*sp%vel(1,p))/sum(sp%pos(1:2,p)**2)
        end do
        weight_total = sum(sp%weight)
    end subroutine ion_rotation
end module pic_particles
! 2026-12-07 00:13 +08:00 | Zhijun Zhou | edit
! 2026-12-07 00:19 +08:00 | Zhijun Zhou | edit
! 2026-12-07 10:38 +08:00 | Zhijun Zhou | edit
! 2026-12-07 11:32 +08:00 | Zhijun Zhou | edit
! 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit
! 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
