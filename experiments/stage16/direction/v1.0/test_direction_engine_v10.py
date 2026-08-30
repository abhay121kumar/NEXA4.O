"""Detection-power tests for the Stage 16 direction engine v1.0.

Synthetic fixtures only. Named tests for each audited checkpoint-9 defect:
authority not read (removal/alteration must change the result), typed-boolean HOLD
(impossible — no free input exists; gates derive from the chain), a no-op counted
as a proceed candidate, and the completion condition that removing required
evidence or authority flips a proceeding route to HOLD.
"""

from __future__ import annotations

import copy
import importlib.util
import re
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent


def _load(name: str):
    spec = importlib.util.spec_from_file_location(name, HERE / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ENGINE = _load("direction_engine_v10")
VERIFIER = _load("verify_direction_v10")

REGISTER = {"possibilities": [
    {"possibility_id": "POS-A-GO", "kind": "GO", "role": "candidate"},
    {"possibility_id": "POS-B-OBTAIN_MISSING_INFORMATION",
     "kind": "OBTAIN_MISSING_INFORMATION", "role": "candidate"},
    {"possibility_id": "POS-C-NONE", "kind": "NO_CHANGE", "role": "context"},
]}
EVIDENCE = {"grades": [
    {"possibility_id": "POS-A-GO", "grade": "ESTABLISHED_BASIS",
     "undetermined_claims": []},
    {"possibility_id": "POS-B-OBTAIN_MISSING_INFORMATION",
     "grade": "UNDETERMINED_DEPENDENT",
     "undetermined_claims": ["CLM-B-basis"]},
    {"possibility_id": "POS-C-NONE", "grade": "ESTABLISHED_BASIS",
     "undetermined_claims": []},
]}
AUTHORITY = {"per_possibility_coverage": [
    {"possibility_id": "POS-A-GO", "action_requirements": [
        {"action_class": "APPROVE",
         "state": "AUTHORITY_PRESENT_DECISION_RECORDED", "granted_by": "AUT-H"}]},
    {"possibility_id": "POS-B-OBTAIN_MISSING_INFORMATION",
     "action_requirements": [
        {"action_class": "APPROVE",
         "state": "AUTHORITY_PRESENT_NO_DECISION_RECORDED",
         "granted_by": "AUT-H"}]},
]}
CONSEQUENCE = {"consequences": [
    {"possibility_id": "POS-A-GO", "constraint_id": "CON-X",
     "consequence_id": "CSQ-POS-A-GO--CON-X", "responsible_surprise": True},
]}


class DirectionEngineTests(unittest.TestCase):
    def determine(self, register=REGISTER, evidence=EVIDENCE,
                  authority=AUTHORITY, consequence=CONSEQUENCE):
        return ENGINE.determine(register, evidence, authority, consequence)

    # --- positive control: a fully decided, established route proceeds ---

    def test_positive_control_direction(self) -> None:
        state = self.determine()
        self.assertEqual("ACCOUNTABLE_DIRECTION", state["direction"]["result"])
        self.assertEqual(["POS-A-GO"], state["direction"]["proceed_candidates"])
        routes = {r["possibility_id"]: r for r in state["routes"]}
        self.assertEqual("PROCEED", routes["POS-A-GO"]["state"])
        self.assertEqual("HOLD",
                         routes["POS-B-OBTAIN_MISSING_INFORMATION"]["state"])
        self.assertEqual(1, routes["POS-A-GO"]["surprise_count"])

    def test_context_is_never_a_proceed_candidate(self) -> None:
        state = self.determine()
        self.assertNotIn("POS-C-NONE", state["direction"]["proceed_candidates"])
        self.assertEqual(1, len(state["context"]))

    def test_information_requests_derive_from_undetermined_claims(self) -> None:
        state = self.determine()
        self.assertEqual([{"route": "POS-B-OBTAIN_MISSING_INFORMATION",
                           "undetermined_claim": "CLM-B-basis"}],
                         state["information_requests"])

    def test_verifier_matches_engine(self) -> None:
        state = self.determine()
        self.assertEqual([], VERIFIER.verify_against(
            state, REGISTER, EVIDENCE, AUTHORITY, CONSEQUENCE))

    def test_determinism(self) -> None:
        import json as _json
        self.assertEqual(_json.dumps(self.determine(), sort_keys=True),
                         _json.dumps(self.determine(), sort_keys=True))

    # --- checkpoint-9 defect class: authority must be load-bearing ---

    def test_removing_decision_flips_proceed_to_hold(self) -> None:
        authority = copy.deepcopy(AUTHORITY)
        authority["per_possibility_coverage"][0]["action_requirements"][0][
            "state"] = "AUTHORITY_PRESENT_NO_DECISION_RECORDED"
        state = self.determine(authority=authority)
        self.assertEqual("HOLD", state["direction"]["result"])
        route = {r["possibility_id"]: r for r in state["routes"]}["POS-A-GO"]
        self.assertEqual([{"gate": "AWAITING_DECISION",
                           "action_class": "APPROVE", "holder": "AUT-H"}],
                         route["gates"])

    def test_authority_absent_changes_the_gates(self) -> None:
        authority = copy.deepcopy(AUTHORITY)
        authority["per_possibility_coverage"][0]["action_requirements"][0][
            "state"] = "AUTHORITY_ABSENT_HOLD"
        state = self.determine(authority=authority)
        route = {r["possibility_id"]: r for r in state["routes"]}["POS-A-GO"]
        self.assertEqual("AUTHORITY_ABSENT", route["gates"][0]["gate"])
        self.assertEqual("HOLD", state["direction"]["result"])

    def test_missing_authority_coverage_is_refused_not_ignored(self) -> None:
        authority = copy.deepcopy(AUTHORITY)
        authority["per_possibility_coverage"] = \
            authority["per_possibility_coverage"][1:]
        with self.assertRaises(ENGINE.DirectionError):
            self.determine(authority=authority)

    def test_removing_required_evidence_flips_to_hold(self) -> None:
        evidence = copy.deepcopy(EVIDENCE)
        evidence["grades"][0]["grade"] = "UNDETERMINED_DEPENDENT"
        evidence["grades"][0]["undetermined_claims"] = ["CLM-A-basis"]
        state = self.determine(evidence=evidence)
        self.assertEqual("HOLD", state["direction"]["result"])

    def test_missing_grade_is_refused(self) -> None:
        evidence = copy.deepcopy(EVIDENCE)
        evidence["grades"] = evidence["grades"][1:]
        with self.assertRaises(ENGINE.DirectionError):
            self.determine(evidence=evidence)

    def test_unknown_coverage_state_is_refused(self) -> None:
        authority = copy.deepcopy(AUTHORITY)
        authority["per_possibility_coverage"][0]["action_requirements"][0][
            "state"] = "CONSULTED_TRUE"
        with self.assertRaises(ENGINE.DirectionError):
            self.determine(authority=authority)

    def test_unknown_grade_is_refused(self) -> None:
        evidence = copy.deepcopy(EVIDENCE)
        evidence["grades"][0]["grade"] = "TOTALLY_FINE"
        with self.assertRaises(ENGINE.DirectionError):
            self.determine(evidence=evidence)

    # --- verifier catches tampering ---

    def test_verifier_catches_forged_proceed(self) -> None:
        state = self.determine()
        for route in state["routes"]:
            route["state"] = "PROCEED"
            route["gates"] = []
        state["direction"] = {"result": "ACCOUNTABLE_DIRECTION",
                              "proceed_candidates":
                              [r["possibility_id"] for r in state["routes"]]}
        diffs = VERIFIER.verify_against(state, REGISTER, EVIDENCE, AUTHORITY,
                                        CONSEQUENCE)
        self.assertNotEqual([], diffs)

    def test_verifier_catches_flipped_overall_result(self) -> None:
        state = self.determine()
        state["direction"]["result"] = "HOLD"
        state["direction"]["proceed_candidates"] = []
        diffs = VERIFIER.verify_against(state, REGISTER, EVIDENCE, AUTHORITY,
                                        CONSEQUENCE)
        self.assertNotEqual([], diffs)

    # --- domain erasure ---

    def test_universal_files_are_domain_erased(self) -> None:
        forbidden = re.compile(
            r"(?i)\b(herschel|spire|harness|connector|pin|ncr|eicd|catia|autodesk|"
            r"siemens|dassault|cad|cae|bim|plm|f-35|f35|f135)\b")
        for name in ("direction_engine_v10.py", "verify_direction_v10.py"):
            text = (HERE / name).read_text(encoding="utf-8")
            self.assertIsNone(forbidden.search(text), msg=name)


if __name__ == "__main__":
    unittest.main()
