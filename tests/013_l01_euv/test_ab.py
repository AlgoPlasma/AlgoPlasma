"""Regression against the paper's independent, frozen AB arrays and source scaling."""

import sys
from pathlib import Path
import unittest
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz import solve_ab
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab import bulk_pressure_diagnostic
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import Z_REF_M


class BaselineTests(unittest.TestCase):
    def test_archived_profiles(self):
        ref = Path(__file__).parent / "reference" / "benchmarks.npz"
        with np.load(ref) as archive:
            # Covers formation, developed sheath, the switch, and early/late afterglow.
            times = archive["full_t_ns"]
            ix = np.array([np.argmin(abs(times - a)) for a in (0.1, 10, 100, 150, 2000, 20000)])
            sol = solve_ab(None, archive["z_mm"] * 1e-3, times[ix] * 1e-9)
            for key in ("ne", "ni", "nHp", "nH2", "nH3", "Te", "uH2"):
                with self.subTest(field=key):
                    scale = 1e15 if key.startswith("n") else 1e3 if key == "uH2" else 1.0
                    reference = archive["full_" + key + "_AB"][ix] * scale
                    relative = np.max(abs(sol.fields[key] - reference), axis=1) / np.max(
                        abs(reference), axis=1
                    )
                    self.assertLess(relative.max(), 3e-4)
            self.assertTrue(np.isnan(sol.fields["phi"][-1]).all())
            self.assertTrue(np.isnan(sol.fields["TH2"]).all())

    def test_vacuum_and_energy_scaling(self):
        z = [0.0, 0.001, 0.02]
        t = [0.0, 75e-9, 1e-6]
        a = solve_ab(dict(pulse_width_s=75e-9, pressure_pa=2.0), z, t)
        b = solve_ab(dict(pulse_width_s=75e-9, pressure_pa=2.0, pulse_energy_j=0.002), z, t)
        self.assertTrue(np.isnan(a.fields["ue"][0]).all())
        np.testing.assert_array_equal(a.fields["ni"][0], 0.0)
        self.assertEqual(a.fields["ni"][-1, 0], 0.0)
        for k in ("nHp", "nH2", "nH3", "GHp", "GH2", "GH3"):
            np.testing.assert_allclose(b.fields[k], 2 * a.fields[k], rtol=5e-11)
        self.assertTrue(np.isfinite(a.fields["phi"][1]).all())


    def test_afterglow_pressure_diagnostic(self):
        z = np.array([0.0, 0.004, Z_REF_M, 0.015])
        t = [100e-9, 100.1e-9, 300e-9]
        b = bulk_pressure_diagnostic(None, z, t, minimum_scale_ratio=10.0)
        self.assertTrue(np.isnan(b["phi_bulk_v"][:2]).all())
        self.assertTrue(np.isnan(b["phi_bulk_v"][:, 0]).all())
        self.assertEqual(b["phi_bulk_v"][-1, 2], 0.0)
        self.assertTrue(np.isfinite(b["Ez_interval_v_m"][-1, 1:]).all())
        np.testing.assert_allclose(
            b["Ez_interval_v_m"][-1, 1:],
            -np.diff(b["phi_bulk_v"][-1, 1:]) / np.diff(z[1:]),
        )
        with self.assertRaises(ValueError):
            bulk_pressure_diagnostic(None, z, t, minimum_scale_ratio=1.0)


if __name__ == "__main__":
    unittest.main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:46 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:13 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
