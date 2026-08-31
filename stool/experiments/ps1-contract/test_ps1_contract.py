"""Detection-power tests for the PS1 contract validator.

The real frozen contract must validate; every anti-repeat guard must be provably
able to fail on a mutated in-memory copy.
"""

from __future__ import annotations

import copy
import importlib.util
import json
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("validate_ps1_contract",
                                              HERE / "validate_ps1_contract.py")
MOD = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MOD)

CONTRACT = json.loads(
    (HERE / "PS001-PROOF-CONTRACT-v1.0.json").read_text(encoding="utf-8"))


class PS1ContractTests(unittest.TestCase):
    def test_frozen_contract_is_valid(self) -> None:
        result = MOD.validate(CONTRACT)
        self.assertEqual("VALID", result["status"])
        self.assertEqual(35, result["attacks"])

    def test_missing_section_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        del contract["prohibited_claims"]
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_authored_conclusion_key_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["formulas"]["F-TIP-MARGIN"]["expected_result"] = 42.0
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_nested_answer_key_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["derivation_rules"]["answer"] = "make the base wider"
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_revealed_live_expression_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["human_purpose_class"]["literal_live_expression"] = \
            "my stool feels tippy"
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_altered_output_vocabulary_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["output_vocabulary"].append("PROBABLY_FINE")
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_untyped_margin_threshold_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["formulas"]["F-STABILITY-VERDICT"]["margin_threshold"] = 5.0
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_missing_formula_assumptions_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        del contract["formulas"]["F-TIP-MARGIN"]["assumptions"]
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_thin_adversarial_family_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["adversarial_registry"] = [
            row for row in contract["adversarial_registry"]
            if not row["id"].startswith("A-PS6")]
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_duplicate_attack_id_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["adversarial_registry"].append(
            dict(contract["adversarial_registry"][0]))
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_invalid_candidate_bounds_are_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["derivation_rules"]["candidate_variable_space"][
            "base_radius_m"] = {"min": 0.4, "max": 0.2}
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_empty_prohibited_claims_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["prohibited_claims"] = []
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_3d_experience_wording_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["experience_requirements_4d"]["definition"] = \
            "an interactive 3D scene"
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_loose_tolerance_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["independent_verification"]["numeric_tolerance"][
            "relative"] = 0.5
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)

    def test_bad_unit_factor_is_refused(self) -> None:
        contract = copy.deepcopy(CONTRACT)
        contract["conventions"]["unit_conversions"]["mm"]["factor"] = 0
        with self.assertRaises(MOD.ContractError):
            MOD.validate(contract)


if __name__ == "__main__":
    unittest.main()
