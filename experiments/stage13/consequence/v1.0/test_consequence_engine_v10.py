"""Detection-power tests for the Stage 13 consequence engine v1.0.

Synthetic fixtures only. Each audited checkpoint-6 defect has a named test:
authored/arbitrary consequences (impossible + verifier-caught), missing graph
provenance (unknown possibility/constraint refused), surprise computed not
asserted, and edge-removal falsification that can itself fail.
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


ENGINE = _load("consequence_engine_v10")
VERIFIER = _load("verify_consequence_v10")

REGISTER = {"possibilities": [
    {"possibility_id": "POS-DA-MAKE", "kind": "MAKE", "role": "candidate",
     "generated_from_dimension": "DA"},
    {"possibility_id": "POS-DB-FIND", "kind": "FIND", "role": "candidate",
     "generated_from_dimension": "DB"},
    {"possibility_id": "POS-DA-NONE", "kind": "NO_CHANGE", "role": "context",
     "generated_from_dimension": "DA"},
]}
CONSTRAINT_STATE = {
    "constraints": [
        {"constraint_id": "CON-P", "provenance": {
            "type": "reality_verdict", "assertion_id": "A-B",
            "required_verdict": "UNDETERMINED_SEMANTIC_PRESENCE"}},
        {"constraint_id": "CON-G", "provenance": {
            "type": "governance_document", "path": "x", "sha256": "0" * 64}},
    ],
    "per_possibility_constraints": {
        "POS-DA-MAKE": ["CON-P", "CON-G"],
        "POS-DB-FIND": ["CON-G"],
        "POS-DA-NONE": [],
    },
}
GAP_STATE = {"results": {
    "DA": {"outcome": "GAP_UNDETERMINED",
           "trace": {"reality_assertions": ["A-A"], "capability_claims": []}},
    "DB": {"outcome": "GAP_UNDETERMINED",
           "trace": {"reality_assertions": ["A-B"], "capability_claims": []}},
}}
CONTRACT = {"implication_templates": {
    "CON-P": {"statement_template":
              "{possibility_id} inherits the undetermined condition behind "
              "{constraint_id}", "uncertainty": "bounded"},
    "CON-G": {"statement_template":
              "{possibility_id} stops at proposal under {constraint_id}",
              "uncertainty": "bounded"},
}}


class ConsequenceEngineTests(unittest.TestCase):
    def derive(self, contract=CONTRACT, register=REGISTER,
               state=CONSTRAINT_STATE, gap=GAP_STATE):
        return ENGINE.derive(contract, register, state, gap)

    # --- positive control ---

    def test_positive_control(self) -> None:
        out = self.derive()
        self.assertEqual(3, out["consequence_count"])
        by_id = {c["consequence_id"]: c for c in out["consequences"]}
        # CON-P originates from A-B which belongs to DB; applied to a DA
        # possibility -> machine-computed cross-dimension surprise
        self.assertTrue(by_id["CSQ-POS-DA-MAKE--CON-P"]["responsible_surprise"])
        # governance constraint has no reality dimension -> never a surprise
        self.assertFalse(by_id["CSQ-POS-DA-MAKE--CON-G"]["responsible_surprise"])
        self.assertFalse(by_id["CSQ-POS-DB-FIND--CON-G"]["responsible_surprise"])
        self.assertEqual(1, out["surprise_count"])
        for c in out["consequences"]:
            self.assertEqual(2, len(c["edge_path"]))
            self.assertEqual(1, len(c["relevance_path"]))

    def test_determinism(self) -> None:
        import json as _json
        self.assertEqual(_json.dumps(self.derive(), sort_keys=True),
                         _json.dumps(self.derive(), sort_keys=True))

    def test_verifier_matches_engine(self) -> None:
        out = self.derive()
        self.assertEqual([], VERIFIER.verify_against(
            out, CONTRACT, REGISTER, CONSTRAINT_STATE, GAP_STATE))

    # --- checkpoint-6 defect class ---

    def test_unknown_possibility_in_state_is_refused(self) -> None:
        state = copy.deepcopy(CONSTRAINT_STATE)
        state["per_possibility_constraints"]["POS-GHOST"] = ["CON-P"]
        with self.assertRaises(ENGINE.ConsequenceError):
            self.derive(state=state)

    def test_unknown_constraint_in_state_is_refused(self) -> None:
        state = copy.deepcopy(CONSTRAINT_STATE)
        state["per_possibility_constraints"]["POS-DA-MAKE"].append("CON-GHOST")
        with self.assertRaises(ENGINE.ConsequenceError):
            self.derive(state=state)

    def test_missing_template_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        del contract["implication_templates"]["CON-G"]
        with self.assertRaises(ENGINE.ConsequenceError):
            self.derive(contract=contract)

    def test_context_possibility_with_constraint_is_refused(self) -> None:
        state = copy.deepcopy(CONSTRAINT_STATE)
        state["per_possibility_constraints"]["POS-DA-NONE"] = ["CON-G"]
        with self.assertRaises(ENGINE.ConsequenceError):
            self.derive(state=state)

    def test_no_surprise_derivable_is_fail_closed(self) -> None:
        gap = copy.deepcopy(GAP_STATE)
        gap["results"]["DB"]["trace"]["reality_assertions"] = []
        gap["results"]["DA"]["trace"]["reality_assertions"] = ["A-A", "A-B"]
        # now CON-P's assertion A-B maps to DA = same dimension -> no surprise
        with self.assertRaises(ENGINE.ConsequenceError):
            self.derive(gap=gap)

    def test_verifier_catches_injected_arbitrary_consequence(self) -> None:
        out = self.derive()
        out["consequences"].append({
            "consequence_id": "CSQ-POS-DA-MAKE--CON-MOON",
            "possibility_id": "POS-DA-MAKE", "constraint_id": "CON-MOON",
            "statement": "an arbitrary catastrophic outcome",
            "responsible_surprise": True})
        diffs = VERIFIER.verify_against(out, CONTRACT, REGISTER,
                                        CONSTRAINT_STATE, GAP_STATE)
        self.assertTrue(any("CON-MOON" in d for d in diffs))

    def test_verifier_catches_flipped_surprise_flag(self) -> None:
        out = self.derive()
        for c in out["consequences"]:
            c["responsible_surprise"] = True
        diffs = VERIFIER.verify_against(out, CONTRACT, REGISTER,
                                        CONSTRAINT_STATE, GAP_STATE)
        self.assertNotEqual([], diffs)

    # --- edge-removal falsification ---

    def test_edge_removal_makes_consequence_disappear(self) -> None:
        out = self.derive()
        surprise = next(c for c in out["consequences"]
                        if c["responsible_surprise"])
        record = ENGINE.falsify_by_edge_removal(
            CONTRACT, REGISTER, CONSTRAINT_STATE, GAP_STATE, surprise)
        self.assertIn(record["outcome"].split(":")[0],
                      {"DISAPPEARED", "UNDETERMINED_AFTER_REMOVAL"})

    def test_falsification_refuses_absent_edge(self) -> None:
        out = self.derive()
        fake = dict(next(c for c in out["consequences"]
                         if c["responsible_surprise"]))
        fake["constraint_id"] = "CON-G"
        fake["possibility_id"] = "POS-DA-NONE"
        with self.assertRaises(ENGINE.ConsequenceError):
            ENGINE.falsify_by_edge_removal(CONTRACT, REGISTER, CONSTRAINT_STATE,
                                           GAP_STATE, fake)

    def test_falsifier_fails_when_consequence_survives(self) -> None:
        # a broken derive that ignores the graph must make falsification fail
        out = self.derive()
        surprise = next(c for c in out["consequences"]
                        if c["responsible_surprise"])
        original = ENGINE.derive
        try:
            ENGINE.derive = lambda *a, **k: out  # graph-insensitive derivation
            with self.assertRaises(ENGINE.ConsequenceError):
                ENGINE.falsify_by_edge_removal(CONTRACT, REGISTER,
                                               CONSTRAINT_STATE, GAP_STATE,
                                               surprise)
        finally:
            ENGINE.derive = original

    # --- domain erasure ---

    def test_universal_files_are_domain_erased(self) -> None:
        forbidden = re.compile(
            r"(?i)\b(herschel|spire|harness|connector|pin|ncr|eicd|catia|autodesk|"
            r"siemens|dassault|cad|cae|bim|plm|f-35|f35|f135)\b")
        for name in ("consequence_engine_v10.py", "verify_consequence_v10.py"):
            text = (HERE / name).read_text(encoding="utf-8")
            self.assertIsNone(forbidden.search(text), msg=name)


if __name__ == "__main__":
    unittest.main()
