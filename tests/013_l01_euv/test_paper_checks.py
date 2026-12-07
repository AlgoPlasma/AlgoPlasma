"""Independent regression against the published revision tables and optical Gauss test."""

from pathlib import Path
import os
import shutil
import subprocess
import tempfile
import sys
import unittest

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "examples/L01_euv_mask_plasma"))
import paper_checks as checks


class RevisionBenchmarks(unittest.TestCase):
    def test_forward_endpoint_without_reference_data(self):
        source = ROOT / "examples/L01_euv_mask_plasma/paper_forward"
        env = {**os.environ, "OPENBLAS_NUM_THREADS": "1", "OMP_NUM_THREADS": "1"}
        with tempfile.TemporaryDirectory() as temporary:
            isolated = Path(temporary)
            for name in ("run.py", "transport.py", "inputs.py", "birth-speeds.npz", "mesh.npz"):
                shutil.copyfile(source / name, isolated / name)
            profile = isolated / "pulse.csv"
            subprocess.run(
                [sys.executable, "-B", "run.py", "--output", str(profile)],
                cwd=isolated, env=env, capture_output=True, check=True,
            )
            # Give only the scorer access to the frozen profiles.
            result = subprocess.run(
                [sys.executable, "-B", str(source / "score.py"), str(profile), "--verify-published"],
                cwd=isolated, env=env, capture_output=True, check=True, text=True,
            )
            self.assertIn("5.570745%", result.stdout)
            self.assertIn("6.661977%", result.stdout)

    def test_control_and_observation_windows(self):
        with (
            np.load(checks.REFERENCE / "benchmarks.npz") as data,
            np.load(checks.REFERENCE / "benchmark-checks.npz") as native,
        ):
            table = checks.benchmark_table(data)
            np.testing.assert_allclose(
                table[1, 1:5], [25.11875, 5.570745, 9.89024, 6.661977], atol=1e-5, rtol=0
            )
            np.testing.assert_allclose(
                checks.temperature_estimators(data, native),
                [[4.11, 0.68], [15.58, 2.05], [2.86, 1.22], [10.79, 4.70]],
                atol=0.005,
                rtol=0,
            )
            np.testing.assert_allclose(
                checks.force_controls(data, native),
                [[9.7238, -0.00325], [7.0567, 4.00229], [6.6606, 4.33695]],
                atol=1e-4,
                rtol=0,
            )
            pic, ts = checks.wall_fluxes(native)
            np.testing.assert_allclose(ts.sum(axis=1) / 1e18, [6.00, 6.76, 5.74, 4.94], atol=0.005)
            np.testing.assert_allclose(pic.sum(axis=1) / 1e18, [3.18, 8.89, 6.80, 5.09], atol=0.005)
            np.testing.assert_allclose(ts[0] / pic[0], [0.9292, 4.6935, 13.6105], atol=0.0001)

    def test_charge_and_ion_balances(self):
        with (
            np.load(checks.REFERENCE / "benchmarks.npz") as data,
            np.load(checks.REFERENCE / "benchmark-checks.npz") as native,
        ):
            self.assertLess(abs(checks.inventory_residuals(native)).max(), 3e-13)
            cells = checks.illuminated_gauss(data, native)
            z, grad, source, residual, ions, electrons = cells[
                np.argmin(abs(cells[:, 0] - 0.001624))
            ]
            self.assertAlmostEqual(z * 1000, 1.623578, places=6)
            self.assertEqual(grad, 0.0)
            np.testing.assert_allclose([source, residual], [3.1524e6, -3.1524e6], rtol=1e-5)
            np.testing.assert_allclose([ions, electrons], [1.0660e15, 0.8918e15], rtol=1e-5)
        with np.load(checks.REFERENCE / "feedback-checks.npz") as native:
            np.testing.assert_allclose(
                checks.feedback_residuals(native), [1.30e-9, 5.99e-8], rtol=0.005
            )
            expected = [[0.0218, 0.2654], [0.0080, 0.3478], [0.0098, 1.0735], [0.0438, 1.1166]]
            np.testing.assert_allclose(checks.refinement(native), expected, atol=5e-5, rtol=0)


if __name__ == "__main__":
    unittest.main()

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:34 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
