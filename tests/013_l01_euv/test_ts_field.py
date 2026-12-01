"""Check physical transition ordering and face-flux Poisson balance."""

from pathlib import Path
import sys
import unittest

import numpy as np
from scipy.constants import elementary_charge as E, epsilon_0 as EPS

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab_light import Illumination
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import ModelParams
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.rays import CENTERS, DZ
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.spectral_field import Spectrum, poisson
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.switch import Switch


class NegativeSheathTests(unittest.TestCase):
    def test_charging_and_ion_response(self):
        switch = Switch(Illumination(ModelParams()))
        self.assertAlmostEqual(switch.reversal * 1e9, 0.74496, places=3)
        self.assertAlmostEqual(switch.ion_time * 1e9, 26.08415, places=3)
        self.assertGreater(switch.voltage(np.array([0.0]), 0.5 * switch.reversal)[0], 0.0)
        self.assertLess(switch.voltage(np.array([0.0]), 2 * switch.reversal)[0], 0.0)

    def test_integrated_gauss_law(self):
        light = Illumination(ModelParams())
        spectrum = Spectrum(
            light, {"x": np.array([0.0, 55.0]), "ratio": np.ones(2), "temperature_eV": 3.0}
        )
        ions = 1e15 * np.ones_like(CENTERS)
        pot, field, ne, Te, _, gamma_wall, error = poisson(
            ions, 1e15, spectrum, 3.0, 3.0, np.zeros_like(CENTERS)
        )
        mismatch = EPS / E * np.diff(field) / DZ - (ions - ne)
        self.assertLess(np.max(np.abs(mismatch)) / ions.max(), 1e-7)
        self.assertLess(error, 1e-7)
        self.assertGreater(gamma_wall, 0.0)
        self.assertLess(pot[0], pot[-1])
        self.assertEqual(field[-1], 0.0)
        self.assertTrue(np.all(ne > 0) and np.all(Te > 0))


if __name__ == "__main__":
    unittest.main()

# Contributor: OpenAI Codex 2026-12-01 09:11 +0800
