"""Verify the intermediate D populations and one-way wall supply used by TS."""

from pathlib import Path
import sys
import unittest
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import ModelParams
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab_light import Illumination
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.switch import Switch
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.rays import CENTERS
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.reference_ions import reference_ions


class IonReferenceTests(unittest.TestCase):
    def test_original_switch_and_dark_populations(self):
        light = Illumination(ModelParams())
        r = reference_ions(
            light, Switch(light), CENTERS[[0, 10, 31, 63]], np.array([0, 50e-9, 900e-9])
        )
        # D-ion.npz, full central column, 150 and 1000 ns from light onset.
        expected = np.array(
            [
                [4.15828278e13, 1.30997318e14, 4.45706143e13],
                [5.49195743e12, 6.38450998e12, 8.83653071e13],
            ]
        )
        np.testing.assert_allclose(r["n"][1:, :, 0], expected, rtol=0.005)
        np.testing.assert_allclose(
            r["j"][1, :, 0], [-1.73903973e18, -3.28520494e18, -9.47918736e17], rtol=0.005
        )
        np.testing.assert_allclose(
            r["n_post"][1, :, 0], [2.47882583e10, 1.69874645e12, 2.38722499e11], rtol=0.004
        )
        self.assertTrue(np.all(r["wall"] >= 0))
        self.assertTrue(np.all(r["n_post"] <= r["n"]))
        self.assertTrue(np.isfinite(r["THp"]).all())
        np.testing.assert_array_equal(r["n_post"][0], 0)


if __name__ == "__main__":
    unittest.main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:53 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
