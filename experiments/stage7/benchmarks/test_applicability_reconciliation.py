from __future__ import annotations

import copy
import importlib.util
import json
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[2]
SPEC = importlib.util.spec_from_file_location("reconcile_applicability", HERE / "reconcile_applicability.py")
module = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = module
SPEC.loader.exec_module(module)


class ApplicabilityReconciliationTests(unittest.TestCase):
    def setUp(self):
        self.registry = json.loads((HERE / "applicability-v0.2.json").read_text(encoding="utf-8"))

    def test_all_twenty_states_match_bound_development_manifest(self):
        report = module.validate(PROJECT, self.registry)
        self.assertTrue(report["valid"])
        self.assertEqual({"total":20,"run":5,"pass":5,"fail":0,"not_applicable":2,"blocked_not_run":13,"c6_pass":False}, report["summary"])

    def test_stale_not_run_for_a_pass_is_rejected(self):
        candidate = copy.deepcopy(self.registry)
        next(item for item in candidate["questions"] if item["question_id"] == "Q-HISTORY-COST")["run_state"] = "NOT_RUN"
        with self.assertRaisesRegex(module.ReconciliationError, "state/verdict mismatch"):
            module.validate(PROJECT, candidate)

    def test_conflict_scope_cannot_imply_multi_writer_proof(self):
        candidate = copy.deepcopy(self.registry)
        next(item for item in candidate["questions"] if item["question_id"] == "Q-CONFLICT-BEHAVIOR")["scope_note"] = "PASS"
        with self.assertRaisesRegex(module.ReconciliationError, "scope note missing"):
            module.validate(PROJECT, candidate)


if __name__ == "__main__":
    unittest.main()
