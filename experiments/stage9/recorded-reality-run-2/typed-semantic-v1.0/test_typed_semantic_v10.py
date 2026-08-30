from __future__ import annotations

import copy
import unittest
from pathlib import Path

import build_run2_typed_semantic_v10 as builder
import typed_semantic_engine_v10 as engine


ROOT = Path(__file__).resolve().parents[4]


class TypedSemanticTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.spec, cls.source_map, cls.scans, cls.corpus_closed = builder.inputs(ROOT)
        cls.package = engine.evaluate(ROOT, cls.spec, cls.source_map, cls.scans, cls.corpus_closed)
        engine.validate_package_shape(cls.package)

    def mutated_result(self, package: dict) -> set[tuple[str, str | None]]:
        result = engine.verify_generated(self.package, package)
        return {(row["reason"], row.get("assertion_id")) for row in result["failures"]}

    def row(self, package: dict, assertion_id: str) -> dict:
        return next(row for row in package["assertions"] if row["assertion_id"] == assertion_id)

    def value(self, row: dict, role: str) -> dict:
        values = [row["typed_predicate"]["operator"], *row["typed_predicate"]["arguments"], *row["typed_predicate"]["qualifiers"]]
        return next(value for value in values if value["role"] == role)

    def test_positive_evaluation_has_all_rows_and_no_residuals(self) -> None:
        self.assertEqual("PASS", self.package["evaluation"]["status"])
        self.assertEqual(11, len(self.package["assertions"]))
        self.assertEqual([], self.package["residuals"])

    def test_universal_layer_is_domain_erased(self) -> None:
        result = builder.verify_domain_erasure([
            builder.SCHEMA, builder.RULES, builder.HERE / "typed_semantic_engine_v10.py"
        ])
        self.assertEqual({"status": "PASS", "files_checked": 3, "hits": []}, result)

    def test_spec_cannot_contain_authored_predicate(self) -> None:
        broken = copy.deepcopy(self.spec)
        broken["assertions"][0]["predicate"] = "typed by producer"
        with self.assertRaisesRegex(engine.TypedSemanticError, "AUTHORED_PREDICATE_FORBIDDEN"):
            engine.validate_spec(broken)

    def test_subject_swap_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.value(self.row(broken, "R2A-001"), "subject")["value"] = "different subject"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-001"), self.mutated_result(broken))

    def test_negation_injection_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.row(broken, "R2A-004")["typed_predicate"]["operator"]["value"] = "does not have"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-004"), self.mutated_result(broken))

    def test_quantifier_change_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.value(self.row(broken, "R2A-005"), "count")["value"] = "four"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-005"), self.mutated_result(broken))

    def test_value_change_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.value(self.row(broken, "R2A-003"), "value")["value"] = "99,999"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-003"), self.mutated_result(broken))

    def test_unit_change_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.value(self.row(broken, "R2A-008"), "unit")["value"] = "newtons"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-008"), self.mutated_result(broken))

    def test_time_removal_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        broken["assertions"] = [row for row in broken["assertions"] if row["assertion_id"] != "R2A-002"]
        self.assertIn(("ASSERTION_SET_MISMATCH", None), self.mutated_result(broken))

    def test_family_to_variant_collapse_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.value(self.row(broken, "R2A-006"), "subject")["value"] = "one exact variant"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-006"), self.mutated_result(broken))

    def test_modality_strengthening_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.row(broken, "R2A-007")["typed_predicate"]["kind"] = "WORLD_FACT"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-007"), self.mutated_result(broken))

    def test_dangling_antecedent_context_is_red(self) -> None:
        broken_spec = copy.deepcopy(self.spec)
        row = next(row for row in broken_spec["assertions"] if row["assertion_id"] == "R2A-007")
        row["bindings"][0]["exact_span"] = "more than 1,300 of which currently power all three variants"
        result = engine.evaluate(ROOT, broken_spec, self.source_map, self.scans, self.corpus_closed)
        self.assertEqual("FAIL", result["evaluation"]["status"])
        self.assertIn("R2A-007", {item["assertion_id"] for item in result["residuals"]})

    def test_semantic_absence_promotion_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.row(broken, "R2A-009")["evidence_verdict"] = "NOT_FOUND"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-009"), self.mutated_result(broken))

    def test_legal_permission_inference_is_red(self) -> None:
        broken = engine.mutation_copy(self.package)
        self.row(broken, "R2A-011")["evidence_verdict"] = "PUBLICLY_PERMITTED"
        self.assertIn(("GENERATED_ASSERTION_MISMATCH", "R2A-011"), self.mutated_result(broken))


if __name__ == "__main__":
    unittest.main()
