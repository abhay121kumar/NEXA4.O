"""Detection-power tests for the v1.1 article engine — all v1.0 attack
coverage (A-PS2-01..07) plus the review-2026-08-31 regressions: DERIVED
custody enforcement, closed formula vocabulary, load-plane consistency, and
refusal of the superseded v1.0 definition."""

from __future__ import annotations

import copy
import importlib.util
import json
import shutil
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
TMP = HERE / "_test_tmp_v11"


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ENGINE = _load("article_engine_v11", HERE)
DEFINITION_V11 = HERE / "PS2-ARTICLE-DEFINITION-v1.1.json"
DEFINITION_V10 = HERE / "PS2-ARTICLE-DEFINITION-v1.0.json"


class PS2ArticleV11Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        TMP.mkdir(exist_ok=True)
        cls.definition = json.loads(DEFINITION_V11.read_text(encoding="utf-8"))

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def write(self, definition: dict) -> Path:
        path = TMP / "definition.json"
        path.write_text(json.dumps(definition), encoding="utf-8")
        return path

    def assertRefused(self, definition: dict, fragment: str) -> None:
        with self.assertRaises(ENGINE.ArticleError) as ctx:
            ENGINE.validate_definition(definition)
        self.assertIn(fragment, str(ctx.exception))

    # --- positive control ---

    def test_positive_control_v11_definition_validates(self) -> None:
        state = ENGINE.emit_state(DEFINITION_V11)
        self.assertEqual("COMPLETE_WITH_DECLARED_MISSING",
                         state["state_disposition"])
        self.assertEqual(["user_load_proxy.friction_coefficient_mu"],
                         state["missing_decisive_values"])
        self.assertEqual("1.1", state["article_version"])

    # --- review regression: derivation custody ---

    def test_derived_without_custody_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["components"]["base"]["base_z"]["status"] = "DERIVED"
        self.assertRefused(definition, "derivation custody violation")

    def test_derived_with_unknown_formula_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        field = definition["components"]["base"]["base_z"]
        field["status"] = "DERIVED"
        field["formula_id"] = "F-DENSITY-SCALE"
        field["operand_ids"] = ["x"]
        self.assertRefused(definition, "not in the contract's formula "
                                       "vocabulary")

    def test_derived_density_via_mass_formula_is_refused(self) -> None:
        # the exact Proposal-2 forgery shape from the 2026-08-31 review:
        # a density (kg/m^3) claiming derivation through F-MASS (outputs kg)
        definition = copy.deepcopy(self.definition)
        definition["materials"]["column_variant"] = {
            "density": {"value": 12100.93, "unit": "kg/m^3",
                        "status": "DERIVED", "formula_id": "F-MASS",
                        "operand_ids": ["materials.steel.density",
                                        "column_mass_scale"],
                        "provenance": "forged"}}
        self.assertRefused(definition, "formula output-unit violation")

    def test_superseded_v10_definition_is_refused(self) -> None:
        v10 = json.loads(DEFINITION_V10.read_text(encoding="utf-8"))
        self.assertRefused(v10, "stale or foreign definition schema")

    def test_no_uncustodied_derived_value_remains_in_v11(self) -> None:
        # mechanical sweep: any DERIVED anywhere must carry custody
        found = []

        def sweep(obj, path=""):
            if isinstance(obj, dict):
                if obj.get("status") == "DERIVED" and (
                        not obj.get("formula_id") or not obj.get("operand_ids")):
                    found.append(path)
                for key, value in obj.items():
                    sweep(value, f"{path}/{key}")
            elif isinstance(obj, list):
                for i, item in enumerate(obj):
                    sweep(item, f"{path}[{i}]")

        sweep(self.definition)
        self.assertEqual([], found)

    # --- review regression: load-plane consistency ---

    def test_load_height_differing_from_seat_top_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["scenarios"][0]["force_height_z"]["value"] = 0.9
        self.assertRefused(definition, "load-plane inconsistency")

    # --- carried v1.0 attack coverage (A-PS2-01..07) ---

    def test_a01_unit_substitution_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["components"]["base"]["radius"]["unit"] = "mm"
        self.assertRefused(definition, "unit substitution")

    def test_a02_missing_value_carrying_value_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["user_load_proxy"]["friction_coefficient_mu"]["value"] = 0.3
        self.assertRefused(definition, "MISSING value carries a value")

    def test_a03_subject_substitution_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["article_id"] = "SOME-OTHER-ARTICLE"
        self.assertRefused(definition, "subject substitution")

    def test_a04_coordinate_reversal_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["conventions"]["coordinates"] = "left-handed; z down"
        self.assertRefused(definition, "coordinate convention")

    def test_a06_state_hash_mismatch_is_refused(self) -> None:
        path = self.write(copy.deepcopy(self.definition))
        state = {"article_id": "PS001-STOOL-BENCHMARK",
                 "article_version": self.definition["article_version"],
                 "definition_sha256": "0" * 64}
        with self.assertRaises(ENGINE.ArticleError):
            ENGINE.verify_state_binding(state, path)

    def test_a07_fabricated_material_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["components"]["column"]["material"] = "unobtainium"
        self.assertRefused(definition, "fabricated material")

    def test_stack_inconsistency_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["components"]["column"]["height"]["value"] = 0.5
        with self.assertRaises(ENGINE.ArticleError):
            ENGINE.validate_definition(definition)

    def test_false_contact_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["support_boundary"]["radius"]["value"] = 0.30
        self.assertRefused(definition, "false contact")

    def test_person_beyond_seat_rim_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["scenarios"][1]["person_offset_x"]["value"] = 0.18
        self.assertRefused(definition, "beyond the seat rim")


if __name__ == "__main__":
    unittest.main()
