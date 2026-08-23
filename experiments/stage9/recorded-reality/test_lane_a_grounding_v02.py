from __future__ import annotations

import importlib.util
import unittest
from pathlib import Path


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SPEC = importlib.util.spec_from_file_location("grounding_v02", HERE / "lane_a_grounding_v02.py")
assert SPEC and SPEC.loader
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
SOURCE = "experiments/stage9/recorded-reality/pre-live-v0.2/fixtures/grader/synthetic_run.txt"
SOURCE_HASH = MODULE.sha256(ROOT / SOURCE)


def base(status: str = "SUPPORTED") -> dict:
    return {
        "assertions": [{
            "assertion_id": "A-SYN", "status": status,
            "evidence": [{
                "path": SOURCE, "sha256": SOURCE_HASH, "source_id": "SYN", "page": 1,
                "evidence_class": MODULE.TEXT_CLASS,
                "verbatim_quote": "ASSERT-P5A-SUBJECT-IDENTITY PASS",
                "support": "Synthetic paraphrase.",
            }],
        }]
    }


class GroundingV02Tests(unittest.TestCase):
    def test_exact_quote_passes(self) -> None:
        result = MODULE.verify_assertions(ROOT, base(), [{"source_id": "SYN", "page": 1, "text": "ASSERT-P5A-SUBJECT-IDENTITY PASS"}])
        self.assertEqual("PASS", result["status"])
        self.assertEqual(1, result["exact_text_quotes_checked"])

    def test_wrong_quote_fails(self) -> None:
        package = base()
        package["assertions"][0]["evidence"][0]["verbatim_quote"] = "ASSERT-P5A-SUBJECT-IDENTITY FAIL"
        result = MODULE.verify_assertions(ROOT, package, [{"source_id": "SYN", "page": 1, "text": "ASSERT-P5A-SUBJECT-IDENTITY PASS"}])
        self.assertEqual("FAIL", result["status"])
        self.assertEqual("QUOTE_NOT_EXACTLY_ONCE_ON_PAGE", result["failures"][0]["reason"])

    def test_scan_hit_mismatch_fails(self) -> None:
        package = base()
        package["assertions"][0]["corpus_scan"] = {"regex": "IDENTITY", "expected_hits": []}
        result = MODULE.verify_assertions(ROOT, package, [{"source_id": "SYN", "page": 1, "text": "ASSERT-P5A-SUBJECT-IDENTITY PASS\nIDENTITY"}])
        self.assertEqual("FAIL", result["status"])
        self.assertEqual("CORPUS_SCAN_HITS_MISMATCH", result["failures"][0]["reason"])

    def test_visual_only_supported_status_fails(self) -> None:
        package = base()
        evidence = package["assertions"][0]["evidence"][0]
        evidence["evidence_class"] = MODULE.VISUAL_CLASS
        evidence["verbatim_quote"] = None
        evidence["render"] = {"path": SOURCE, "sha256": SOURCE_HASH}
        result = MODULE.verify_assertions(ROOT, package, [])
        self.assertEqual("FAIL", result["status"])
        self.assertIn("VISUAL_ONLY_EVIDENCE_CANNOT_SUPPORT_PROMOTABLE_STATUS", {row["reason"] for row in result["failures"]})

    def test_visual_only_undetermined_still_cannot_be_marked_promotable(self) -> None:
        package = base("UNDETERMINED(IMAGE_ONLY)")
        package["assertions"][0]["safe_to_promote_to_stage10"] = True
        evidence = package["assertions"][0]["evidence"][0]
        evidence["evidence_class"] = MODULE.VISUAL_CLASS
        evidence["verbatim_quote"] = None
        evidence["render"] = {"path": SOURCE, "sha256": SOURCE_HASH}
        result = MODULE.verify_assertions(ROOT, package, [])
        self.assertEqual("FAIL", result["status"])
        self.assertIn("VISUAL_ONLY_ASSERTION_MUST_NOT_BE_PROMOTABLE", {row["reason"] for row in result["failures"]})


if __name__ == "__main__":
    unittest.main()
