from __future__ import annotations

import copy
import unittest
from pathlib import Path

import run2_candidate_v11 as subject


ROOT = Path(__file__).resolve().parents[3]


class CandidateTests(unittest.TestCase):
    def setUp(self) -> None:
        self.package = subject.build_candidate(ROOT)

    def reasons(self, package: dict) -> set[str]:
        return {row["reason"] for row in subject.verify_candidate(ROOT, package)["failures"]}

    def row(self, package: dict, assertion_id: str) -> dict:
        return next(row for row in package["assertions"] if row["assertion_id"] == assertion_id)

    def test_positive_candidate_is_mechanically_valid_but_not_promoted(self) -> None:
        result = subject.verify_candidate(ROOT, self.package)
        self.assertEqual("PASS", result["status"])
        self.assertEqual("NOT_PROMOTABLE_PENDING_INDEPENDENT_SEMANTIC_REVIEW", self.package["package_state"])

    def test_scan_only_absence_grade_is_rejected(self) -> None:
        broken = copy.deepcopy(self.package)
        self.row(broken, "R2A-009")["candidate_evidence_verdict"] = "NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS"
        self.assertIn("SCAN_ONLY_SEMANTIC_ABSENCE_FORBIDDEN", self.reasons(broken))

    def test_virtual_model_absence_grade_is_rejected(self) -> None:
        broken = copy.deepcopy(self.package)
        self.row(broken, "R2A-010")["candidate_evidence_verdict"] = "NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS"
        self.assertIn("SCAN_ONLY_SEMANTIC_ABSENCE_FORBIDDEN", self.reasons(broken))

    def test_old_design_data_predicate_is_rejected(self) -> None:
        broken = copy.deepcopy(self.package)
        self.row(broken, "R2A-009")["predicate"] = "design-grade data is not present"
        self.assertIn("R2A_009_BOUNDED_PREDICATE_MISMATCH", self.reasons(broken))

    def test_old_virtual_model_predicate_is_rejected(self) -> None:
        broken = copy.deepcopy(self.package)
        self.row(broken, "R2A-010")["predicate"] = "a virtual working model is not recorded"
        self.assertIn("R2A_010_BOUNDED_PREDICATE_MISMATCH", self.reasons(broken))

    def test_final_status_field_is_rejected(self) -> None:
        broken = copy.deepcopy(self.package)
        self.row(broken, "R2A-001")["status"] = "SUPPORTED"
        self.assertIn("FINAL_STATUS_FIELD_FORBIDDEN", self.reasons(broken))

    def test_missing_independent_review_gate_is_rejected(self) -> None:
        broken = copy.deepcopy(self.package)
        self.row(broken, "R2A-001")["semantic_review_state"] = "PASS"
        self.assertIn("SEMANTIC_REVIEW_NOT_PENDING", self.reasons(broken))

    def test_unblocked_promotion_is_rejected(self) -> None:
        broken = copy.deepcopy(self.package)
        self.row(broken, "R2A-001")["promotion_state"] = "PROMOTED"
        self.assertIn("ASSERTION_PROMOTION_NOT_BLOCKED", self.reasons(broken))

    def test_legal_access_claim_cannot_be_strengthened(self) -> None:
        broken = copy.deepcopy(self.package)
        self.row(broken, "R2A-011")["candidate_evidence_verdict"] = "NOT_LAWFULLY_AVAILABLE"
        self.assertIn("R2A_011_LEGAL_STATUS_OVERCLAIM", self.reasons(broken))

    def test_source_package_hash_mismatch_is_rejected(self) -> None:
        broken = copy.deepcopy(self.package)
        broken["source_assertion_package_sha256"] = "0" * 64
        self.assertIn("SOURCE_ASSERTION_PACKAGE_IDENTITY_MISMATCH", self.reasons(broken))


if __name__ == "__main__":
    unittest.main()
