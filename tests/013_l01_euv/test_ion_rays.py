"""Check wall clipping, exact moment integration and the illuminated paper benchmarks."""

from pathlib import Path
import sys
import unittest
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.common import ModelParams
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ab_light import Illumination
from L_Physics_Models.L01_EUV_mask_plasma_1Dz.ts_core.rays import (
    Acceleration,
    interval_moments,
    light_ions,
    light_wall_flux,
)


class LightIonTests(unittest.TestCase):
    def test_surviving_interval_and_signed_moments(self):
        # Half of the original mass has intersected the wall. The remainder spans [0,1].
        x = np.array([[-1.0, 1.0]])
        velocity = np.array([[-2.0, 2.0]])
        low = np.array([[-1.0, 1.0]])
        output = interval_moments(x, velocity, low, np.array([[2.0]]), np.array([0.0, 0.5, 1.0]))
        np.testing.assert_allclose(output, [[0.5, 0.5], [0.25, 0.75], [1 / 6, 7 / 6]])
        # A folding material interval has the same spatial moments if its endpoints reverse.
        reverse = interval_moments(
            x[:, ::-1],
            velocity[:, ::-1],
            low[:, ::-1],
            np.array([[2.0]]),
            np.array([0.0, 0.5, 1.0]),
        )
        np.testing.assert_allclose(reverse, output)

    def test_wall_crossings_at_switch_off(self):
        # Published optical cell-budget crossing derivative, 99.50217364–100 ns.
        light = Illumination(ModelParams())
        flux = light_wall_flux(light, Acceleration(light))
        np.testing.assert_allclose(flux, [5.48787376e16, 7.59792387e14, 2.24608176e14], rtol=3e-6)

    def test_paper_illuminated_profiles(self):
        path = Path(__file__).parent / "reference" / "benchmarks.npz"
        light = Illumination(ModelParams())
        field = Acceleration(light)
        with np.load(path) as ref:
            for t in (0.1, 0.2, 10.0, 100.0):
                ix = np.argmin(abs(ref["full_t_ns"] - t))
                output = light_ions(light, t * 1e-9, field)
                actual = [*output[:, 0, :] * 1e-15, output[1, 1] / output[1, 0] * 1e-3]
                for key, y in zip(("nHp", "nH2", "nH3", "uH2"), actual):
                    expected = ref[f"full_{key}_TS"][ix]
                    with self.subTest(time=t, field=key):
                        error = np.max(abs(y - expected)) / np.max(abs(expected))
                        self.assertLess(error, 3e-5)


if __name__ == "__main__":
    unittest.main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:10 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:16 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
