"""Check physical transition ordering and face-flux Poisson balance."""

from pathlib import Path
import sys
import unittest
from unittest.mock import patch

import numpy as np
from scipy.constants import elementary_charge as E, epsilon_0 as EPS

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz import solve_ts, ts as ts_solver
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab_light import Illumination
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import ModelParams
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.rays import Acceleration, CENTERS, DZ, FACES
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

    def test_afterglow_flux_is_independent_of_requested_times(self):
        # At this height the old solver changed Ge(200 ns) by 19% when
        # a 199 ns output split the integration interval for the wall hits.
        z = [2.10126e-3]
        ns = 1e-9
        single = solve_ts(None, z, np.array([200.0]) * ns)
        pair = solve_ts(None, z, np.array([199.0, 200.0]) * ns)
        end = 200.0 * ns
        extended_times = np.r_[np.array([199.0, 199.25, 199.5]) * ns,
                               np.nextafter(end, -np.inf), end, np.nextafter(end, np.inf),
                               220.0 * ns]
        # Retain the converged ion currents and face fields for an independent
        # charge-continuity check at a time between two field updates.
        history = []
        original_afterglow = ts_solver.afterglow

        def record(*args):
            state = original_afterglow(*args)
            history.append(state)
            return state

        with patch.object(ts_solver, "afterglow", side_effect=record):
            extended = solve_ts(None, z, extended_times)

        for result in (single, pair, extended):
            self.assertEqual(result.diagnostics["feedback_status"], "converged")
        np.testing.assert_array_equal(
            single.diagnostics["wall_time_s"], pair.diagnostics["wall_time_s"]
        )
        for name, values in single.fields.items():
            with self.subTest(field=name):
                np.testing.assert_allclose(pair.fields[name][1], values[0], rtol=1e-10, atol=0)
                # One-ULP roundoff at a field node must preserve its interval assignment.
                for row in (3, 4, 5):
                    np.testing.assert_allclose(extended.fields[name][row], values[0], rtol=1e-10, atol=0)
                np.testing.assert_allclose(extended.fields[name][0], pair.fields[name][0], rtol=1e-10, atol=0)

        # These three off-grid times lie in one feedback interval. Verify
        # that interpolated state and flux actually resolve distinct times.
        for name in ("ne", "phi", "Ge"):
            with self.subTest(interpolated_field=name):
                left, middle, right = extended.fields[name][:3, 0]
                self.assertTrue(min(left, right) < middle < max(left, right))
                np.testing.assert_allclose(middle, (left + right) / 2, rtol=1e-10)
        np.testing.assert_allclose(extended.fields["ne"] * extended.fields["ue"],
                                   extended.fields["Ge"], rtol=1e-12)

        t_ions, ions, t_field, feedback, _, _ = history[0]
        tau = extended_times[1] - ModelParams().pulse_width_s
        right = np.searchsorted(t_field, tau)
        step = t_field[right] - t_field[right - 1]
        dE_dt = (feedback["E"][right] - feedback["E"][right - 1]) / step
        displacement = np.interp(z[0], CENTERS, np.interp(CENTERS, FACES, dE_dt)) * EPS / E
        summed_ion_flux = ions["j_cell"].sum(axis=1)
        ion_flux_at_z = [np.interp(z[0], CENTERS, row) for row in summed_ion_flux]
        expected = np.interp(tau, t_ions, ion_flux_at_z) + displacement
        np.testing.assert_allclose(extended.fields["Ge"][1, 0], expected, rtol=1e-12)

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
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-04 09:08 +0800
