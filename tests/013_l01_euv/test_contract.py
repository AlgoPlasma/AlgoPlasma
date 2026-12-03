"""Grid, units and missing-value contract shared by AB and TS."""

from pathlib import Path
import sys
import unittest

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import ModelParams, ModelResult, prepare


class Contract(unittest.TestCase):
    def test_scalar_and_units(self):
        p, z, t = prepare({"pulse_width_s": 50e-9}, 1e-3, 50e-9)
        result = ModelResult.empty("AB", z, t)
        self.assertEqual(p.pulse_width_s, 50e-9)
        self.assertEqual(result.fields["ne"].shape, (1, 1))
        self.assertEqual(result.units["Ge"], "m^-2 s^-1")
        self.assertFalse(result.valid["TH3"].any())

    def test_bad_samples(self):
        for z, t in (
            ([-1e-5], [0]),
            ([0.021], [0]),
            ([0.001, 0.001], [0]),
            ([0], [1.0, 0]),
            ([0], [21e-6]),
            ([np.nan], [0]),
            ([], []),
        ):
            with self.subTest(z=z, t=t), self.assertRaises(ValueError):
                prepare(None, z, t)

    def test_bad_parameters(self):
        for args in (
            {"pressure_pa": 0},
            {"pressure_pa": "5"},
            {"pressure_pa": True},
            {"pulse_width_s": 20e-6},
            {"pulse_energy_j": -1},
            {"pulse_energy_j": np.nan},
        ):
            with self.subTest(args=args), self.assertRaises(ValueError):
                ModelParams(**args)


if __name__ == "__main__":
    unittest.main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:55 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
