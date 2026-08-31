"""Detection-power tests for the PS4 math kernel — the seven contract attacks
A-PS4-01..07 each have a named test, plus positive/independence controls.

Synthetic fixtures are written into a test-local temp dir under this folder
(D-drive), so the frozen article files are never touched.
"""

from __future__ import annotations

import copy
import importlib.util
import json
import shutil
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
TMP = HERE / "_test_tmp"


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


KERNEL = _load("math_kernel_v10", HERE)
VERIFY = _load("verify_math_v10", HERE)
ARTICLE = _load("article_engine_v10", HERE.parent / "ps2-article")
DEFINITION_SRC = HERE.parent / "ps2-article" / "PS2-ARTICLE-DEFINITION-v1.0.json"


def _write(definition: dict) -> tuple[Path, Path]:
    TMP.mkdir(exist_ok=True)
    dpath = TMP / "definition.json"
    dpath.write_text(json.dumps(definition, indent=1), encoding="utf-8")
    state = ARTICLE.emit_state(dpath)
    spath = TMP / "state.json"
    spath.write_text(json.dumps(state, indent=1), encoding="utf-8")
    return dpath, spath


class PS4MathTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.definition = json.loads(DEFINITION_SRC.read_text(encoding="utf-8"))

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def compute(self, definition=None):
        dpath, spath = _write(definition or self.definition)
        return KERNEL.compute(dpath, spath), dpath

    # --- positive control and independent agreement ---

    def test_positive_control_values(self) -> None:
        result, dpath = self.compute()
        # sanity anchors computed by hand from the frozen benchmark:
        base_mass = result["components"]["base"]["mass"]["value"]
        self.assertAlmostEqual(19.729, base_mass, delta=0.01)
        total = result["total_mass"]["value"]
        self.assertAlmostEqual(35.73, total, delta=0.02)
        com_z = result["assembly_com"]["value"][2]
        self.assertAlmostEqual(0.1742, com_z, delta=0.0005)
        self.assertEqual(0.0, result["assembly_com"]["value"][0])
        for component in result["components"].values():
            for key in ("volume", "mass"):
                self.assertEqual("DERIVED", component[key]["status"])
                self.assertTrue(component[key]["formula_id"])
                self.assertTrue(component[key]["operand_ids"])

    def test_independent_verifier_agrees(self) -> None:
        result, dpath = self.compute()
        self.assertEqual([], VERIFY.verify_against(result, dpath))

    def test_determinism(self) -> None:
        result_a, _ = self.compute()
        result_b, _ = self.compute()
        self.assertEqual(result_a["result_sha256"], result_b["result_sha256"])

    # --- A-PS4-01 unsupported literal / A-PS4-07 conclusion injection ---

    def test_typed_conclusion_in_input_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["components"]["base"]["mass"] = {"value": 1.0, "unit": "kg"}
        dpath, spath = _write(definition)
        with self.assertRaises(KERNEL.MathError):
            KERNEL.compute(dpath, spath)

    def test_answer_key_in_input_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["user_load_proxy"]["expected_result"] = "stable"
        dpath, spath = _write(definition)
        with self.assertRaises(KERNEL.MathError):
            KERNEL.compute(dpath, spath)

    # --- A-PS4-02 density swap (verifier catches a swapped result) ---

    def test_verifier_catches_density_swap_in_result(self) -> None:
        result, dpath = self.compute()
        base = result["components"]["base"]["mass"]["value"]
        seat = result["components"]["seat"]["mass"]["value"]
        result["components"]["base"]["mass"]["value"] = seat
        result["components"]["seat"]["mass"]["value"] = base
        diffs = VERIFY.verify_against(result, dpath)
        self.assertTrue(any("mass differs" in d for d in diffs))

    # --- A-PS4-03 unit change mid-chain ---

    def test_unit_change_is_refused(self) -> None:
        # bypass the PS2 validator (which also catches this) so the KERNEL's
        # own unit guard is proven independently
        definition = copy.deepcopy(self.definition)
        definition["materials"]["steel"]["density"]["unit"] = "g/cm^3"
        TMP.mkdir(exist_ok=True)
        dpath = TMP / "definition.json"
        dpath.write_text(json.dumps(definition), encoding="utf-8")
        import hashlib as _h
        state = {"schema_version": "ps001-article-state-v1.0",
                 "article_id": definition["article_id"],
                 "article_version": definition["article_version"],
                 "definition_sha256":
                     _h.sha256(dpath.read_bytes()).hexdigest().upper()}
        spath = TMP / "state.json"
        spath.write_text(json.dumps(state), encoding="utf-8")
        with self.assertRaises(KERNEL.MathError):
            KERNEL.compute(dpath, spath)

    # --- A-PS4-04 sign change ---

    def test_verifier_catches_sign_change(self) -> None:
        result, dpath = self.compute()
        result["assembly_com"]["value"][2] *= -1.0
        diffs = VERIFY.verify_against(result, dpath)
        self.assertTrue(any("assembly com axis 2" in d for d in diffs))

    # --- A-PS4-05 component omission ---

    def test_verifier_catches_component_omission(self) -> None:
        result, dpath = self.compute()
        del result["components"]["column"]
        diffs = VERIFY.verify_against(result, dpath)
        self.assertTrue(any("missing" in d for d in diffs))

    # --- A-PS4-06 stale operand ---

    def test_stale_state_binding_is_refused(self) -> None:
        dpath, spath = _write(self.definition)
        state = json.loads(spath.read_text(encoding="utf-8"))
        state["definition_sha256"] = "0" * 64
        spath.write_text(json.dumps(state), encoding="utf-8")
        with self.assertRaises(KERNEL.MathError):
            KERNEL.compute(dpath, spath)

    def test_verifier_refuses_unbound_result(self) -> None:
        result, dpath = self.compute()
        result["definition_sha256"] = "0" * 64
        diffs = VERIFY.verify_against(result, dpath)
        self.assertEqual(["result does not bind these definition bytes"], diffs)

    # --- validity ---

    def test_nonpositive_dimension_is_refused(self) -> None:
        definition = copy.deepcopy(self.definition)
        definition["components"]["column"]["radius"]["value"] = 0.03
        definition["components"]["column"]["height"]["value"] = -0.63
        dpath = TMP / "definition.json"
        TMP.mkdir(exist_ok=True)
        dpath.write_text(json.dumps(definition), encoding="utf-8")
        # bypass PS2 validation deliberately to prove the kernel's own guard
        import hashlib as _h
        state = {"schema_version": "ps001-article-state-v1.0",
                 "article_id": definition["article_id"],
                 "article_version": definition["article_version"],
                 "definition_sha256":
                     _h.sha256(dpath.read_bytes()).hexdigest().upper()}
        spath = TMP / "state.json"
        spath.write_text(json.dumps(state), encoding="utf-8")
        with self.assertRaises(KERNEL.MathError):
            KERNEL.compute(dpath, spath)


if __name__ == "__main__":
    unittest.main()
