"""Optional validation: compare an already-generated CSV against the packaged reference."""

import argparse
from pathlib import Path
import numpy as np


def model_suffix(reference, model):
    """Resolve a published model ID in either distribution or upstream manuscript data."""
    if f"full_ni_{model}" in reference:
        return model
    # The manuscript stores the published ID in parentheses after its description.
    for entry in reference["models"].item().rstrip(".").split(";"):
        suffix, separator, description = entry.partition("=")
        if separator and description.strip().endswith(f"({model})"):
            return suffix.strip()
    raise ValueError(f"No reference profiles for model {model}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument(
        "--reference",
        type=Path,
        default=Path(__file__).resolve().parents[3] / "tests/013_l01_euv/reference/benchmarks.npz",
    )
    parser.add_argument(
        "--verify-published",
        action="store_true",
        help="Require the publication-resolution pulse result to reproduce archived AB and TS.",
    )
    args = parser.parse_args()
    p = np.loadtxt(args.profile, delimiter=",", skiprows=1)
    with np.load(args.reference) as ref:
        idx = np.flatnonzero(np.isclose(ref["full_t_ns"], 100.0, rtol=1e-9, atol=1e-6)).item()
        z = ref["z_mm"]
        np.testing.assert_allclose(p[:, 0], z, atol=1e-10, rtol=0)
        faces = ref["z_faces_mm"]
        ni_pic = ref["full_ni_pic"][idx] * 1e15
        valid = ref["full_ni_pic_valid"][idx].astype(bool)
        u_pic = ref["full_uH2_pic"][idx] * 1e3
        u_valid = ref["full_uH2_pic_valid"][idx].astype(bool)
        if args.verify_published:
            for col, model in ((4, "TS"), (6, "AB")):
                suffix = model_suffix(ref, model)
                np.testing.assert_allclose(
                    p[:, col], ref["full_ni_" + suffix][idx] * 1e15, rtol=1e-8, atol=1e4
                )
                np.testing.assert_allclose(
                    p[:, col + 1], ref["full_uH2_" + suffix][idx] * 1e3, rtol=1e-8, atol=1e-5
                )
            print(
                "All 64 density and drift samples reproduce the archived 100 ns AB and TS profiles."
            )
    for hi in (3.0, 20.0):
        w = valid * np.clip(hi - faces[:-1], 0, np.diff(faces))
        err = 100 * np.sum(w * abs(p[:, 4] - ni_pic)) / np.sum(w * ni_pic)
        print(f"0-{hi:g} mm: integrated absolute density error / PIC inventory = {err:.6f}%")
    i = np.argmin(abs(z - 1.335))
    if u_valid[i]:
        print(f"At z={z[i]:.6f} mm: predicted u(H2+)={p[i, 5]:.6f}, PIC={u_pic[i]:.6f} m/s")


if __name__ == "__main__":
    main()

# Manuscript source: supplement/forward/score.py
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:27 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:57 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
