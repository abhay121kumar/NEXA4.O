"""Detection-power tests for the Stage 11 possibility engine v1.0.

All fixtures are synthetic. The suite never touches the real promoted gap state or
reality package, so running it does not execute Stage 11.

The audited sweep defect — authored nonsense possibilities accepted because their
IDs resolved — is structurally impossible here (there is no authored register
input), and these tests prove the surrounding guards can each fail:
gap-state/reality inconsistency, unknown vocabulary, ranking injection,
satisfied-dimension gap routes, absence-derived established gaps, unreachable
required coverage, and authored-injection detection at the independent-comparison
step.
"""

from __future__ import annotations

import copy
import importlib.util
import json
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


ENGINE = _load("possibility_engine_v10")
VERIFIER = _load("verify_possibility_v10")

RULES = {
    "by_outcome": {
        "PURPOSE_ALREADY_SATISFIED": [
            {"kind": "NO_CHANGE", "role": "context", "coverage": ["no_change"],
             "statement_template": "{dimension_id} satisfied: {title}"}],
        "GAP_UNDETERMINED": [
            {"kind": "OBTAIN_MISSING_INFORMATION", "role": "candidate",
             "coverage": ["missing_information"],
             "statement_template": "resolve {dimension_id}: {reason}"},
            {"kind": "REFINE_PURPOSE", "role": "candidate",
             "coverage": ["non_obvious_alternative"],
             "statement_template": "refine {dimension_id}"}],
        "GAP_ESTABLISHED": [
            {"kind": "BUILD_UNDEMONSTRATED_CAPABILITY", "role": "candidate",
             "coverage": [], "statement_template": "build for {dimension_id}"}],
    },
    "by_dimension_extra": {
        "DX-U": [
            {"kind": "USE_EXISTING_IF_FOUND", "role": "candidate",
             "coverage": ["existing_thing"],
             "statement_template": "use existing for {dimension_id}"}],
    },
    "required_coverage": ["no_change", "existing_thing", "missing_information",
                          "non_obvious_alternative"],
}
CONTRACT = {"generation_rules": RULES}

REALITY = {"assertions": [
    {"assertion_id": "A-SUP", "evidence_verdict": "SUPPORTED_AS_SOURCE_LITERAL"},
    {"assertion_id": "A-UND", "evidence_verdict": "UNDETERMINED_SEMANTIC_PRESENCE"},
]}

GAP_STATE = {"results": {
    "DX-S": {"title": "satisfied element", "outcome": "PURPOSE_ALREADY_SATISFIED",
             "reason": "supported",
             "trace": {"reality_assertions": ["A-SUP"], "capability_claims": []}},
    "DX-U": {"title": "undetermined element", "outcome": "GAP_UNDETERMINED",
             "reason": "EXISTENCE_UNDETERMINED",
             "trace": {"reality_assertions": ["A-UND"], "capability_claims": []}},
    "DX-C": {"title": "capability element", "outcome": "GAP_ESTABLISHED",
             "reason": "undemonstrated behaviours",
             "trace": {"reality_assertions": [],
                       "capability_claims": [{"claim": "P5-X", "evidenced": 1,
                                              "required": 3,
                                              "status": "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED"}]}},
}}


class PossibilityEngineTests(unittest.TestCase):
    def gen(self, contract=CONTRACT, gap=GAP_STATE, reality=REALITY):
        return ENGINE.generate(contract, gap, reality)

    # --- positive control and determinism ---

    def test_positive_control_generates_expected_register(self) -> None:
        register = self.gen()
        ids = [p["possibility_id"] for p in register["possibilities"]]
        self.assertEqual(ids, sorted(ids))
        self.assertEqual(5, register["possibility_count"])
        self.assertIn("POS-DX-S-NO_CHANGE", ids)
        self.assertIn("POS-DX-U-OBTAIN_MISSING_INFORMATION", ids)
        self.assertIn("POS-DX-U-REFINE_PURPOSE", ids)
        self.assertIn("POS-DX-U-USE_EXISTING_IF_FOUND", ids)
        self.assertIn("POS-DX-C-BUILD_UNDEMONSTRATED_CAPABILITY", ids)
        self.assertEqual(sorted(RULES["required_coverage"]),
                         register["coverage_achieved"])

    def test_generation_is_deterministic(self) -> None:
        a = json.dumps(self.gen(), sort_keys=True)
        b = json.dumps(self.gen(), sort_keys=True)
        self.assertEqual(a, b)

    def test_no_change_is_context_and_bases_inherited_from_trace(self) -> None:
        register = self.gen()
        by_id = {p["possibility_id"]: p for p in register["possibilities"]}
        self.assertEqual("context", by_id["POS-DX-S-NO_CHANGE"]["role"])
        self.assertEqual(["A-UND"],
                         by_id["POS-DX-U-REFINE_PURPOSE"]["basis_reality_assertions"])
        self.assertEqual(["P5-X"],
                         by_id["POS-DX-C-BUILD_UNDEMONSTRATED_CAPABILITY"]
                         ["basis_capability_claims"])
        for p in register["possibilities"]:
            self.assertEqual(ENGINE.NON_CLAIMS, p["non_claims"])

    # --- audit-class defects must be refused ---

    def test_trace_assertion_missing_from_reality_is_refused(self) -> None:
        gap = copy.deepcopy(GAP_STATE)
        gap["results"]["DX-U"]["trace"]["reality_assertions"] = ["A-NOWHERE"]
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(gap=gap)

    def test_satisfied_dimension_on_undetermined_basis_is_refused(self) -> None:
        gap = copy.deepcopy(GAP_STATE)
        gap["results"]["DX-S"]["trace"]["reality_assertions"] = ["A-UND"]
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(gap=gap)

    def test_unknown_gap_outcome_is_refused(self) -> None:
        gap = copy.deepcopy(GAP_STATE)
        gap["results"]["DX-U"]["outcome"] = "GAP_TOTALLY_REAL"
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(gap=gap)

    def test_unknown_reality_verdict_is_refused(self) -> None:
        reality = copy.deepcopy(REALITY)
        reality["assertions"][1]["evidence_verdict"] = "SUPPORTED"
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(reality=reality)

    def test_established_gap_without_positive_basis_is_refused(self) -> None:
        gap = copy.deepcopy(GAP_STATE)
        gap["results"]["DX-C"]["trace"]["capability_claims"] = []
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(gap=gap)

    def test_ranking_field_in_rules_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["generation_rules"]["by_outcome"]["GAP_UNDETERMINED"][0]["rank"] = 1
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(contract=contract)

    def test_score_field_variant_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["generation_rules"]["by_outcome"]["GAP_UNDETERMINED"][1][
            "preference_score"] = 0.9
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(contract=contract)

    def test_satisfied_outcome_candidate_template_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["generation_rules"]["by_outcome"]["PURPOSE_ALREADY_SATISFIED"][0][
            "role"] = "candidate"
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(contract=contract)

    def test_extras_on_satisfied_dimension_are_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["generation_rules"]["by_dimension_extra"]["DX-S"] = [
            {"kind": "SNEAKY_ROUTE", "role": "candidate", "coverage": [],
             "statement_template": "x"}]
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(contract=contract)

    def test_unreachable_required_coverage_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        del contract["generation_rules"]["by_dimension_extra"]["DX-U"]
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(contract=contract)  # existing_thing becomes unreachable

    def test_empty_gap_state_is_refused(self) -> None:
        with self.assertRaises(ENGINE.PossibilityError):
            self.gen(gap={"results": {}})

    # --- independent recomputation catches authored injection ---

    def test_verifier_matches_engine_on_clean_inputs(self) -> None:
        register = self.gen()
        diffs = VERIFIER.verify_against(register, CONTRACT, GAP_STATE, REALITY)
        self.assertEqual([], diffs)

    def test_verifier_catches_injected_authored_possibility(self) -> None:
        register = self.gen()
        register["possibilities"].append({
            "possibility_id": "POS-DX-U-TELEPORT_BY_MAGIC",
            "kind": "TELEPORT_BY_MAGIC", "role": "candidate",
            "generated_from_dimension": "DX-U",
            "dimension_outcome": "GAP_UNDETERMINED", "dimension_reason": "x",
            "statement": "teleport it", "basis_reality_assertions": ["A-SUP"],
            "basis_capability_claims": [], "coverage": [],
            "non_claims": list(ENGINE.NON_CLAIMS)})
        register["possibility_count"] += 1
        diffs = VERIFIER.verify_against(register, CONTRACT, GAP_STATE, REALITY)
        self.assertTrue(any("TELEPORT_BY_MAGIC" in d for d in diffs))

    def test_verifier_catches_removed_possibility(self) -> None:
        register = self.gen()
        register["possibilities"] = register["possibilities"][1:]
        register["possibility_count"] -= 1
        diffs = VERIFIER.verify_against(register, CONTRACT, GAP_STATE, REALITY)
        self.assertNotEqual([], diffs)

    def test_verifier_catches_mutated_statement(self) -> None:
        register = self.gen()
        register["possibilities"][0]["statement"] += " and it is definitely feasible"
        diffs = VERIFIER.verify_against(register, CONTRACT, GAP_STATE, REALITY)
        self.assertNotEqual([], diffs)

    # --- domain erasure of the universal files ---

    def test_universal_files_are_domain_erased(self) -> None:
        forbidden = re.compile(
            r"(?i)\b(herschel|spire|harness|connector|pin|ncr|eicd|catia|autodesk|"
            r"siemens|dassault|cad|cae|bim|plm|f-35|f35|f135)\b")
        # This test file is exempt for exactly one reason: it must name the
        # forbidden terms in order to scan for them. The shipped universal
        # files (engine and verifier) must be clean.
        for name in ("possibility_engine_v10.py", "verify_possibility_v10.py"):
            text = (HERE / name).read_text(encoding="utf-8")
            self.assertIsNone(forbidden.search(text), msg=name)


if __name__ == "__main__":
    unittest.main()
