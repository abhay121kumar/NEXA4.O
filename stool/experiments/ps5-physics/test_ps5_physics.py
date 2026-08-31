"""Detection-power tests for the PS5 physics kernel — contract attacks
A-PS5-01..06 as named tests, plus positive controls against the real frozen
inputs (read-only; results are not persisted by tests)."""

from __future__ import annotations

import copy
import importlib.util
import json
import shutil
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
TMP = HERE / "_test_tmp"


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


KERNEL = _load("physics_kernel_v10", HERE)
VERIFY = _load("verify_physics_v10", HERE)
MATH = _load("math_kernel_v10", HERE.parent / "ps4-math")
ARTICLE = _load("article_engine_v10", HERE.parent / "ps2-article")
DEFINITION_SRC = HERE.parent / "ps2-article" / "PS2-ARTICLE-DEFINITION-v1.0.json"


def _prepare(definition: dict) -> tuple[Path, Path, Path]:
    TMP.mkdir(exist_ok=True)
    dpath = TMP / "definition.json"
    dpath.write_text(json.dumps(definition, indent=1), encoding="utf-8")
    state = ARTICLE.emit_state(dpath)
    spath = TMP / "state.json"
    spath.write_text(json.dumps(state, indent=1), encoding="utf-8")
    mass_properties = MATH.compute(dpath, spath)
    mpath = TMP / "massprops.json"
    mpath.write_text(json.dumps(mass_properties, indent=1), encoding="utf-8")
    return dpath, spath, mpath


class PS5PhysicsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.definition = json.loads(DEFINITION_SRC.read_text(encoding="utf-8"))

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def compute(self, definition=None):
        dpath, spath, mpath = _prepare(definition or self.definition)
        return KERNEL.compute(dpath, spath, mpath), dpath

    # --- positive controls (hand-checked anchors) ---

    def test_positive_control_scenarios(self) -> None:
        result, _ = self.compute()
        by_id = {s["scenario_id"]: s for s in result["scenarios"]}
        s1 = by_id["S1-CENTRED-LIGHT-REACH"]
        self.assertEqual("BOUNDED_SCENARIO_SATISFIED", s1["verdict"])
        self.assertAlmostEqual(102.8, s1["stability_margin"]["value"], delta=0.2)
        s2 = by_id["S2-EDGE-LEAN-STRONG-PUSH"]
        self.assertEqual("BOUNDED_SCENARIO_NOT_SATISFIED", s2["verdict"])
        self.assertAlmostEqual(-9.9, s2["stability_margin"]["value"], delta=0.2)
        # the honest missing-mu path
        self.assertEqual("INFORMATION_REQUEST", s1["sliding_check"]["result"])
        self.assertEqual(1, len(result["information_requests"]))
        # sensitivities are derived quantities
        self.assertGreater(
            s1["sensitivities"]["d_margin_d_support_radius"]["value"], 0)
        self.assertLess(
            s1["sensitivities"]["d_margin_d_horizontal_force"]["value"], 0)

    def test_independent_verifier_agrees(self) -> None:
        result, dpath = self.compute()
        self.assertEqual([], VERIFY.verify_against(result, dpath))

    def test_verdict_flips_with_inputs(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["scenarios"][0]["horizontal_force"]["value"] = 250.0
        result, dpath = self.compute(definition)
        s1 = result["scenarios"][0]
        self.assertEqual("BOUNDED_SCENARIO_NOT_SATISFIED", s1["verdict"])
        self.assertEqual([], VERIFY.verify_against(result, dpath))

    def test_underdetermined_band_between_zero_and_threshold(self) -> None:
        # margin in [0, 5) N*m must be UNDERDETERMINED, not SATISFIED
        definition = copy.deepcopy(self.definition)
        definition["scenarios"][0]["horizontal_force"]["value"] = 208.0
        result, dpath = self.compute(definition)
        s1 = result["scenarios"][0]
        self.assertTrue(0 <= s1["stability_margin"]["value"] < 5.0)
        self.assertEqual("UNDERDETERMINED", s1["verdict"])
        self.assertEqual([], VERIFY.verify_against(result, dpath))

    # --- A-PS5-01 force direction reversal ---

    def test_verifier_catches_reversed_direction_result(self) -> None:
        result, dpath = self.compute()
        for scenario in result["scenarios"]:
            scenario["restoring_moment"]["value"] += 50.0
            scenario["stability_margin"]["value"] += 50.0
            scenario["verdict"] = "BOUNDED_SCENARIO_SATISFIED"
        diffs = VERIFY.verify_against(result, dpath)
        self.assertTrue(any("restoring differs" in d for d in diffs))
        self.assertTrue(any("verdict differs" in d for d in diffs))

    # --- A-PS5-02 moment-arm substitution ---

    def test_verifier_catches_moment_arm_substitution(self) -> None:
        result, dpath = self.compute()
        result["scenarios"][1]["overturning_moment"]["value"] = 1.0
        result["scenarios"][1]["stability_margin"]["value"] = 91.0
        result["scenarios"][1]["verdict"] = "BOUNDED_SCENARIO_SATISFIED"
        diffs = VERIFY.verify_against(result, dpath)
        self.assertTrue(any("overturning differs" in d for d in diffs))

    # --- A-PS5-03 occupant omission ---

    def test_occupant_omission_is_caught(self) -> None:
        # a kernel that dropped the person would produce different moments;
        # simulate the tampered result and require the verifier to catch it
        result, dpath = self.compute()
        scenario = result["scenarios"][1]
        # remove the person's restoring contribution (75*g*(0.2-0.17))
        scenario["restoring_moment"]["value"] -= 75 * 9.80665 * 0.03
        scenario["stability_margin"]["value"] -= 75 * 9.80665 * 0.03
        diffs = VERIFY.verify_against(result, dpath)
        self.assertTrue(any("restoring differs" in d for d in diffs))

    # --- A-PS5-04 support-radius substitution ---

    def test_support_radius_substitution_is_refused_or_caught(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["support_boundary"]["radius"]["value"] = 0.175  # seat radius
        result, dpath = self.compute(definition)
        # legitimate recompute with the smaller declared support must still
        # agree with the independent route (both read the same declaration)
        self.assertEqual([], VERIFY.verify_against(result, dpath))
        # but substituting the radius only in the result is caught
        result["scenarios"][0]["restoring_moment"]["value"] += 10.0
        diffs = VERIFY.verify_against(result, dpath)
        self.assertNotEqual([], diffs)

    # --- A-PS5-05 false contact ---

    def test_false_contact_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["support_boundary"]["radius"]["value"] = 0.30
        dpath = TMP / "definition.json"
        TMP.mkdir(exist_ok=True)
        dpath.write_text(json.dumps(definition), encoding="utf-8")
        import hashlib as _h
        sha = _h.sha256(dpath.read_bytes()).hexdigest().upper()
        spath = TMP / "state.json"
        spath.write_text(json.dumps(
            {"definition_sha256": sha,
             "article_id": definition["article_id"],
             "article_version": definition["article_version"]}),
            encoding="utf-8")
        mpath = TMP / "massprops.json"
        mpath.write_text(json.dumps({"definition_sha256": sha,
                                     "components": {}}), encoding="utf-8")
        with self.assertRaises(KERNEL.PhysicsError):
            KERNEL.compute(dpath, spath, mpath)

    # --- A-PS5-06 friction assumption promotion ---

    def test_missing_mu_cannot_become_no_sliding(self) -> None:
        result, _ = self.compute()
        for scenario in result["scenarios"]:
            self.assertEqual("INFORMATION_REQUEST",
                             scenario["sliding_check"]["result"])
            self.assertIn("conditional", scenario["sliding_check"]["note"])

    def test_declared_mu_computes_sliding(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["user_load_proxy"]["friction_coefficient_mu"] = {
            "value": 0.05, "unit": "dimensionless",
            "status": "DECLARED_BENCHMARK_ASSUMPTION", "provenance": "test"}
        result, dpath = self.compute(definition)
        s2 = result["scenarios"][1]
        self.assertEqual("SLIDING_POSSIBLE", s2["sliding_check"]["result"])
        self.assertEqual([], VERIFY.verify_against(result, dpath))

    # --- verdict source and input hygiene ---

    def test_visual_confirmation_input_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["scenarios"][0]["visual_confirmation"] = True
        dpath, spath, mpath = _prepare_bypass(definition)
        with self.assertRaises(KERNEL.PhysicsError):
            KERNEL.compute(dpath, spath, mpath)

    def test_stale_mass_properties_are_refused(self) -> None:
        dpath, spath, mpath = _prepare(self.definition)
        mass_properties = json.loads(mpath.read_text(encoding="utf-8"))
        mass_properties["definition_sha256"] = "0" * 64
        mpath.write_text(json.dumps(mass_properties), encoding="utf-8")
        with self.assertRaises(KERNEL.PhysicsError):
            KERNEL.compute(dpath, spath, mpath)


def _prepare_bypass(definition: dict) -> tuple[Path, Path, Path]:
    """Build inputs without PS2 validation so kernel-level guards are proven."""
    import hashlib as _h
    TMP.mkdir(exist_ok=True)
    dpath = TMP / "definition.json"
    dpath.write_text(json.dumps(definition), encoding="utf-8")
    sha = _h.sha256(dpath.read_bytes()).hexdigest().upper()
    spath = TMP / "state.json"
    spath.write_text(json.dumps({"definition_sha256": sha,
                                 "article_id": definition["article_id"],
                                 "article_version":
                                     definition["article_version"]}),
                     encoding="utf-8")
    mpath = TMP / "massprops.json"
    mpath.write_text(json.dumps({"definition_sha256": sha,
                                 "components": {}}), encoding="utf-8")
    return dpath, spath, mpath


if __name__ == "__main__":
    unittest.main()
