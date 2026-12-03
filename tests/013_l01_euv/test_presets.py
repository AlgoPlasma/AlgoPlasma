"""Check the reader's published curves against independent manuscript diagnostics."""

import json
from copy import deepcopy
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np

from examples.L01_euv_mask_plasma.build_presets import compare_preset, read_preset


ROOT = Path(__file__).resolve().parents[2]
STATIC = ROOT / "docs/source/_static/L_Physics_Models/L01_EUV_mask_plasma_1Dz"
REFERENCE = Path(__file__).with_name("reference")
SPECIES = ("nHp", "nH2", "nH3")


def load_case(name):
    text = (STATIC / f"case-{name}.js").read_text(encoding="utf-8")
    return json.loads(text.split(f'globalThis.L01_CASES["{name}"]=', 1)[1].strip()[:-1])


def time_index(times, time_ns):
    (index,) = np.flatnonzero(np.isclose(times, time_ns, rtol=1e-9, atol=1e-10))
    return index


class PortablePresetCheck(unittest.TestCase):
    def setUp(self):
        self.shipped = {
            "params": {"pressure_pa": 5.0}, "z_mm": [0.0405548], "t_ns": [105.0],
            "AB": {"phi": [[None]]},
            "TS": {"phi": [[-8.851791]], "ne": [[2.0]], "Ge": [[0.0]]},
            "ts_feedback": {"feedback_status": "converged", "iterations": 6,
                            "max_wall_current_relative": 2e-7},
        }

    def test_ts_potential_at_105_ns_across_libraries(self):
        fresh = deepcopy(self.shipped)
        fresh["TS"]["phi"][0][0] = -8.851912
        compare_preset("paper", fresh, self.shipped)
        fresh["TS"]["phi"][0][0] = -8.861791
        with self.assertRaisesRegex(ValueError, r"TS\.phi at t=105 ns, z=0.0405548 mm"):
            compare_preset("paper", fresh, self.shipped)

    def test_field_structure_null_masks_and_diagnostics(self):
        for section, key, replacement in (
            ("AB", "phi", [[0.0]]), ("TS", "phi", [[None]]),
            ("TS", "phi", [[-8.851791, -8.851791]]),
            ("ts_feedback", "iterations", 5), ("ts_feedback", "feedback_status", "failed"),
            ("ts_feedback", "max_wall_current_relative", 1e-3),
            ("params", "pressure_pa", 5.000001),
        ):
            with self.subTest(section=section, key=key, value=replacement):
                fresh = deepcopy(self.shipped)
                fresh[section][key] = replacement
                with self.assertRaises(ValueError):
                    compare_preset("paper", fresh, self.shipped)
        fresh = deepcopy(self.shipped)
        del fresh["TS"]["phi"]
        with self.assertRaisesRegex(ValueError, "field names"):
            compare_preset("paper", fresh, self.shipped)

    def test_only_json_null_can_mask_a_sample(self):
        with TemporaryDirectory() as folder:
            path = Path(folder) / "case-paper.js"
            for invalid in (float("nan"), "NaN", False):
                bad = deepcopy(self.shipped)
                bad["AB"]["phi"][0][0] = invalid
                script = 'globalThis.L01_CASES ??= {};\nglobalThis.L01_CASES["paper"]='
                path.write_text(script + json.dumps(bad) + ";", encoding="utf-8")
                with self.subTest(value=invalid), self.assertRaises(ValueError):
                    compare_preset("paper", self.shipped, read_preset(path, "paper"))

    def test_low_density_flux_uses_local_species_density(self):
        fresh = deepcopy(self.shipped)
        # A 20 m^-2 s^-1 error here implies 10 m/s at n_e=2 m^-3.
        fresh["TS"]["Ge"][0][0] = 20.0
        with self.assertRaisesRegex(ValueError, r"TS\.Ge"):
            compare_preset("paper", fresh, self.shipped)


class PublishedCurves(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.paper = load_case("paper")
        with np.load(REFERENCE / "benchmarks.npz") as ref:
            cls.ref = dict(ref)

    def test_reference_model_ids(self):
        tables = (
            ("benchmarks.npz", ("ne", "ni", *SPECIES, "Te", "uH2"), {"full_t_ns", "full_Te_weight"}),
            ("additional-moments.npz", ("ue", "uHp", "uH3", "Tp"), set()),
        )
        for filename, fields, coordinates in tables:
            with self.subTest(archive=filename), np.load(REFERENCE / filename) as ref:
                expected = set(coordinates)
                for field in fields:
                    for model, mask in (("AB", "status"), ("TS", "status"), ("pic", "valid")):
                        key = f"full_{field}_{model}"
                        expected.update((key, f"{key}_{mask}"))
                self.assertEqual({key for key in ref.files if key.startswith("full_")}, expected)

    def test_switch_off_profile_on_every_cell(self):
        sample = time_index(self.paper["t_ns"], 100)
        snapshot = time_index(self.ref["full_t_ns"], 100)
        np.testing.assert_array_equal(self.paper["z_mm"], self.ref["z_mm"])
        for model in ("AB", "TS"):
            for field in ("ne", "ni", *SPECIES):
                with self.subTest(model=model, field=field):
                    actual = self.paper[model][field][sample]
                    expected = self.ref[f"full_{field}_{model}"][snapshot] * 1e15
                    np.testing.assert_allclose(
                        actual, expected, atol=2e-4 * np.max(expected), rtol=0
                    )

    def test_revised_density_windows(self):
        centers = np.asarray(self.paper["z_mm"])
        faces = np.asarray(self.paper["z_faces_mm"])
        np.testing.assert_array_equal(faces, self.ref["z_faces_mm"])
        i = time_index(self.paper["t_ns"], 100)
        observed = np.asarray(self.paper["PIC"]["ni"][i])
        for upper_mm, expected in ((3.0, (25.1, 5.6)), (20.0, (9.9, 6.7))):
            overlap = np.clip(upper_mm - faces[:-1], 0.0, np.diff(faces))
            if upper_mm == 3.0:
                self.assertEqual(np.count_nonzero(faces[1:] <= upper_mm), 22)
                self.assertGreater(overlap[22], 0.0)
                self.assertGreater(centers[22], upper_mm)
            for model, reported in zip(("AB", "TS"), expected):
                prediction = np.asarray(self.paper[model]["ni"][i])
                error = 100 * (overlap @ np.abs(prediction - observed)) / (overlap @ observed)
                self.assertEqual(round(error, 1), reported)

    def test_species_inventory_and_sheath_voltage(self):
        widths_m = np.diff(self.ref["z_faces_mm"]) * 1e-3
        z_mm = self.ref["z_mm"]
        for time in (100, 300, 20000):
            i = time_index(self.paper["t_ns"], time)
            j = time_index(self.ref["full_t_ns"], time)
            for model in ("AB", "TS"):
                for field in SPECIES:
                    with self.subTest(time=time, model=model, field=field):
                        actual = np.asarray(self.paper[model][field][i]) @ widths_m
                        expected = self.ref[f"full_{field}_{model}"][j] @ widths_m * 1e15
                        # One ion per square metre bounds roundoff in depleted H₂⁺.
                        np.testing.assert_allclose(actual, expected, rtol=0.01, atol=1.0)
            if time > 100:
                row = time_index(self.ref["diag_t_ns"], time)
                native_voltage = self.ref["diag_phiP_node_V"][row]
                z_native = self.ref["diag_z_nodes_m"] * 1e3
                expected = np.diff(np.interp([9.842, 1.335], z_native, native_voltage))[0]
                actual = np.interp(1.335, z_mm, self.paper["TS"]["phi"][i])
                self.assertAlmostEqual(actual, expected, delta=0.025)
            pic = self.ref["diag_pic_full_phi"][j]
            expected = pic - np.interp(9.842, z_mm, pic)
            np.testing.assert_allclose(self.paper["PIC"]["phi"][i], expected, rtol=6e-7, atol=1e-7)

    def test_masks_cases_and_feedback(self):
        reference_times = self.ref["full_t_ns"]
        for index, time in enumerate(self.paper["t_ns"]):
            mask = np.isclose(reference_times, time, rtol=1e-9, atol=1e-10)
            received = np.isfinite(np.asarray(self.paper["PIC"]["ne"][index], dtype=float))
            if mask.any():
                np.testing.assert_array_equal(received, self.ref["full_ne_pic_valid"][mask][0])
            else:
                self.assertFalse(received.any())
        for case in ("paper", "pressure", "short"):
            with self.subTest(case=case):
                data = self.paper if case == "paper" else load_case(case)
                self.assertEqual("PIC" in data, case == "paper")
                self.assertEqual(data["ts_feedback"]["feedback_status"], "converged")
                self.assertGreater(data["ts_feedback"]["iterations"], 0)
                self.assertLess(data["ts_feedback"]["max_wall_current_relative"], 1e-4)
                density = np.asarray(data["TS"]["ni"], float)
                np.testing.assert_allclose(
                    density, sum(np.asarray(data["TS"][key]) for key in SPECIES), rtol=1.1e-6
                )
                if case != "paper":
                    row = time_index(data["t_ns"], 50)
                    baseline = np.asarray(
                        self.paper["TS"]["ni"][time_index(self.paper["t_ns"], 50)]
                    )
                    self.assertGreater(
                        np.max(np.abs(density[row] - baseline)), 0.1 * np.max(baseline)
                    )


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:11 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 11:32 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 13:56 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Yinjian Zhao (赵隐剑), Codex-assisted 2026-12-03 16:15 +0800
