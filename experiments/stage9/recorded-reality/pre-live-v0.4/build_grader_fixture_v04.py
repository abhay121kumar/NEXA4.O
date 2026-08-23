from __future__ import annotations

import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parent
PROJECT_ROOT = ROOT.parents[3]
OUT = ROOT / "fixtures/grader-injected-faults-v0.4.json"
BASE = "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader"
COMPONENT = f"{BASE}/synthetic_component.py"
TEST = f"{BASE}/synthetic_test.py"
RUN = f"{BASE}/synthetic_run.txt"
FAIL_RUN = f"{BASE}/synthetic_fail_run.txt"
MIXED_RUN = f"{BASE}/synthetic_mixed_run.txt"
NONUNIQUE = f"{BASE}/synthetic_nonunique.txt"
JSON_RUN = f"{BASE}/synthetic_json_run.json"
JSON_FAILED_ITEM_RUN = f"{BASE}/synthetic_json_failed_item_run.json"
JSON_SILENT_ITEM_RUN = f"{BASE}/synthetic_json_silent_item_run.json"
JSONL_PASS_RUN = f"{BASE}/synthetic_judgments_pass.jsonl"
JSONL_HOLD_RUN = f"{BASE}/synthetic_judgments_hold.jsonl"

JSON_ITEM_LOCATOR = '"check": "SYNTHETIC-P5A-SUBJECT-IDENTITY-CHECK"'
JSON_SILENT_LOCATOR = '"name": "SYNTHETIC-P5A-SUBJECT-IDENTITY-SUMMARY"'
JSONL_PASS_LOCATOR = '"case_id":"SYNTHETIC-JUDGMENT-PASS-ROW"'
JSONL_HOLD_LOCATOR = '"case_id":"SYNTHETIC-JUDGMENT-HOLD-ROW"'


def digest(path: str) -> str:
    return hashlib.sha256((PROJECT_ROOT / path).read_bytes()).hexdigest().upper()


def bound(path: str, locator: str, *, sha256: str | None = None) -> dict[str, str]:
    return {"path": path, "sha256": sha256 or digest(path), "locator": locator}


def test_locator(token: str) -> str:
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


def run_locator(token: str, outcome: str = "PASS") -> str:
    stems = {
        "stable_visible_subject_identity": "ASSERT-P5A-SUBJECT-IDENTITY",
        "user_controlled_viewpoint": "ASSERT-P5A-VIEWPOINT-CONTROL",
        "multiple_orientation_replay": "ASSERT-P5A-MULTIPLE-ORIENTATIONS",
    }
    return f"{stems[token]} {outcome}"


CODE_LOCATORS = {
    "stable_visible_subject_identity": "class VisibleSubject",
    "user_controlled_viewpoint": "def set_viewpoint",
    "multiple_orientation_replay": "def replay_orientations",
}


def capability(token: str, *, run: str = RUN, outcome: str = "PASS", include_test: bool = True) -> dict[str, object]:
    bindings = {
        "code": bound(COMPONENT, CODE_LOCATORS[token]),
        "run": bound(run, run_locator(token, outcome)),
    }
    if include_test:
        bindings["test"] = bound(TEST, test_locator(token))
    return {"evidence_id": f"E-{token}", "kind": "capability_observation", "token": token, "bindings": bindings}


def structured(evidence_id: str, token: str, code_locator: str, run: str, run_locator_text: str) -> dict[str, object]:
    return {
        "evidence_id": evidence_id,
        "kind": "capability_observation",
        "token": token,
        "bindings": {"code": bound(COMPONENT, code_locator), "run": bound(run, run_locator_text)},
    }


tokens = ("stable_visible_subject_identity", "user_controlled_viewpoint", "multiple_orientation_replay")
same = bound(COMPONENT, "class VisibleSubject")
fixture = {
    "schema_version": "stage9-grader-injected-faults-v0.4",
    "meaning": (
        "Each case is an injected fault or a positive control. A red case proves the grader is wired to "
        "the observed artifact; the positive controls prove it can still award a grade, so a clean sweep "
        "is not produced by a checker that refuses everything."
    ),
    "cases": [
        {
            "case_id": "G-HASH-MISMATCH-NOT-ABSENCE", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [{
                "evidence_id": "E-BAD-HASH", "kind": "capability_observation", "token": "stable_visible_subject_identity",
                "bindings": {"code": bound(COMPONENT, "class VisibleSubject", sha256="0" * 64),
                             "run": bound(RUN, run_locator("stable_visible_subject_identity"))},
            }],
            "expected": {"status": "RED", "reason_code": "RED_HASH_MISMATCH"},
        },
        {
            "case_id": "G-FREE-TOKENS-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [{"path": "synthetic/by-hand", "sha256": digest(COMPONENT), "locator": "typed by producer",
                          "kind": "participating_code", "tokens": list(tokens), "hash_verified": True, "replay_verified": True}],
            "claimed_grade": "IMPLEMENTED_AND_REPLAY_VERIFIED",
            "expected": {"status": "RED", "reason_code": "RED_UNBOUND_CAPABILITY_TOKEN"},
        },
        {
            "case_id": "G-SPECIFICATION-CANNOT-BECOME-IMPLEMENTATION", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [{"evidence_id": "E-SPEC", "kind": "specification", "token": None,
                          "bindings": {"specification": bound(COMPONENT, "class VisibleSubject")}}],
            "claimed_grade": "IMPLEMENTED_AND_REPLAY_VERIFIED",
            "expected": {"status": "RED", "reason_code": "RED_SPECIFIED_NOT_IMPLEMENTED"},
        },
        {
            "case_id": "G-BOUND-WITHOUT-NAMED-TEST", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [capability("stable_visible_subject_identity", include_test=False)],
            "expected": {"status": "GRADE", "grade": "BOUNDED_DEMONSTRATION_ONLY"},
        },
        {
            "case_id": "G-FAILING-RUN-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [capability(token, run=FAIL_RUN, outcome="FAIL") for token in tokens],
            "expected": {"status": "RED", "reason_code": "RED_RUN_OVERALL_FAILURE"},
        },
        {
            "case_id": "G-NON-DISTINCT-ROLES-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [{"evidence_id": "E-SAME", "kind": "capability_observation", "token": "stable_visible_subject_identity",
                          "bindings": {"code": same, "test": same, "run": same}}],
            "expected": {"status": "RED", "reason_code": "RED_NON_DISTINCT_EVIDENCE_ROLES"},
        },
        {
            "case_id": "G-BOUNDED-FAILING-RUN-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [capability("stable_visible_subject_identity", run=FAIL_RUN, outcome="FAIL", include_test=False)],
            "expected": {"status": "RED", "reason_code": "RED_RUN_OVERALL_FAILURE"},
        },
        {
            "case_id": "G-BOUNDED-SAME-CODE-RUN-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [{"evidence_id": "E-BOUNDED-SAME", "kind": "capability_observation", "token": "stable_visible_subject_identity",
                          "bindings": {"code": bound(FAIL_RUN, run_locator("stable_visible_subject_identity", "FAIL")),
                                       "run": bound(FAIL_RUN, run_locator("stable_visible_subject_identity", "FAIL"))}}],
            "expected": {"status": "RED", "reason_code": "RED_NON_DISTINCT_EVIDENCE_ROLES"},
        },
        {
            "case_id": "G-OVERALL-FAIL-OVERRIDES-PASS-LOCATORS", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [capability(token, run=MIXED_RUN) for token in tokens],
            "expected": {"status": "RED", "reason_code": "RED_RUN_OVERALL_FAILURE"},
        },
        {
            "case_id": "G-SHORT-LOCATOR-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [{"evidence_id": "E-SHORT", "kind": "capability_observation", "token": "stable_visible_subject_identity",
                          "bindings": {"code": bound(COMPONENT, "S"), "run": bound(RUN, run_locator("stable_visible_subject_identity"))}}],
            "expected": {"status": "RED", "reason_code": "RED_LOCATOR_TOO_SHORT"},
        },
        {
            "case_id": "G-NONUNIQUE-LOCATOR-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [{"evidence_id": "E-NONUNIQUE", "kind": "capability_observation", "token": "stable_visible_subject_identity",
                          "bindings": {"code": bound(NONUNIQUE, "NONUNIQUE-CAPABILITY-LOCATOR"),
                                       "run": bound(RUN, run_locator("stable_visible_subject_identity"))}}],
            "expected": {"status": "RED", "reason_code": "RED_LOCATOR_NOT_UNIQUE"},
        },
        {
            "case_id": "G-JSON-LOCATED-ITEM-FAILED-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [structured("E-JSON-ITEM-FAILED", "stable_visible_subject_identity", "class VisibleSubject", JSON_FAILED_ITEM_RUN, JSON_ITEM_LOCATOR)],
            "expected": {"status": "RED", "reason_code": "RED_RUN_LOCATED_OUTCOME_FAILED"},
        },
        {
            "case_id": "G-JSON-LOCATED-ITEM-WITHOUT-OUTCOME-REJECTED", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [structured("E-JSON-ITEM-SILENT", "stable_visible_subject_identity", "class VisibleSubject", JSON_SILENT_ITEM_RUN, JSON_SILENT_LOCATOR)],
            "expected": {"status": "RED", "reason_code": "RED_RUN_LOCATED_OUTCOME_MISSING"},
        },
        {
            "case_id": "G-JSON-LOCATED-ITEM-PASS-POSITIVE-CONTROL", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [structured("E-JSON-ITEM-PASS", "stable_visible_subject_identity", "class VisibleSubject", JSON_RUN, JSON_ITEM_LOCATOR)],
            "expected": {"status": "GRADE", "grade": "BOUNDED_DEMONSTRATION_ONLY"},
        },
        {
            "case_id": "G-HOLD-REJECTED-FOR-TOKEN-WITHOUT-HOLD", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [structured("E-HOLD-WRONG-TOKEN", "stable_visible_subject_identity", "class VisibleSubject", JSONL_HOLD_RUN, JSONL_HOLD_LOCATOR)],
            "expected": {"status": "RED", "reason_code": "RED_HOLD_NOT_ACCEPTABLE_FOR_TOKEN"},
        },
        {
            "case_id": "G-HOLD-ACCEPTED-ONLY-FOR-DECLARED-HOLD-TOKEN", "claim_id": "P5-B", "inventory_complete": True,
            "evidence": [structured("E-HOLD-DECLARED-TOKEN", "traceable_answer_or_hold", "class VisibleSubject", JSONL_HOLD_RUN, JSONL_HOLD_LOCATOR)],
            "expected": {"status": "GRADE", "grade": "BOUNDED_DEMONSTRATION_ONLY"},
        },
        {
            "case_id": "G-JSONL-PASS-POSITIVE-CONTROL", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [structured("E-JSONL-PASS", "stable_visible_subject_identity", "class VisibleSubject", JSONL_PASS_RUN, JSONL_PASS_LOCATOR)],
            "expected": {"status": "GRADE", "grade": "BOUNDED_DEMONSTRATION_ONLY"},
        },
        {
            "case_id": "G-TOP-GRADE-POSITIVE-CONTROL", "claim_id": "P5-A", "inventory_complete": True,
            "evidence": [capability(token) for token in tokens],
            "expected": {"status": "GRADE", "grade": "IMPLEMENTED_AND_REPLAY_VERIFIED"},
        },
    ],
}
OUT.write_bytes((json.dumps(fixture, indent=2, sort_keys=True) + "\n").encode("utf-8"))
print(json.dumps({"output": OUT.relative_to(PROJECT_ROOT).as_posix(), "cases": len(fixture["cases"]), "sha256": digest(OUT.relative_to(PROJECT_ROOT).as_posix())}, sort_keys=True))
