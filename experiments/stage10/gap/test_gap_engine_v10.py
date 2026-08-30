"""Detection-power tests for the Stage 10 gap engine.

The engine must be able to say "nothing needs changing" (a P2R-03 completion
requirement), must flip its answer when the mapped reality flips, and must refuse to
manufacture a gap when the mapped reality is missing or undetermined.
"""

from __future__ import annotations

import copy
import importlib.util
import unittest
from pathlib import Path


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("gap_engine_v10", HERE / "gap_engine_v10.py")
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MODULE)

REALITY = {"assertions": [
    {"assertion_id": "A-SUP", "status": "SUPPORTED"},
    {"assertion_id": "A-ABS", "status": "NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS"},
    {"assertion_id": "A-UND", "status": "LEGAL_ACCESS_STATUS_UNDETERMINED"},
]}
CAPABILITY = {"revised_entries": {
    "P5-X": {"evidenced_token_count": 1, "required_token_count": 3,
             "claim_level_status": "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED"},
}}


def dim(**kw):
    base = {"dimension_id": "D-T", "title": "t", "purpose_element": "t",
            "kind": "DESIRED_CONDITION_VS_RECORDED_REALITY"}
    base.update(kw)
    return base


class GapEngineTests(unittest.TestCase):
    def one(self, dimension, reality=REALITY, capability=None):
        return MODULE.run({"dimensions": [dimension]}, reality, capability)["results"]["D-T"]

    def test_no_change_answer_is_reachable(self) -> None:
        result = self.one(dim(satisfied_if_supported=["A-SUP"]))
        self.assertEqual("PURPOSE_ALREADY_SATISFIED", result["outcome"])

    def test_absence_yields_scoped_gap(self) -> None:
        result = self.one(dim(gap_if_absent=["A-ABS"]))
        self.assertEqual("GAP_ESTABLISHED", result["outcome"])
        self.assertIn("admitted evidence", result["scope"])

    def test_flipping_reality_flips_the_answer(self) -> None:
        reality = copy.deepcopy(REALITY)
        reality["assertions"][1]["status"] = "SUPPORTED"
        result = self.one(dim(gap_if_absent=["A-ABS"], satisfied_if_supported=["A-ABS"]), reality)
        self.assertEqual("PURPOSE_ALREADY_SATISFIED", result["outcome"])

    def test_undetermined_reality_cannot_become_a_gap(self) -> None:
        result = self.one(dim(gap_if_absent=["A-ABS"], undetermined_if_undetermined=["A-UND"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])

    def test_missing_mapped_assertion_is_undetermined_not_gap(self) -> None:
        result = self.one(dim(gap_if_absent=["A-NOT-THERE"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])
        self.assertIn("MAPPED_REALITY_ASSERTION_MISSING", result["reason"])

    def test_capability_gap_from_accepted_record(self) -> None:
        result = self.one(dim(kind="CAPABILITY_VS_REQUIRED_BEHAVIOUR", capability_claims=["P5-X"]),
                          capability=CAPABILITY)
        self.assertEqual("GAP_ESTABLISHED", result["outcome"])

    def test_capability_no_gap_when_demonstrated(self) -> None:
        capability = copy.deepcopy(CAPABILITY)
        capability["revised_entries"]["P5-X"]["claim_level_status"] = "DEMONSTRATED"
        result = self.one(dim(kind="CAPABILITY_VS_REQUIRED_BEHAVIOUR", capability_claims=["P5-X"]),
                          capability=capability)
        self.assertEqual("NO_GAP", result["outcome"])

    def test_missing_capability_input_is_undetermined(self) -> None:
        result = self.one(dim(kind="CAPABILITY_VS_REQUIRED_BEHAVIOUR", capability_claims=["P5-X"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])


if __name__ == "__main__":
    unittest.main()
