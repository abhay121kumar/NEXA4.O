"""Detection-power tests for the Stages 11-16 chain engine."""

from __future__ import annotations

import importlib.util
import unittest
from pathlib import Path


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("chain_engine_v10", HERE / "chain_engine_v10.py")
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MODULE)

GAPS = {"D1", "D2"}
ASSERTS = {"A-1": {"status": "SUPPORTED"}, "A-2": {"status": "LEGAL_ACCESS_STATUS_UNDETERMINED"}}


def pos(pid="P-1", **kw):
    base = {"possibility_id": pid, "solve_class": "CREATE_BOUNDED", "status": "PROPOSED",
            "addresses_gap_dimensions": ["D1"], "basis_assertions": ["A-1"]}
    base.update(kw)
    return base


class ChainEngineTests(unittest.TestCase):
    def test_clean_possibility_passes(self) -> None:
        self.assertEqual([], MODULE.validate_possibilities({"possibilities": [pos()]}, GAPS, set(ASSERTS)))

    def test_unresolved_gap_trace_is_red(self) -> None:
        failures = MODULE.validate_possibilities({"possibilities": [pos(addresses_gap_dimensions=["D-NOPE"])]}, GAPS, set(ASSERTS))
        self.assertIn("UNRESOLVED_TRACE:addresses_gap_dimensions:D-NOPE", {f["reason"] for f in failures})

    def test_ranking_at_stage_11_is_red(self) -> None:
        failures = MODULE.validate_possibilities({"possibilities": [pos(rank=1)]}, GAPS, set(ASSERTS))
        self.assertIn("RANKING_FORBIDDEN_AT_STAGE_11", {f["reason"] for f in failures})

    def test_selected_status_is_red(self) -> None:
        failures = MODULE.validate_possibilities({"possibilities": [pos(status="SELECTED")]}, GAPS, set(ASSERTS))
        self.assertIn("POSSIBILITY_MUST_BE_PROPOSED_NOT_SELECTED", {f["reason"] for f in failures})

    def test_constraint_without_provenance_is_red(self) -> None:
        failures = MODULE.validate_constraints({"constraints": [{"constraint_id": "C-1", "provenance": []}]}, set(ASSERTS), set())
        self.assertIn("CONSTRAINT_WITHOUT_PROVENANCE", {f["reason"] for f in failures})

    def test_false_quantitative_relation_is_red(self) -> None:
        failures = MODULE.validate_constraints({"constraints": [{
            "constraint_id": "C-2", "provenance": ["A-1"], "kind": "QUANTITATIVE_RECORD",
            "recorded_relation": {"left": 40000, "op": ">", "right": 43000}}]}, set(ASSERTS), set())
        self.assertIn("QUANTITATIVE_RELATION_DOES_NOT_HOLD:40000.0>43000.0", {f["reason"] for f in failures})

    def test_true_quantitative_relation_passes(self) -> None:
        failures = MODULE.validate_constraints({"constraints": [{
            "constraint_id": "C-3", "provenance": ["A-1"], "kind": "QUANTITATIVE_RECORD",
            "recorded_relation": {"left": 43000, "op": ">=", "right": 40000}}]}, set(ASSERTS), set())
        self.assertEqual([], failures)

    def test_evidence_grades_are_computed_from_statuses(self) -> None:
        grades = MODULE.compute_evidence_grades(
            {"possibilities": [pos(), pos(pid="P-2", basis_assertions=["A-2"]), pos(pid="P-3", basis_assertions=[])]},
            ASSERTS)
        self.assertEqual({"P-1": "ESTABLISHED_BASIS", "P-2": "UNDETERMINED_DEPENDENT", "P-3": "NO_ASSERTION_BASIS"}, grades)

    def test_nexa_external_action_true_is_red(self) -> None:
        failures = MODULE.validate_authority({"authorities": [
            {"authority_id": "AU-1", "holder": "OWNER", "consulted": True},
            {"authority_id": "AU-2", "holder": "NEXA", "external_action_permitted": True, "consulted": True}]})
        self.assertIn("NEXA_EXTERNAL_ACTION_MUST_BE_FALSE", {f["reason"] for f in failures})

    def test_direction_holds_when_everything_is_gated(self) -> None:
        result = MODULE.determine_direction(
            {"possibilities": [pos()]},
            {"consequences": [{"consequence_id": "Q-1", "of_possibilities": ["P-1"], "requires_owner_decision": True}]},
            {}, {"P-1": "ESTABLISHED_BASIS"})
        self.assertEqual("HOLD", result["direction"])
        self.assertIn("OWNER_DECISION:Q-1", result["owner_choices"]["P-1"])

    def test_direction_proceeds_only_with_ungated_route(self) -> None:
        result = MODULE.determine_direction(
            {"possibilities": [pos()]}, {"consequences": []}, {}, {"P-1": "ESTABLISHED_BASIS"})
        self.assertEqual("PROCEED_CANDIDATES", result["direction"])
        self.assertEqual(["P-1"], result["executable_now"])

    def test_no_change_route_cannot_make_direction_proceed(self) -> None:
        result = MODULE.determine_direction(
            {"possibilities": [pos(pid="P-NC", solve_class="NO_CHANGE"),
                               pos(pid="P-GATED")]},
            {"consequences": [{"consequence_id": "Q-1", "of_possibilities": ["P-GATED"], "requires_owner_decision": True}]},
            {}, {"P-NC": "ESTABLISHED_BASIS", "P-GATED": "ESTABLISHED_BASIS"})
        self.assertEqual("HOLD", result["direction"])
        self.assertEqual(["P-NC"], result["no_change_context"])

    def test_undetermined_evidence_gates_the_route(self) -> None:
        result = MODULE.determine_direction(
            {"possibilities": [pos()]}, {"consequences": []}, {}, {"P-1": "UNDETERMINED_DEPENDENT"})
        self.assertEqual("HOLD", result["direction"])


if __name__ == "__main__":
    unittest.main()
