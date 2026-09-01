"""Detection-power tests for PS10 v1.2 — typed units, exact arity,
fail-closed structure, and four trails (baseline + proposal). Includes the
eighth review's two reproduced attacks: unit substitution (v1.1 returned no
findings) and a deleted operand (v1.1 crashed)."""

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


ENGINE = _load("explanation_engine_v12", HERE)
VERIFY = _load("verify_explanation_v12", HERE)


def find_node(root, name):
    for candidate in VERIFY._walk(root):
        if candidate.get("name") == name:
            return candidate
    return None


class PS10V12Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.explanation = ENGINE.build_explanation(ROOT)

    def fresh(self) -> dict:
        return copy.deepcopy(self.explanation)

    def verify(self, explanation: dict) -> list[str]:
        return VERIFY.verify(explanation, ROOT)

    def trail(self, explanation: dict, scope: str, sid: str) -> dict:
        for trail in explanation["verdict_trails"]:
            if trail["scope"] == scope and trail["scenario_id"] == sid:
                return trail
        raise AssertionError(f"trail {scope}/{sid} not found")

    # ---- positive controls ----

    def test_positive_control_builds_and_verifies(self) -> None:
        self.assertEqual([], self.verify(self.explanation))

    def test_positive_control_four_trails(self) -> None:
        pairs = {(t["scope"], t["scenario_id"])
                 for t in self.explanation["verdict_trails"]}
        self.assertEqual(4, len(pairs))
        self.assertIn(("BASELINE", "S2-EDGE-LEAN-STRONG-PUSH"), pairs)
        self.assertIn(("PS001-PROPOSAL-1", "S2-EDGE-LEAN-STRONG-PUSH"),
                      pairs)

    def test_positive_control_proposal_trail_explains_the_after_state(self):
        trail = self.trail(self.explanation, "PS001-PROPOSAL-1",
                           "S2-EDGE-LEAN-STRONG-PUSH")
        self.assertEqual("BOUNDED_SCENARIO_SATISFIED", trail["verdict"])
        self.assertAlmostEqual(5.000001, trail["margin"]["value"], places=6)
        self.assertIn("PROPOSAL-STATE",
                      trail["margin"]["source_artifact"])
        # the proposal's own geometry drives it: wider base radius
        radius = find_node(trail["margin"],
                           "PS001-PROPOSAL-1.components.base.radius")
        self.assertIsNotNone(radius)
        self.assertAlmostEqual(0.2098874896867728, radius["value"])

    def test_positive_control_every_node_has_a_unit(self) -> None:
        for trail in self.explanation["verdict_trails"]:
            for node in VERIFY._walk(trail["margin"]):
                self.assertTrue(node.get("unit"), node.get("name"))

    # ---- the two reproduced attacks ----

    def test_unit_substitution_on_margin_is_caught(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "BASELINE",
                           "S2-EDGE-LEAN-STRONG-PUSH")
        trail["margin"]["unit"] = "kg"
        diffs = self.verify(explanation)
        self.assertTrue(any("unit substitution" in d for d in diffs))

    def test_deleted_operand_is_a_finding_not_a_crash(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "BASELINE",
                           "S1-CENTRED-LIGHT-REACH")
        overturning = find_node(
            trail["margin"],
            "BASELINE.S1-CENTRED-LIGHT-REACH.overturning_moment")
        del overturning["inputs"][1]
        diffs = self.verify(explanation)   # must not raise
        self.assertTrue(any("arity violation" in d for d in diffs))

    # ---- further typed/structural attacks ----

    def test_operand_unit_substitution_is_caught(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "BASELINE",
                           "S1-CENTRED-LIGHT-REACH")
        node = find_node(trail["margin"],
                         "BASELINE.components.base.volume")
        node["inputs"][1]["unit"] = "mm"
        diffs = self.verify(explanation)
        self.assertTrue(any("operand" in d and "unit substitution" in d
                            for d in diffs))

    def test_leaf_unit_mismatch_against_source_is_caught(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "BASELINE",
                           "S1-CENTRED-LIGHT-REACH")
        node = find_node(trail["margin"],
                         "BASELINE.user_load_proxy.person_mass")
        node["unit"] = "N"   # the source records kg
        diffs = self.verify(explanation)
        self.assertTrue(any("unit substitution on leaf" in d
                            for d in diffs))

    def test_extra_operand_is_caught(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "BASELINE",
                           "S1-CENTRED-LIGHT-REACH")
        node = find_node(trail["margin"],
                         "BASELINE.S1-CENTRED-LIGHT-REACH.overturning_moment")
        node["inputs"].append(copy.deepcopy(node["inputs"][0]))
        diffs = self.verify(explanation)
        self.assertTrue(any("arity violation" in d for d in diffs))

    def test_missing_node_by_name_is_caught(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "BASELINE",
                           "S1-CENTRED-LIGHT-REACH")
        restoring = find_node(
            trail["margin"],
            "BASELINE.S1-CENTRED-LIGHT-REACH.restoring_moment")
        # drop the person term entirely (a hidden occupant omission)
        restoring["inputs"] = [
            node for node in restoring["inputs"]
            if not node["name"].endswith("term.person_proxy")]
        diffs = self.verify(explanation)
        self.assertTrue(any("omits" in d for d in diffs))

    def test_forged_intermediate_is_caught_in_every_scope(self) -> None:
        for scope in ("BASELINE", "PS001-PROPOSAL-1"):
            explanation = self.fresh()
            trail = self.trail(explanation, scope,
                               "S2-EDGE-LEAN-STRONG-PUSH")
            node = find_node(
                trail["margin"],
                f"{scope}.S2-EDGE-LEAN-STRONG-PUSH.term.person_proxy")
            node["value"] += 1.0
            diffs = self.verify(explanation)
            self.assertTrue(any("term.person_proxy" in d for d in diffs),
                            f"scope {scope}")

    def test_forged_pi_is_caught(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "BASELINE",
                           "S1-CENTRED-LIGHT-REACH")
        find_node(trail["margin"], "constants.pi")["value"] = 3.14
        diffs = self.verify(explanation)
        self.assertTrue(any("recomputes" in d or "not pi" in d
                            for d in diffs))

    def test_dropped_proposal_trail_is_caught(self) -> None:
        explanation = self.fresh()
        explanation["verdict_trails"] = [
            t for t in explanation["verdict_trails"]
            if t["scope"] == "BASELINE"]
        diffs = self.verify(explanation)
        self.assertTrue(any("no trail explains PS001-PROPOSAL-1" in d
                            for d in diffs))

    def test_proposal_margin_detached_from_anchor_is_caught(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "PS001-PROPOSAL-1",
                           "S2-EDGE-LEAN-STRONG-PUSH")
        # forge both the margin and its two operands so the arithmetic is
        # self-consistent: only the live anchor can catch it
        trail["margin"]["value"] = 99.0
        trail["margin"]["inputs"][0]["value"] = 99.0 + \
            trail["margin"]["inputs"][1]["value"]
        diffs = self.verify(explanation)
        self.assertTrue(any("differs from its anchor" in d
                            or "recomputes" in d for d in diffs))

    def test_malformed_trail_is_a_finding_not_a_crash(self) -> None:
        explanation = self.fresh()
        explanation["verdict_trails"].append({"scope": "BASELINE",
                                              "scenario_id": "GHOST"})
        diffs = self.verify(explanation)   # must not raise
        self.assertTrue(any("malformed trail" in d for d in diffs))

    def test_non_object_node_is_a_finding_not_a_crash(self) -> None:
        explanation = self.fresh()
        trail = self.trail(explanation, "BASELINE",
                           "S1-CENTRED-LIGHT-REACH")
        trail["margin"]["inputs"][0] = "not-a-node"
        diffs = self.verify(explanation)   # must not raise
        self.assertTrue(any("non-object operand" in d for d in diffs))

    def test_live_open_act_rules_still_hold(self) -> None:
        explanation = self.fresh()
        explanation["holds"] = [h for h in explanation["holds"]
                                if h["type"] != "OPEN_HUMAN_ACT"]
        diffs = self.verify(explanation)
        self.assertTrue(any("omits the open act" in d for d in diffs))


if __name__ == "__main__":
    unittest.main()
