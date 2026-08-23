from __future__ import annotations

import copy
import importlib.util
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("lane_b_token_presentation_v06", HERE / "lane_b_token_presentation_v06.py")
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MODULE)


class TokenPresentationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.rules = json.loads((HERE / "pre-live-v0.4/P5-GRADE-RULES-v0.4.json").read_text(encoding="utf-8"))
        cls.package = json.loads((HERE / "run-v0.4/LANE-B-EVIDENCE-PACKAGE-v0.4.json").read_text(encoding="utf-8"))
        cls.grades = json.loads((HERE / "run-v0.4/LANE-B-GRADE-RESULT-v0.4.json").read_text(encoding="utf-8"))
        cls.reply = (ROOT / "docs/research/purpose-to-reality/STAGE-9-INDEPENDENT-REPRODUCTION-REPLY-ABHAY-COMPLETE-2026-08-20.md").read_text(encoding="utf-8")

    def build(self, rules=None, package=None, grades=None, reply=None):
        return MODULE.build_payload(rules or self.rules, package or self.package, grades or self.grades, reply or self.reply)

    def test_exact_token_counts_and_no_promotion(self) -> None:
        value = self.build()
        expected = {"P5-A": (1, 3), "P5-B": (1, 3), "P5-C": (1, 5), "P5-E": (2, 5)}
        self.assertEqual(set(expected), set(value["revised_entries"]))
        for claim_id, counts in expected.items():
            row = value["revised_entries"][claim_id]
            self.assertEqual(counts, (row["evidenced_token_count"], row["required_token_count"]))
            self.assertFalse(row["claim_level_promotable"])
            self.assertEqual("DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED", row["claim_level_status"])

    def test_unknown_evidence_token_is_red(self) -> None:
        package = copy.deepcopy(self.package)
        package["claims"]["P5-A"]["evidence"][0]["token"] = "invented_token"
        with self.assertRaises(MODULE.PresentationError):
            self.build(package=package)

    def test_duplicate_evidence_token_is_red(self) -> None:
        package = copy.deepcopy(self.package)
        package["claims"]["P5-E"]["evidence"].append(copy.deepcopy(package["claims"]["P5-E"]["evidence"][0]))
        with self.assertRaises(MODULE.PresentationError):
            self.build(package=package)

    def test_missing_reviewer_hold_is_red(self) -> None:
        with self.assertRaises(MODULE.PresentationError):
            self.build(reply=self.reply.replace("**P5-A — HOLD.**", "**P5-A — PASS.**"))

    def test_attempted_stronger_prior_grade_is_red(self) -> None:
        grades = copy.deepcopy(self.grades)
        grades["grades"]["P5-A"]["grade"] = "IMPLEMENTED_AND_REPLAY_VERIFIED"
        with self.assertRaises(MODULE.PresentationError):
            self.build(grades=grades)

    def test_fully_evidenced_claim_is_outside_correction(self) -> None:
        package = copy.deepcopy(self.package)
        required = self.rules["claims"]["P5-A"]["required_tokens_for_implemented"]
        template = package["claims"]["P5-A"]["evidence"][0]
        package["claims"]["P5-A"]["evidence"] = [dict(copy.deepcopy(template), token=token, evidence_id=f"X-{index}") for index, token in enumerate(required)]
        with self.assertRaises(MODULE.PresentationError):
            self.build(package=package)

    def test_p5d_acceptance_must_remain_unchanged(self) -> None:
        grades = copy.deepcopy(self.grades)
        grades["grades"]["P5-D"]["grade"] = "UNDETERMINED"
        with self.assertRaises(MODULE.PresentationError):
            self.build(grades=grades)


if __name__ == "__main__":
    unittest.main()
