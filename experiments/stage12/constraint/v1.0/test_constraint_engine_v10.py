"""Detection-power tests for the Stage 12 constraint engine v1.0.

Synthetic fixtures only; the suite never reads the real promoted inputs, so
running it does not execute Stage 12. Each audited checkpoint-5 defect has a named
test that would turn red if reintroduced: literal operands (the 999999>=1 class),
unbound values, missing custody, unverified provenance, preference override of a
standing constraint, and silent unit mixing.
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


ENGINE = _load("constraint_engine_v10")
VERIFIER = _load("verify_constraint_v10")


def _assertion(aid, verdict, roles):
    args = [{"role": r, "value": v, "origin": {"binding_id": "b",
                                               "capture_group": r}}
            for r, v in roles.items()]
    return {"assertion_id": aid, "evidence_verdict": verdict,
            "typed_predicate": {"kind": "SOURCE_LITERAL_RECORD",
                                "operator": {"role": "op", "value": "rel",
                                             "origin": {"binding_id": "b",
                                                        "capture_group": "op"}},
                                "arguments": args, "qualifiers": []}}


REALITY = {"assertions": [
    _assertion("A-Q1", "SUPPORTED_AS_SOURCE_LITERAL",
               {"value": "5,000", "unit": "u-a"}),
    _assertion("A-Q2", "SUPPORTED_AS_SOURCE_LITERAL",
               {"value": "4,000", "unit": "u-b"}),
    _assertion("A-U", "UNDETERMINED_SEMANTIC_PRESENCE", {"note": "x"}),
]}
REGISTER = {"possibilities": [
    {"possibility_id": "POS-X-KIND_ONE", "kind": "KIND_ONE", "role": "candidate"},
    {"possibility_id": "POS-X-KIND_TWO", "kind": "KIND_TWO", "role": "candidate"},
    {"possibility_id": "POS-X-NO_CHANGE", "kind": "NO_CHANGE", "role": "context"},
]}
CAPABILITY = {"revised_entries": {
    "P5-X": {"evidenced_token_count": 1, "required_token_count": 3,
             "claim_level_status": "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED"}}}

RELATION = {
    "relation_id": "QR-T", "comparator": ">=",
    "left": {"assertion_id": "A-Q1", "role": "value"}, "left_unit_role": "unit",
    "right": {"assertion_id": "A-Q2", "role": "value"}, "right_unit_role": "unit",
    "custody": {"dimension": "d", "unit_normalization": {"u-a": "u", "u-b": "u"},
                "assumptions": ["a"], "applicability": ["bounded"],
                "negative_verification_case": "comparator swap must fail"}}

CONTRACT = {
    "standing_constraints": [
        {"constraint_id": "CON-A", "statement": "s",
         "provenance": {"type": "reality_verdict", "assertion_id": "A-U",
                        "required_verdict": "UNDETERMINED_SEMANTIC_PRESENCE"},
         "applies_to_kinds": ["KIND_ONE", "KIND_TWO"]},
        {"constraint_id": "CON-B", "statement": "s",
         "provenance": {"type": "capability_grade", "claims": ["P5-X"],
                        "required_status": "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED"},
         "applies_to_kinds": ["KIND_TWO"]},
    ],
    "quantitative_relations": [RELATION],
}


class ConstraintEngineTests(unittest.TestCase):
    def run_engine(self, contract=CONTRACT, reality=REALITY, register=REGISTER,
                   capability=CAPABILITY, preference=None):
        return ENGINE.run(contract, reality, register, capability, HERE,
                          preference=preference)

    # --- positive control ---

    def test_positive_control(self) -> None:
        state = self.run_engine()
        self.assertEqual(2, state["constraint_count"])
        self.assertEqual("CONSISTENT",
                         state["quantitative_relations"][0]["result"])
        self.assertEqual(["CON-A"],
                         state["per_possibility_constraints"]["POS-X-KIND_ONE"])
        self.assertEqual(["CON-A", "CON-B"],
                         state["per_possibility_constraints"]["POS-X-KIND_TWO"])
        self.assertEqual([],
                         state["per_possibility_constraints"]["POS-X-NO_CHANGE"])

    def test_verifier_matches_engine(self) -> None:
        state = self.run_engine()
        self.assertEqual([], VERIFIER.verify_against(
            state, CONTRACT, REALITY, REGISTER, CAPABILITY, HERE))

    # --- checkpoint-5 defect class: typed-in numbers ---

    def test_literal_operand_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["quantitative_relations"][0]["left"] = {"literal": 999999}
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_extra_field_on_atom_ref_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["quantitative_relations"][0]["right"] = {
            "assertion_id": "A-Q2", "role": "value", "fallback_value": 1}
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_relation_answer_flips_with_source_atom(self) -> None:
        reality = copy.deepcopy(REALITY)
        reality["assertions"][0]["typed_predicate"]["arguments"][0]["value"] = "3,000"
        with self.assertRaises(ENGINE.ConstraintError):
            # INCONSISTENT between promoted records is fail-closed
            self.run_engine(reality=reality)

    def test_comparator_swap_negative_verification_case(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["quantitative_relations"][0]["comparator"] = "<="
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_unit_outside_normalization_map_is_refused(self) -> None:
        reality = copy.deepcopy(REALITY)
        reality["assertions"][1]["typed_predicate"]["arguments"][1]["value"] = "u-z"
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(reality=reality)

    def test_mixed_normalized_units_are_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["quantitative_relations"][0]["custody"]["unit_normalization"] = {
            "u-a": "u-metric", "u-b": "u-imperial"}
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_missing_custody_field_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        del contract["quantitative_relations"][0]["custody"]["assumptions"]
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_non_numeric_atom_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["quantitative_relations"][0]["left"]["role"] = "unit"
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    # --- constraint provenance must verify ---

    def test_provenance_verdict_mismatch_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["standing_constraints"][0]["provenance"][
            "required_verdict"] = "SUPPORTED_AS_SOURCE_LITERAL"
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_missing_provenance_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        del contract["standing_constraints"][0]["provenance"]
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_governance_document_hash_mismatch_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["standing_constraints"][0]["provenance"] = {
            "type": "governance_document",
            "path": "test_constraint_engine_v10.py",
            "sha256": "0" * 64}
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_capability_provenance_status_mismatch_is_refused(self) -> None:
        capability = copy.deepcopy(CAPABILITY)
        capability["revised_entries"]["P5-X"]["claim_level_status"] = "DEMONSTRATED"
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(capability=capability)

    def test_mapping_to_absent_kind_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["standing_constraints"][0]["applies_to_kinds"] = ["KIND_GHOST"]
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(contract=contract)

    def test_uncovered_candidate_is_refused(self) -> None:
        register = copy.deepcopy(REGISTER)
        register["possibilities"].append(
            {"possibility_id": "POS-X-KIND_THREE", "kind": "KIND_THREE",
             "role": "candidate"})
        contract = copy.deepcopy(CONTRACT)
        contract["standing_constraints"][0]["applies_to_kinds"].append("KIND_THREE")
        state = self.run_engine(contract=contract, register=register)
        self.assertIn("CON-A",
                      state["per_possibility_constraints"]["POS-X-KIND_THREE"])
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(register=register)  # unmapped candidate refused

    # --- constraints survive later preferences ---

    def test_preference_dropping_constraint_is_refused(self) -> None:
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(preference={"drop_constraint": "CON-A"})

    def test_any_preference_input_is_refused(self) -> None:
        with self.assertRaises(ENGINE.ConstraintError):
            self.run_engine(preference={"prefer": "POS-X-KIND_ONE"})

    # --- independent recomputation catches tampering ---

    def test_verifier_catches_tampered_application(self) -> None:
        state = self.run_engine()
        state["per_possibility_constraints"]["POS-X-KIND_ONE"] = []
        diffs = VERIFIER.verify_against(state, CONTRACT, REALITY, REGISTER,
                                        CAPABILITY, HERE)
        self.assertNotEqual([], diffs)

    def test_verifier_catches_tampered_relation_result(self) -> None:
        state = self.run_engine()
        state["quantitative_relations"][0]["left_value"] = 999999.0
        diffs = VERIFIER.verify_against(state, CONTRACT, REALITY, REGISTER,
                                        CAPABILITY, HERE)
        self.assertNotEqual([], diffs)

    # --- domain erasure of shipped universal files ---

    def test_universal_files_are_domain_erased(self) -> None:
        forbidden = re.compile(
            r"(?i)\b(herschel|spire|harness|connector|pin|ncr|eicd|catia|autodesk|"
            r"siemens|dassault|cad|cae|bim|plm|f-35|f35|f135)\b")
        for name in ("constraint_engine_v10.py", "verify_constraint_v10.py"):
            text = (HERE / name).read_text(encoding="utf-8")
            self.assertIsNone(forbidden.search(text), msg=name)


if __name__ == "__main__":
    unittest.main()
