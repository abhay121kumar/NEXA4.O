"""Detection-power tests for the Run 2 verification engine.

Each named fault must turn red for the intended reason, and the positive control must
stay green, so a passing run is evidence rather than decoration.
"""

from __future__ import annotations

import copy
import importlib.util
import json
import unittest
from pathlib import Path


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SPEC = importlib.util.spec_from_file_location("run2_assess_v10", HERE / "run2_assess_v10.py")
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MODULE)

CUSTODY = MODULE.load_json(ROOT / "evidence/stage-9/recorded-reality-run-2/source-custody/RUN2-CUSTODY-MANIFEST-v1.0.json")
REAL_QUOTE_S01 = "Power Plant: One Pratt & Whitney \nF135-PW-100 turbofan engine"
REAL_QUOTE_S02 = "the F135 engine is the heartbeat of the F-35."


def assertion(**overrides) -> dict:
    base = {
        "assertion_id": "T-001", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "test", "predicate": "test",
        "evidence": [{"source_id": "R2-S01", "page": 2, "verbatim_quote": REAL_QUOTE_S01}],
    }
    base.update(overrides)
    return base


class Run2EngineTests(unittest.TestCase):
    def check(self, rows, custody=None):
        return MODULE.verify_assertions(ROOT, custody or CUSTODY, {"assertions": rows})

    def test_positive_control_pdf_and_html(self) -> None:
        rows = [
            assertion(),
            assertion(assertion_id="T-002",
                      evidence=[{"source_id": "R2-S02", "verbatim_quote": REAL_QUOTE_S02}]),
        ]
        result = self.check(rows)
        self.assertEqual("PASS", result["status"], result["failures"])
        self.assertEqual(2, result["quote_checks"])

    def test_fabricated_quote_is_red(self) -> None:
        rows = [assertion(evidence=[{"source_id": "R2-S01", "page": 2,
                                     "verbatim_quote": "THE ENGINE IS FULLY EXPORTABLE WITHOUT RESTRICTION"}])]
        result = self.check(rows)
        self.assertEqual("FAIL", result["status"])
        self.assertEqual("QUOTE_NOT_EXACTLY_ONCE_ON_FRESH_PAGE", result["failures"][0]["reason"])

    def test_wrong_page_is_red(self) -> None:
        rows = [assertion(evidence=[{"source_id": "R2-S01", "page": 1, "verbatim_quote": REAL_QUOTE_S01}])]
        self.assertEqual("FAIL", self.check(rows)["status"])

    def test_tampered_custody_hash_is_red(self) -> None:
        custody = copy.deepcopy(CUSTODY)
        custody["sources"][0]["sha256"] = "0" * 64
        result = self.check([assertion()], custody)
        self.assertEqual("FAIL", result["status"])
        self.assertEqual("SOURCE_IDENTITY_MISMATCH", result["failures"][0]["reason"])

    def test_ungrounded_assertion_is_red(self) -> None:
        result = self.check([assertion(evidence=[], corpus_scans=[])])
        self.assertEqual("FAIL", result["status"])
        self.assertIn("UNGROUNDED_ASSERTION", {f["reason"] for f in result["failures"]})

    def test_invalid_status_is_red(self) -> None:
        result = self.check([assertion(status="NOT_LAWFULLY_AVAILABLE_MAYBE")])
        self.assertEqual("FAIL", result["status"])
        self.assertIn("INVALID_STATUS", {f["reason"] for f in result["failures"]})

    def test_scan_count_mismatch_is_red(self) -> None:
        rows = [assertion(evidence=[], corpus_scans=[{
            "regex": r"(?i)F135", "measured_hits": [
                {"source_id": "R2-S01", "hits": 999},
                {"source_id": "R2-S02", "hits": 999},
                {"source_id": "R2-S03", "hits": 999}]}])]
        result = self.check(rows)
        self.assertEqual("FAIL", result["status"])
        self.assertIn("SCAN_HITS_MISMATCH", {f["reason"] for f in result["failures"]})

    def test_forbidden_conclusion_field_is_red(self) -> None:
        result = self.check([assertion(feasibility_conclusion="it can be built")])
        self.assertEqual("FAIL", result["status"])
        self.assertIn("FORBIDDEN_CONCLUSION_FIELD", {f["reason"] for f in result["failures"]})

    def test_corpus_composition_mismatch_is_red(self) -> None:
        rows = [assertion(evidence=[], grounded_in_corpus_composition=True,
                          corpus_composition={"source_count": 99, "content_types": ["model/step"]})]
        result = self.check(rows)
        self.assertEqual("FAIL", result["status"])
        self.assertIn("CORPUS_COMPOSITION_MISMATCH", {f["reason"] for f in result["failures"]})


if __name__ == "__main__":
    unittest.main()
