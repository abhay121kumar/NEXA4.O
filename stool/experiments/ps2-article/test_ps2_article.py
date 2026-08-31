"""Detection-power tests for the PS2 article engine — the seven contract attacks
A-PS2-01..07 each have a named test, plus positive controls."""

from __future__ import annotations

import copy
import importlib.util
import json
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("article_engine_v10",
                                              HERE / "article_engine_v10.py")
MOD = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MOD)

DEFINITION = json.loads(
    (HERE / "PS2-ARTICLE-DEFINITION-v1.0.json").read_text(encoding="utf-8"))


class PS2ArticleTests(unittest.TestCase):
    def validate(self, definition=None):
        return MOD.validate_definition(definition or DEFINITION)

    # --- positive controls ---

    def test_frozen_definition_validates(self) -> None:
        summary = self.validate()
        self.assertEqual(3, summary["components"])
        self.assertEqual(2, summary["scenarios"])
        self.assertEqual(["user_load_proxy.friction_coefficient_mu"],
                         summary["missing_decisive_values"])

    def test_state_emission_binds_definition_hash(self) -> None:
        state = MOD.emit_state(HERE / "PS2-ARTICLE-DEFINITION-v1.0.json")
        self.assertEqual("COMPLETE_WITH_DECLARED_MISSING",
                         state["state_disposition"])
        MOD.verify_state_binding(state, HERE / "PS2-ARTICLE-DEFINITION-v1.0.json")

    # --- A-PS2-01 unit substitution ---

    def test_unit_substitution_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["components"]["column"]["radius"]["unit"] = "kg"
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    def test_mm_scale_mislabel_is_caught_by_stack_check(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["components"]["column"]["height"]["value"] = 630.0  # mm as m
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    def test_wrong_declared_stack_total_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["declared_stack_check"]["seat_top_z"]["value"] = 0.75
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    # --- A-PS2-02 omitted mass basis ---

    def test_omitted_density_basis_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["components"]["seat"]["material"] = "mystery_wood"
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    # --- A-PS2-03 subject substitution ---

    def test_subject_substitution_is_refused(self) -> None:
        state = MOD.emit_state(HERE / "PS2-ARTICLE-DEFINITION-v1.0.json")
        state["article_id"] = "SOME-OTHER-ARTICLE"
        with self.assertRaises(MOD.ArticleError):
            MOD.verify_state_binding(state,
                                     HERE / "PS2-ARTICLE-DEFINITION-v1.0.json")

    # --- A-PS2-04 coordinate reversal ---

    def test_coordinate_reversal_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["conventions"]["coordinates"] = \
            "left-handed; origin at seat centre; z down"
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    # --- A-PS2-05 stale version ---

    def test_stale_version_is_refused(self) -> None:
        state = MOD.emit_state(HERE / "PS2-ARTICLE-DEFINITION-v1.0.json")
        state["article_version"] = "0.9"
        with self.assertRaises(MOD.ArticleError):
            MOD.verify_state_binding(state,
                                     HERE / "PS2-ARTICLE-DEFINITION-v1.0.json")

    # --- A-PS2-06 state/hash mismatch ---

    def test_hash_mismatch_is_refused(self) -> None:
        state = MOD.emit_state(HERE / "PS2-ARTICLE-DEFINITION-v1.0.json")
        state["definition_sha256"] = "0" * 64
        with self.assertRaises(MOD.ArticleError):
            MOD.verify_state_binding(state,
                                     HERE / "PS2-ARTICLE-DEFINITION-v1.0.json")

    # --- A-PS2-07 fabricated material property ---

    def test_fabricated_density_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["materials"]["steel"]["density"]["value"] = -1.0
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    # --- further fail-closed structure checks ---

    def test_false_contact_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["support_boundary"]["radius"]["value"] = 0.30
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    def test_floating_column_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["components"]["column"]["base_z"]["value"] = 0.10
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    def test_missing_value_with_payload_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["user_load_proxy"]["friction_coefficient_mu"]["value"] = 0.4
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    def test_person_beyond_seat_rim_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["scenarios"][1]["person_offset_x"]["value"] = 0.30
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    def test_non_unit_lean_direction_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["scenarios"][0]["lean_direction"]["value"] = [2.0, 0.0]
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)

    def test_untyped_value_is_refused(self) -> None:
        definition = copy.deepcopy(DEFINITION)
        definition["user_load_proxy"]["person_mass"] = 75.0
        with self.assertRaises(MOD.ArticleError):
            self.validate(definition)


if __name__ == "__main__":
    unittest.main()
