"""Detection-power tests for the corrected Stage 10 gap engine v1.1.

Every audited v1.0 defect has a named test that would turn red if the defect were
reintroduced:

- an undetermined or absent-from-corpus reality can never become GAP_ESTABLISHED;
- a v1.0-style ``gap_if_absent`` contract is refused before any dimension runs;
- purpose-element resolution is separate from desired-condition satisfaction, so a
  family/variant collapse attempt fails;
- only the exact typed Run-2 verdict vocabulary counts (legacy/forged statuses are
  fail-closed undetermined);
- the mandatory "nothing needs changing" answer remains reachable and the answer
  flips when the mapped reality flips.
"""

from __future__ import annotations

import copy
import importlib.util
import unittest
from pathlib import Path


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("gap_engine_v11", HERE / "gap_engine_v11.py")
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MODULE)

REALITY = {"assertions": [
    {"assertion_id": "A-SUP", "evidence_verdict": "SUPPORTED_AS_SOURCE_LITERAL"},
    {"assertion_id": "A-SUP2", "evidence_verdict": "SUPPORTED_AS_SOURCE_LITERAL"},
    {"assertion_id": "A-UNDP", "evidence_verdict": "UNDETERMINED_SEMANTIC_PRESENCE"},
    {"assertion_id": "A-UNDL", "evidence_verdict": "LEGAL_ACCESS_STATUS_UNDETERMINED"},
    {"assertion_id": "A-LEGACY", "evidence_verdict": "SUPPORTED"},
    {"assertion_id": "A-FORGED", "evidence_verdict": "NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS"},
    {"assertion_id": "A-MALFORMED"},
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


class GapEngineV11Tests(unittest.TestCase):
    def one(self, dimension, reality=REALITY, capability=None):
        return MODULE.run({"dimensions": [dimension]}, reality, capability)["results"]["D-T"]

    # --- audit correction 1: absence/undetermined can never establish a gap ---

    def test_v10_style_absence_contract_is_refused(self) -> None:
        with self.assertRaises(MODULE.GapError):
            MODULE.run({"dimensions": [dim(gap_if_absent=["A-UNDP"])]}, REALITY, None)

    def test_undetermined_semantic_presence_yields_undetermined(self) -> None:
        result = self.one(dim(undetermined_if_undetermined=["A-UNDP"],
                              undetermined_reason="DESIRED_DELIVERABLE_EXISTENCE_UNDETERMINED"))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])
        self.assertEqual("DESIRED_DELIVERABLE_EXISTENCE_UNDETERMINED", result["reason"])

    def test_legal_undetermined_yields_undetermined(self) -> None:
        result = self.one(dim(undetermined_if_undetermined=["A-UNDL"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])

    def test_no_reality_dimension_outcome_is_ever_established(self) -> None:
        for aid in ("A-SUP", "A-UNDP", "A-UNDL", "A-LEGACY", "A-FORGED",
                    "A-MALFORMED", "A-NOT-THERE"):
            for field in ("satisfied_if_supported", "undetermined_if_undetermined"):
                result = self.one(dim(**{field: [aid]}))
                self.assertNotEqual("GAP_ESTABLISHED", result["outcome"],
                                    msg=f"{field}:{aid}")

    def test_structural_guard_catches_an_established_reality_result(self) -> None:
        broken = copy.deepcopy(MODULE.determine)

        def forged(dimension, reality, capability):
            return {"outcome": "GAP_ESTABLISHED", "reason": "forged", "trace": {}}

        original = MODULE.determine
        MODULE.determine = forged
        try:
            with self.assertRaises(MODULE.GapError):
                MODULE.run({"dimensions": [dim()]}, REALITY, None)
        finally:
            MODULE.determine = original
        del broken

    # --- audit correction 2: family identity vs variant/version/configuration ---

    def test_family_satisfaction_is_reachable_no_change_answer(self) -> None:
        result = self.one(dim(satisfied_if_supported=["A-SUP", "A-SUP2"]))
        self.assertEqual("PURPOSE_ALREADY_SATISFIED", result["outcome"])

    def test_variant_resolution_with_no_resolving_assertion_is_undetermined(self) -> None:
        result = self.one(dim(kind="PURPOSE_ELEMENT_RESOLUTION",
                              resolution_assertions=[],
                              unresolved_reason="PURPOSE_VARIANT_VERSION_CONFIGURATION_UNRESOLVED"))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])
        self.assertEqual("PURPOSE_VARIANT_VERSION_CONFIGURATION_UNRESOLVED", result["reason"])

    def test_collapse_attempt_family_support_cannot_resolve_variant(self) -> None:
        # supported family assertions declared as the variant's resolution basis
        # do resolve ONLY if the contract explicitly names them; an empty
        # resolution list stays undetermined even while family support exists.
        family = self.one(dim(dimension_id="D-T", satisfied_if_supported=["A-SUP"]))
        self.assertEqual("PURPOSE_ALREADY_SATISFIED", family["outcome"])
        variant = self.one(dim(kind="PURPOSE_ELEMENT_RESOLUTION", resolution_assertions=[]))
        self.assertEqual("GAP_UNDETERMINED", variant["outcome"])

    def test_resolution_kind_with_undetermined_basis_is_undetermined(self) -> None:
        result = self.one(dim(kind="PURPOSE_ELEMENT_RESOLUTION",
                              resolution_assertions=["A-UNDP"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])

    # --- typed vocabulary is exact; legacy/forged statuses are fail-closed ---

    def test_legacy_supported_status_does_not_satisfy(self) -> None:
        result = self.one(dim(satisfied_if_supported=["A-LEGACY"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])
        self.assertIn("UNRECOGNIZED_STATUS", result["reason"])

    def test_legacy_absence_status_does_not_establish_or_satisfy(self) -> None:
        result = self.one(dim(undetermined_if_undetermined=["A-FORGED"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])
        self.assertIn("UNRECOGNIZED_STATUS", result["reason"])

    def test_malformed_verdict_is_fail_closed(self) -> None:
        result = self.one(dim(satisfied_if_supported=["A-MALFORMED"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])

    # --- shared fail-closed behaviour ---

    def test_missing_mapped_assertion_is_undetermined_not_gap(self) -> None:
        result = self.one(dim(satisfied_if_supported=["A-NOT-THERE"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])
        self.assertIn("MAPPED_REALITY_ASSERTION_MISSING", result["reason"])

    def test_empty_reality_mapping_is_undetermined(self) -> None:
        result = self.one(dim())
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])
        self.assertIn("NO_MAPPED_REALITY_DECLARED", result["reason"])

    def test_flipping_reality_flips_the_answer(self) -> None:
        reality = copy.deepcopy(REALITY)
        result = self.one(dim(satisfied_if_supported=["A-UNDP"]), reality)
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])
        reality["assertions"][2]["evidence_verdict"] = "SUPPORTED_AS_SOURCE_LITERAL"
        result = self.one(dim(satisfied_if_supported=["A-UNDP"]), reality)
        self.assertEqual("PURPOSE_ALREADY_SATISFIED", result["outcome"])

    # --- capability dimension (the only lawful GAP_ESTABLISHED source) ---

    def test_capability_gap_from_accepted_record(self) -> None:
        result = self.one(dim(kind="CAPABILITY_VS_REQUIRED_BEHAVIOUR",
                              capability_claims=["P5-X"]), capability=CAPABILITY)
        self.assertEqual("GAP_ESTABLISHED", result["outcome"])
        self.assertIn("independently accepted", result["scope"])

    def test_capability_no_gap_when_demonstrated(self) -> None:
        capability = copy.deepcopy(CAPABILITY)
        capability["revised_entries"]["P5-X"]["claim_level_status"] = "DEMONSTRATED"
        result = self.one(dim(kind="CAPABILITY_VS_REQUIRED_BEHAVIOUR",
                              capability_claims=["P5-X"]), capability=capability)
        self.assertEqual("NO_GAP", result["outcome"])

    def test_missing_capability_input_is_undetermined(self) -> None:
        result = self.one(dim(kind="CAPABILITY_VS_REQUIRED_BEHAVIOUR",
                              capability_claims=["P5-X"]))
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])

    def test_unknown_capability_claim_is_undetermined(self) -> None:
        result = self.one(dim(kind="CAPABILITY_VS_REQUIRED_BEHAVIOUR",
                              capability_claims=["P5-NOPE"]), capability=CAPABILITY)
        self.assertEqual("GAP_UNDETERMINED", result["outcome"])

    def test_unknown_dimension_kind_is_refused(self) -> None:
        with self.assertRaises(MODULE.GapError):
            MODULE.run({"dimensions": [dim(kind="SOMETHING_ELSE")]}, REALITY, None)


if __name__ == "__main__":
    unittest.main()
