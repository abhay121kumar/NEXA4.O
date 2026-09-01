"""Detection-power tests for PS10 v1.1 — the complete recomputed derivation
graph and the live-ledger open acts."""

from __future__ import annotations

import copy
import importlib.util
import math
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


ENGINE = _load("explanation_engine_v11", HERE)
VERIFY = _load("verify_explanation_v11", HERE)


def find_node(node, name):
    for candidate in VERIFY._walk(node):
        if candidate.get("name") == name:
            return candidate
    return None


class PS10V11Tests(unittest.TestCase):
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

    def test_positive_control_complete_graph_present(self) -> None:
        trail = self.explanation["verdict_trails"][1]
        formulas = {n.get("formula_id")
                    for n in VERIFY._walk(trail["margin"])}
        for required in ("F-VOL-CYL", "F-MASS", "F-TIP-MARGIN.term",
                         "F-TIP-MARGIN.term_person",
                         "F-TIP-MARGIN.restoring",
                         "F-TIP-MARGIN.overturning", "F-TIP-MARGIN"):
            self.assertIn(required, formulas)
        pi_node = find_node(trail["margin"], "constants.pi")
        self.assertIsNotNone(pi_node)
        self.assertEqual(math.pi, pi_node["value"])
        # ~19 nodes/trail in v1.0; the full graph is far deeper
        nodes = sum(1 for _ in VERIFY._walk(trail["margin"]))
        self.assertGreaterEqual(nodes, 35)

    def test_positive_control_live_open_acts(self) -> None:
        open_ids = ENGINE.open_requests_from_ledger(ROOT)
        recorded = {h["subject"] for h in self.explanation["holds"]
                    if h["type"] == "OPEN_HUMAN_ACT"}
        self.assertEqual(set(open_ids), recorded)
        self.assertTrue(open_ids)  # the real ledger has an open request

    # ---- forged intermediates (every step, not only the margin) ----

    def test_forged_volume_is_caught(self) -> None:
        explanation = self.fresh()
        node = find_node(explanation["verdict_trails"][0]["margin"],
                         "components.base.volume")
        node["value"] = 0.9
        diffs = self.verify(explanation)
        self.assertTrue(any("components.base.volume" in d for d in diffs))

    def test_forged_pi_is_caught(self) -> None:
        explanation = self.fresh()
        node = find_node(explanation["verdict_trails"][0]["margin"],
                         "constants.pi")
        node["value"] = 3.14
        diffs = self.verify(explanation)
        self.assertTrue(any("recomputes" in d or "not pi" in d
                            for d in diffs))

    def test_forged_moment_term_is_caught(self) -> None:
        explanation = self.fresh()
        trail = explanation["verdict_trails"][1]
        node = find_node(trail["margin"],
                         f"{trail['scenario_id']}.term.person_proxy")
        node["value"] += 1.0
        diffs = self.verify(explanation)
        self.assertTrue(any("term.person_proxy" in d for d in diffs))

    def test_forged_overturning_is_caught(self) -> None:
        explanation = self.fresh()
        trail = explanation["verdict_trails"][1]
        node = find_node(trail["margin"],
                         f"{trail['scenario_id']}.overturning_moment")
        node["value"] -= 5.0
        diffs = self.verify(explanation)
        self.assertTrue(any("overturning_moment" in d for d in diffs))

    def test_removed_decomposition_step_is_caught(self) -> None:
        explanation = self.fresh()
        trail = explanation["verdict_trails"][0]
        # collapse the restoring node into a leafless authored number
        restoring = trail["margin"]["inputs"][0]
        restoring.pop("inputs")
        restoring.pop("formula_id")
        diffs = self.verify(explanation)
        self.assertTrue(any("omits the F-TIP-MARGIN.restoring step" in d
                            or "no live source" in d for d in diffs))

    def test_forged_leaf_is_caught(self) -> None:
        explanation = self.fresh()
        node = find_node(explanation["verdict_trails"][0]["margin"],
                         "components.base.radius")
        node["value"] = 0.5
        diffs = self.verify(explanation)
        self.assertTrue(any("components.base.radius" in d for d in diffs))

    def test_forged_verdict_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["verdict_trails"][1]["verdict"] = \
            "BOUNDED_SCENARIO_SATISFIED"
        diffs = self.verify(explanation)
        self.assertTrue(any("does not re-derive" in d for d in diffs))

    # ---- live-ledger consistency ----

    def test_omitted_open_act_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["holds"] = [h for h in explanation["holds"]
                                if h["type"] != "OPEN_HUMAN_ACT"]
        diffs = self.verify(explanation)
        self.assertTrue(any("omits the open act" in d for d in diffs))

    def test_invented_open_act_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["holds"].append({
            "type": "OPEN_HUMAN_ACT", "subject": "ghost-request-9999",
            "fact": "invented", "source_artifact": VERIFY.LEDGER_REL,
            "source_sha256": explanation["ledger_sha256"]})
        diffs = self.verify(explanation)
        self.assertTrue(any("does not hold open" in d for d in diffs))

    def test_omitted_pending_judgment_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["responsibility"]["OWNER_PENDING"] = [
            "friction coefficient mu (open INFORMATION_REQUEST)",
            "PS8 human observation of the running experience",
            "the PS11 previously unseen purpose expression"]
        diffs = self.verify(explanation)
        self.assertTrue(any("omits the open judgment" in d for d in diffs))


if __name__ == "__main__":
    unittest.main()
