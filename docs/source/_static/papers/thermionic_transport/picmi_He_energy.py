import numpy as np
import scipy.constants as sc
from pywarpx import callbacks, particle_containers, picmi, fields
import math
from mpi4py import MPI as mpi
from collections import defaultdict

comm = mpi.COMM_WORLD
rank = comm.Get_rank()
size = comm.Get_size()

numprocs = [64]

max_steps = 10000000
diag_period = 1000
diag_period_par = 10000
diag_I = 100

n0 = 5.0e14
Te = 3.0
Ti = 0.15

me = sc.m_e
mi = 6.64e-27

Te_c = 0.2
flux_c = 7.25e19

def calculate_flux(n0, Ti, mi):
    vpi = np.sqrt(Ti * sc.e / sc.pi / mi / 2.0)
    flux_p = n0 * vpi
    return flux_p, vpi

flux_p, vpi = calculate_flux(n0, Ti, mi)

if rank == 0:
    print(f"发射电子通量 = {flux_c:.4e} m^-2 * s^-1")
    print(f"等离子体通量 = {flux_p:.4e} m^-2 * s^-1")

lmd = np.sqrt(sc.epsilon_0 * Te / (n0 * sc.e))
Nz = 4096
Lz = 0.1
dz = Lz / Nz
if rank == 0:
    print("Lz,dz,n0,flux_p:", Lz, dz, n0, flux_p)

nppc = 1000
w0 = n0 * dz / nppc

zmin = 0.0
zmax = Lz

wpe = np.sqrt(n0 * sc.e**2 / (sc.m_e * sc.epsilon_0))
vte = np.sqrt(Te * sc.e / me)
vti = np.sqrt(Ti * sc.e / mi)

cs = np.sqrt(Te * sc.e / mi)
vde = 0.0
vdi = 0.0
vte_c = np.sqrt(Te_c * sc.e / me)

dt = 0.2 * dz / vte
if rank == 0:
    print("dt,dt*wpe:", dt, dt * wpe)
    print("dz,lmd:", dz, lmd)
    print(f"电子等离子体频率 ω_pe = {wpe:.4e} rad/s")
    print(f"离子声速 c_s = {cs:.4e} m/s")
    print(f"离子热速度 v_ti = {vti:.4e} m/s")
    print("vte,vte*dt,w0:", vte, vte * dt, w0)
    print(f"发射电子热速度 vte_c = {vte_c:.4e} m/s")

qe = -sc.e
qi = sc.e

phi0 = 0.0
phi1 = 40.0

N_INERT = 2.9e21  # m^-3
T_INERT_E = 300   # K, electrons use room-temperature neutral background
T_INERT_I = 1740  # K, ions use effective background temperature matching Ti≈0.15 eV

grid = picmi.Cartesian1DGrid(
    number_of_cells=[Nz],
    lower_bound=[zmin],
    upper_bound=[zmax],
    lower_boundary_conditions=['dirichlet'],
    upper_boundary_conditions=['dirichlet'],
    lower_boundary_conditions_particles=['absorbing'],
    upper_boundary_conditions_particles=['absorbing'],
    warpx_potential_lo_z=phi0,
    warpx_potential_hi_z=phi1,
)

solver = picmi.ElectrostaticSolver(
    grid=grid, method='Multigrid', required_precision=1.0e-6
)

uniform_plasma_source_electrons = picmi.AnalyticDistribution(
    density_expression=n0,
    rms_velocity=[vte, vte, vte],
    lower_bound=[zmin, None, None],
    upper_bound=[zmax, None, None]
)

uniform_plasma_source_ions = picmi.AnalyticDistribution(
    density_expression=n0,
    rms_velocity=[vti, vti, vti],
    lower_bound=[zmin, None, None],
    upper_bound=[zmax, None, None]
)

plasma_electrons = picmi.Species(
    name='plasma_electrons',
    charge=qe,
    mass=me,
    initial_distribution=uniform_plasma_source_electrons
)

emission_electrons = picmi.Species(
    name='emission_electrons',
    charge=qe,
    mass=me,
    initial_distribution=None
)

ions = picmi.Species(
    name='ions',
    charge=qi,
    mass=mi,
    initial_distribution=uniform_plasma_source_ions
)

cross_sec_direc = '/home/all/zhangwushun/warpx-data/MCC_cross_sections/He/'
mcc_plasma_e = picmi.MCCCollisions(
    name='coll_plasma_e',
    species=plasma_electrons,
    background_density=N_INERT,
    background_temperature=T_INERT_E,
    background_mass=mi,
    scattering_processes={
        'elastic': {'cross_section': cross_sec_direc + 'electron_scattering.dat'},
#        'excitation1' : {
#            'cross_section':cross_sec_direc+'excitation_1.dat',
#            'energy' : 19.82,
#            },
    }
)

mcc_emission_e = picmi.MCCCollisions(
    name='coll_emission_e',
    species=emission_electrons,
    background_density=N_INERT,
    background_temperature=T_INERT_E,
    background_mass=mi,
    scattering_processes={
        'elastic': {'cross_section': cross_sec_direc + 'electron_scattering.dat'},
#        'excitation1' : {
#            'cross_section':cross_sec_direc+'excitation_1.dat',
#            'energy' : 19.82,
#            },
    }
)

mcc_ions = picmi.MCCCollisions(
    name='coll_ion',
    species=ions,
    background_density=N_INERT,
    background_temperature=T_INERT_I,
    background_mass=mi,
    scattering_processes={
        'charge_exchange': {'cross_section': cross_sec_direc + 'charge_exchange.dat'}
    }
)

sim = picmi.Simulation(
    solver=solver,
    time_step_size=dt,
    verbose=1,
    particle_shape=1,
    warpx_use_filter=0,
    warpx_collisions=[mcc_plasma_e, mcc_emission_e, mcc_ions],
    warpx_numprocs=numprocs
)

sim.add_species(plasma_electrons, layout=picmi.GriddedLayout(grid=grid, n_macroparticle_per_cell=[nppc]))
sim.add_species(emission_electrons, layout=picmi.GriddedLayout(grid=grid, n_macroparticle_per_cell=[0]))
sim.add_species(ions, layout=picmi.GriddedLayout(grid=grid, n_macroparticle_per_cell=[nppc]))

# 当前诊断步实际发射的电子宏粒子数
n_emit_mp_diag = 0

def _concat_or_none(blocks):
    if len(blocks) == 0:
        return None
    nonempty = [b for b in blocks if len(b) > 0]
    if len(nonempty) == 0:
        return None
    return np.concatenate(nonempty)

def _boundary_count_energy(species_name, mass):
    wrapper = particle_containers.ParticleContainerWrapper(species_name)

    z = _concat_or_none(wrapper.get_particle_z())
    ux = _concat_or_none(wrapper.get_particle_ux())
    uy = _concat_or_none(wrapper.get_particle_uy())
    uz = _concat_or_none(wrapper.get_particle_uz())

    anode_count = 0
    cathode_count = 0
    anode_energy = 0.0
    cathode_energy = 0.0

    if z is not None:
        cross_anode = (z + uz * dt >= zmax)
        cross_cathode = ((z + uz * dt <= zmin) & (uz < 0.0))

        anode_count = int(np.count_nonzero(cross_anode))
        cathode_count = int(np.count_nonzero(cross_cathode))

        kinetic = 0.5 * mass * (ux**2 + uy**2 + uz**2)

        if anode_count > 0:
            anode_energy = float(np.sum(kinetic[cross_anode]) * w0)
        if cathode_count > 0:
            cathode_energy = float(np.sum(kinetic[cross_cathode]) * w0)

    anode_count = comm.allreduce(anode_count, op=mpi.SUM)
    cathode_count = comm.allreduce(cathode_count, op=mpi.SUM)
    anode_energy = comm.allreduce(anode_energy, op=mpi.SUM)
    cathode_energy = comm.allreduce(cathode_energy, op=mpi.SUM)

    return anode_count, cathode_count, anode_energy, cathode_energy


def compute_z_boundary_loss():
    ne_out_p, ne_back_p, _, _ = _boundary_count_energy('plasma_electrons', me)
    ne_out_e, ne_back_e, _, _ = _boundary_count_energy('emission_electrons', me)
    ni_out_a, ni_out_c, _, _ = _boundary_count_energy('ions', mi)
    return ne_out_p, ne_back_p, ne_out_e, ne_back_e, ni_out_a, ni_out_c


def inject_species_volume(species, vt, vd, z_positions):
    n_inject = len(z_positions)
    x = np.zeros(n_inject)
    y = np.zeros(n_inject)
    ux = np.random.normal(0.0, vt, n_inject)
    uy = np.random.normal(0.0, vt, n_inject)
    uz1 = np.random.normal(0.0, vt, n_inject)
    z = z_positions + rank * (zmax - zmin) * 2

    wrapper = particle_containers.ParticleContainerWrapper(species)
    wrapper.add_particles(
        x=x, y=y, z=z, ux=ux, uy=uy, uz=uz1,
        w=np.full(n_inject, w0), unique_particles=True
    )


def inject_c(species, vt, vd, n_inject):
    ux = np.random.normal(0.0, vt, n_inject)
    uy = np.random.normal(0.0, vt, n_inject)
    uz = np.sqrt(-np.log(np.random.rand(n_inject))) * vt * np.sqrt(2.0)
    x = np.zeros(n_inject)
    y = np.zeros(n_inject)
    z = zmin + dt * uz + rank * zmax * 2
    wrapper = particle_containers.ParticleContainerWrapper(species)
    wrapper.add_particles(
        x=x, y=y, z=z, ux=ux, uy=uy, uz=uz,
        w=np.full(n_inject, w0), unique_particles=True
    )


def inject():
    global n_emit_mp_diag

    ne_out_a_plasma, ne_out_c_plasma, ne_out_a_em, ne_out_c_em, ni_out_a, ni_out_c = compute_z_boundary_loss()

    count_vol = 0
    if rank == 0:
        total_ion_loss = ni_out_a + ni_out_c
        count_vol = total_ion_loss
        if count_vol - int(count_vol) > np.random.rand():
            count_vol = int(count_vol) + 1
        else:
            count_vol = int(count_vol)
    n_inject_vol = comm.allreduce(count_vol, op=mpi.SUM)

    if n_inject_vol > 0:
        z_positions = np.random.uniform(zmin, zmax, n_inject_vol)
        inject_species_volume('plasma_electrons', vte, 0.0, z_positions)
        inject_species_volume('ions', vti, 0.0, z_positions)

    count_em = 0
    if rank == 0:
        count_em = flux_c * dt / w0
        if count_em - int(count_em) > np.random.rand():
            count_em = int(count_em) + 1
        else:
            count_em = int(count_em)
    n_inject_em = comm.allreduce(count_em, op=mpi.SUM)

    n_emit_mp_diag = n_inject_em

    if n_inject_em > 0:
        inject_c('emission_electrons', vte_c, 0.0, n_inject_em)

    it = sim.extension.warpx.getistep(lev=0)

    if rank == 0:
        print(f"Step {it}: "
              f"阳极吸收 e(plasma)={ne_out_a_plasma}, e(em)={ne_out_a_em}, 离子={ni_out_a} | "
              f"阴极吸收 e(plasma)={ne_out_c_plasma}, e(em)={ne_out_c_em}, 离子={ni_out_c} | "
              f"体积注入 {n_inject_vol} 对 (e,i) | 阴极发射 {n_inject_em} 电子")


callbacks.installparticleinjection(inject)

if comm.rank == 0:
    with open('I.txt', 'w') as file:
        file.write(f"# dt = {dt:.16e}\n")
        file.write(f"# w0 = {w0:.16e}\n")
        file.write(f"# flux_c = {flux_c:.16e}\n")
        file.write(f"# Te_c = {Te_c:.16e}\n")
        file.write(f"# Te = {Te:.16e}\n")
        file.write(f"# Ti = {Ti:.16e}\n")
        file.write("# columns: step time ne_out_e ne_out_p ne_out_total ni_anode "
                   "ne_back_e ne_back_p ne_back_total ni_cathode n_emit_mp\n")
    with open('E.txt', 'w') as file:
        file.write(f"# dt = {dt:.16e}\n")
        file.write(f"# w0 = {w0:.16e}\n")
        file.write(f"# flux_c = {flux_c:.16e}\n")
        file.write(f"# Te_c = {Te_c:.16e}\n")
        file.write(f"# Te = {Te:.16e}\n")
        file.write(f"# Ti = {Ti:.16e}\n")
        file.write("# units: energies are total kinetic energies crossing the boundary during one timestep, in J/m^2\n")
        file.write("# columns: step time "
                   "E_out_em_anode E_out_p_anode E_ion_anode "
                   "E_back_em_cath E_back_p_cath E_ion_cath\n")


def get_I():
    global n_emit_mp_diag

    ne_out_p, ne_back_p, E_out_p_anode, E_back_p_cath = _boundary_count_energy('plasma_electrons', me)
    ne_out_e, ne_back_e, E_out_em_anode, E_back_em_cath = _boundary_count_energy('emission_electrons', me)
    ni_anode, ni_cathode, E_ion_anode, E_ion_cath = _boundary_count_energy('ions', mi)

    ne_out_total = ne_out_p + ne_out_e
    ne_back_total = ne_back_p + ne_back_e

    it = sim.extension.warpx.getistep(lev=0)

    if it % diag_I == 0 and rank == 0:
        with open('I.txt', 'a') as file:
            file.write(f"{it} {it*dt} {ne_out_e} {ne_out_p} {ne_out_total} {ni_anode} "
                       f"{ne_back_e} {ne_back_p} {ne_back_total} {ni_cathode} "
                       f"{n_emit_mp_diag}\n")
        with open('E.txt', 'a') as file:
            file.write(f"{it} {it*dt} "
                       f"{E_out_em_anode:.16e} {E_out_p_anode:.16e} {E_ion_anode:.16e} "
                       f"{E_back_em_cath:.16e} {E_back_p_cath:.16e} {E_ion_cath:.16e}\n")


callbacks.installafterdiagnostics(get_I)

diag_field = picmi.FieldDiagnostic(
    name='diag_field',
    grid=grid,
    period=diag_period,
    warpx_file_min_digits=10,
    data_list=['rho_plasma_electrons', 'rho_emission_electrons', 'rho_ions', 'E', 'phi', 'rho', 'J']
)

diag_part = picmi.ParticleDiagnostic(
    name='diag_part',
    period=diag_period_par,
    warpx_file_min_digits=10,
    species=[plasma_electrons, emission_electrons, ions]
)

reduced_diag1 = picmi.ReducedDiagnostic(name='ParticleEnergy', diag_type='ParticleEnergy', period=diag_period)
reduced_diag2 = picmi.ReducedDiagnostic(name='FieldEnergy', diag_type='FieldEnergy', period=diag_period)
reduced_diag3 = picmi.ReducedDiagnostic(name='ParticleNumber', diag_type='ParticleNumber', period=diag_period)

sim.add_diagnostic(diag_field)
sim.add_diagnostic(diag_part)
sim.add_diagnostic(reduced_diag1)
sim.add_diagnostic(reduced_diag2)
sim.add_diagnostic(reduced_diag3)

sim.initialize_inputs()
sim.initialize_warpx()
sim.step(max_steps)
