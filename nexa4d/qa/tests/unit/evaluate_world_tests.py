"""Regression suite for the world acceptance evaluator (WP6).

A world built the right way passes; each way a built world can be wrong - a part with no entity, an entity that
traces to nothing, storeys at one height, an 'above' relation not honoured, an opening floating under the root, a
foundation above the floor, a flat world, a second sentence that changed two things - is injected and must go red.
World JSON is in the shape World::dump writes: entities with local positions and parents, typed component props.

    python tests/unit/evaluate_world_tests.py [result.json]
"""

import copy, importlib.util, json, sys, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location("evaluate_world", ROOT / "qa" / "tools" / "evaluate-world.py")
ev = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ev)

UNDERSTANDING = {
    "subject": "two-storey home",
    "parts": [{"id": "foundation", "name": "foundation", "role": "structural_element"}, {"id": "ground_floor", "name": "ground floor", "role": "level"},
              {"id": "first_floor", "name": "first floor", "role": "level"}, {"id": "walls", "name": "external walls", "role": "structural_element"},
              {"id": "front_door", "name": "front door", "role": "opening"}, {"id": "roof", "name": "roof", "role": "structural_element"}],
    "relationships": [{"from": "first_floor", "type": "above", "to": "ground_floor"}, {"from": "foundation", "type": "supports", "to": "ground_floor"},
                      {"from": "walls", "type": "supports", "to": "first_floor"}, {"from": "front_door", "type": "opens_through", "to": "walls"},
                      {"from": "roof", "type": "above", "to": "first_floor"}],
}


def ent(i, name, category, parent, z, x=0.0):
    return {"id": i, "name": name, "category": category, "parent": parent, "children": [], "local": {"position": {"x": x, "y": 0.0, "z": z}}}


def geom(cid, owner, x, y, z):
    return {"id": cid, "owner": owner, "type": "geometry", "props": {"primitive": {"t": "string", "v": "box"}, "x": {"t": "double", "v": x}, "y": {"t": "double", "v": y}, "z": {"t": "double", "v": z}}}


def origin(cid, owner, kind, semantic, assumption=""):
    s = lambda v: {"t": "string", "v": v}
    return {"id": cid, "owner": owner, "type": "origin", "props": {"origin_id": s(f"storey-envelope/{semantic}/{owner}"), "origin_kind": s(kind), "semantic_entity_id": s(semantic),
            "provider_id": s("storey-envelope"), "provider_version": s("2"), "assumption_id": s(assumption), "confidence": {"t": "double", "v": 0.5}, "generation_revision": {"t": "int", "v": 1}}}


def good_world():
    ents = [ent(1, "two-storey home", "understood.two_storey_home", None, 2.6), ent(2, "foundation", "understood.part", 1, -3.0),
            ent(3, "ground floor", "understood.part", 1, -2.7), ent(4, "first floor", "understood.part", 1, 0.0),
            ent(5, "external walls", "understood.part", 1, 0.0), ent(6, "south wall, storey 1", "understood.piece", 5, -1.25),
            ent(7, "front door", "understood.part", 6, -0.3), ent(8, "roof", "understood.part", 1, 2.6), ent(9, "east slope of the roof", "understood.piece", 8, 0.8),
            ent(16, "assumed window (assumed)", "understood.piece", 6, 0.2)]
    comps = [geom(10, 2, 8.4, 6.4, 0.3), geom(11, 3, 8, 6, 0.25), geom(12, 4, 8, 6, 0.25), geom(13, 6, 8, 0.25, 2.7), geom(14, 7, 0.85, 0.08, 2.05), geom(15, 9, 4.6, 6.6, 0.2),
             origin(20, 1, "user_stated", "root"), origin(21, 2, "model_hypothesis", "foundation"), origin(22, 3, "model_hypothesis", "ground_floor"),
             origin(23, 4, "model_hypothesis", "first_floor"), origin(24, 5, "model_hypothesis", "walls"), origin(25, 6, "generated_piece", "walls"),
             origin(26, 7, "model_hypothesis", "front_door"), origin(27, 8, "model_hypothesis", "roof"), origin(28, 9, "generated_piece", "roof"),
             origin(29, 16, "provider_assumption", "walls", "assumed-openings")]
    return {"format": "nexa-world-v3", "entities": ents, "components": comps}


def by_name(crits):
    return {c["name"]: c for c in crits}


class WorldEvaluatorTests(unittest.TestCase):
    def test_a_well_built_world_passes_every_applicable_criterion(self):
        got = by_name(ev.evaluate(UNDERSTANDING, good_world()))
        for name in ("every_part_has_an_entity", "every_entity_traces_to_a_part", "storeys_stand_at_different_heights", "openings_are_hosted_by_walls", "structure_reaches_the_ground", "nothing_is_flat",
                     "every_entity_has_an_origin", "every_piece_and_assumption_names_a_semantic_part", "assumptions_are_distinguishable_by_origin_not_by_name"):
            self.assertTrue(got[name]["pass"], f"{name}: {got[name]['detail']}")
        self.assertIsNone(got["constructed_not_placeholder"]["pass"])

    # ---- v2 of the evaluator (N3): origins
    def test_an_entity_without_an_origin_fails(self):
        w = good_world(); w["components"] = [c for c in w["components"] if not (c["type"] == "origin" and c["owner"] == 6)]
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["every_entity_has_an_origin"]["pass"])

    def test_a_piece_whose_semantic_part_is_missing_fails(self):
        w = good_world()
        for c in w["components"]:
            if c["type"] == "origin" and c["owner"] == 9: c["props"]["semantic_entity_id"] = {"t": "string", "v": "chimney"}
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["every_piece_and_assumption_names_a_semantic_part"]["pass"])

    def test_an_assumed_entity_marked_only_by_its_name_fails(self):
        w = good_world()
        for c in w["components"]:
            if c["type"] == "origin" and c["owner"] == 16: c["props"]["origin_kind"] = {"t": "string", "v": "generated_piece"}
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["assumptions_are_distinguishable_by_origin_not_by_name"]["pass"])
        w2 = good_world()
        for c in w2["components"]:
            if c["type"] == "origin" and c["owner"] == 16: c["props"]["assumption_id"] = {"t": "string", "v": ""}
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w2))["assumptions_are_distinguishable_by_origin_not_by_name"]["pass"])

    def test_a_v2_world_leaves_the_origin_criteria_not_applicable(self):
        w = good_world(); w["format"] = "nexa-world-v2"; w["components"] = [c for c in w["components"] if c["type"] != "origin"]
        got = by_name(ev.evaluate(UNDERSTANDING, w))
        for name in ("every_entity_has_an_origin", "every_piece_and_assumption_names_a_semantic_part", "assumptions_are_distinguishable_by_origin_not_by_name"):
            self.assertIsNone(got[name]["pass"])
        self.assertTrue(ev.EVALUATOR_VERSION.startswith("v2"))

    def test_a_missing_part_entity_fails(self):
        w = good_world(); w["entities"] = [e for e in w["entities"] if e["name"] != "roof"]
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["every_part_has_an_entity"]["pass"])

    def test_an_entity_that_traces_to_nothing_fails(self):
        w = good_world(); w["entities"].append(ent(30, "chandelier", "understood.part", 1, 1.0))
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["every_entity_traces_to_a_part"]["pass"])
        w2 = good_world(); w2["entities"].append(ent(31, "loose piece", "understood.piece", 1, 1.0))
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w2))["every_entity_traces_to_a_part"]["pass"])

    # ---- v2.1 (2026-10-31, finding A2): NEXA's assumed services hang on the thing itself and name in their origin the part
    #      they were made for; that traces them. One whose origin names no part of the understanding still fails.
    def test_an_assumed_piece_on_the_thing_traces_to_the_part_its_origin_names(self):
        w = good_world()
        w["entities"] += [ent(32, "Water supply (assumed)", "understood.piece", 1, 0.0), ent(33, "Water supply pipe 1 (20 mm)", "understood.piece", 32, -0.75)]
        w["components"] += [origin(34, 32, "provider_assumption", "ground_floor", "assumed-water"), origin(35, 33, "generated_piece", "ground_floor")]
        self.assertTrue(by_name(ev.evaluate(UNDERSTANDING, w))["every_entity_traces_to_a_part"]["pass"], by_name(ev.evaluate(UNDERSTANDING, w))["every_entity_traces_to_a_part"]["detail"])
        for c in w["components"]:
            if c["type"] == "origin" and c["owner"] == 33: c["props"]["semantic_entity_id"] = {"t": "string", "v": "chimney"}
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["every_entity_traces_to_a_part"]["pass"])

    def test_storeys_at_one_height_fail_and_an_inverted_above_fails(self):
        w = good_world(); [e for e in w["entities"] if e["name"] == "first floor"][0]["local"]["position"]["z"] = -2.7
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["storeys_stand_at_different_heights"]["pass"])
        w2 = good_world(); a = [e for e in w2["entities"] if e["name"] == "first floor"][0]; b = [e for e in w2["entities"] if e["name"] == "ground floor"][0]
        a["local"]["position"]["z"], b["local"]["position"]["z"] = b["local"]["position"]["z"], a["local"]["position"]["z"]
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w2))["storeys_stand_at_different_heights"]["pass"])

    def test_an_opening_floating_under_the_root_fails(self):
        w = good_world(); [e for e in w["entities"] if e["name"] == "front door"][0]["parent"] = 1
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["openings_are_hosted_by_walls"]["pass"])

    def test_a_foundation_above_the_floor_fails(self):
        w = good_world(); [e for e in w["entities"] if e["name"] == "foundation"][0]["local"]["position"]["z"] = 5.0
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["structure_reaches_the_ground"]["pass"])

    def test_a_flat_world_fails(self):
        w = good_world()
        for e in w["entities"]: e["local"]["position"]["z"] = 0.0
        for c in w["components"]: c["props"]["z"] = {"t": "double", "v": 0.1}
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w))["nothing_is_flat"]["pass"])

    def test_a_second_sentence_must_change_exactly_one_geometry(self):
        w = good_world(); m = copy.deepcopy(w); m["components"][5]["props"]["z"] = {"t": "double", "v": 0.4}
        self.assertTrue(by_name(ev.evaluate(UNDERSTANDING, w, m))["a_second_sentence_changed_exactly_one_part"]["pass"])
        m2 = copy.deepcopy(m); m2["components"][1]["props"]["z"] = {"t": "double", "v": 0.5}
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w, m2))["a_second_sentence_changed_exactly_one_part"]["pass"])
        self.assertFalse(by_name(ev.evaluate(UNDERSTANDING, w, w))["a_second_sentence_changed_exactly_one_part"]["pass"])

    def test_without_roles_the_storey_and_opening_criteria_are_not_applicable(self):
        u = copy.deepcopy(UNDERSTANDING)
        for p in u["parts"]: p.pop("role", None)
        got = by_name(ev.evaluate(u, good_world()))
        self.assertIsNone(got["storeys_stand_at_different_heights"]["pass"]); self.assertIsNone(got["openings_are_hosted_by_walls"]["pass"])


if __name__ == "__main__":
    result_path = sys.argv.pop(1) if len(sys.argv) > 1 else None
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(WorldEvaluatorTests)
    result = unittest.TextTestRunner(verbosity=1).run(suite)
    if result_path:
        Path(result_path).write_text(json.dumps({"checks": [{"name": "evaluate_world_regression", "pass": result.wasSuccessful(), "detail": f"{result.testsRun} tests, {len(result.failures)} failures, {len(result.errors)} errors"}]}, indent=1), encoding="utf-8")
    sys.exit(0 if result.wasSuccessful() else 1)
