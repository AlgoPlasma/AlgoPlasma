"""Check physical transition ordering and face-flux Poisson balance."""

from pathlib import Path
import sys
import unittest

import numpy as np
from scipy.constants import elementary_charge as E, epsilon_0 as EPS

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz import solve_ts
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab_light import Illumination
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import ModelParams
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.rays import Acceleration, CENTERS, DZ
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.spectral_field import Spectrum, poisson
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.switch import Switch


class NegativeSheathTests(unittest.TestCase):
    def test_charging_and_ion_response(self):
        switch = Switch(Illumination(ModelParams()))
        self.assertAlmostEqual(switch.reversal * 1e9, 0.74496, places=3)
        self.assertAlmostEqual(switch.ion_time * 1e9, 26.08415, places=3)
        self.assertGreater(switch.voltage(np.array([0.0]), 0.5 * switch.reversal)[0], 0.0)
        self.assertLess(switch.voltage(np.array([0.0]), 2 * switch.reversal)[0], 0.0)

    def test_short_pulse_barrier_at_70_ns(self):
        # This frozen-ion barrier sets the loss-cone contribution to the near-wall
        # electron flux. Reference charge integration: rtol=2e-12, atol=1e-19
        # C/m² and maximum step one 3200th of the ion response time.
        params = ModelParams(pulse_width_s=50e-9)
        switch = Switch(Illumination(params))
        delay = 70e-9 - params.pulse_width_s
        barrier = switch.b_of_q(switch.solution.sol(delay)[0])
        self.assertAlmostEqual(float(barrier), 4.040617334, delta=2e-7)

    def test_pressure_preset_at_and_across_ion_response(self):
        params = ModelParams(pressure_pa=7.5)
        switch = Switch(Illumination(params))
        endpoint = params.pulse_width_s + switch.ion_time
        z = [0.001]
        single = solve_ts(params, z, [endpoint])
        self.assertEqual(single.diagnostics["iterations"], 0)
        # Neighbouring floats and a sub-femtosecond offset resolve to the same endpoint.
        # A later, separately resolved observation must run the coupled feedback.
        times = [np.nextafter(endpoint, -np.inf), endpoint, np.nextafter(endpoint, np.inf),
                 endpoint + 0.5e-15, endpoint + 2e-15]
        mixed = solve_ts(params, z, times)
        self.assertEqual(mixed.diagnostics["feedback_status"], "converged")
        for key in ("ne", "phi", "Ge", "Te"):
            with self.subTest(field=key):
                values = mixed.fields[key][:, 0]
                self.assertTrue(np.isfinite(values).all())
                np.testing.assert_allclose(values[:-1], single.fields[key][0, 0], rtol=1e-8)

    def test_long_pulse_early_sample(self):
        # Later in this 5 us pulse the emitting branch ends. Early queries are valid.
        params = ModelParams(pulse_width_s=5e-6)
        z = [CENTERS[0], 0.001]
        single = solve_ts(params, z, [1e-9])
        batch = solve_ts(params, z, [1e-9, 10e-9])
        for key in ("nHp", "nH2", "nH3", "ni", "ne", "phi", "Ez", "GH2", "uH2"):
            with self.subTest(field=key):
                self.assertTrue(np.isfinite(single.fields[key][0]).all())
                np.testing.assert_array_equal(single.fields[key][0], batch.fields[key][0])
        # Refining the temporal field mesh to 0.0078125 ns gives 41.327 m/s.
        np.testing.assert_allclose(single.fields["uH2"][0, 0], 41.327, rtol=0.01)

    def test_off_grid_acceleration_uses_same_nodes_as_full_pulse(self):
        light = Illumination(ModelParams())
        stop = 1.137e-9
        early, full = Acceleration(light, stop), Acceleration(light)
        z = CENTERS[:6]
        for t in (0.97e-9, 1.08e-9, stop):
            np.testing.assert_array_equal(early.field(z, t), full.field(z, t))

    def test_last_partial_cell_of_emitting_branch(self):
        light = Illumination(ModelParams(pulse_width_s=5e-6))
        # The branch ends at ~2326.072 ns between fixed grid nodes. A valid
        # trajectory time can still be evaluated even when its upper node is invalid.
        t = 2326.03e-9
        field = Acceleration(light, t)
        value = field.field(np.array([0.0]), t)
        self.assertTrue(np.isfinite(value[0]) and value[0] > 0)
        with self.assertRaisesRegex(ValueError, "positive barrier"):
            Acceleration(light, 2326.20e-9)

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

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:11 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (赵隐剑), Codex-assisted, 2026-12-03 16:15 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:35 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 19:41 +0800
