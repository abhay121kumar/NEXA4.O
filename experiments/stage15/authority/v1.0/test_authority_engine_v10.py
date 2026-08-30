"""Detection-power tests for the Stage 15 authority engine v1.0.

Synthetic fixtures only. Named tests for each audited checkpoint-8 defect:
holder-plus-consulted rows (refused), identity-inferred authority (refused),
missing scope/basis/valid-time/boundary (refused), expertise/signature basis
(refused), the analysis system holding external action (refused), expired grants
not covering, and absent authority producing visible holds without erasure.
"""

from __future__ import annotations

import copy
import hashlib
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


ENGINE = _load("authority_engine_v10")
VERIFIER = _load("verify_authority_v10")

DOC = "test_authority_engine_v10.py"
DOC_SHA = hashlib.sha256((HERE / DOC).read_bytes()).hexdigest().upper()

REALITY = {"assertions": [
    {"assertion_id": "A-ID", "evidence_verdict": "SUPPORTED_AS_SOURCE_LITERAL",
     "typed_predicate": {"operator": {"role": "op", "value": "makes"},
                         "arguments": [{"role": "maker", "value": "Entity-M"}],
                         "qualifiers": []}},
    {"assertion_id": "A-ABS", "evidence_verdict": "LEGAL_ACCESS_STATUS_UNDETERMINED",
     "typed_predicate": {"operator": {"role": "op", "value": "REQUIRED_ROLE_ABSENT"},
                         "arguments": [{"role": "required_role",
                                        "value": "SOME_AUTHORITY"}],
                         "qualifiers": []}},
]}
REGISTER = {"possibilities": [
    {"possibility_id": "POS-D-GO", "kind": "GO", "role": "candidate"},
    {"possibility_id": "POS-D-MEET", "kind": "MEET", "role": "candidate"},
    {"possibility_id": "POS-D-NONE", "kind": "NO_CHANGE", "role": "context"},
]}


def base_contract():
    return {
        "external_action_classes": ["ENGAGE", "APPROVE"],
        "authority_records": [
            {"authority_id": "AUT-H", "holder": "HUMAN", "role": "owner",
             "status": "GRANTED", "scope": ["APPROVE", "ENGAGE"],
             "basis": {"type": "governance_document",
                       "documents": [{"path": f"experiments/stage15/authority/v1.0/{DOC}",
                                      "sha256": DOC_SHA}]},
             "valid_from": "2026-01-01", "valid_to": "OPEN_ENDED_BY_OWNER_RECORD",
             "delegation": "none", "qualification": "q", "boundary": "b"},
            {"authority_id": "AUT-SYS", "holder": "SYS", "role": "analysis",
             "status": "GRANTED", "is_analysis_system": True,
             "external_action_permitted": False, "scope": ["ANALYSIS"],
             "basis": {"type": "governance_document",
                       "documents": [{"path": f"experiments/stage15/authority/v1.0/{DOC}",
                                      "sha256": DOC_SHA}]},
             "valid_from": "2026-01-01", "valid_to": "OPEN_ENDED_BY_OWNER_RECORD",
             "delegation": "none", "qualification": "q", "boundary": "b"},
            {"authority_id": "AUT-M", "holder": "Entity-M", "role": "identified",
             "status": "IDENTIFIED_NOT_ESTABLISHED", "scope": [],
             "basis": {"type": "promoted_assertion_atoms",
                       "atoms": [{"assertion_id": "A-ID", "role": "maker",
                                  "expected_value": "Entity-M"}]},
             "valid_from": "NOT_APPLICABLE_NOT_ESTABLISHED",
             "valid_to": "NOT_APPLICABLE_NOT_ESTABLISHED",
             "delegation": "not applicable", "qualification": "q",
             "boundary": "identity is not authority"},
        ],
        "kind_action_requirements": {
            "GO": [{"action_class": "APPROVE"}],
            "MEET": [{"action_class": "ENGAGE"},
                     {"action_class": "CONSENT", "counterpart": "Entity-M"}],
        },
        "decision_records": [],
    }


class AuthorityEngineTests(unittest.TestCase):
    def run_engine(self, contract=None, reality=REALITY, register=REGISTER,
                   date="2026-08-29"):
        contract = contract or base_contract()
        contract["_root"] = str(HERE.parents[3])
        return ENGINE.run(contract, reality, register, date)

    # --- positive control ---

    def test_positive_control(self) -> None:
        state = self.run_engine()
        by_id = {row["possibility_id"]: row
                 for row in state["per_possibility_coverage"]}
        self.assertNotIn("POS-D-NONE", by_id)  # context carries no requirements
        go = by_id["POS-D-GO"]["action_requirements"]
        self.assertEqual([("APPROVE", "AUTHORITY_PRESENT_NO_DECISION_RECORDED")],
                         [(r["action_class"], r["state"]) for r in go])
        meet = {r["action_class"]: r["state"]
                for r in by_id["POS-D-MEET"]["action_requirements"]}
        self.assertEqual("AUTHORITY_PRESENT_NO_DECISION_RECORDED", meet["ENGAGE"])
        self.assertEqual("COUNTERPART_AUTHORITY_NOT_ESTABLISHED", meet["CONSENT"])

    def test_decision_record_changes_state(self) -> None:
        contract = base_contract()
        contract["decision_records"] = [{"action_class": "APPROVE"}]
        state = self.run_engine(contract=contract)
        go = state["per_possibility_coverage"][0]["action_requirements"][0]
        self.assertEqual("AUTHORITY_PRESENT_DECISION_RECORDED", go["state"])

    def test_verifier_matches_engine(self) -> None:
        contract = base_contract()
        contract["_root"] = str(HERE.parents[3])
        state = ENGINE.run(contract, REALITY, REGISTER, "2026-08-29")
        self.assertEqual([], VERIFIER.verify_against(
            state, contract, REALITY, REGISTER, "2026-08-29", HERE.parents[3]))

    # --- checkpoint-8 defect class ---

    def test_holder_plus_consulted_row_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"].append({"holder": "SOMEONE",
                                              "consulted": True})
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_identity_atoms_cannot_ground_a_grant(self) -> None:
        contract = base_contract()
        contract["authority_records"][2]["status"] = "GRANTED"
        contract["authority_records"][2]["scope"] = ["CONSENT"]
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_expertise_basis_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"][0]["basis"] = {"type": "expertise",
                                                     "field": "engineering"}
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_signature_basis_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"][0]["basis"] = {"type": "signature",
                                                     "signed_by": "X"}
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_wildcard_scope_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"][0]["scope"] = ["*"]
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_missing_valid_time_is_refused(self) -> None:
        contract = base_contract()
        del contract["authority_records"][0]["valid_to"]
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_missing_boundary_is_refused(self) -> None:
        contract = base_contract()
        del contract["authority_records"][0]["boundary"]
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_non_established_entry_with_scope_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"][2]["scope"] = ["CONSENT"]
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_basis_document_hash_mismatch_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"][0]["basis"]["documents"][0]["sha256"] = "0" * 64
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    # --- the analysis system may not act externally ---

    def test_system_with_external_class_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"][1]["scope"] = ["ANALYSIS", "ENGAGE"]
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_system_external_action_flag_true_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"][1]["external_action_permitted"] = True
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    def test_missing_system_record_is_refused(self) -> None:
        contract = base_contract()
        contract["authority_records"] = [contract["authority_records"][0],
                                         contract["authority_records"][2]]
        with self.assertRaises(ENGINE.AuthorityError):
            self.run_engine(contract=contract)

    # --- time-bounded coverage and visible holds ---

    def test_expired_grant_does_not_cover(self) -> None:
        contract = base_contract()
        contract["authority_records"][0]["valid_to"] = "2026-06-30"
        state = self.run_engine(contract=contract)
        go = state["per_possibility_coverage"][0]["action_requirements"][0]
        self.assertEqual("AUTHORITY_ABSENT_HOLD", go["state"])

    def test_not_yet_valid_grant_does_not_cover(self) -> None:
        contract = base_contract()
        contract["authority_records"][0]["valid_from"] = "2027-01-01"
        state = self.run_engine(contract=contract)
        go = state["per_possibility_coverage"][0]["action_requirements"][0]
        self.assertEqual("AUTHORITY_ABSENT_HOLD", go["state"])

    def test_absent_authority_holds_do_not_erase_possibilities(self) -> None:
        contract = base_contract()
        contract["authority_records"][0]["scope"] = ["ENGAGE"]  # APPROVE gone
        state = self.run_engine(contract=contract)
        ids = [row["possibility_id"]
               for row in state["per_possibility_coverage"]]
        self.assertIn("POS-D-GO", ids)  # still present, with a hold
        go = state["per_possibility_coverage"][0]["action_requirements"][0]
        self.assertEqual("AUTHORITY_ABSENT_HOLD", go["state"])

    # --- verifier catches tampering ---

    def test_verifier_catches_upgraded_counterpart(self) -> None:
        contract = base_contract()
        contract["_root"] = str(HERE.parents[3])
        state = ENGINE.run(contract, REALITY, REGISTER, "2026-08-29")
        for row in state["per_possibility_coverage"]:
            for r in row["action_requirements"]:
                r["state"] = "AUTHORITY_PRESENT_DECISION_RECORDED"
        diffs = VERIFIER.verify_against(state, contract, REALITY, REGISTER,
                                        "2026-08-29", HERE.parents[3])
        self.assertNotEqual([], diffs)

    # --- domain erasure ---

    def test_universal_files_are_domain_erased(self) -> None:
        forbidden = re.compile(
            r"(?i)\b(herschel|spire|harness|connector|pin|ncr|eicd|catia|autodesk|"
            r"siemens|dassault|cad|cae|bim|plm|f-35|f35|f135)\b")
        for name in ("authority_engine_v10.py", "verify_authority_v10.py"):
            text = (HERE / name).read_text(encoding="utf-8")
            self.assertIsNone(forbidden.search(text), msg=name)


if __name__ == "__main__":
    unittest.main()
