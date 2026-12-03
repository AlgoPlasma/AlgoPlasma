"""D ion reference for TS matching and randomized-stock transport.

This computation is independent of the TS field feedback. It propagates gas-born
molecular packets, the surviving recoil protons and tagged charge-exchange daughters.
Inputs are physical parameters and the published reference geometry.
"""

import numpy as np
from ..ab import proton_temperature
from ..ab_dark import Afterglow, molecular_conversion
from .rays import CENTERS
from .reference_boundary import HeatHistory, MolecularWall
from .reference_recoil import ReferenceProtons


def reference_ions(light, switch, z_m, tau_s):
    """Return density and outward flux (nt,3,nz), post-pulse subset, inward wall flux (nt,3).

    Ordering is proton, H2+, H3+. tau_s is measured from optical switch-off.
    The Robin and sheath branches match on physical cells before spatial sampling.
    """
    z = np.asarray(z_m, dtype=float)
    tau = np.asarray(tau_s, dtype=float)
    if tau.ndim != 1 or len(tau) == 0 or np.any(tau < 0) or np.any(np.diff(tau) <= 0):
        raise ValueError("Expected sorted, distinct nonnegative afterglow times.")
    qz = np.r_[0.0, CENTERS]
    n = np.zeros((len(tau), 3, len(qz)))
    j = n.copy()
    post = n.copy()
    post_j = n.copy()
    wall = np.zeros((len(tau), 3))
    precursors = np.zeros((len(tau), len(qz)))
    temperature = np.zeros((len(tau), len(qz)))
    base = Afterglow(light, qz)
    heat = HeatHistory(base)
    if tau[-1] > 0:
        mol = MolecularWall(base, heat, tau)
        pro = ReferenceProtons(base, heat, tau[-1])
    for i, t in enumerate(tau):
        if t == 0:
            n[i], j[i] = light.birth(qz, light.width)
            precursors[i] = n[i].sum(0)
            temperature[i] = proton_temperature(light, qz, light.width, n[i, 0])
            wall[i] = np.maximum(0, -j[i, :, 0])
            continue
        parent, grad, pn, pg = base.parent(t)
        diff = heat.D(t)
        pj = -diff * pg
        parent_flux = (
            molecular_conversion(base.initial_flux, t, light.nu) * np.exp(-heat.rate * t)
            - diff * grad
        )
        parent_flux[0] = -diff * grad[0]
        change, slope, mol_wall = mol.correction(qz, t)
        n[i, 1:] = parent[1:] + change[0]
        j[i, 1:] = parent_flux[1:] - diff * slope[0]
        post[i] = pn
        post_j[i] = pj
        post[i, 1:] += change[1]
        post_j[i, 1:] -= diff * slope[1]
        recoil = pro.moments(qz, t, parent[0], parent_flux[0])
        # The entrance for the proton field uses the predecessor C positive density:
        # its molecular-origin populations satisfy an absorbing mask.
        uncorrected = parent[1:].sum(0) + recoil[[0, 2, 4]].sum(0)
        precursors[i] = uncorrected
        temperature[i, 1:] = pro.sheath(qz[1:], t, recoil[:, 1:], uncorrected[1:], switch.ion_time)
        temperature[i, 0] = temperature[i, 1]
        n[i] += recoil[[0, 2, 4]]
        j[i] += recoil[[1, 3, 5]]
        wall[i, 0] = max(0, -j[i, 0, 1])
        wall[i, 1:] = np.maximum(0, mol_wall - recoil[[3, 5], 0])
        j[i, 1:, 0] = -wall[i, 1:]
        # At the physical wall D's molecular population follows the finite-supply
        # Robin trace. The half-space Dirichlet correction is evaluated by its limit.
        trace = mol.trace[np.searchsorted(mol.t, t)] @ mol.w
        at_wall = np.column_stack([trace[:, 1], trace[:, 0] - trace[:, 1]])
        n[i, 1:, 0] = at_wall[0] + recoil[[2, 4], 0]
        post[i, 1:, 0] = at_wall[1]
        post_j[i, 1:, 0] = -mol.speed[np.searchsorted(mol.t, t)] * at_wall[1]

    def sample(values):
        flat = values.reshape(-1, len(qz))
        return np.stack([np.interp(z, qz, row) for row in flat]).reshape(len(tau), 3, len(z))

    return dict(
        n=sample(n),
        j=sample(j),
        n_post=sample(post),
        j_post=sample(post_j),
        wall=wall,
        n_charge_pre_molecular=np.stack([np.interp(z, qz, row) for row in precursors]),
        THp=np.stack([np.interp(z, qz, row) for row in temperature]),
    )


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:48 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
