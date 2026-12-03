"""Generate a 100 ns ion profile from physical inputs; comparison data are not read."""

import argparse
from pathlib import Path

import numpy as np

from inputs import T, baseline, load_inputs
from transport import Field, compute


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--mode", choices=["pulse", "off", "frozen", "matched", "ballistic"], default="pulse"
    )
    parser.add_argument(
        "--fine",
        action="store_true",
        help="Refined quadrature for resolution and sensitivity tests",
    )
    parser.add_argument("--output", type=Path, required=True)
    opt = parser.parse_args()
    speeds, centers, faces, times = load_inputs()
    ab = baseline(centers, T, speeds)
    field = (
        None
        if opt.mode == "off"
        else Field(times, speeds, opt.fine, opt.mode in ("matched", "ballistic"))
    )
    moment = compute(field, (centers, faces), speeds, opt.mode, opt.fine)
    ni = moment[:, 0].sum(axis=0)
    u2 = moment[1, 1] / moment[1, 0]
    names = "z_mm,n_Hp_m-3,n_H2p_m-3,n_H3p_m-3,n_i_m-3,u_H2p_m_s,AB_n_i_m-3,AB_u_H2p_m_s"
    np.savetxt(
        opt.output,
        np.column_stack([centers * 1e3, moment[:, 0].T, ni, u2, ab]),
        delimiter=",",
        header=names,
        comments="",
        fmt="%.14e",
    )
    i = np.argmax(ni[centers < 0.003])
    print(
        f"{opt.mode} near-mask peak: z={1e3 * centers[i]:.6f} mm, n_i={ni[i]:.8e} m^-3, "
        f"u(H2+)={u2[i]:.6f} m/s"
    )


if __name__ == "__main__":
    main()

# Manuscript source: supplement/forward/run.py
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
