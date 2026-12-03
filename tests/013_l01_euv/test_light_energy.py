"""The TS energy path is independent of PIC and of the user's choice of output grid."""

from pathlib import Path
import sys
import unittest
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import ModelParams
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab_light import Illumination
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.energy import CENTERS, illuminated_electrons


class LightEnergy(unittest.TestCase):
    def test_benchmark_and_spectrum(self):
        light = Illumination(ModelParams())
        at = [0.0, 0.1e-9, 0.2e-9, 10e-9, 100e-9]
        temperature, spectrum = illuminated_electrons(light, CENTERS, at)
        with np.load(Path(__file__).parent / "reference/benchmarks.npz") as data:
            archive = data["full_Te_TS"][:5]
        self.assertTrue(np.isnan(temperature[0]).all())
        # Early analytic moments; later gas integrals use independent Sobol quadrature.
        np.testing.assert_allclose(temperature[1:3], archive[1:3], atol=2e-5)
        self.assertLess(np.max(abs(temperature[3] - archive[3])), 0.10)
        self.assertLess(np.max(abs(temperature[4] - archive[4])), 0.36)
        self.assertTrue(np.all(np.isfinite(spectrum["ratio"]) & (spectrum["ratio"] > 0)))
        self.assertEqual(spectrum["x"].size, 192)
        self.assertGreater(spectrum["temperature_eV"], 0)
        sample, _ = illuminated_electrons(light, CENTERS[::8], [10e-9], initial_spectrum=False)
        np.testing.assert_allclose(sample[0], temperature[3, ::8], rtol=1e-8)


if __name__ == "__main__":
    unittest.main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:55 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
