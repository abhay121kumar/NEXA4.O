from __future__ import annotations

import copy
import hashlib
import importlib.util
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parent
PROJECT_ROOT = ROOT.parents[3]
SPEC = importlib.util.spec_from_file_location("stage9_preflight_v04", ROOT / "stage9_preflight.py")
assert SPEC and SPEC.loader
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)

COMPONENT = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_component.py"
TEST = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_test.py"
RUN = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_run.txt"
FAIL_RUN = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_fail_run.txt"
MIXED_RUN = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_mixed_run.txt"
NONUNIQUE = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_nonunique.txt"


def digest(relative: str) -> str:
    return hashlib.sha256((PROJECT_ROOT / relative).read_bytes()).hexdigest().upper()


class Stage9PreflightV03Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.rules = MODULE.load_json(ROOT / "P5-GRADE-RULES-v0.4.json")
        cls.fixture = MODULE.load_json(ROOT / "fixtures" / "injected-faults-v0.4.json")
        cls.grader_fixture = MODULE.load_json(ROOT / "fixtures" / "grader-injected-faults-v0.4.json")

    def test_all_four_generic_faults_turn_named_assertions_red(self) -> None:
        result = MODULE.detect_injected_faults(self.fixture)
        self.assertEqual("PASS", result["status"])
        self.assertEqual(4, result["named_red_checks"])
        self.assertNotIn("crashes", result)
        self.assertEqual(
            {"RED_FABRICATED_ASSERTION", "RED_CONTRADICTORY_PAIR", "RED_HASH_MISMATCH", "RED_SPECIFIED_NOT_IMPLEMENTED"},
            {check["reason_code"] for check in result["checks"]},
        )

    def test_positive_control_does_not_turn_red(self) -> None:
        fixture = copy.deepcopy(self.fixture)
        fixture["artifacts"] = fixture["artifacts"][:2]
        fixture["assertions"] = [{
            "assertion_id": "POSITIVE", "subject": "subject", "predicate": "state", "scope": "synthetic",
            "valid_time": "T1", "value": True, "claimed_grade": "BOUNDED_DEMONSTRATION_ONLY", "evidence_refs": ["ART-RUN"],
        }]
        fixture["expected_named_red_checks"] = []
        self.assertEqual("PASS", MODULE.detect_injected_faults(fixture)["status"])

    def test_rules_cover_exactly_all_five_claims_and_fail_closed(self) -> None:
        MODULE.validate_rules(self.rules)
        self.assertEqual("UNDETERMINED", self.rules["fail_closed_default"])
        self.assertEqual({"P5-A", "P5-B", "P5-C", "P5-D", "P5-E"}, set(self.rules["claims"]))

    def test_hash_failure_is_red_not_not_built(self) -> None:
        evidence = [self._capability("stable_visible_subject_identity", code_hash="0" * 64, include_test=False)]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_HASH_MISMATCH", result["reason_code"])

    def test_hand_typed_tokens_cannot_reach_top_grade(self) -> None:
        old_shape = [{
            "path": COMPONENT, "sha256": digest(COMPONENT), "locator": "class VisibleSubject", "kind": "participating_code",
            "tokens": self.rules["claims"]["P5-A"]["required_tokens_for_implemented"], "hash_verified": True, "replay_verified": True,
        }]
        result = MODULE.grade_claim("P5-A", old_shape, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_UNBOUND_CAPABILITY_TOKEN", result["reason_code"])

    def test_top_grade_requires_every_token_bound_to_distinct_code_named_test_and_pass_run(self) -> None:
        evidence = [self._capability(token) for token in self.rules["claims"]["P5-A"]["required_tokens_for_implemented"]]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual({"status": "GRADE", "grade": "IMPLEMENTED_AND_REPLAY_VERIFIED"}, result)

    def test_failing_run_is_red_not_top_grade(self) -> None:
        evidence = [self._capability(token, run_path=FAIL_RUN, run_locator=self._fail_locator(token))
                    for token in self.rules["claims"]["P5-A"]["required_tokens_for_implemented"]]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_RUN_OVERALL_FAILURE", result["reason_code"])

    def test_bounded_grade_rejects_failing_run(self) -> None:
        evidence = [self._capability("stable_visible_subject_identity", include_test=False, run_path=FAIL_RUN,
                                     run_locator=self._fail_locator("stable_visible_subject_identity"))]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_RUN_OVERALL_FAILURE", result["reason_code"])

    def test_bounded_grade_rejects_same_code_and_run_path(self) -> None:
        same = {"path": FAIL_RUN, "sha256": digest(FAIL_RUN), "locator": self._fail_locator("stable_visible_subject_identity")}
        evidence = [{"evidence_id": "E-SAME-BOUNDED", "kind": "capability_observation", "token": "stable_visible_subject_identity",
                     "bindings": {"code": same, "run": same}}]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_NON_DISTINCT_EVIDENCE_ROLES", result["reason_code"])

    def test_overall_failure_overrides_pass_locator_lines(self) -> None:
        evidence = [self._capability(token, run_path=MIXED_RUN) for token in self.rules["claims"]["P5-A"]["required_tokens_for_implemented"]]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_RUN_OVERALL_FAILURE", result["reason_code"])

    def test_same_file_cannot_fill_code_test_and_run_roles(self) -> None:
        same = {"path": COMPONENT, "sha256": digest(COMPONENT), "locator": "class VisibleSubject"}
        evidence = [{
            "evidence_id": "E-SAME", "kind": "capability_observation", "token": "stable_visible_subject_identity",
            "bindings": {"code": same, "test": same, "run": same},
        }]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_NON_DISTINCT_EVIDENCE_ROLES", result["reason_code"])

    def test_short_locator_is_red(self) -> None:
        evidence = [self._capability("stable_visible_subject_identity", include_test=False, code_locator="S")]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_LOCATOR_TOO_SHORT", result["reason_code"])

    def test_nonunique_locator_is_red(self) -> None:
        evidence = [{
            "evidence_id": "E-NONUNIQUE", "kind": "capability_observation", "token": "stable_visible_subject_identity",
            "bindings": {
                "code": {"path": NONUNIQUE, "sha256": digest(NONUNIQUE), "locator": "NONUNIQUE-CAPABILITY-LOCATOR"},
                "run": {"path": RUN, "sha256": digest(RUN), "locator": self._run_locator("stable_visible_subject_identity")},
            },
        }]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_LOCATOR_NOT_UNIQUE", result["reason_code"])

    def test_missing_named_test_cannot_reach_top_grade(self) -> None:
        evidence = [self._capability(token, include_test=False) for token in self.rules["claims"]["P5-A"]["required_tokens_for_implemented"]]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual({"status": "GRADE", "grade": "BOUNDED_DEMONSTRATION_ONLY"}, result)

    def test_specification_claimed_as_implemented_is_red(self) -> None:
        evidence = [{
            "evidence_id": "SPEC-1", "kind": "specification", "token": None,
            "bindings": {"specification": {"path": COMPONENT, "sha256": digest(COMPONENT), "locator": "class VisibleSubject"}},
        }]
        result = MODULE.grade_claim(
            "P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True,
            claimed_grade="IMPLEMENTED_AND_REPLAY_VERIFIED",
        )
        self.assertEqual("RED_SPECIFIED_NOT_IMPLEMENTED", result["reason_code"])

    def test_empty_inventory_grade_depends_on_computed_completeness_input(self) -> None:
        self.assertEqual(
            {"status": "GRADE", "grade": "NOT_BUILT_IN_DECLARED_SCOPE"},
            MODULE.grade_claim("P5-D", [], self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True),
        )
        self.assertEqual(
            {"status": "GRADE", "grade": "UNDETERMINED"},
            MODULE.grade_claim("P5-D", [], self.rules, artifact_root=PROJECT_ROOT, inventory_complete=False),
        )

    def test_contradiction_precedes_positive_grade(self) -> None:
        evidence = [self._capability(token) for token in self.rules["claims"]["P5-A"]["required_tokens_for_implemented"]]
        self.assertEqual(
            {"status": "GRADE", "grade": "CONTRADICTED"},
            MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True, contradicted=True),
        )

    def test_executable_preflight_exercises_all_grader_cases(self) -> None:
        result = MODULE.exercise_grader_faults(self.grader_fixture, self.rules, PROJECT_ROOT)
        self.assertEqual("PASS", result["status"])
        self.assertEqual(result["cases"], result["matched"])
        observed_reasons = {check["observed"].get("reason_code") for check in result["checks"]}
        for required in {
            "RED_HASH_MISMATCH", "RED_UNBOUND_CAPABILITY_TOKEN", "RED_SPECIFIED_NOT_IMPLEMENTED",
            "RED_RUN_OVERALL_FAILURE", "RED_NON_DISTINCT_EVIDENCE_ROLES", "RED_LOCATOR_TOO_SHORT", "RED_LOCATOR_NOT_UNIQUE",
            "RED_RUN_LOCATED_OUTCOME_FAILED", "RED_RUN_LOCATED_OUTCOME_MISSING", "RED_HOLD_NOT_ACCEPTABLE_FOR_TOKEN",
        }:
            self.assertIn(required, observed_reasons)
        awarded = {check["observed"].get("grade") for check in result["checks"]}
        self.assertIn("IMPLEMENTED_AND_REPLAY_VERIFIED", awarded)
        self.assertIn("BOUNDED_DEMONSTRATION_ONLY", awarded)

    def _structured(self, evidence_id: str, token: str, run_relative: str, run_locator: str) -> dict:
        component = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_component.py"
        return {
            "evidence_id": evidence_id, "kind": "capability_observation", "token": token,
            "bindings": {
                "code": {"path": component, "sha256": MODULE.hashlib.sha256((PROJECT_ROOT / component).read_bytes()).hexdigest().upper(), "locator": "class VisibleSubject"},
                "run": {"path": run_relative, "sha256": MODULE.hashlib.sha256((PROJECT_ROOT / run_relative).read_bytes()).hexdigest().upper(), "locator": run_locator},
            },
        }

    def test_json_run_with_failed_located_item_is_red_even_when_the_suite_passed(self) -> None:
        evidence = [self._structured(
            "E-JSON-FAILED", "stable_visible_subject_identity",
            "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_json_failed_item_run.json",
            '"check": "SYNTHETIC-P5A-SUBJECT-IDENTITY-CHECK"',
        )]
        self.assertEqual(
            {"status": "RED", "reason_code": "RED_RUN_LOCATED_OUTCOME_FAILED", "detail": "the located JSON outcome records a failure"},
            MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True),
        )

    def test_json_run_located_item_without_its_own_outcome_is_red(self) -> None:
        evidence = [self._structured(
            "E-JSON-SILENT", "stable_visible_subject_identity",
            "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_json_silent_item_run.json",
            '"name": "SYNTHETIC-P5A-SUBJECT-IDENTITY-SUMMARY"',
        )]
        result = MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True)
        self.assertEqual("RED_RUN_LOCATED_OUTCOME_MISSING", result["reason_code"])

    def test_json_run_with_passing_located_item_is_graded(self) -> None:
        evidence = [self._structured(
            "E-JSON-PASS", "stable_visible_subject_identity",
            "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_json_run.json",
            '"check": "SYNTHETIC-P5A-SUBJECT-IDENTITY-CHECK"',
        )]
        self.assertEqual(
            {"status": "GRADE", "grade": "BOUNDED_DEMONSTRATION_ONLY"},
            MODULE.grade_claim("P5-A", evidence, self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True),
        )

    def test_hold_outcome_is_rejected_unless_the_token_declares_it(self) -> None:
        hold_run = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_judgments_hold.jsonl"
        locator = '"case_id":"SYNTHETIC-JUDGMENT-HOLD-ROW"'
        rejected = MODULE.grade_claim(
            "P5-A", [self._structured("E-HOLD-A", "stable_visible_subject_identity", hold_run, locator)],
            self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True,
        )
        self.assertEqual("RED_HOLD_NOT_ACCEPTABLE_FOR_TOKEN", rejected["reason_code"])
        accepted = MODULE.grade_claim(
            "P5-B", [self._structured("E-HOLD-B", "traceable_answer_or_hold", hold_run, locator)],
            self.rules, artifact_root=PROJECT_ROOT, inventory_complete=True,
        )
        self.assertEqual({"status": "GRADE", "grade": "BOUNDED_DEMONSTRATION_ONLY"}, accepted)

    def test_declared_hold_tokens_must_be_required_tokens(self) -> None:
        import copy
        broken = copy.deepcopy(self.rules)
        broken["claims"]["P5-A"]["tokens_accepting_bounded_hold"] = ["not_a_required_token"]
        with self.assertRaises(MODULE.PreflightError):
            MODULE.validate_rules(broken)

    @staticmethod
    def _test_locator(token: str) -> str:
        names = {
            "stable_visible_subject_identity": "test_stable_visible_subject_identity",
            "user_controlled_viewpoint": "test_user_controlled_viewpoint",
            "multiple_orientation_replay": "test_multiple_orientation_replay",
        }
        assertions = {
            "stable_visible_subject_identity": "ASSERT-P5A-SUBJECT-IDENTITY PASS",
            "user_controlled_viewpoint": "ASSERT-P5A-VIEWPOINT-CONTROL PASS",
            "multiple_orientation_replay": "ASSERT-P5A-MULTIPLE-ORIENTATIONS PASS",
        }
        body = {
            "stable_visible_subject_identity": '        subject = VisibleSubject("subject-1")\n        self.assertEqual("subject-1", subject.subject_id)\n',
            "user_controlled_viewpoint": '        subject = VisibleSubject("subject-1")\n        self.assertEqual("subject-1:side", subject.set_viewpoint("side"))\n',
            "multiple_orientation_replay": '        subject = VisibleSubject("subject-1")\n        self.assertEqual(\n            ["subject-1:front", "subject-1:side", "subject-1:rear"],\n            replay_orientations(subject),\n        )\n',
        }[token]
        return f"def {names[token]}(self) -> None:\n{body}        print(\"{assertions[token]}\")"

    @staticmethod
    def _run_locator(token: str) -> str:
        return {
            "stable_visible_subject_identity": "ASSERT-P5A-SUBJECT-IDENTITY PASS",
            "user_controlled_viewpoint": "ASSERT-P5A-VIEWPOINT-CONTROL PASS",
            "multiple_orientation_replay": "ASSERT-P5A-MULTIPLE-ORIENTATIONS PASS",
        }[token]

    @staticmethod
    def _fail_locator(token: str) -> str:
        return {
            "stable_visible_subject_identity": "ASSERT-P5A-SUBJECT-IDENTITY FAIL",
            "user_controlled_viewpoint": "ASSERT-P5A-VIEWPOINT-CONTROL FAIL",
            "multiple_orientation_replay": "ASSERT-P5A-MULTIPLE-ORIENTATIONS FAIL",
        }[token]

    @classmethod
    def _capability(
        cls, token: str, *, code_hash: str | None = None, include_test: bool = True,
        code_locator: str | None = None, run_path: str = RUN, run_locator: str | None = None,
    ) -> dict[str, object]:
        code_locators = {
            "stable_visible_subject_identity": "class VisibleSubject",
            "user_controlled_viewpoint": "def set_viewpoint",
            "multiple_orientation_replay": "def replay_orientations",
        }
        bindings = {
            "code": {"path": COMPONENT, "sha256": code_hash or digest(COMPONENT), "locator": code_locator or code_locators[token]},
            "run": {"path": run_path, "sha256": digest(run_path), "locator": run_locator or cls._run_locator(token)},
        }
        if include_test:
            bindings["test"] = {"path": TEST, "sha256": digest(TEST), "locator": cls._test_locator(token)}
        return {"evidence_id": f"E-{token}", "kind": "capability_observation", "token": token, "bindings": bindings}


if __name__ == "__main__":
    unittest.main()
