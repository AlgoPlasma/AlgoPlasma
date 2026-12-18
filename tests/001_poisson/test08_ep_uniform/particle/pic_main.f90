!> @file pic_main.f90
!> @author Zhijun ZHOU (2026/12/07)
!> @brief Test electrostatic field coupling with cold and rotating particle populations.

program pic_3draz
    use, intrinsic :: iso_fortran_env, only: error_unit
    use mpi
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite, ieee_quiet_nan, ieee_value
    use pic_particles, only: pic_mesh, particle_species, load_cold_species, load_archived_species, &
        deposit_species, push_species, kick_species
    use mod_D03_hypre_3Draz_uniform, only: sub_D03_hypre_3Draz_uniform_A_mpi
    use mod_D08_ep_3Draz_uniform, only: sub_D08_ep_kappa
    use mod_D08_ep_fieldstep, only: sub_D08_ep_solve
    implicit none

    real, parameter :: pi=acos(-1.), qe=1.602176634e-19, me=9.1093837015e-31, eps0=8.8541878128e-12
    real, parameter :: proton=1.67262192369e-27
    real, parameter :: cep=4.
    real, parameter :: reference_wall_voltage=61.015635798109578
    real, parameter :: reference_ion_mass=2.18017e-25
    real, parameter :: reference_e_weight=2812.7634325935342, reference_i_weight=2812.5
    type(pic_mesh) :: mesh
    type(particle_species) :: electrons, ions
    character(16) :: case_kind='cold', method='ep'
    character(512) :: input_file, archived_particles=''
    integer :: nr=8, na=32, nz=16, ppc=16, steps=200, sample_every=1, seed=1729
    real :: dt=5.e-11, perturbation=0.001
    logical :: drive=.true., legacy_probes=.false.
    namelist /pic/ case_kind,method,nr,na,nz,ppc,steps,sample_every,seed,dt,perturbation,drive,legacy_probes,archived_particles

    integer :: rank, ranks, ierr, unit, trace, io, step, nlocal, nzloc, complete, k
    integer :: lo(3), hi(3), bc(6), period(3)
    integer, parameter :: probe_count=8
    integer :: probe_trace
    real :: probe_r(3), probe_z(5)
    integer, allocatable :: counts(:), offsets(:)
    integer(8) :: solver, grid, stencil, matrix, vec_b, vec_x
    logical :: peer(6), cold, effective
    real :: dr, da, dz, bz, rcenter, n0, mi
    real :: bc_value(6), start, elapsed, global_elapsed, omega_p, rms, initial_rms, charge_error
    real :: ne_count, ni_count, radial_bound, tolerance
    real, allocatable :: ne(:,:,:), ni(:,:,:), kappa(:,:,:), local_kappa(:,:,:), volume(:)
    real, allocatable :: phi(:,:,:), field(:,:,:,:), a_vac(:), rhs_bc(:), rho(:), solution(:), boundary(:)

    call MPI_Init(ierr)
    call MPI_Comm_rank(MPI_COMM_WORLD,rank,ierr)
    call MPI_Comm_size(MPI_COMM_WORLD,ranks,ierr)
    call get_command_argument(1,input_file)
    if (len_trim(input_file)==0) call fail('usage: pic_3draz input.nml')
    open(newunit=unit,file=trim(input_file),action='read',status='old',iostat=io)
    if (io/=0) call fail('could not open input namelist')
    read(unit,nml=pic,iostat=io)
    close(unit)
    if (io/=0) call fail('invalid pic namelist')
    cold=case_kind=='cold'
    effective=method=='ep'
    if (.not.cold .and. case_kind/='ecdi') call fail('case_kind must be cold or ecdi')
    if (cold .and. len_trim(archived_particles)>0) call fail('archived_particles requires the ECDI case')
    if (.not.cold .and. (len_trim(archived_particles)==0 .or. .not.drive .or. &
        ranks/=4 .or. nr/=24 .or. na/=96 .or. nz/=4)) &
        call fail('the ECDI case requires archived particles, a 24x96x4 grid and four ranks')
    if (legacy_probes .and. cold) call fail('legacy_probes requires the ecdi case')
    if (.not.effective .and. method/='explicit') call fail('method must be explicit or ep')
    if (min(nr,na,nz)<4 .or. mod(nz,ranks)/=0 .or. min(ppc,steps,sample_every)<1 .or. &
        dt<=0. .or. perturbation<=0.) call fail('invalid mesh, rank count, step or perturbation')
    call HYPRE_Initialize(ierr)

    if (cold) then
        rcenter=0.040
        radial_bound=0.015
        mesh%theta_span=0.35
        mesh%lz=0.030
        n0=1.e16
        mi=proton
        bz=0.
        tolerance=1.e-10
        bc=[3,3,0,0,2,2]
    else
        rcenter=0.25
        radial_bound=0.00144
        mesh%theta_span=0.0225
        mesh%lz=0.000256
        n0=1.e17
        mi=reference_ion_mass
        bz=0.02
        tolerance=1.e-7
        bc=[2,2,0,0,3,3]
    end if
    mesh%nr=nr
    mesh%na=na
    mesh%nz=nz
    mesh%rlo=rcenter-radial_bound
    mesh%rhi=rcenter+radial_bound
    mesh%z_periodic=.false.
    dr=(mesh%rhi-mesh%rlo)/nr
    da=mesh%theta_span/na
    dz=mesh%lz/nz
    omega_p=sqrt(n0*qe**2/eps0*(1./me+1./mi))

    electrons%charge=-qe
    electrons%mass=me
    ions%charge=qe
    ions%mass=mi
    if (cold) then
        call load_cold_species(mesh,electrons,n0,ppc,perturbation*mesh%lz,rank,ranks)
        call load_cold_species(mesh,ions,n0,ppc,0.,rank,ranks)
    else
        call load_archived_species(mesh,electrons,trim(archived_particles),'ele',reference_e_weight,rank,ranks)
        call load_archived_species(mesh,ions,trim(archived_particles),'ion',reference_i_weight,rank,ranks)
    end if
    call MPI_Allreduce(sum(electrons%weight),ne_count,1,MPI_DOUBLE_PRECISION,MPI_SUM,MPI_COMM_WORLD,ierr)
    call MPI_Allreduce(sum(ions%weight),ni_count,1,MPI_DOUBLE_PRECISION,MPI_SUM,MPI_COMM_WORLD,ierr)

    nzloc=nz/ranks
    lo=[1,1,rank*nzloc+1]
    hi=[nr,na,lo(3)+nzloc-1]
    nlocal=nr*na*nzloc
    allocate(counts(ranks),offsets(ranks),volume(nr))
    counts=nlocal
    offsets=[(k*nlocal,k=0,ranks-1)]
    volume=[((mesh%rlo+(k-0.5)*dr)*dr*da*dz,k=1,nr)]
    allocate(ne(nr,na,nz),ni(nr,na,nz),kappa(nr,na,nz),phi(nr,na,nz),field(3,nr,na,nz))
    allocate(local_kappa(0:nr+1,0:na+1,0:nzloc+1))
    allocate(a_vac(7*nlocal),rhs_bc(nlocal),rho(nlocal),solution(nlocal),boundary(nlocal))
    period=[0,na,0]
    peer=[.false.,.false.,.false.,.false.,rank>0,rank<ranks-1]
    bc_value=0.
    if (.not.cold) bc_value(2)=reference_wall_voltage
    rho=0.
    solution=0.
    call sub_D03_hypre_3Draz_uniform_A_mpi(lo,hi,mesh%rlo,eps0,dr,da,dz,period,peer,bc,bc_value,a_vac,rho,rhs_bc)

    if (rank==0) then
        if (cold) then
            open(newunit=trace,file='modes.csv',action='write',status='replace')
            write(trace,'(a)') 'step,t,mode,e_real,e_imag,ni_real,ni_imag,ui,er_rms'
        end if
        print '(a,es16.8,a,es16.8)', 'omega_p=',omega_p, ' h=',omega_p*dt
    end if
    if (legacy_probes) call open_probe_files()
    charge_error=0.
    call solve_field(0)
    initial_rms=field_rms()
    if (initial_rms<=0. .or. .not.ieee_is_finite(initial_rms)) call fail('missing initial field')
    call diagnostics(0,initial_rms)
    if (cold) then
        call kick_species(mesh,electrons,field,bz,-0.5*dt)
        call kick_species(mesh,ions,field,bz,-0.5*dt)
    end if

    call MPI_Barrier(MPI_COMM_WORLD,ierr)
    start=MPI_Wtime()
    complete=0
    do step=1,steps
        call push_species(mesh,electrons,field,bz,dt)
        call push_species(mesh,ions,field,bz,dt)
        call solve_field(step)
        complete=step
        if (mod(step,sample_every)==0 .or. step==steps .or. cold) then
            rms=field_rms()
            call diagnostics(step,rms)
            if (cold .and. rms>10*initial_rms) exit
        end if
    end do
    elapsed=MPI_Wtime()-start
    call MPI_Reduce(elapsed,global_elapsed,1,MPI_DOUBLE_PRECISION,MPI_MAX,0,MPI_COMM_WORLD,ierr)
    if (charge_error>5.e-12) call fail('particle deposition lost charge')
    call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,mesh%rlo,dr,da,dz,eps0,period,local_kappa,a_vac,rhs_bc,rho, &
        tolerance,solution,.false.,.true.,solver,grid,stencil,matrix,vec_b,vec_x)
    if (rank==0) then
        if (cold) close(trace)
        if (legacy_probes) close(probe_trace)
        print '(a,i0,2(1x,es17.9))', 'PIC_RESULT ',complete,global_elapsed,charge_error
    end if
    call HYPRE_Finalize(ierr)
    call MPI_Finalize(ierr)

contains

    subroutine fail(message)
        character(*), intent(in) :: message
        if (rank==0) then
            write(error_unit,'(a)') message
            flush(error_unit)
        end if
        call MPI_Abort(MPI_COMM_WORLD,1,ierr)
    end subroutine

    subroutine solve_field(field_step)
        integer, intent(in) :: field_step
        logical :: initial
        integer :: i,j,k,z_index,solve_status
        real :: left,right,radius,relative_residual

        initial=field_step==0
        call deposit_species(mesh,electrons,ne)
        call deposit_species(mesh,ions,ni)
        call MPI_Allreduce(MPI_IN_PLACE,ne,size(ne),MPI_DOUBLE_PRECISION,MPI_SUM,MPI_COMM_WORLD,ierr)
        call MPI_Allreduce(MPI_IN_PLACE,ni,size(ni),MPI_DOUBLE_PRECISION,MPI_SUM,MPI_COMM_WORLD,ierr)
        if (.not.cold) then
            rho=reshape(qe*(ni(:,:,lo(3):hi(3))-ne(:,:,lo(3):hi(3))),[nlocal])
        else
            rho=reshape(qe*((ni(:,:,lo(3):hi(3))-n0)-(ne(:,:,lo(3):hi(3))-n0)),[nlocal])
        end if
        if (effective) then
            call sub_D08_ep_kappa(ne,ni,-qe,me,qe,mi,dt,eps0,cep,kappa)
            do k=0,nzloc+1
                z_index=max(1,min(nz,lo(3)+k-1))
                do j=0,na+1
                    local_kappa(1:nr,j,k)=kappa(:,1+modulo(j-1,na),z_index)
                end do
            end do
            local_kappa(0,:,:)=local_kappa(1,:,:)
            local_kappa(nr+1,:,:)=local_kappa(nr,:,:)
        else
            local_kappa=1.
        end if
        call sub_D08_ep_solve(MPI_COMM_WORLD,lo,hi,mesh%rlo,dr,da,dz,eps0,period,local_kappa,a_vac,rhs_bc,rho, &
            tolerance,solution,initial,.false.,solver,grid,stencil,matrix,vec_b,vec_x, &
            reuse_matrix=(.not.effective .and. .not.initial),boundary_rhs=boundary, &
            status=solve_status,residual=relative_residual)
        if (solve_status/=0) then
            if (rank==0) then
                write(error_unit,'(a,i0,a,i0,a,es12.4,a,es12.4)') 'PIC field solve failed at step ',field_step, &
                    ', status=',solve_status,', relative residual=',relative_residual,', tolerance=',tolerance
                flush(error_unit)
            end if
            ! D08 reports a collective status. Let rank zero finish the diagnostic before aborting.
            call MPI_Barrier(MPI_COMM_WORLD,ierr)
            call MPI_Abort(MPI_COMM_WORLD,1,ierr)
        end if
        call MPI_Allgatherv(solution,nlocal,MPI_DOUBLE_PRECISION,phi,counts,offsets,MPI_DOUBLE_PRECISION,MPI_COMM_WORLD,ierr)
        if (.not.all(ieee_is_finite(phi))) call fail('nonfinite solved potential')

        do k=1,nz
            do j=1,na
                do i=1,nr
                    radius=mesh%rlo+(i-0.5)*dr
                    left=phi(max(i-1,1),j,k)
                    right=phi(min(i+1,nr),j,k)
                    if (.not.cold .and. i==1) left=-phi(i,j,k)
                    if (.not.cold .and. i==nr) right=2*bc_value(2)-phi(i,j,k)
                    field(1,i,j,k)=(left-right)/(2*dr)
                    field(2,i,j,k)=(phi(i,1+modulo(j-2,na),k)-phi(i,1+modulo(j,na),k))/(2*radius*da)
                    left=phi(i,j,max(k-1,1))
                    right=phi(i,j,min(k+1,nz))
                    if (cold .and. k==1) left=-phi(i,j,k)
                    if (cold .and. k==nz) right=-phi(i,j,k)
                    field(3,i,j,k)=(left-right)/(2*dz)
                end do
            end do
        end do
    end subroutine

    real function field_rms()
        integer :: i
        field_rms=0.
        do i=1,nr
            field_rms=field_rms+volume(i)*sum(field(:,i,:,:)**2)
        end do
        field_rms=sqrt(field_rms/(sum(volume)*na*nz))
    end function

    subroutine diagnostics(index,rms_field)
        integer, intent(in) :: index
        real, intent(in) :: rms_field
        integer :: j
        real :: axial_mode

        charge_error=max(charge_error,abs(sum(matmul(volume,reshape(ne,[nr,na*nz])))/ne_count-1.), &
            abs(sum(matmul(volume,reshape(ni,[nr,na*nz])))/ni_count-1.))
        if (legacy_probes) call sample_probes(index)
        if (.not.cold .or. rank/=0) return
        axial_mode=0.
        do j=1,nz
            axial_mode=axial_mode+sin(2*pi*(j-0.5)/nz)*dot_product(volume,sum(field(3,:,:,j),dim=2))
        end do
        axial_mode=2*axial_mode/(sum(volume)*na*nz)
        write(trace,'(i0,a,es23.15,a,i0,6(a,es23.15))') index,',',index*dt,',',1, &
            ',',axial_mode,',',0.,',',0.,',',0.,',',0.,',',rms_field
    end subroutine

    subroutine open_probe_files()
        integer :: metadata, ir, iz, patch

        probe_r = mesh%rlo+(mesh%rhi-mesh%rlo)*[0.25,0.50,0.75]
        probe_z = mesh%lz*[0.0,0.25,0.50,0.75,1.0]
        if (rank/=0) return
        open(newunit=metadata,file='ecdi_patches.csv',action='write',status='replace')
        write(metadata,'(a)') 'patch,rlo_m,rhi_m,zlo_m,zhi_m,angular_span_rad,mpi_ranks,sample_stride'
        do iz=1,4
            do ir=1,2
                patch=2*(iz-1)+ir
                write(metadata,'(i0,5(",",es22.14e3),2(",",i0))') &
                    patch,probe_r(ir:ir+1),probe_z(iz:iz+1),mesh%theta_span,ranks,sample_every
            end do
        end do
        close(metadata)
        open(newunit=probe_trace,file='ecdi_modes.csv',action='write',status='replace')
        write(probe_trace,'(a)') 'step,time_s,patch,r_m,z_m,Ltheta_m,mode,ea_re,ea_im,ni_re,ni_im,'// &
            'ne0,ni0,ez0,br0,ue_theta,ui_theta,te_eV,ti_eV,bz0,te_perp_r_eV,ti_perp_r_eV,ne_macro,ni_macro,'// &
            'er0,te_perp_z_eV,ti_perp_z_eV,ne_re,ne_im'
    end subroutine open_probe_files

    subroutine probe_particle_moments(sp, moments)
        type(particle_species), intent(in) :: sp
        real, intent(out) :: moments(8,probe_count)
        real :: r,z,v(3),w
        integer :: p,ir,iz,patch

        moments=0.
        do p=1,size(sp%weight)
            r=hypot(sp%pos(1,p),sp%pos(2,p))
            z=sp%pos(3,p)
            if (r<probe_r(1) .or. r>=probe_r(3) .or. z<probe_z(1) .or. z>=probe_z(5)) cycle
            ir=merge(1,2,r<probe_r(2))
            iz=count(z>=probe_z(1:4))
            patch=2*(iz-1)+ir
            v(1)=(sp%pos(1,p)*sp%vel(1,p)+sp%pos(2,p)*sp%vel(2,p))/r
            v(2)=(sp%pos(1,p)*sp%vel(2,p)-sp%pos(2,p)*sp%vel(1,p))/r
            v(3)=sp%vel(3,p)
            w=sp%weight(p)
            moments(:,patch)=moments(:,patch)+[1.,w,w*v,w*v*v]
        end do
    end subroutine probe_particle_moments

    subroutine probe_velocity_stats(moment,mass,ua,temp,temp_perp_r,temp_perp_z)
        real, intent(in) :: moment(8), mass
        real, intent(out) :: ua, temp, temp_perp_r, temp_perp_z
        real :: mean(3), variance(3)

        if (moment(2)<=0.) then
            ua=ieee_value(0.,ieee_quiet_nan)
            temp=ua
            temp_perp_r=ua
            temp_perp_z=ua
            return
        end if
        mean=moment(3:5)/moment(2)
        variance=max(0.,moment(6:8)/moment(2)-mean**2)*mass/qe
        ua=mean(2)
        temp=sum(variance)/3
        temp_perp_r=sum(variance(2:3))/2
        temp_perp_z=sum(variance(1:2))/2
    end subroutine probe_velocity_stats

    subroutine sample_probes(index)
        integer, intent(in) :: index
        real :: loc(8,probe_count,2), moments(8,probe_count,2)
        real :: bins(5,na), avg(5), w, total_volume, rlo,rhi,dz_overlap,mid_r,mid_z
        real :: ue,ui,temp_e,temp_i,te_r,ti_r,te_z,ti_z
        real :: theta(na), projection_real(na), projection_imag(na)
        integer :: i,j,k,ir,iz,patch,mode_id

        call probe_particle_moments(electrons,loc(:,:,1))
        call probe_particle_moments(ions,loc(:,:,2))
        call MPI_Reduce(loc,moments,size(loc),MPI_DOUBLE_PRECISION,MPI_SUM,0,MPI_COMM_WORLD,ierr)
        if (rank/=0) return

        ! Densities and fields have already been gathered onto this rank. Integrate
        ! each cell by its radial and axial overlap with the probe volume.
        theta=[(2*pi*(j-0.5)/na,j=1,na)]
        do iz=1,4
            do ir=1,2
                patch=2*(iz-1)+ir
                mid_r=0.5*sum(probe_r(ir:ir+1))
                mid_z=0.5*sum(probe_z(iz:iz+1))
                bins=0.
                total_volume=0.
                do k=1,nz
                    dz_overlap=min(k*dz,probe_z(iz+1))-max((k-1)*dz,probe_z(iz))
                    if (dz_overlap<=0.) cycle
                    do i=1,nr
                        rlo=max(mesh%rlo+(i-1)*dr,probe_r(ir))
                        rhi=min(mesh%rlo+i*dr,probe_r(ir+1))
                        if (rhi<=rlo) cycle
                        w=0.5*(rhi-rlo)*(rhi+rlo)*dz_overlap*da
                        total_volume=total_volume+w*na
                        do j=1,na
                            bins(:,j)=bins(:,j)+w*[field(2,i,j,k),ni(i,j,k),ne(i,j,k),field(3,i,j,k),field(1,i,j,k)]
                        end do
                    end do
                end do
                avg=sum(bins,dim=2)/total_volume
                call probe_velocity_stats(moments(:,patch,1),me,ue,temp_e,te_r,te_z)
                call probe_velocity_stats(moments(:,patch,2),mi,ui,temp_i,ti_r,ti_z)
                do mode_id=1,min(24,(na-1)/2)
                    projection_real=cos(mode_id*theta)/total_volume
                    projection_imag=-sin(mode_id*theta)/total_volume
                    write(probe_trace,'(i0,",",es22.14e3,",",i0,3(",",es22.14e3),",",i0,15(",",es22.14e3), &
                        & 2(",",i0),5(",",es22.14e3))') index,index*dt,patch,mid_r,mid_z,mid_r*mesh%theta_span,mode_id, &
                        dot_product(bins(1,:),projection_real),dot_product(bins(1,:),projection_imag), &
                        dot_product(bins(2,:),projection_real),dot_product(bins(2,:),projection_imag), &
                        avg(3),avg(2),avg(4),0.,ue,ui,temp_e,temp_i,bz,te_r,ti_r, &
                        nint(moments(1,patch,1)),nint(moments(1,patch,2)),avg(5),te_z,ti_z, &
                        dot_product(bins(3,:),projection_real),dot_product(bins(3,:),projection_imag)
                end do
            end do
        end do
        flush(probe_trace)
    end subroutine sample_probes
end program pic_3draz
! 2026-12-07 00:14 +08:00 | Zhijun Zhou | edit
! 2026-12-07 09:58 +08:00 | Zhijun Zhou | edit
! 2026-12-07 10:38 +08:00 | Zhijun Zhou | edit
! 2026-12-07 12:36 +08:00 | Zhijun Zhou | edit
! Contributor: Zhijun Zhou, 2026-12-13 19:35 +08:00
! 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
! 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
! 2026-12-17 13:21 +08:00 | Zhijun Zhou
