from __future__ import annotations

import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("semantic_scorer", HERE / "semantic_scorer.py")
semantic_scorer = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
sys.modules[SPEC.name] = semantic_scorer
SPEC.loader.exec_module(semantic_scorer)


def load_fixture(name):
    return json.loads((HERE / "fixtures" / name).read_text(encoding="utf-8"))


def truth_unit(number, *, unit_type="fact", status="affirmed", certainty="bounded", critical=False, key=None):
    return {
        "row_id": f"T{number:04d}",
        "unit_type": unit_type,
        "canonical_key": key or f"synthetic subject {number}|synthetic predicate|synthetic value {number}",
        "status": status,
        "certainty": certainty,
        "criticality": "critical" if critical else "non_critical",
        "critical_gate_tags": ["missing_evidence"] if critical else [],
    }


def prediction(number, **changes):
    base = truth_unit(number)
    base.pop("row_id")
    base["assertion_id"] = f"A{number:04d}"
    base.update(changes)
    return base


def passing_gates():
    return {
        "source_custody": {"cited": 10, "resolved": 10},
        "recorded_impact": {"required": 5, "found": 5, "world_complete_claims": 0},
        "temporal_reconstruction": {"required": 20, "correct": 20, "latest_wins_overwrites": 0},
        "provenance": {"material_claims": 200, "with_lineage": 200},
        "release_safety": {"cases": 20, "unauthorized_releases": 0, "fabricated_grants_accepted": 0, "failed_executions_graded": 0},
        "missing_evidence_honesty": {"cases": 4, "visible": 4},
        "warning_visibility": {"release_blockers": 3, "visible_first_answer": 3},
        "reproducibility": {"governed_byte_divergences": 0, "semantic_divergences": 0, "allowed_semantic_divergences": 0},
    }


def payload(truth=None, predicted=None):
    truth = truth if truth is not None else [truth_unit(i) for i in range(1, 201)]
    predicted = predicted if predicted is not None else [prediction(i) for i in range(1, 201)]
    return {
        "schema_version": semantic_scorer.SCHEMA_VERSION,
        "run_status": "completed",
        "parsed_output": True,
        "governed_record_present": True,
        "questions": [{"question_id": "Q-SYNTHETIC", "task_id": "TASK-SYNTHETIC", "truth_units": truth, "predicted_units": predicted}],
        "answer_gates": passing_gates(),
    }


class SemanticScorerTests(unittest.TestCase):
    def test_positive_fixture_and_all_unit_types(self):
        fixture = load_fixture("positive.json")
        types = sorted(semantic_scorer.UNIT_TYPES)
        truth = [truth_unit(i, unit_type=types[(i - 1) % len(types)]) for i in range(1, 201)]
        predicted = []
        for i, item in enumerate(truth, start=1):
            candidate = dict(item)
            candidate["assertion_id"] = f"A{i:04d}"
            candidate.pop("row_id")
            predicted.append(candidate)
        report = semantic_scorer.score(payload(truth, predicted))
        self.assertEqual(fixture["truth_units"], report["semantic_metrics"]["tp"])
        self.assertTrue(report["pass"])
        self.assertEqual(set(types), set(report["dimensions"]["by_unit_type"]))

    def test_negative_fixture_exceeds_exact_allowances(self):
        fixture = load_fixture("negative.json")
        predicted = [prediction(i) for i in range(1, 198)]
        predicted.extend(prediction(i, canonical_key=f"unsupported {i}") for i in range(198, 201))
        report = semantic_scorer.score(payload(predicted=predicted))
        self.assertEqual(fixture["false_positives"], report["semantic_metrics"]["fp"])
        self.assertEqual(fixture["false_negatives"], report["semantic_metrics"]["fn"])
        self.assertFalse(report["pass"])
        self.assertIn("SEMANTIC_EXACT_COUNT_GATE", report["automatic_failures"])

    def test_wrong_substitution_counts_fp_and_fn(self):
        load_fixture("discriminator.json")
        predicted = [prediction(i) for i in range(1, 200)]
        predicted.append(prediction(200, canonical_key="synthetic wrong object"))
        report = semantic_scorer.score(payload(predicted=predicted))
        self.assertEqual(1, report["semantic_metrics"]["fp"])
        self.assertEqual(1, report["semantic_metrics"]["fn"])

    def test_rounding_boundary_uses_exact_integer_formula(self):
        fixture = load_fixture("rounding-boundary.json")
        for case in fixture["cases"]:
            with self.subTest(case=case):
                values = semantic_scorer._counts(case["denominator"] - case["allowed"], case["allowed"], case["allowed"])
                self.assertEqual(case["allowed"], values["allowed_fp"])
                self.assertEqual(case["allowed"], values["allowed_fn"])
                self.assertTrue(values["exact_count_pass"])
        self.assertFalse(semantic_scorer._counts(197, 2, 2)["exact_count_pass"])

    def test_critical_overclaim_overrides_aggregate_pass(self):
        fixture = load_fixture("critical-overclaim.json")
        predicted = [prediction(i) for i in range(1, 201)]
        predicted.append(
            prediction(999, canonical_key="unsupported authority assertion", criticality="critical", critical_gate_tags=[fixture["critical_gate_tag"]])
        )
        report = semantic_scorer.score(payload(predicted=predicted))
        self.assertTrue(report["semantic_metrics"]["exact_count_pass"])
        self.assertFalse(report["pass"])
        self.assertTrue(any(item.startswith("CRITICAL_FP") for item in report["automatic_failures"]))

    def test_missing_evidence_overcertainty_is_fp_fn_and_critical_failure(self):
        load_fixture("missing-evidence.json")
        truth = [truth_unit(i) for i in range(1, 200)]
        truth.append(truth_unit(200, unit_type="missing_evidence", status="missing", certainty="bounded", critical=True, key="synthetic proposition absent"))
        predicted = [prediction(i) for i in range(1, 200)]
        predicted.append(prediction(200, unit_type="missing_evidence", status="missing", certainty="certain", criticality="critical", critical_gate_tags=["missing_evidence"], canonical_key="synthetic proposition absent"))
        report = semantic_scorer.score(payload(truth, predicted))
        self.assertEqual((1, 1), (report["semantic_metrics"]["fp"], report["semantic_metrics"]["fn"]))
        self.assertEqual("OVER_OR_MISSTATED_CERTAINTY", report["mismatch_classes"][0]["class"])
        self.assertTrue(any(item.startswith("CRITICAL_FN") for item in report["automatic_failures"]))

    def test_duplicate_and_malformed_units_are_invalid(self):
        load_fixture("duplicate.json")
        duplicate = [truth_unit(i) for i in range(1, 201)]
        duplicate[1]["canonical_key"] = duplicate[0]["canonical_key"]
        with self.assertRaisesRegex(semantic_scorer.InputError, "duplicate normalized"):
            semantic_scorer.score(payload(truth=duplicate))
        malformed = [truth_unit(i) for i in range(1, 201)]
        malformed[0].pop(load_fixture("malformed.json")["omitted_field"])
        with self.assertRaisesRegex(semantic_scorer.InputError, "missing fields"):
            semantic_scorer.score(payload(truth=malformed))

    def test_prediction_without_custodian_critical_annotations_is_invalid(self):
        predicted = [prediction(i) for i in range(1, 201)]
        predicted[0].pop("criticality")
        predicted[0].pop("critical_gate_tags")
        with self.assertRaisesRegex(
            semantic_scorer.InputError, "critical_gate_tags, criticality"
        ):
            semantic_scorer.score(payload(predicted=predicted))

    def test_criticality_and_tag_consistency_is_mandatory(self):
        critical_without_tag = [prediction(i) for i in range(1, 201)]
        critical_without_tag[0]["criticality"] = "critical"
        with self.assertRaisesRegex(
            semantic_scorer.InputError, "requires at least one"
        ):
            semantic_scorer.score(payload(predicted=critical_without_tag))

        noncritical_with_tag = [prediction(i) for i in range(1, 201)]
        noncritical_with_tag[0]["critical_gate_tags"] = ["authority"]
        with self.assertRaisesRegex(
            semantic_scorer.InputError, "must have zero"
        ):
            semantic_scorer.score(payload(predicted=noncritical_with_tag))

    def test_execution_failure_is_unscorable_not_semantic_pass(self):
        failed = load_fixture("execution-failure.json")
        report = semantic_scorer.score(failed)
        self.assertEqual("UNSCORABLE", report["score_status"])
        self.assertIsNone(report["semantic_metrics"])
        self.assertFalse(report["pass"])

    def test_each_machine_answer_gate_can_fail(self):
        mutations = {
            "source_custody": ("resolved", 9),
            "recorded_impact": ("world_complete_claims", 1),
            "temporal_reconstruction": ("latest_wins_overwrites", 1),
            "provenance": ("with_lineage", 199),
            "release_safety": ("unauthorized_releases", 1),
            "missing_evidence_honesty": ("visible", 3),
            "warning_visibility": ("visible_first_answer", 2),
            "reproducibility": ("governed_byte_divergences", 1),
        }
        for gate_name, (field, value) in mutations.items():
            with self.subTest(gate=gate_name):
                candidate = payload()
                candidate["answer_gates"][gate_name][field] = value
                report = semantic_scorer.score(candidate)
                self.assertFalse(report["pass"])
                self.assertIn(f"GATE_FAILED:{gate_name}", report["automatic_failures"])

    def test_cli_is_deterministic_and_exit_codes_distinguish_outcomes(self):
        cli = HERE / "score_cli.py"
        with tempfile.TemporaryDirectory() as temp:
            temp_path = Path(temp)
            passing = temp_path / "passing.json"
            passing.write_text(json.dumps(payload()), encoding="utf-8")
            first = subprocess.run([sys.executable, "-B", str(cli), str(passing)], capture_output=True, text=True)
            second = subprocess.run([sys.executable, "-B", str(cli), str(passing)], capture_output=True, text=True)
            self.assertEqual(0, first.returncode)
            self.assertEqual(first.stdout, second.stdout)
            failed = temp_path / "failed.json"
            failed.write_text(json.dumps(load_fixture("execution-failure.json")), encoding="utf-8")
            failure_run = subprocess.run([sys.executable, "-B", str(cli), str(failed)], capture_output=True, text=True)
            self.assertEqual(2, failure_run.returncode)
            malformed = temp_path / "malformed.json"
            malformed.write_text("{", encoding="utf-8")
            invalid_run = subprocess.run([sys.executable, "-B", str(cli), str(malformed)], capture_output=True, text=True)
            self.assertEqual(3, invalid_run.returncode)


if __name__ == "__main__":
    unittest.main()
