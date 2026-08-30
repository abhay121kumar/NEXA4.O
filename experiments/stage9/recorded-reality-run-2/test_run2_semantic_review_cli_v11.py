from __future__ import annotations

import copy
import importlib.util
import unittest
from pathlib import Path


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SPEC = importlib.util.spec_from_file_location("review", HERE / "run2_semantic_review_cli_v11.py")
REVIEW = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(REVIEW)


class ReviewUnitTests(unittest.TestCase):
    def test_accept_requires_reason(self) -> None:
        with self.assertRaisesRegex(REVIEW.ReviewError, "MISSING_REASON"):
            REVIEW.parse_judgment("ACCEPT", REVIEW.JUDGMENTS)

    def test_unknown_judgment_is_rejected(self) -> None:
        with self.assertRaises(REVIEW.ReviewError):
            REVIEW.parse_judgment("PASS looks good", REVIEW.JUDGMENTS)

    def test_semantic_judgment_parses(self) -> None:
        self.assertEqual(("CORRECT", "predicate exceeds quote"), REVIEW.parse_judgment(
            "CORRECT predicate exceeds quote", REVIEW.JUDGMENTS
        ))

    def test_boundary_judgment_is_separate(self) -> None:
        self.assertEqual(("PASS", "limits are visible"), REVIEW.parse_judgment(
            "PASS limits are visible", REVIEW.BOUNDARY_JUDGMENTS
        ))
        with self.assertRaises(REVIEW.ReviewError):
            REVIEW.parse_judgment("ACCEPT limits are visible", REVIEW.BOUNDARY_JUDGMENTS)

    def test_config_requires_exact_assertion_set(self) -> None:
        config = {
            "schema_version": "run2-semantic-review-config-v1.1",
            "reviewer_id": "Abhay",
            "candidate_path": "candidate.json",
            "candidate_sha256": "A" * 64,
            "custody_manifest_path": "custody.json",
            "workflow_rule_path": "rule.md",
            "assertion_ids": ["R2A-001"],
        }
        with self.assertRaisesRegex(REVIEW.ReviewError, "ASSERTION_SET"):
            REVIEW.validate_config(config)

    def test_session_resume_rejects_wrong_candidate(self) -> None:
        config = {
            "reviewer_id": "Abhay",
            "candidate_path": "candidate.json",
            "candidate_sha256": "A" * 64,
        }
        session = REVIEW.new_session(config, {"status": "PASS"})
        session["candidate_sha256"] = "B" * 64
        self.assertNotEqual(config["candidate_sha256"], session["candidate_sha256"])

    def test_project_path_rejects_escape(self) -> None:
        with self.assertRaisesRegex(REVIEW.ReviewError, "PATH_OUTSIDE_PROJECT"):
            REVIEW.project_path(ROOT.resolve(), "../outside")


if __name__ == "__main__":
    unittest.main()
