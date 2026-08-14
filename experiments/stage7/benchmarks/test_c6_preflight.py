from __future__ import annotations

import copy
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


HERE = Path(__file__).resolve().parent
STAGE5 = HERE.parents[1] / "stage5"
SPEC = importlib.util.spec_from_file_location("c6_preflight", HERE / "c6_preflight.py")
c6 = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
sys.modules[SPEC.name] = c6
SPEC.loader.exec_module(c6)


def read(name):
    return json.loads((HERE / name).read_text(encoding="utf-8"))


def fixture(name):
    return read(f"fixtures/{name}")


class C6PreflightTests(unittest.TestCase):
    def setUp(self):
        self.registry = read("applicability-v0.1.json")

    def test_registry_covers_all_twenty_and_keeps_everything_not_run(self):
        report = c6.validate_registry(self.registry)
        self.assertEqual(20, report["question_count"])
        self.assertEqual(9, report["mandatory_q8_count"])
        self.assertEqual("NOT_RUN", report["run_state"])
        self.assertFalse(report["c6_pass"])

    def test_registry_ids_and_mandatory_q8_match_stage5_v02_list(self):
        sys.path.insert(0, str(STAGE5))
        try:
            import s5_benchmarks
        finally:
            sys.path.pop(0)
        stage5_ids = {question.id for question in s5_benchmarks.QUESTIONS}
        stage5_q8 = {question.id for question in s5_benchmarks.QUESTIONS if question.mandatory_q8}
        self.assertEqual(stage5_ids, c6.EXPECTED_QUESTIONS)
        self.assertEqual(stage5_q8, c6.MANDATORY_Q8)

    def test_registry_rejects_missing_mandatory_q8_and_threshold(self):
        missing = copy.deepcopy(self.registry)
        missing["questions"] = [q for q in missing["questions"] if q["question_id"] != "Q-FANOUT"]
        with self.assertRaisesRegex(c6.PreflightError, "missing benchmark questions: Q-FANOUT"):
            c6.validate_registry(missing)
        no_threshold = copy.deepcopy(self.registry)
        no_threshold["questions"][1].pop("threshold")
        with self.assertRaisesRegex(c6.PreflightError, "threshold:Q-FANOUT must be an object"):
            c6.validate_registry(no_threshold)

    def test_registry_rejects_invalid_na_without_reason_and_evidence(self):
        candidate = copy.deepcopy(self.registry)
        question = candidate["questions"][9]
        question["disposition"] = "not_applicable"
        question["reason"] = ""
        question["evidence_refs"] = []
        with self.assertRaisesRegex(c6.PreflightError, "missing reason"):
            c6.validate_registry(candidate)

    def test_registry_rejects_post_result_fields_and_pass_claim(self):
        candidate = copy.deepcopy(self.registry)
        candidate["questions"][0]["verdict"] = "PASS"
        with self.assertRaisesRegex(c6.PreflightError, "post-result fields"):
            c6.validate_registry(candidate)
        candidate = copy.deepcopy(self.registry)
        candidate["questions"][0]["run_state"] = "PASS"
        with self.assertRaisesRegex(c6.PreflightError, "must remain NOT_RUN"):
            c6.validate_registry(candidate)
        candidate = copy.deepcopy(self.registry)
        candidate["questions"][0]["threshold"]["observed"] = 1
        with self.assertRaisesRegex(c6.PreflightError, "post-result threshold fields"):
            c6.validate_registry(candidate)

    def test_generic_threshold_positive_and_crossing_negatives(self):
        self.assertTrue(c6.evaluate_document(fixture("benchmark-positive.json"))["pass"])
        self.assertFalse(c6.evaluate_document(fixture("benchmark-negative-threshold.json"))["pass"])
        self.assertFalse(c6.evaluate_document(fixture("benchmark-negative-zero-tolerance.json"))["pass"])

    def test_exchange_positive_admits_pdf_cfb_and_preserves_markers(self):
        report = c6.evaluate_document(fixture("exchange-positive.json"))
        self.assertTrue(report["pass"])
        self.assertEqual(2, len(report["explicit_markers"]))

    def test_exchange_detects_roundtrip_field_loss_and_audit_failures(self):
        fixture("exchange-negative.json")
        candidate = fixture("exchange-positive.json")
        candidate["attachments"][0]["exported_base64"] = "YXVkaXQtcHVibGlj"
        candidate["normalized_exports"][0]["records"][0].pop("lossy")
        candidate["audit_packet"]["references"][0]["expected_sha256"] = "0" * 64
        report = c6.evaluate_document(candidate)
        self.assertFalse(report["pass"])
        self.assertTrue(any(item.startswith("ROUND_TRIP_BYTES") for item in report["failures"]))
        self.assertTrue(any(item.startswith("NORMALIZED_FIELD_DROP") for item in report["failures"]))
        self.assertTrue(any(item.startswith("AUDIT_REFERENCE_HASH") for item in report["failures"]))

    def test_exchange_rejects_silent_feature_marker_omission(self):
        candidate = fixture("exchange-positive.json")
        candidate["attachments"][1].pop("unsupported_features")
        with self.assertRaisesRegex(c6.PreflightError, "explicit unsupported_features"):
            c6.evaluate_document(candidate)

    def test_exchange_detects_wrong_attachment_signature_and_marker_type(self):
        candidate = fixture("exchange-positive.json")
        candidate["attachments"][0]["admitted_base64"] = "YXVkaXQtcHVibGlj"
        candidate["attachments"][0]["exported_base64"] = "YXVkaXQtcHVibGlj"
        candidate["attachments"][0]["declared_bytes"] = 12
        candidate["attachments"][0]["declared_sha256"] = "6CEA4B49BEA827877D77CA1B3A60113B6F7E54892F73CC7D974CF26510D393F0"
        candidate["normalized_exports"][0]["records"][0]["lossy"] = "silent"
        report = c6.evaluate_document(candidate)
        self.assertIn("PDF_SIGNATURE:ATT-PDF", report["failures"])
        self.assertIn("NORMALIZED_MARKER_TYPE:NORM-JSON:0", report["failures"])

    def test_two_layer_reproducibility_positive_and_negative_cases(self):
        positive = c6.evaluate_document(fixture("reproducibility-positive.json"))
        semantic = c6.evaluate_document(fixture("reproducibility-negative-semantic.json"))
        governed = c6.evaluate_document(fixture("reproducibility-negative-governed.json"))
        self.assertTrue(positive["pass"])
        self.assertEqual(["INTERPRETATION_SEMANTIC_DIVERGENCE"], semantic["failures"])
        self.assertEqual(["GOVERNED_BYTE_DIVERGENCE"], governed["failures"])

    def test_cli_is_deterministic_with_nonzero_fail_and_invalid_exits(self):
        cli = HERE / "c6_cli.py"
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "input.json"
            path.write_text(json.dumps(fixture("reproducibility-positive.json")), encoding="utf-8")
            first = subprocess.run([sys.executable, "-B", str(cli), str(path)], capture_output=True, text=True)
            second = subprocess.run([sys.executable, "-B", str(cli), str(path)], capture_output=True, text=True)
            self.assertEqual(0, first.returncode)
            self.assertEqual(first.stdout, second.stdout)
            path.write_text(json.dumps(fixture("reproducibility-negative-governed.json")), encoding="utf-8")
            failed = subprocess.run([sys.executable, "-B", str(cli), str(path)], capture_output=True, text=True)
            self.assertEqual(2, failed.returncode)
            path.write_text("{", encoding="utf-8")
            invalid = subprocess.run([sys.executable, "-B", str(cli), str(path)], capture_output=True, text=True)
            self.assertEqual(3, invalid.returncode)


if __name__ == "__main__":
    unittest.main()
