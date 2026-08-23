from __future__ import annotations

import copy
import importlib.util
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("stage9_guardrails_v05", HERE / "stage9_guardrails_v05.py")
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(MODULE)


class GuardrailTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.rules = json.loads((HERE / "pre-live-v0.4/P5-GRADE-RULES-v0.4.json").read_text(encoding="utf-8"))
        cls.policy = json.loads((HERE / "pre-live-v0.4/DOMAIN-ERASURE-POLICY-v0.4.json").read_text(encoding="utf-8"))
        cls.manifest = json.loads((HERE / "run-v0.4/STAGE-9-RUN-MANIFEST-v0.4.json").read_text(encoding="utf-8"))
        cls.lane_a = json.loads((HERE / "run-v0.4/LANE-A-ASSERTIONS-v0.4.json").read_text(encoding="utf-8"))
        cls.promotion = (ROOT / "docs/research/purpose-to-reality/STAGE-9-PROMOTION-SCOPE-v0.1.md").read_text(encoding="utf-8")

    def test_current_overlay_passes(self) -> None:
        self.assertEqual("PASS", MODULE.evaluate(ROOT, self.rules, self.policy, self.manifest, self.lane_a, self.promotion)["status"])

    def test_producer_cannot_expand_hold_eligibility(self) -> None:
        rules = copy.deepcopy(self.rules)
        rules["claims"]["P5-A"]["tokens_accepting_bounded_hold"] = ["stable_visible_subject_identity"]
        with self.assertRaises(MODULE.GuardrailError): MODULE.check_hold_policy(rules)

    def test_omitted_domain_file_is_rejected(self) -> None:
        policy = copy.deepcopy(self.policy)
        policy["declared_sample_population_files"].pop(0)
        with self.assertRaises(MODULE.GuardrailError): MODULE.check_domain_population(policy)

    def test_reordered_domain_population_is_rejected(self) -> None:
        policy = copy.deepcopy(self.policy)
        policy["universal_contract_files"].reverse()
        with self.assertRaises(MODULE.GuardrailError): MODULE.check_domain_population(policy)

    def test_bogus_recipe_is_rejected(self) -> None:
        manifest = copy.deepcopy(self.manifest); manifest["aggregate_recipe"] = {"bogus": True}
        with self.assertRaises(MODULE.GuardrailError): MODULE.check_recipe(manifest)

    def test_point5_cannot_replace_human_purpose(self) -> None:
        old = "Stage 10 can determine a gap only against the **Point-5 product purpose**"
        with self.assertRaises(MODULE.GuardrailError): MODULE.check_promotion_scope(old)

    def test_declared_terms_do_not_claim_complete_semantics(self) -> None:
        result = MODULE.declared_quote_term_boundary(self.lane_a)
        self.assertFalse(result["mechanically_proves_complete_predicate_semantics"])
        self.assertEqual("PENDING_INDEPENDENT_HUMAN_REVIEW", result["complete_predicate_semantics"])


if __name__ == "__main__":
    unittest.main()
