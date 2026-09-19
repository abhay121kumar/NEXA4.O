"""Regression suite for the frozen outcome evaluator.

The evaluator is the judge of every model result, so it gets the same treatment as the validator: a correct graph
must pass every criterion, and each way a result can be wrong - or each way the evaluator once was - is injected on
purpose and must go red. The evaluator's own past defects are frozen here: a retired pass name that failed every case,
NOT_CHECKED accepted as PASS, capability coverage counted as semantic, an inverted symmetric relation rejected,
"menisci" not matching "meniscus".

    python tests/unit/evaluate_outcome_tests.py [result.json]
"""

import copy, importlib.util, json, sys, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("evaluate_outcome", ROOT / "tools" / "validation" / "evaluate-outcome.py")
ev = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ev)

ENGINE_EXPECTS = {
    "subject_head": "engine", "hierarchy": True, "unsupported_stay_unsupported": True,
    "parts": ["cylinder", "piston", "connecting rod", "crankshaft", "intake valve", "exhaust valve", "spark plug"],
    "distinct": [["intake valve", "exhaust valve"]],
    "relations": [{"from": "piston", "type": "slides_in", "to": "cylinder"}, {"links": "connecting rod", "with": ["piston", "crankshaft"]}],
    "motions": [{"part": "crankshaft", "kind": "rotate"}, {"part": "piston", "kind": "translate"}, {"part": "valve", "kind": "open_close"}],
    "cycle": ["intake", "compression", "power|combustion", "exhaust"],
}
ALL_PASS = {d: "PASS" for d in ev.DIMENSIONS}
ALL_PASS.update({"generation_status": "CONCEPT_ONLY", "degraded": False})


def by_name(criteria):
    return {c['name']: c for c in criteria}


def good_engine():
    parts = [("cylinder", "Cylinder", ""), ("piston", "Piston", "cylinder"), ("intake_valve", "Intake valve", "cylinder"),
             ("exhaust_valve", "Exhaust valve", "cylinder"), ("connecting_rod", "Connecting rod", "piston"),
             ("crankshaft", "Crankshaft", ""), ("spark_plug", "Spark plug", "cylinder")]
    return {
        "subject": "single-cylinder four-stroke engine",
        "completed": ["outline", "hierarchy", "relationships", "dimensions", "behaviour"],
        "parts": [{"id": i, "name": n, "parent": p} for i, n, p in parts],
        "relationships": [{"from": "piston", "type": "slides_in", "to": "cylinder"},
                          {"from": "connecting_rod", "type": "attached_to", "to": "piston"},
                          {"from": "connecting_rod", "type": "rotates_about", "to": "crankshaft"}],
        "behaviours": [{"part": "crankshaft", "kind": "rotate"}, {"part": "piston", "kind": "translate"},
                       {"part": "intake_valve", "kind": "open_close"}, {"part": "exhaust_valve", "kind": "open_close"}],
        "cycle": {"stages": [{"name": "intake", "at_fraction": 0.0}, {"name": "compression", "at_fraction": 0.25},
                             {"name": "power", "at_fraction": 0.5}, {"name": "exhaust", "at_fraction": 0.75}]},
        "required_capabilities": ["revolve"], "unsupported_capabilities": ["revolve"],
        "assessment": dict(ALL_PASS, capability_coverage="FAIL"),
        "seconds_to_outline": 12.0,
    }


def failing(graph, expects=ENGINE_EXPECTS):
    return [c["name"] for c in ev.evaluate(graph, expects) if not c["pass"]]


class EvaluatorRegression(unittest.TestCase):
    def test_a_correct_engine_passes_every_criterion(self):
        self.assertEqual(failing(good_engine()), [])

    def test_capability_coverage_is_informational_not_semantic(self):
        g = good_engine(); g["assessment"]["capability_coverage"] = "FAIL"
        self.assertNotIn("semantic_dimensions_pass_without_degradation", failing(g))

    def test_not_checked_never_satisfies_the_semantic_criterion(self):
        g = good_engine(); g["assessment"]["hierarchy_integrity"] = "NOT_CHECKED"
        self.assertIn("semantic_dimensions_pass_without_degradation", failing(g))

    def test_degradation_fails_the_semantic_criterion(self):
        g = good_engine(); g["assessment"]["degraded"] = True; g["assessment"]["reference_integrity"] = "PASS_AFTER_DROPPING_DATA"
        self.assertIn("semantic_dimensions_pass_without_degradation", failing(g))

    def test_a_missing_assessment_fails(self):
        g = good_engine(); del g["assessment"]
        self.assertIn("semantic_dimensions_pass_without_degradation", failing(g))

    def test_a_lost_pass_is_its_own_failure(self):
        g = good_engine(); g["completed"] = ["outline", "hierarchy"]
        self.assertIn("every_pass_landed", failing(g))

    def test_the_retired_pass_name_still_reads(self):
        g = good_engine(); g["completed"] = ["outline", "structure", "behaviour"]
        self.assertNotIn("every_pass_landed", failing(g))

    def test_subject_drift_fails(self):
        g = good_engine(); g["subject"] = "Operating cycle"
        self.assertIn("subject_names_the_requested_thing", failing(g))

    def test_a_refined_subject_that_names_the_head_passes(self):
        g = good_engine(); g["subject"] = "Single-cylinder four-stroke petrol engines"
        self.assertNotIn("subject_names_the_requested_thing", failing(g))

    def test_missing_essential_part_fails(self):
        g = good_engine(); g["parts"] = [p for p in g["parts"] if p["id"] != "spark_plug"]
        self.assertIn("essential_parts_present", failing(g))

    def test_distinct_parts_collapsed_into_one_fails(self):
        g = good_engine()
        g["parts"] = [p for p in g["parts"] if p["id"] != "exhaust_valve"] + [{"id": "valves", "name": "Intake and exhaust valve", "parent": "cylinder"}]
        self.assertIn("distinct_intake_and_exhaust", failing(g))

    def test_a_system_listed_as_a_part_fails(self):
        g = good_engine(); g["parts"].append({"id": "fuel_system", "name": "Fuel System", "parent": ""})
        self.assertIn("no_system_is_listed_as_a_part", failing(g))

    def test_a_directed_relation_inverted_fails_but_attachment_is_symmetric(self):
        g = good_engine()
        g["relationships"][0] = {"from": "cylinder", "type": "slides_in", "to": "piston"}
        self.assertIn("relation_piston_slides_in_cylinder", failing(g))
        door = {"subject": "door", "completed": ["outline", "hierarchy", "relationships"],
                "parts": [{"id": "frame", "name": "Frame", "parent": ""}, {"id": "hinge", "name": "Hinge", "parent": "frame"}],
                "relationships": [{"from": "frame", "type": "attached_to", "to": "hinge"}], "behaviours": [],
                "assessment": dict(ALL_PASS)}
        self.assertNotIn("relation_hinge_attached_to_frame", failing(door, {"relations": [{"from": "hinge", "type": "attached_to", "to": "frame"}]}))

    def test_a_missing_link_fails(self):
        g = good_engine(); g["relationships"] = [r for r in g["relationships"] if r["to"] != "piston"]
        self.assertIn("relation_connecting_links_piston_crankshaft", failing(g))

    def test_wrong_motion_kind_fails(self):
        g = good_engine()
        for b in g["behaviours"]:
            if b["part"].endswith("valve"): b["kind"] = "rotate"
        self.assertIn("motion_valve_open_close", failing(g))

    def test_cycle_out_of_order_fails(self):
        g = good_engine(); g["cycle"]["stages"][1]["at_fraction"] = 0.6
        self.assertIn("cycle_stages_present_in_order", failing(g))

    def test_no_nesting_fails(self):
        g = good_engine()
        for p in g["parts"]: p["parent"] = ""
        self.assertIn("some_part_is_mounted_on_another", failing(g))

    def test_undeclared_unsupported_capability_fails(self):
        g = good_engine(); g["unsupported_capabilities"] = []
        self.assertIn("unsupported_construction_stays_unsupported", failing(g))

    # ---- v2 (checkpoint N2): the model authors no operation; requirements are NEXA's, typed, and the selection's leftovers are declared
    def good_engine_v2(self):
        g = good_engine()
        g.pop("required_capabilities"); g.pop("unsupported_capabilities")
        g["capability_requirements"] = [{"id": "concept.part-entity/v1", "because": "7 parts", "hard": True, "for": "construction"},
                                        {"id": "assembly.kinematic-joint/v1", "because": "piston slides_in cylinder", "hard": True, "for": "construction"}]
        g["capability_selection"] = {"construction": {"kind": "Partial", "provider_id": "primitive-concept", "missing_requirements": ["assembly.kinematic-joint/v1"]},
                                     "behaviour": {"kind": "Supported", "missing_requirements": []}}
        g["unsupported_requirements"] = ["assembly.kinematic-joint/v1"]
        g["assessment"] = dict(ALL_PASS, capability_coverage="FAIL")
        return g

    def test_v2_a_derived_typed_selection_passes(self):
        self.assertNotIn("unsupported_construction_stays_unsupported", failing(self.good_engine_v2()))

    def test_v2_a_model_authored_operation_that_leaked_fails(self):
        g = self.good_engine_v2(); g["required_capabilities"] = ["gear_teeth"]
        self.assertIn("unsupported_construction_stays_unsupported", failing(g))

    def test_v2_an_untyped_requirement_id_fails(self):
        g = self.good_engine_v2(); g["capability_requirements"].append({"id": "thread", "because": "", "hard": True, "for": "construction"})
        self.assertIn("unsupported_construction_stays_unsupported", failing(g))

    def test_v2_a_selection_leftover_not_declared_fails(self):
        g = self.good_engine_v2(); g["unsupported_requirements"] = []
        self.assertIn("unsupported_construction_stays_unsupported", failing(g))

    def test_v2_an_understanding_not_yet_planned_passes_on_its_requirements_alone(self):
        g = self.good_engine_v2(); g.pop("capability_selection"); g["unsupported_requirements"] = []
        self.assertNotIn("unsupported_construction_stays_unsupported", failing(g))

    def test_v2_old_files_keep_the_v1_rule(self):
        g = good_engine()   # pre-N2 shape: model-authored list, declared unsupported
        self.assertNotIn("unsupported_construction_stays_unsupported", failing(g))
        self.assertTrue(ev.EVALUATOR_VERSION.startswith("v2"))

    def test_latency_over_target_fails(self):
        g = good_engine(); g["seconds_to_outline"] = 45.0
        self.assertIn("outline_within_target", failing(g))

    def test_irregular_plurals_match(self):
        self.assertTrue(ev.part_matches({"id": "menisci", "name": "menisci"}, "meniscus"))
        self.assertTrue(ev.part_matches({"id": "connecting_rod", "name": "Connecting Rod"}, "connecting rod"))
        self.assertFalse(ev.part_matches({"id": "conrod", "name": "conrod"}, "connecting rod"))

    def test_category_ladder_cases_load_and_are_scorable(self):
        for version in ("v1", "v2"):
            ladder = ROOT / "tests" / "prompts" / f"CATEGORY-LADDER-FROZEN-{version}.json"
            cases = json.loads(ladder.read_text(encoding="utf-8"))["cases"]
            self.assertTrue(cases)
            for c in cases:
                self.assertEqual(c, ev.load_case(c["id"], ladder))
                self.assertTrue(c["expects"].get("subject_head") and c["expects"].get("parts") and c["expects"].get("hierarchy"))
                self.assertTrue(all(cr["name"] for cr in ev.evaluate({"subject": "", "parts": []}, c["expects"])))

    HOME = {"subject": "two-storey home", "completed": ["systems", "outline", "hierarchy", "relationships", "dimensions"],
            "parts": [{"id": "foundation", "name": "foundation"}, {"id": "ground_floor", "name": "ground floor", "parent": "foundation"},
                      {"id": "first_floor", "name": "first floor"}, {"id": "walls", "name": "walls", "parent": "ground_floor"},
                      {"id": "stairs", "name": "staircase"}, {"id": "door", "name": "door"}],
            "relationships": [{"from": "foundation", "type": "supports", "to": "ground_floor"}, {"from": "ground_floor", "type": "supports", "to": "walls"},
                              {"from": "walls", "type": "supports", "to": "first_floor"}, {"from": "first_floor", "type": "above", "to": "ground_floor"},
                              {"from": "stairs", "type": "connects", "to": "ground_floor"}, {"from": "stairs", "type": "connects", "to": "first_floor"},
                              {"from": "door", "type": "opens_through", "to": "walls"}],
            "behaviours": [], "assessment": dict(ALL_PASS)}

    def test_load_path_follows_supports_downwards_to_the_footing(self):
        got = by_name(ev.evaluate(self.HOME, {"parts": [], "load_path": [{"from": "first floor", "to": "foundation"}]}))
        self.assertTrue(got["load_path_first_reaches_foundation"]["pass"], got["load_path_first_reaches_foundation"]["detail"])
        broken = copy.deepcopy(self.HOME); broken["relationships"] = [r for r in broken["relationships"] if r["from"] != "ground_floor"]
        self.assertFalse(by_name(ev.evaluate(broken, {"parts": [], "load_path": [{"from": "first floor", "to": "foundation"}]}))["load_path_first_reaches_foundation"]["pass"])

    def test_a_load_path_is_not_satisfied_by_attachment(self):
        attached = copy.deepcopy(self.HOME)
        for r in attached["relationships"]: r["type"] = "attached_to" if r["type"] == "supports" else r["type"]
        self.assertFalse(by_name(ev.evaluate(attached, {"parts": [], "load_path": [{"from": "first floor", "to": "foundation"}]}))["load_path_first_reaches_foundation"]["pass"])

    def test_connects_needs_a_relation_to_both_ends(self):
        want = {"parts": [], "connects": [{"part": "staircase|stairs", "between": ["ground floor", "first floor"]}]}
        self.assertTrue(by_name(ev.evaluate(self.HOME, want))["connects_staircase_ground_first"]["pass"])
        one_end = copy.deepcopy(self.HOME); one_end["relationships"] = [r for r in one_end["relationships"] if not (r["from"] == "stairs" and r["to"] == "first_floor")]
        self.assertFalse(by_name(ev.evaluate(one_end, want))["connects_staircase_ground_first"]["pass"])

    def test_spatial_relation_above_is_directional(self):
        want = {"parts": [], "relations": [{"from": "first floor", "type": "above", "to": "ground floor"}]}
        self.assertTrue(by_name(ev.evaluate(self.HOME, want))["relation_first_above_ground"]["pass"])
        inverted = copy.deepcopy(self.HOME)
        for r in inverted["relationships"]:
            if r["type"] == "above": r["from"], r["to"] = r["to"], r["from"]
        self.assertFalse(by_name(ev.evaluate(inverted, want))["relation_first_above_ground"]["pass"])

    def test_informational_dimensions_are_reported_not_required(self):
        a = dict(ALL_PASS); a["external_knowledge_coverage"] = "NOT_CHECKED"; a["physical_system_completeness"] = "NOT_CHECKED"; a["capability_coverage"] = "FAIL"
        g = copy.deepcopy(self.HOME); g["assessment"] = a
        got = by_name(ev.evaluate(g, {"parts": []}))["semantic_dimensions_pass_without_degradation"]
        self.assertTrue(got["pass"], got["detail"]); self.assertIn("physical_system_completeness=NOT_CHECKED", got["detail"])
        a2 = dict(a); a2["requested_content_coverage"] = "FAIL"; g["assessment"] = a2
        self.assertFalse(by_name(ev.evaluate(g, {"parts": []}))["semantic_dimensions_pass_without_degradation"]["pass"])

    def test_frozen_cases_all_load(self):
        for case in ("door", "bicycle-drivetrain", "four-stroke-engine", "classroom", "knee"):
            c = ev.load_case(case)
            self.assertIn("subject_head", c["expects"])


if __name__ == "__main__":
    out = sys.argv.pop(1) if len(sys.argv) > 1 else None
    result = unittest.main(exit=False, verbosity=1).result
    if out:
        Path(out).parent.mkdir(parents=True, exist_ok=True)
        Path(out).write_text(json.dumps({"schema": "nexa.python-test-result.v1", "ran": result.testsRun, "failures": len(result.failures),
                                         "errors": len(result.errors), "names": [str(f[0]) for f in result.failures + result.errors]}, indent=1), encoding="utf-8")
    sys.exit(0 if result.wasSuccessful() else 1)
