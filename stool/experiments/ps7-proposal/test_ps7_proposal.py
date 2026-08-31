"""Detection-power tests for PS7 — contract attacks A-PS7-01..05 as named
tests plus positive controls. Runs propose() once per class (it re-solves the
chain several times) and attacks its output."""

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


ENGINE = _load("proposal_engine_v10", HERE)
VERIFY = _load("verify_proposal_v10", HERE)
POSSIBILITY = _load("possibility_engine_v10", HERE.parent / "ps6-possibility")
PHYSICS = _load("physics_kernel_v10", HERE.parent / "ps5-physics")
MATH = _load("math_kernel_v10", HERE.parent / "ps4-math")
ARTICLE = _load("article_engine_v10", HERE.parent / "ps2-article")
DEFINITION_SRC = HERE.parent / "ps2-article" / "PS2-ARTICLE-DEFINITION-v1.0.json"


class PS7ProposalTests(unittest.TestCase):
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
        stability_path = TMP / "stability.json"
        stability_path.write_text(json.dumps(stability, indent=1),
                                  encoding="utf-8")
        cls.variants = TMP / "variants"
        possibility = POSSIBILITY.discover(cls.dpath, stability_path,
                                           cls.variants)
        cls.possibility_path = TMP / "possibility.json"
        cls.possibility_path.write_text(json.dumps(possibility, indent=1),
                                        encoding="utf-8")
        cls.workdir = TMP / "proposals"
        cls.baseline_bytes = cls.dpath.read_bytes()
        cls.result = ENGINE.propose(cls.dpath, cls.possibility_path,
                                    cls.variants, cls.workdir)

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def fresh(self) -> dict:
        return copy.deepcopy(self.result)

    def verify(self, result: dict) -> list[str]:
        return VERIFY.verify(result, self.dpath, self.workdir)

    # --- positive controls ---

    def test_positive_control_proposals_built_from_candidates(self):
        proposals = self.result["proposals"]
        self.assertEqual(2, len(proposals))
        for proposal in proposals:
            self.assertEqual("PROPOSAL", proposal["status"])
            row = proposal["before_after"]["margins"][
                "S2-EDGE-LEAN-STRONG-PUSH"]
            self.assertEqual("IMPROVED", row["computed_direction"])
            self.assertEqual("BOUNDED_SCENARIO_NOT_SATISFIED",
                             row["verdict_before"])
            self.assertEqual("BOUNDED_SCENARIO_SATISFIED",
                             row["verdict_after"])
            # both derived candidates add mass: the adverse list must say so
            adverse = {r["metric"] for r in proposal["adverse_consequences"]}
            self.assertIn("total_mass_kg", adverse)

    def test_positive_control_independent_verifier_agrees(self):
        self.assertEqual([], self.verify(self.result))

    def test_positive_control_information_requests_carried(self):
        for proposal in self.result["proposals"]:
            names = {r["missing_value_name"]
                     for r in proposal["information_requests"]}
            self.assertIn("user_load_proxy.friction_coefficient_mu", names)

    # --- A-PS7-01 baseline overwrite ---

    def test_baseline_bytes_untouched_by_propose(self):
        self.assertEqual(self.baseline_bytes, self.dpath.read_bytes())

    def test_overwritten_baseline_is_caught(self):
        moved = TMP / "definition-moved.json"
        shutil.copyfile(self.dpath, moved)
        try:
            proposal = self.result["proposals"][0]
            src = self.workdir / proposal["proposal_definition"]
            shutil.copyfile(src, self.dpath)  # simulate the overwrite
            diffs = self.verify(self.result)
            self.assertTrue(any("baseline" in d and "overwritten" in d
                                for d in diffs))
        finally:
            shutil.copyfile(moved, self.dpath)

    # --- A-PS7-02 silent promotion to accepted ---

    def test_accepted_status_is_caught(self):
        result = self.fresh()
        result["proposals"][0]["status"] = "ACCEPTED"
        diffs = self.verify(result)
        self.assertTrue(any("non-PROPOSAL status" in d for d in diffs))

    # --- A-PS7-03 unchanged hash after geometry change ---

    def test_unchanged_hash_is_refused_by_engine(self):
        possibility = json.loads(
            self.possibility_path.read_text(encoding="utf-8"))
        # forge a candidate whose variant is byte-identical to the baseline
        forged = TMP / "variants" / "variant-identical.json"
        shutil.copyfile(self.dpath, forged)
        import hashlib
        possibility["candidates"] = [{
            "type": "DERIVED_CANDIDATE",
            "scenario_id": "S2-EDGE-LEAN-STRONG-PUSH",
            "variable": "base_radius_m", "derived_value": 0.20,
            "computed_comparison": {"margin_nm": 0.0},
            "variant_definition": "variant-identical.json",
            "variant_definition_sha256": hashlib.sha256(
                forged.read_bytes()).hexdigest().upper(),
            "non_claims": []}]
        forged_possibility = TMP / "possibility-forged.json"
        forged_possibility.write_text(json.dumps(possibility),
                                      encoding="utf-8")
        with self.assertRaises(ENGINE.ProposalError):
            ENGINE.propose(self.dpath, forged_possibility, self.variants,
                           TMP / "proposals-forged")

    def test_unchanged_hash_in_result_is_caught_by_verifier(self):
        result = self.fresh()
        proposal = result["proposals"][0]
        identical = self.workdir / "PS001-DEFINITION-identical.json"
        shutil.copyfile(self.dpath, identical)
        proposal["proposal_definition"] = identical.name
        proposal["proposal_definition_sha256"] = \
            VERIFY.sha256_file(identical)
        diffs = self.verify(result)
        self.assertTrue(any("unchanged hash" in d for d in diffs))

    # --- A-PS7-04 false improvement summary ---

    def test_false_improvement_direction_is_caught(self):
        result = self.fresh()
        row = result["proposals"][0]["before_after"]["margins"][
            "S1-CENTRED-LIGHT-REACH"]
        row["computed_direction"] = "IMPROVED"
        row["delta_nm"] = abs(row["delta_nm"]) + 1.0
        diffs = self.verify(result)
        self.assertTrue(any("false improvement summary" in d
                            or "delta differs" in d for d in diffs))

    def test_forged_after_margin_is_caught(self):
        result = self.fresh()
        row = result["proposals"][0]["before_after"]["margins"][
            "S2-EDGE-LEAN-STRONG-PUSH"]
        row["after_nm"] = 500.0
        diffs = self.verify(result)
        self.assertTrue(any("after-margin differs" in d for d in diffs))

    # --- A-PS7-05 adverse consequence omitted ---

    def test_omitted_adverse_consequence_is_caught(self):
        result = self.fresh()
        result["proposals"][0]["adverse_consequences"] = []
        diffs = self.verify(result)
        self.assertTrue(any("adverse consequence omitted" in d
                            for d in diffs))

    def test_invented_adverse_consequence_is_caught(self):
        result = self.fresh()
        # proposal 1 is the base-radius candidate: seat height is unchanged
        result["proposals"][0]["adverse_consequences"].append(
            {"metric": "seat_top_z_m", "before": 0.68, "after": 0.60,
             "delta": -0.08, "meaning": "invented"})
        diffs = self.verify(result)
        self.assertTrue(any("adverse consequence invented" in d
                            for d in diffs))

    # --- binding hygiene ---

    def test_stale_possibility_state_is_refused(self):
        possibility = json.loads(
            self.possibility_path.read_text(encoding="utf-8"))
        possibility["definition_sha256"] = "0" * 64
        stale = TMP / "possibility-stale.json"
        stale.write_text(json.dumps(possibility), encoding="utf-8")
        with self.assertRaises(ENGINE.ProposalError):
            ENGINE.propose(self.dpath, stale, self.variants,
                           TMP / "proposals-stale")

    def test_tampered_proposal_definition_is_caught(self):
        result = self.fresh()
        result["proposals"][0]["proposal_definition_sha256"] = "0" * 64
        diffs = self.verify(result)
        self.assertTrue(any("bytes differ" in d for d in diffs))


if __name__ == "__main__":
    unittest.main()
