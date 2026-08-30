"""Detection-power tests for the Stage 14 evidence engine v1.0.

Synthetic fixtures only. Named tests for each audited checkpoint-7 defect:
self-selected basis (refused via trace cross-check), unrelated-assertion grade
inflation (structurally impossible + tested), whole-possibility grading without
per-claim decomposition (claim counts verified), over-certainty (guarded),
contradiction blindness (refused), and hollow independent verification.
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


ENGINE = _load("evidence_engine_v10")
VERIFIER = _load("verify_evidence_v10")


def _assertion(aid, verdict, rule, sources):
    return {"assertion_id": aid, "evidence_verdict": verdict, "rule_id": rule,
            "limits": ["L1"],
            "typed_predicate": {"source_ids": sources, "arguments": []}}


REALITY = {"assertions": [
    _assertion("A-S1", "SUPPORTED_AS_SOURCE_LITERAL", "SOURCE_LITERAL_CAPTURE",
               ["SRC-1"]),
    _assertion("A-S2", "SUPPORTED_AS_SOURCE_LITERAL", "SOURCE_LITERAL_CAPTURE",
               ["SRC-2"]),
    _assertion("A-U1", "UNDETERMINED_SEMANTIC_PRESENCE",
               "FINITE_SCAN_NON_ENTAILMENT", []),
]}
GAP_STATE = {"results": {
    "DS": {"outcome": "PURPOSE_ALREADY_SATISFIED", "reason": "ok",
           "trace": {"reality_assertions": ["A-S1", "A-S2"],
                     "capability_claims": []}},
    "DU": {"outcome": "GAP_UNDETERMINED", "reason": "und",
           "trace": {"reality_assertions": ["A-U1"], "capability_claims": []}},
    "DC": {"outcome": "GAP_ESTABLISHED", "reason": "cap",
           "trace": {"reality_assertions": [],
                     "capability_claims": [{"claim": "P5-X"}]}},
}}
REGISTER = {"possibilities": [
    {"possibility_id": "POS-DS-NONE", "kind": "NO_CHANGE", "role": "context",
     "generated_from_dimension": "DS", "basis_reality_assertions": ["A-S1", "A-S2"]},
    {"possibility_id": "POS-DU-GO", "kind": "GO", "role": "candidate",
     "generated_from_dimension": "DU", "basis_reality_assertions": ["A-U1"]},
    {"possibility_id": "POS-DC-BUILD", "kind": "BUILD", "role": "candidate",
     "generated_from_dimension": "DC", "basis_reality_assertions": []},
]}
CONSTRAINT_STATE = {
    "constraints": [
        {"constraint_id": "CON-R", "provenance_verified": True,
         "provenance": {"type": "reality_verdict", "assertion_id": "A-U1",
                        "required_verdict": "UNDETERMINED_SEMANTIC_PRESENCE"}},
        {"constraint_id": "CON-C", "provenance_verified": True,
         "provenance": {"type": "capability_grade", "claims": ["P5-X"],
                        "required_status": "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED"}},
    ],
    "per_possibility_constraints": {"POS-DS-NONE": [],
                                    "POS-DU-GO": ["CON-R"],
                                    "POS-DC-BUILD": ["CON-C"]},
    "quantitative_relations": [{"relation_id": "QR-1", "result": "CONSISTENT"}],
}
CONSEQUENCE_STATE = {"consequences": [
    {"possibility_id": "POS-DU-GO", "constraint_id": "CON-R"},
    {"possibility_id": "POS-DC-BUILD", "constraint_id": "CON-C"},
]}
CAPABILITY = {"revised_entries": {
    "P5-X": {"claim_level_status": "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED"}}}


class EvidenceEngineTests(unittest.TestCase):
    def evaluate(self, register=REGISTER, reality=REALITY, gap=GAP_STATE,
                 constraint=CONSTRAINT_STATE, consequence=CONSEQUENCE_STATE,
                 capability=CAPABILITY):
        return ENGINE.evaluate(register, reality, gap, constraint, consequence,
                               capability)

    # --- positive control ---

    def test_positive_control(self) -> None:
        state = self.evaluate()
        by_id = {g["possibility_id"]: g for g in state["grades"]}
        self.assertEqual("ESTABLISHED_BASIS", by_id["POS-DS-NONE"]["grade"])
        self.assertEqual("CORROBORATED_MULTI_SOURCE",
                         by_id["POS-DS-NONE"]["independence"])
        self.assertEqual("UNDETERMINED_DEPENDENT", by_id["POS-DU-GO"]["grade"])
        self.assertEqual(2, len(by_id["POS-DU-GO"]["undetermined_claims"]))
        self.assertEqual("ESTABLISHED_BASIS", by_id["POS-DC-BUILD"]["grade"])
        # per-claim decomposition: dimension + 2 basis = 3 claims for context;
        # dimension + 1 basis + constraint + consequence = 4 for POS-DU-GO
        self.assertEqual(3, by_id["POS-DS-NONE"]["claim_count"])
        self.assertEqual(4, by_id["POS-DU-GO"]["claim_count"])
        self.assertIn("L1", by_id["POS-DS-NONE"]["limits"])

    def test_verifier_matches_engine(self) -> None:
        state = self.evaluate()
        self.assertEqual([], VERIFIER.verify_against(
            state, REGISTER, REALITY, GAP_STATE, CONSTRAINT_STATE,
            CONSEQUENCE_STATE, CAPABILITY))

    def test_grade_flips_with_basis_verdict(self) -> None:
        reality = copy.deepcopy(REALITY)
        reality["assertions"][2]["evidence_verdict"] = \
            "SUPPORTED_AS_SOURCE_LITERAL"
        gap = copy.deepcopy(GAP_STATE)
        gap["results"]["DU"]["outcome"] = "PURPOSE_ALREADY_SATISFIED"
        state = self.evaluate(reality=reality, gap=gap)
        by_id = {g["possibility_id"]: g for g in state["grades"]}
        self.assertEqual("ESTABLISHED_BASIS", by_id["POS-DU-GO"]["grade"])

    # --- checkpoint-7 defect class ---

    def test_self_selected_basis_is_refused(self) -> None:
        register = copy.deepcopy(REGISTER)
        # the nonsense possibility attaches an unrelated SUPPORTED assertion
        register["possibilities"][1]["basis_reality_assertions"] = ["A-S1"]
        with self.assertRaises(ENGINE.EvidenceError):
            self.evaluate(register=register)

    def test_extra_attached_assertion_is_refused(self) -> None:
        register = copy.deepcopy(REGISTER)
        register["possibilities"][1]["basis_reality_assertions"] = ["A-U1", "A-S1"]
        with self.assertRaises(ENGINE.EvidenceError):
            self.evaluate(register=register)

    def test_established_gap_without_positive_basis_is_refused(self) -> None:
        gap = copy.deepcopy(GAP_STATE)
        gap["results"]["DC"]["trace"]["capability_claims"] = []
        with self.assertRaises(ENGINE.EvidenceError):
            self.evaluate(gap=gap)

    def test_promoted_contradiction_is_refused(self) -> None:
        constraint = copy.deepcopy(CONSTRAINT_STATE)
        constraint["quantitative_relations"][0]["result"] = "INCONSISTENT"
        with self.assertRaises(ENGINE.EvidenceError):
            self.evaluate(constraint=constraint)

    def test_unverified_constraint_provenance_is_refused(self) -> None:
        constraint = copy.deepcopy(CONSTRAINT_STATE)
        constraint["constraints"][0]["provenance_verified"] = False
        with self.assertRaises(ENGINE.EvidenceError):
            self.evaluate(constraint=constraint)

    def test_constraint_without_consequence_is_refused(self) -> None:
        consequence = copy.deepcopy(CONSEQUENCE_STATE)
        consequence["consequences"] = consequence["consequences"][1:]
        with self.assertRaises(ENGINE.EvidenceError):
            self.evaluate(consequence=consequence)

    def test_unknown_rule_id_is_refused(self) -> None:
        reality = copy.deepcopy(REALITY)
        reality["assertions"][0]["rule_id"] = "AUTHORED_PROSE"
        with self.assertRaises(ENGINE.EvidenceError):
            self.evaluate(reality=reality)

    def test_capability_drift_is_refused(self) -> None:
        capability = copy.deepcopy(CAPABILITY)
        capability["revised_entries"]["P5-X"]["claim_level_status"] = "DEMONSTRATED"
        with self.assertRaises(ENGINE.EvidenceError):
            self.evaluate(capability=capability)

    def test_over_certainty_guard_fires(self) -> None:
        original = ENGINE._aggregate
        try:
            ENGINE._aggregate = lambda claims: "ESTABLISHED_BASIS"
            with self.assertRaises(ENGINE.EvidenceError):
                self.evaluate()
        finally:
            ENGINE._aggregate = original

    # --- verifier catches tampering ---

    def test_verifier_catches_inflated_grade(self) -> None:
        state = self.evaluate()
        for g in state["grades"]:
            if g["possibility_id"] == "POS-DU-GO":
                g["grade"] = "ESTABLISHED_BASIS"
        diffs = VERIFIER.verify_against(state, REGISTER, REALITY, GAP_STATE,
                                        CONSTRAINT_STATE, CONSEQUENCE_STATE,
                                        CAPABILITY)
        self.assertTrue(any("grade differs" in d for d in diffs))

    def test_verifier_catches_dropped_undetermined_claim(self) -> None:
        state = self.evaluate()
        for g in state["grades"]:
            g["undetermined_claims"] = []
        diffs = VERIFIER.verify_against(state, REGISTER, REALITY, GAP_STATE,
                                        CONSTRAINT_STATE, CONSEQUENCE_STATE,
                                        CAPABILITY)
        self.assertNotEqual([], diffs)

    # --- domain erasure ---

    def test_universal_files_are_domain_erased(self) -> None:
        forbidden = re.compile(
            r"(?i)\b(herschel|spire|harness|connector|pin|ncr|eicd|catia|autodesk|"
            r"siemens|dassault|cad|cae|bim|plm|f-35|f35|f135)\b")
        for name in ("evidence_engine_v10.py", "verify_evidence_v10.py"):
            text = (HERE / name).read_text(encoding="utf-8")
            self.assertIsNone(forbidden.search(text), msg=name)


if __name__ == "__main__":
    unittest.main()
