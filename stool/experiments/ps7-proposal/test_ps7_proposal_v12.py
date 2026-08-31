"""Detection-power tests for PS7 v1.2 — attacks A-PS7-01..05 plus the
review-2026-08-31 regressions (abstract-direction promotion refusal, formula
custody, dropped hold rows)."""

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


ENGINE = _load("proposal_engine_v12", HERE)
VERIFY = _load("verify_proposal_v12", HERE)
POSSIBILITY = _load("possibility_engine_v12", HERE.parent / "ps6-possibility")
PHYSICS = _load("physics_kernel_v10", HERE.parent / "ps5-physics")
MATH = _load("math_kernel_v10", HERE.parent / "ps4-math")
ARTICLE = _load("article_engine_v12", HERE.parent / "ps2-article")
DEFINITION_SRC = HERE.parent / "ps2-article" / "PS2-ARTICLE-DEFINITION-v1.2.json"


class PS7ProposalV12Tests(unittest.TestCase):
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
        return VERIFY.verify(result, self.dpath, self.possibility_path,
                             self.workdir)

    # --- positive controls ---

    def test_positive_control_single_realizable_proposal(self):
        proposals = self.result["proposals"]
        self.assertEqual(1, len(proposals))
        proposal = proposals[0]
        self.assertEqual("PROPOSAL", proposal["status"])
        self.assertEqual("base_radius_m",
                         proposal["derived_from_candidate"]["variable"])
        row = proposal["before_after"]["margins"]["S2-EDGE-LEAN-STRONG-PUSH"]
        self.assertEqual("IMPROVED", row["computed_direction"])
        self.assertEqual("BOUNDED_SCENARIO_NOT_SATISFIED",
                         row["verdict_before"])
        self.assertEqual("BOUNDED_SCENARIO_SATISFIED", row["verdict_after"])
        adverse = {r["metric"] for r in proposal["adverse_consequences"]}
        self.assertEqual({"total_mass_kg", "footprint_radius_m"}, adverse)
        self.assertIn("unmodelled", proposal["adverse_boundary"])

    def test_positive_control_column_direction_is_held_not_proposed(self):
        holds = self.result["non_promotable_directions"]
        self.assertEqual(1, len(holds))
        self.assertEqual("column_mass_scale", holds[0]["variable"])
        self.assertEqual("PHYSICAL_MEANS_UNSPECIFIED", holds[0]["reason"])
        proposed = {p["derived_from_candidate"]["variable"]
                    for p in self.result["proposals"]}
        self.assertNotIn("column_mass_scale", proposed)

    def test_positive_control_independent_verifier_agrees(self):
        self.assertEqual([], self.verify(self.result))

    def test_positive_control_baseline_untouched(self):
        self.assertEqual(self.baseline_bytes, self.dpath.read_bytes())

    # --- review regressions ---

    def test_abstract_row_offered_as_candidate_is_refused_by_engine(self):
        possibility = json.loads(
            self.possibility_path.read_text(encoding="utf-8"))
        possibility["candidates"].extend(possibility["abstract_directions"])
        forged = TMP / "possibility-promoted.json"
        forged.write_text(json.dumps(possibility), encoding="utf-8")
        with self.assertRaises(ENGINE.ProposalError):
            ENGINE.propose(self.dpath, forged, self.variants,
                           TMP / "proposals-promoted")

    def test_abstract_proposal_in_result_is_caught_by_verifier(self):
        result = self.fresh()
        forged = copy.deepcopy(result["proposals"][0])
        forged["proposal_id"] = "PS001-PROPOSAL-FORGED"
        forged["derived_from_candidate"]["variable"] = "column_mass_scale"
        result["proposals"].append(forged)
        diffs = self.verify(result)
        self.assertTrue(any("non-realizable variable" in d for d in diffs))

    def test_dropped_hold_row_is_caught(self):
        result = self.fresh()
        result["non_promotable_directions"] = []
        diffs = self.verify(result)
        self.assertTrue(any("abstract direction dropped" in d for d in diffs))

    def test_forged_density_custody_in_proposal_definition_is_caught(self):
        result = self.fresh()
        proposal = result["proposals"][0]
        ppath = self.workdir / proposal["proposal_definition"]
        content = json.loads(ppath.read_text(encoding="utf-8"))
        content["materials"]["forged"] = {
            "density": {"value": 12100.93, "unit": "kg/m^3",
                        "status": "DERIVED", "formula_id": "F-MASS",
                        "operand_ids": ["x"]}}
        forged = self.workdir / "PS001-DEFINITION-forged.json"
        forged.write_text(json.dumps(content, indent=1), encoding="utf-8")
        proposal["proposal_definition"] = forged.name
        proposal["proposal_definition_sha256"] = VERIFY.sha256_file(forged)
        diffs = self.verify(result)
        self.assertTrue(any("formula output-unit violation" in d
                            for d in diffs))

    # --- carried A-PS7 attack coverage ---

    def test_a01_overwritten_baseline_is_caught(self):
        moved = TMP / "definition-moved.json"
        shutil.copyfile(self.dpath, moved)
        try:
            proposal = self.result["proposals"][0]
            src = self.workdir / proposal["proposal_definition"]
            shutil.copyfile(src, self.dpath)
            diffs = self.verify(self.result)
            self.assertTrue(any("baseline" in d and "overwritten" in d
                                for d in diffs))
        finally:
            shutil.copyfile(moved, self.dpath)

    def test_a02_accepted_status_is_caught(self):
        result = self.fresh()
        result["proposals"][0]["status"] = "ACCEPTED"
        diffs = self.verify(result)
        self.assertTrue(any("non-PROPOSAL status" in d for d in diffs))

    def test_a03_unchanged_content_is_caught_by_verifier(self):
        result = self.fresh()
        proposal = result["proposals"][0]
        identical = self.workdir / "PS001-DEFINITION-identical.json"
        shutil.copyfile(self.dpath, identical)
        proposal["proposal_definition"] = identical.name
        proposal["proposal_definition_sha256"] = \
            VERIFY.sha256_file(identical)
        diffs = self.verify(result)
        self.assertTrue(any("unchanged hash" in d for d in diffs))

    def test_a04_false_improvement_is_caught(self):
        result = self.fresh()
        row = result["proposals"][0]["before_after"]["margins"][
            "S2-EDGE-LEAN-STRONG-PUSH"]
        row["after_nm"] = 500.0
        diffs = self.verify(result)
        self.assertTrue(any("after-margin differs" in d for d in diffs))

    def test_a05_omitted_adverse_consequence_is_caught(self):
        result = self.fresh()
        result["proposals"][0]["adverse_consequences"] = []
        diffs = self.verify(result)
        self.assertTrue(any("adverse consequence omitted" in d
                            for d in diffs))

    def test_stale_possibility_state_is_refused(self):
        possibility = json.loads(
            self.possibility_path.read_text(encoding="utf-8"))
        possibility["definition_sha256"] = "0" * 64
        stale = TMP / "possibility-stale.json"
        stale.write_text(json.dumps(possibility), encoding="utf-8")
        with self.assertRaises(ENGINE.ProposalError):
            ENGINE.propose(self.dpath, stale, self.variants,
                           TMP / "proposals-stale")

    def test_v11_possibility_schema_is_refused(self):
        possibility = json.loads(
            self.possibility_path.read_text(encoding="utf-8"))
        possibility["schema_version"] = "ps001-possibility-state-v1.1"
        stale = TMP / "possibility-v11.json"
        stale.write_text(json.dumps(possibility), encoding="utf-8")
        with self.assertRaises(ENGINE.ProposalError):
            ENGINE.propose(self.dpath, stale, self.variants,
                           TMP / "proposals-v11")


if __name__ == "__main__":
    unittest.main()
