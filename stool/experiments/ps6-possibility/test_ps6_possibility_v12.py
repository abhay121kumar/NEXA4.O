"""Detection-power tests for PS6 v1.2 — attacks A-PS6-01..05 plus the
review-2026-08-31 regressions (abstract-direction promotion, formula-custody
forgery). Discovery runs once per class; tests attack its output."""

from __future__ import annotations

import copy
import importlib.util
import json
import shutil
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
TMP = HERE / "_test_tmp_v12"


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ENGINE = _load("possibility_engine_v12", HERE)
VERIFY = _load("verify_possibility_v12", HERE)
PHYSICS = _load("physics_kernel_v10", HERE.parent / "ps5-physics")
MATH = _load("math_kernel_v10", HERE.parent / "ps4-math")
ARTICLE = _load("article_engine_v12", HERE.parent / "ps2-article")
DEFINITION_SRC = HERE.parent / "ps2-article" / "PS2-ARTICLE-DEFINITION-v1.2.json"


class PS6PossibilityV12Tests(unittest.TestCase):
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

    def test_positive_control_single_realizable_candidate(self):
        candidates = self.result["candidates"]
        self.assertEqual(1, len(candidates))
        self.assertEqual("base_radius_m", candidates[0]["variable"])
        self.assertEqual("S2-EDGE-LEAN-STRONG-PUSH",
                         candidates[0]["scenario_id"])
        self.assertGreaterEqual(
            candidates[0]["computed_comparison"]["margin_nm"], 5.0)

    def test_positive_control_column_scale_is_abstract_not_candidate(self):
        variables = {c["variable"] for c in self.result["candidates"]}
        self.assertNotIn("column_mass_scale", variables)
        abstract = self.result["abstract_directions"]
        self.assertEqual(1, len(abstract))
        row = abstract[0]
        self.assertEqual("column_mass_scale", row["variable"])
        self.assertEqual("PHYSICAL_MEANS_UNSPECIFIED", row["hold_reason"])
        self.assertTrue(row["non_promotable"])
        self.assertIn("NOT_A_PROPOSAL", row["non_claims"])

    def test_positive_control_probe_density_carries_no_formula_claim(self):
        row = self.result["abstract_directions"][0]
        variant = json.loads(
            (self.workdir / row["variant_definition"]).read_text(
                encoding="utf-8"))
        density = variant["materials"]["column_probe"]["density"]
        self.assertEqual("DECLARED_BENCHMARK_ASSUMPTION", density["status"])
        self.assertNotIn("formula_id", density)

    def test_positive_control_no_hold_when_candidate_sufficient(self):
        # per PS1: HOLD iff no candidate has sufficient basis — one sufficient
        # realizable candidate means NO scenario hold (review 2026-08-31 #3)
        self.assertEqual([], self.result["holds"])

    def test_baseless_hold_is_caught_by_verifier(self):
        result = self.fresh()
        result["holds"].append({"type": "HOLD",
                                "scenario_id": "S2-EDGE-LEAN-STRONG-PUSH",
                                "reason": "ONLY_ONE_REALIZABLE_CANDIDATE_"
                                          "WITHIN_DECLARED_BOUNDS"})
        diffs = self.verify(result)
        self.assertTrue(any("HOLD without contract basis" in d
                            for d in diffs))

    def test_hold_alongside_sufficient_candidate_is_caught(self):
        result = self.fresh()
        result["holds"].append({"type": "HOLD",
                                "scenario_id": "S2-EDGE-LEAN-STRONG-PUSH",
                                "reason": "NO_REALIZABLE_CANDIDATE_WITHIN_"
                                          "DECLARED_BOUNDS"})
        diffs = self.verify(result)
        self.assertTrue(any("although a sufficient candidate" in d
                            for d in diffs))

    def test_positive_control_no_change_and_info_request(self):
        self.assertEqual(["S1-CENTRED-LIGHT-REACH"],
                         [r["scenario_id"] for r in self.result["no_change"]])
        self.assertEqual("user_load_proxy.friction_coefficient_mu",
                         self.result["information_requests"][0]
                         ["missing_value_name"])

    def test_positive_control_seat_height_insufficiency_recorded(self):
        variables = {r["variable"]
                     for r in self.result["insufficient_within_bounds"]}
        self.assertIn("seat_height_m", variables)

    def test_positive_control_independent_verifier_agrees(self):
        self.assertEqual([], self.verify(self.result))

    # --- review regressions ---

    def test_abstract_variable_promoted_to_candidate_is_caught(self):
        result = self.fresh()
        row = copy.deepcopy(result["abstract_directions"][0])
        row["type"] = "DERIVED_CANDIDATE"
        result["candidates"].append(row)
        diffs = self.verify(result)
        self.assertTrue(any("abstract variable promoted" in d for d in diffs))

    def test_forged_density_formula_in_variant_is_caught(self):
        result = self.fresh()
        row = result["abstract_directions"][0]
        vpath = self.workdir / row["variant_definition"]
        variant = json.loads(vpath.read_text(encoding="utf-8"))
        variant["materials"]["column_probe"]["density"]["status"] = "DERIVED"
        variant["materials"]["column_probe"]["density"]["formula_id"] = "F-MASS"
        variant["materials"]["column_probe"]["density"]["operand_ids"] = ["x"]
        forged = self.workdir / "variant-forged-density.json"
        forged.write_text(json.dumps(variant, indent=1), encoding="utf-8")
        row["variant_definition"] = forged.name
        row["variant_definition_sha256"] = VERIFY.sha256_file(forged)
        diffs = self.verify(result)
        self.assertTrue(any("formula output-unit violation" in d
                            for d in diffs))

    def test_engine_refuses_forged_density_variant(self):
        # the v1.1 article engine refuses the forgery at solve time too
        definition = json.loads(self.dpath.read_text(encoding="utf-8"))
        definition["materials"]["column_probe"] = {
            "density": {"value": 12100.93, "unit": "kg/m^3",
                        "status": "DERIVED", "formula_id": "F-MASS",
                        "operand_ids": ["x"], "provenance": "forged"}}
        with self.assertRaises(ARTICLE.ArticleError):
            ARTICLE.validate_definition(definition)

    # --- carried A-PS6 attack coverage ---

    def test_out_of_bounds_value_is_refused_by_engine(self):
        with self.assertRaises(ENGINE.PossibilityError):
            ENGINE.solve_variant(self.dpath, self.workdir,
                                 "base_radius_m", 0.50, "attack-oob")

    def test_copied_margin_is_caught(self):
        result = self.fresh()
        result["candidates"][0]["computed_comparison"]["margin_nm"] = 42.0
        diffs = self.verify(result)
        self.assertTrue(any("copied/unsupported answer" in d for d in diffs))

    def test_ranking_key_is_caught(self):
        result = self.fresh()
        result["candidates"][0]["score"] = 0.9
        diffs = self.verify(result)
        self.assertTrue(any("ranking/selection key" in d for d in diffs))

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

    def test_under_threshold_row_is_caught(self):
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
