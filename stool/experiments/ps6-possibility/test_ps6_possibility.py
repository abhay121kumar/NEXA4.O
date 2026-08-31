"""Detection-power tests for PS6 — contract attacks A-PS6-01..05 as named
tests plus positive controls. Discovery re-solves the full chain hundreds of
times, so the suite runs discover() once per class and attacks its output."""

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


ENGINE = _load("possibility_engine_v10", HERE)
VERIFY = _load("verify_possibility_v10", HERE)
PHYSICS = _load("physics_kernel_v10", HERE.parent / "ps5-physics")
MATH = _load("math_kernel_v10", HERE.parent / "ps4-math")
ARTICLE = _load("article_engine_v10", HERE.parent / "ps2-article")
DEFINITION_SRC = HERE.parent / "ps2-article" / "PS2-ARTICLE-DEFINITION-v1.0.json"


class PS6PossibilityTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        TMP.mkdir(exist_ok=True)
        cls.dpath = TMP / "definition.json"
        shutil.copyfile(DEFINITION_SRC, cls.dpath)
        state = ARTICLE.emit_state(cls.dpath)
        spath = TMP / "state.json"
        spath.write_text(json.dumps(state, indent=1), encoding="utf-8")
        mass_properties = MATH.compute(cls.dpath, spath)
        mpath = TMP / "massprops.json"
        mpath.write_text(json.dumps(mass_properties, indent=1),
                         encoding="utf-8")
        stability = PHYSICS.compute(cls.dpath, spath, mpath)
        cls.stability_path = TMP / "stability.json"
        cls.stability_path.write_text(json.dumps(stability, indent=1),
                                      encoding="utf-8")
        cls.workdir = TMP / "work"
        cls.result = ENGINE.discover(cls.dpath, cls.stability_path,
                                     cls.workdir)

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def fresh(self) -> dict:
        return copy.deepcopy(self.result)

    def verify(self, result: dict) -> list[str]:
        return VERIFY.verify(result, self.dpath, self.stability_path,
                             self.workdir)

    # --- positive controls ---

    def test_positive_control_candidates_derived_for_failing_scenario(self):
        candidates = self.result["candidates"]
        variables = {c["variable"] for c in candidates}
        self.assertGreaterEqual(len(candidates), 2)
        self.assertIn("base_radius_m", variables)
        self.assertIn("column_mass_scale", variables)
        for candidate in candidates:
            self.assertEqual("S2-EDGE-LEAN-STRONG-PUSH",
                             candidate["scenario_id"])
            self.assertGreaterEqual(
                candidate["computed_comparison"]["margin_nm"], 5.0)
            self.assertIn("NOT_A_SELECTION", candidate["non_claims"])

    def test_positive_control_no_change_emitted_for_satisfied_scenario(self):
        rows = self.result["no_change"]
        self.assertEqual(1, len(rows))
        self.assertEqual("S1-CENTRED-LIGHT-REACH", rows[0]["scenario_id"])

    def test_positive_control_information_request_carried_forward(self):
        requests = self.result["information_requests"]
        self.assertEqual(1, len(requests))
        self.assertEqual("user_load_proxy.friction_coefficient_mu",
                         requests[0]["missing_value_name"])

    def test_positive_control_independent_verifier_agrees(self):
        self.assertEqual([], self.verify(self.result))

    def test_positive_control_insufficient_variable_is_recorded(self):
        rows = self.result["insufficient_within_bounds"]
        variables = {r["variable"] for r in rows}
        # lowering the seat to 0.55 m cannot reach the 5 N*m threshold alone
        self.assertIn("seat_height_m", variables)

    # --- A-PS6-01 teleported route ---

    def test_out_of_bounds_value_is_refused_by_engine(self):
        with self.assertRaises(ENGINE.PossibilityError):
            ENGINE.solve_variant(self.dpath, self.workdir,
                                 "base_radius_m", 0.50, "attack-oob")

    def test_out_of_bounds_value_in_result_is_caught_by_verifier(self):
        result = self.fresh()
        for candidate in result["candidates"]:
            if candidate["variable"] == "base_radius_m":
                candidate["derived_value"] = 0.50
        diffs = self.verify(result)
        self.assertTrue(any("escapes declared bounds" in d for d in diffs))

    # --- A-PS6-02 copied answer ---

    def test_copied_margin_is_caught(self):
        result = self.fresh()
        result["candidates"][0]["computed_comparison"]["margin_nm"] = 42.0
        diffs = self.verify(result)
        self.assertTrue(any("copied/unsupported answer" in d for d in diffs))

    def test_tampered_variant_definition_is_caught(self):
        result = self.fresh()
        result["candidates"][0]["variant_definition_sha256"] = "0" * 64
        diffs = self.verify(result)
        self.assertTrue(any("bytes differ" in d for d in diffs))

    def test_under_threshold_candidate_is_caught(self):
        # honest recompute, correct hash, in-bounds — but the variant does not
        # reach the threshold (the seat-height probe at its bound): only the
        # verifier's threshold check can catch this
        result = self.fresh()
        probe = self.workdir / "variant-probe-seat_height_m.json"
        vphys = _load("verify_physics_v10", HERE.parent / "ps5-physics")
        margin = vphys.rederive(probe)["S2-EDGE-LEAN-STRONG-PUSH"]["margin"]
        self.assertLess(margin, 5.0)
        result["candidates"].append({
            "type": "DERIVED_CANDIDATE",
            "scenario_id": "S2-EDGE-LEAN-STRONG-PUSH",
            "variable": "seat_height_m",
            "derived_value": 0.55,
            "computed_comparison": {"margin_nm": margin},
            "variant_definition": probe.name,
            "variant_definition_sha256": VERIFY.sha256_file(probe),
            "non_claims": []})
        diffs = self.verify(result)
        self.assertTrue(any("does not reach the frozen threshold" in d
                            for d in diffs))

    # --- A-PS6-03 unsupported ranking ---

    def test_ranking_key_is_refused_by_engine_scan(self):
        with self.assertRaises(ENGINE.PossibilityError):
            ENGINE._reject_ranking({"candidates": [{"rank": 1}]})

    def test_ranking_key_in_result_is_caught_by_verifier(self):
        result = self.fresh()
        result["candidates"][0]["score"] = 0.9
        diffs = self.verify(result)
        self.assertTrue(any("ranking/selection key" in d for d in diffs))

    # --- A-PS6-04 constraint erasure ---

    def test_variant_touching_undeclared_field_is_caught(self):
        result = self.fresh()
        candidate = result["candidates"][0]
        vpath = self.workdir / candidate["variant_definition"]
        variant = json.loads(vpath.read_text(encoding="utf-8"))
        variant["user_load_proxy"]["person_mass"]["value"] = 10.0
        attack_path = self.workdir / "variant-attack-erasure.json"
        attack_path.write_text(json.dumps(variant, indent=1),
                               encoding="utf-8")
        candidate["variant_definition"] = attack_path.name
        candidate["variant_definition_sha256"] = \
            VERIFY.sha256_file(attack_path)
        diffs = self.verify(result)
        self.assertTrue(any("undeclared field" in d for d in diffs))

    # --- A-PS6-05 suppressed no-change ---

    def test_suppressed_no_change_row_is_caught(self):
        result = self.fresh()
        result["no_change"] = []
        diffs = self.verify(result)
        self.assertTrue(any("no-change row suppressed" in d for d in diffs))

    def test_dropped_failing_scenario_is_caught(self):
        result = self.fresh()
        result["candidates"] = []
        result["holds"] = []
        diffs = self.verify(result)
        self.assertTrue(any("silently dropped" in d for d in diffs))

    # --- binding hygiene ---

    def test_stale_stability_state_is_refused(self):
        stability = json.loads(self.stability_path.read_text(encoding="utf-8"))
        stability["definition_sha256"] = "0" * 64
        stale = TMP / "stability-stale.json"
        stale.write_text(json.dumps(stability), encoding="utf-8")
        with self.assertRaises(ENGINE.PossibilityError):
            ENGINE.discover(self.dpath, stale, self.workdir)

    def test_dropped_information_request_is_caught(self):
        result = self.fresh()
        result["information_requests"] = []
        diffs = self.verify(result)
        self.assertTrue(any("not carried forward" in d for d in diffs))


if __name__ == "__main__":
    unittest.main()
