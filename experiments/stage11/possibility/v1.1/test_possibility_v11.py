from __future__ import annotations

import copy
import importlib.util
import json
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]

def mod(name, filename):
    spec = importlib.util.spec_from_file_location(name, HERE / filename)
    value = importlib.util.module_from_spec(spec); spec.loader.exec_module(value)
    return value

E = mod("p11e", "possibility_engine_v11.py")
V = mod("p11v", "verify_possibility_v11.py")
GAP = json.loads((ROOT / "experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json").read_text(encoding="utf-8"))

class Tests(unittest.TestCase):
    def test_positive_and_independent(self):
        state = E.derive(GAP)
        self.assertEqual([], V.verify(state, GAP))
        self.assertEqual("UNDERDETERMINED", state["stage_verdict"])
    def test_arbitrary_structurally_valid_route_rejected(self):
        state = E.derive(GAP)
        state["records"].append(copy.deepcopy(state["records"][0]))
        state["records"][-1]["possibility_id"] = "P11-D1-ARBITRARY"
        state["records"][-1]["operator"] = "ARBITRARY_AUTHORED_ROUTE"
        self.assertTrue(V.verify(state, GAP))
    def test_free_prose_rejected(self):
        state = E.derive(GAP); state["records"][0]["statement"] = "invented"
        self.assertTrue(V.verify(state, GAP))
    def test_mutated_basis_rejected(self):
        state = E.derive(GAP); state["records"][0]["basis"]["reality_assertions"] = ["FAKE"]
        self.assertTrue(V.verify(state, GAP))
    def test_mutated_proof_rejected(self):
        state = E.derive(GAP); state["records"][0]["derivation"]["rule"] = "FAKE"
        self.assertTrue(V.verify(state, GAP))
    def test_unknown_input_outcome_refused(self):
        gap = copy.deepcopy(GAP); gap["results"]["D1"]["outcome"] = "MAGIC"
        with self.assertRaises(E.PossibilityV11Error): E.derive(gap)
    def test_contract_cannot_supply_generation_rules(self):
        contract = json.loads((HERE / "POSSIBILITY-CONTRACT-v1.1.json").read_text())
        self.assertNotIn("generation_rules", contract)
        self.assertNotIn("statement_template", json.dumps(contract))
    def test_current_input_cannot_claim_discovery(self):
        state = E.derive(GAP)
        self.assertFalse(state["coverage"]["evidence_derived_existing_solution"])
        self.assertFalse(state["coverage"]["evidence_derived_non_obvious_alternative"])

if __name__ == "__main__": unittest.main()
