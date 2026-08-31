"""Detection-power tests for the v1.2 article engine — semantic custody.
Includes the reviewer's exact forged-derivation attack (accepted by v1.1)
plus all carried v1.1/v1.0 coverage."""

from __future__ import annotations

import copy
import importlib.util
import json
import shutil
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
TMP = HERE / "_test_tmp_v12"


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ENGINE = _load("article_engine_v12", HERE)
DEFINITION_V12 = HERE / "PS2-ARTICLE-DEFINITION-v1.2.json"


class PS2ArticleV12Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        TMP.mkdir(exist_ok=True)
        cls.definition = json.loads(DEFINITION_V12.read_text(encoding="utf-8"))

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def assertRefused(self, definition: dict, fragment: str) -> None:
        with self.assertRaises(ENGINE.ArticleError) as ctx:
            ENGINE.validate_definition(definition)
        self.assertIn(fragment, str(ctx.exception))

    # --- positive controls ---

    def test_positive_control_v12_definition_validates(self) -> None:
        state = ENGINE.emit_state(DEFINITION_V12)
        self.assertEqual("COMPLETE_WITH_DECLARED_MISSING",
                         state["state_disposition"])
        self.assertEqual("1.2", state["article_version"])
        self.assertEqual(ENGINE.CONTRACT_SHA, state["contract_sha256"])

    def test_positive_control_relationships_are_derived_with_custody(self):
        derived_paths = []

        def sweep(obj, path=""):
            if isinstance(obj, dict):
                if obj.get("status") == "DERIVED":
                    derived_paths.append(path)
                    self.assertIn("formula_id", obj)
                    self.assertIsInstance(obj["operand_ids"], dict)
                for key, value in obj.items():
                    sweep(value, f"{path}/{key}")
            elif isinstance(obj, list):
                for i, item in enumerate(obj):
                    sweep(item, f"{path}[{i}]")

        sweep(self.definition)
        self.assertEqual(8, len(derived_paths))

    # --- the reviewer's exact semantic forgery (v1.1 accepted this) ---

    def test_reviewer_forgery_fcom_with_invented_operands_is_refused(self):
        definition = copy.deepcopy(self.definition)
        field = definition["components"]["base"]["radius"]
        field["status"] = "DERIVED"
        field["formula_id"] = "F-COM"
        field["operand_ids"] = {"subject": "nonexistent.subject",
                                "mass": "nonexistent.mass"}
        self.assertRefused(definition, "inappropriate formula use")

    def test_resolvable_formula_with_invented_operands_is_refused(self):
        definition = copy.deepcopy(self.definition)
        field = definition["components"]["base"]["radius"]
        field["status"] = "DERIVED"
        field["formula_id"] = "F-EQ"
        field["operand_ids"] = {"source": "nonexistent.value"}
        self.assertRefused(definition, "does not resolve")

    def test_custody_with_wrong_recomputed_value_is_refused(self):
        definition = copy.deepcopy(self.definition)
        # claim the column base derives from the stack but declare 0.05
        definition["components"]["column"]["base_z"]["value"] = 0.05
        self.assertRefused(definition, "custody violation")

    def test_operand_symbol_mismatch_is_refused(self):
        definition = copy.deepcopy(self.definition)
        field = definition["components"]["column"]["base_z"]
        field["operand_ids"] = {"wrong_symbol": "components.base.base_z"}
        self.assertRefused(definition, "operand symbols")

    def test_operand_unit_mismatch_is_refused(self):
        definition = copy.deepcopy(self.definition)
        field = definition["components"]["column"]["base_z"]
        field["operand_ids"] = {"z_below": "components.base.base_z",
                                "h_below": "user_load_proxy.person_mass"}
        self.assertRefused(definition, "unit")

    def test_missing_operand_value_is_refused(self):
        definition = copy.deepcopy(self.definition)
        field = definition["components"]["column"]["base_z"]
        field["operand_ids"] = {
            "z_below": "components.base.base_z",
            "h_below": "user_load_proxy.friction_coefficient_mu"}
        self.assertRefused(definition, "custody violation")

    def test_aggregate_formula_in_definition_is_refused(self):
        definition = copy.deepcopy(self.definition)
        # a fresh derived value nothing else depends on, with a matching
        # output unit — only the aggregate-formula guard can refuse it
        definition["declared_stack_check"]["forged_margin"] = {
            "value": 5.0, "unit": "N*m", "status": "DERIVED",
            "formula_id": "F-TIP-MARGIN",
            "operand_ids": {"m_i": "user_load_proxy.person_mass"}}
        self.assertRefused(definition, "inappropriate formula use")

    def test_derived_density_via_mass_formula_is_refused(self):
        definition = copy.deepcopy(self.definition)
        definition["materials"]["column_variant"] = {
            "density": {"value": 12100.93, "unit": "kg/m^3",
                        "status": "DERIVED", "formula_id": "F-MASS",
                        "operand_ids": {"rho": "materials.steel.density",
                                        "V": "materials.steel.density"},
                        "provenance": "forged"}}
        self.assertRefused(definition, "output-unit violation")

    def test_derived_without_custody_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        field = definition["components"]["column"]["base_z"]
        del field["formula_id"]
        del field["operand_ids"]
        self.assertRefused(definition, "custody violation")

    def test_tampered_contract_is_refused(self) -> None:
        tampered = TMP / "contract-tampered.json"
        contract = json.loads(
            ENGINE.CONTRACT_PATH.read_text(encoding="utf-8"))
        contract["formulas"]["F-EQ"]["output_unit"] = "kg"
        tampered.write_text(json.dumps(contract), encoding="utf-8")
        with self.assertRaises(ENGINE.ArticleError) as ctx:
            ENGINE.load_contract(tampered)
        self.assertIn("contract binding failure", str(ctx.exception))

    # --- carried structural/attack coverage ---

    def test_superseded_v11_schema_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["schema_version"] = "ps001-article-definition-v1.1"
        self.assertRefused(definition, "stale or foreign definition schema")

    def test_a01_unit_substitution_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["components"]["base"]["radius"]["unit"] = "mm"
        self.assertRefused(definition, "unit substitution")

    def test_a03_subject_substitution_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["article_id"] = "SOME-OTHER-ARTICLE"
        self.assertRefused(definition, "subject substitution")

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
        with self.assertRaises(ENGINE.ArticleError):
            ENGINE.validate_definition(definition)

    def test_person_beyond_seat_rim_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["scenarios"][1]["person_offset_x"]["value"] = 0.18
        self.assertRefused(definition, "beyond the seat rim")

    def test_missing_mu_carrying_value_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["user_load_proxy"]["friction_coefficient_mu"]["value"] = 0.3
        self.assertRefused(definition, "MISSING value carries a value")


if __name__ == "__main__":
    unittest.main()
