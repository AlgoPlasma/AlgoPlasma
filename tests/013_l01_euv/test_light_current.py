"""Check all paper illumination snapshots against the frozen TS velocity archive."""

import sys
from pathlib import Path
import unittest

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz import ModelParams
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab_light import Illumination
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.light_current import illumination_flux
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.light_density import light_density


class IlluminatedCurrentTests(unittest.TestCase):
    def test_paper_velocity(self):
        ref = Path(__file__).parent / "reference"
        light = Illumination(ModelParams())
        with (
            np.load(ref / "benchmarks.npz") as grid,
            np.load(ref / "additional-moments.npz") as moments,
        ):
            z = grid["z_mm"] * 0.001
            indices = np.flatnonzero((grid["full_t_ns"] > 0) & (grid["full_t_ns"] <= 100.000001))
            for i in indices:
                t = min(grid["full_t_ns"][i] * 1e-9, light.width)
                ne = light_density(light, z, t)
                flux = illumination_flux(light, z, t, ne)
                # Physical SI speeds. The velocity quadrature has a
                # finite quadrature error at the collective-response handover.
                expected = moments["full_ue_TS"][i] * 1000
                with self.subTest(t_ns=t * 1e9):
                    np.testing.assert_allclose(flux / ne, expected, rtol=0.003, atol=300.0)

    def test_vacuum(self):
        light = Illumination(ModelParams())
        z = np.array([0.0, 0.010, 0.020])
        np.testing.assert_array_equal(illumination_flux(light, z, 0.0, np.zeros(3)), np.zeros(3))


if __name__ == "__main__":
    unittest.main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:03 +08:00
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
