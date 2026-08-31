"""Detection-power tests for PS10 — explanation forgery attacks plus
positive controls."""

from __future__ import annotations

import copy
import importlib.util
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ENGINE = _load("explanation_engine_v10", HERE)
VERIFY = _load("verify_explanation_v10", HERE)


class PS10ExplanationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.explanation = ENGINE.build_explanation(ROOT)

    def fresh(self) -> dict:
        return copy.deepcopy(self.explanation)

    def verify(self, explanation: dict) -> list[str]:
        return VERIFY.verify(explanation, ROOT)

    # ---- positive controls ----

    def test_positive_control_builds_and_verifies(self) -> None:
        self.assertEqual([], self.verify(self.explanation))
        self.assertEqual(2, len(self.explanation["verdict_trails"]))

    def test_positive_control_every_node_carries_source_and_class(self):
        for trail in self.explanation["verdict_trails"]:
            for node in VERIFY._walk_nodes(trail["margin"]):
                self.assertIn("source_sha256", node)
                self.assertIn(node["responsibility"],
                              ("MACHINE_COMPUTED", "OWNER_DECLARED",
                               "OWNER_PENDING"))

    def test_positive_control_open_items_all_present(self) -> None:
        types = {h["type"] for h in self.explanation["holds"]}
        self.assertIn("INFORMATION_REQUEST", types)
        self.assertIn("HOLD", types)
        self.assertIn("COMPUTED_INSUFFICIENCY", types)
        self.assertIn("OPEN_HUMAN_ACT", types)
        pending = self.explanation["responsibility"]["OWNER_PENDING"]
        self.assertEqual(4, len(pending))

    # ---- forgery attacks ----

    def test_forged_node_value_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["verdict_trails"][1]["margin"]["value"] = 42.0
        diffs = self.verify(explanation)
        self.assertTrue(any("differs from its source" in d
                            or "does not re-derive" in d for d in diffs))

    def test_authored_node_without_source_is_caught(self) -> None:
        explanation = self.fresh()
        # a determined forger cites the CORRECT definition hash — only the
        # live-source resolution can catch the invented value
        definition_sha = None
        for node in VERIFY._walk_nodes(
                explanation["verdict_trails"][0]["margin"]):
            if node["source_artifact"].endswith(
                    "PS2-ARTICLE-DEFINITION-v1.3.json"):
                definition_sha = node["source_sha256"]
        self.assertIsNotNone(definition_sha)
        explanation["verdict_trails"][0]["margin"]["inputs"].append({
            "name": "invented.safety_factor", "value": 2.0, "unit": "x",
            "source_artifact":
                "ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json",
            "source_sha256": definition_sha,
            "responsibility": "MACHINE_COMPUTED"})
        diffs = self.verify(explanation)
        self.assertTrue(any("authored value" in d for d in diffs))

    def test_forged_verdict_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["verdict_trails"][1]["verdict"] = \
            "BOUNDED_SCENARIO_SATISFIED"
        diffs = self.verify(explanation)
        self.assertTrue(any("does not re-derive" in d for d in diffs))

    def test_stale_source_sha_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["verdict_trails"][0]["margin"]["source_sha256"] = \
            "0" * 64
        diffs = self.verify(explanation)
        self.assertTrue(any("no longer matches" in d for d in diffs))

    def test_omitted_hold_items_are_caught(self) -> None:
        explanation = self.fresh()
        explanation["holds"] = [h for h in explanation["holds"]
                                if h["type"] != "OPEN_HUMAN_ACT"]
        diffs = self.verify(explanation)
        self.assertTrue(any("open acceptance act" in d for d in diffs))
        explanation["holds"] = []
        diffs = self.verify(explanation)
        self.assertTrue(any("mu INFORMATION_REQUEST" in d for d in diffs))

    def test_omitted_pending_responsibility_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["responsibility"]["OWNER_PENDING"] = [
            "friction coefficient mu (open INFORMATION_REQUEST)"]
        diffs = self.verify(explanation)
        self.assertTrue(any("pending owner item" in d for d in diffs))

    def test_missing_conditionality_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["verdict_trails"][0]["conditional_on"] = "nothing"
        diffs = self.verify(explanation)
        self.assertTrue(any("no-sliding" in d for d in diffs))


if __name__ == "__main__":
    unittest.main()
