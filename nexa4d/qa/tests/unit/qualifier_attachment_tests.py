"""Tests of evidence attachment (correction stage 3 of the reading tool, 2026-11-16).

machine-learning/knowledge/tools/attach_qualifiers.py finds, in every sentence of a document's structure tree, the
claims and the qualifiers of those claims, each qualifier with its span, its unit, its role, its target(s) and its
status, and every negation with the exact words it negates. These tests hold it to the owner's stage-3 instruction
(2026-11-16, evening), with the right reading AND the wrong one for each relation (the rule of mistake 265):
structural scope (a qualifier reaches only claims inside its scope), valid targets, the roles kept distinct
(condition, exception, restriction, purpose, explanation and the rest), roles decided by grammatical place and never
by the cue word alone, negation kept with its words, ambiguity kept uncertain with every candidate, several targets
where the source requires them, evidence for every relation, nothing derived.

Passing these tests does not prove that meaning is read rightly: they check structure and form, on pages written here
and on development pages. Part 1 analyses pages written here. Part 2 analyses real pages extracted on this machine
(builds/knowledge, not in git); each is skipped when its tree is missing. Every real page here is a development page
(seen before); the independent evaluation comes after the tool is frozen (stage 8).

    D:\\personal project\\NEXA-4\\.tools\\python-knowledge\\python.exe qa/tests/unit/qualifier_attachment_tests.py
"""

import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TOOL = ROOT / "machine-learning" / "knowledge" / "tools" / "attach_qualifiers.py"
spec = importlib.util.spec_from_file_location("attach_qualifiers", TOOL)
aq = importlib.util.module_from_spec(spec)
spec.loader.exec_module(aq)
ds, cu = aq.ds, aq.cu


def source(standing="law"):
    return {"id": "test", "standing": standing, "publisher": "a test", "country": "India", "region": "", "year": 2020, "status": ""}


def convention(kind="binding", **more):
    c = {"documents": ["test"], "stated": [], "default_part": {"status": "a test part", "kind": kind, "basis": "the test"},
         "definitions_part": None, "interpretation_by": None}
    c.update(more)
    return c


def analysed(*page_texts, **more):
    s = ds.structure_of("test", [{"page": k + 1, "text": t} for k, t in enumerate(page_texts)])
    return s, aq.attach(s, source(), convention(**more), None, None, {})


def text_of(s, locations):
    return " ".join(" ".join(s.page_text[p][a:b].split()) for p, a, b in locations)


def sentence(s, result, words):
    for r in result["sentences"]:
        if " ".join(words.split()) in text_of(s, r["locations"]):
            return r
    raise AssertionError(f"no sentence holds {words!r}")


def qual(s, r, words):
    found = [q for q in r["qualifiers"] if text_of(s, q["at"]).startswith(words) or text_of(s, q["at"]).strip("()").startswith(words)]
    assert found, f"no qualifier opens with {words!r}: {[text_of(s, q['at']) for q in r['qualifiers']]}"
    return found[0]


def claim_ids(r):
    return [c["id"] for c in r["claims"]]


def targets(q):
    return [t["id"] for t in q["targets"]]


def across(result, kind_or_id):
    found = [x for x in result["across_units"] if x["id"].endswith(":as-" + kind_or_id) or x["id"] == kind_or_id]
    return found


def valid(test, s, result):
    """Every relation has evidence and a valid target; every span is the source's own text inside its sentence;
    nothing is derived."""
    ids = set()
    for r in result["sentences"]:
        ids.add(r["id"])
        for c in r.get("claims", []):
            ids.add(c["id"])
        for q in r.get("qualifiers", []):
            ids.add(q["id"])
    for r in result["sentences"]:
        if not r["prose"]["reliable"]:
            test.assertFalse(r.get("claims"), r["id"])
            continue
        test.assertEqual(r["derived"], [])
        inside = {(p, k) for p, a, b in r["locations"] for k in range(a, b)}
        for q in r["qualifiers"]:
            test.assertTrue(all((p, k) in inside for p, a, b in q["at"] for k in range(a, b)), q["id"])
            test.assertIn(q["status"], ("attached", "uncertain", "not attached"))
            for t in q["targets"]:
                test.assertIn(t["id"], ids)
                test.assertTrue(t["basis"])
            if q["status"] == "attached":
                test.assertTrue(q["targets"])
            if q["status"] == "uncertain":
                test.assertGreaterEqual(len(q["candidates"]), 1)
                test.assertFalse(q["targets"])
        for n in r["negations"]:
            test.assertTrue(all((p, k) in inside for p, a, b in n["scope"] for k in range(a, b)))
            test.assertIn(n["in"], ids)
    for x in result["across_units"]:
        for t in x.get("targets", []) + [{"id": c} for c in x.get("candidates", [])]:
            test.assertIn(t["id"], ids)


# ======================================================================= part 1: pages written here

class Scope(unittest.TestCase):
    """A qualifier that stands as a unit or a whole sentence reaches only claims inside its structural scope."""

    def test_a_proviso_reaches_only_its_own_clause(self):
        s, result = analysed("6.1 Roads\nThe road shall be 9 m wide: Provided that the Committee may relax the width to 6 m.\n6.2 Setbacks\nThe setback shall be 3 m.\n")
        rule, other = sentence(s, result, "The road shall be 9 m wide"), sentence(s, result, "The setback shall be 3 m")
        provisos = [x for x in result["across_units"] if x["kind"] == "proviso"]
        self.assertEqual(len(provisos), 1)
        self.assertEqual(provisos[0]["role"], "exception")               # "may relax": it relaxes
        self.assertEqual(targets(provisos[0]), claim_ids(rule))
        self.assertNotIn(claim_ids(other)[0], targets(provisos[0]) + provisos[0]["candidates"])
        valid(self, s, result)

    def test_however_after_a_table_qualifies_its_clause_across_paragraphs(self):
        s, result = analysed("9.1 Shafts\nThe size shall not be less than the values given below:\nHeight in m\n9.0\n1.5\n1.0\n15.0\n3.0\n1.2\n"
                             "However, it is not mandatory in case of buildings where mechanical ventilation is provided.\n9.2 Parapet\nParapets should be 1.0 m high.\n")
        rule = sentence(s, result, "The size shall not be less than")
        however = across(result, "however")
        self.assertEqual(len(however), 1)
        self.assertEqual((however[0]["role"], however[0]["status"]), ("exception", "attached"))
        self.assertEqual(targets(however[0]), claim_ids(rule))
        r = sentence(s, result, "However, it is not mandatory")
        cond = qual(s, r, "in case of buildings")
        self.assertEqual((cond["role"], targets(cond)), ("condition", claim_ids(r)))
        valid(self, s, result)

    def test_however_in_the_next_clause_never_reaches_back(self):
        s, result = analysed("9.1 Shafts\nThe shaft shall be 1.5 sq.m.\n9.2 Parapet\nHowever, it is not mandatory where the roof is not accessible.\n")
        shaft = sentence(s, result, "The shaft shall be")
        for x in result["across_units"]:
            self.assertNotIn(claim_ids(shaft)[0], targets(x) + x.get("candidates", []))

    def test_a_however_sentence_with_its_own_obligation_is_a_separate_claim(self):
        s, result = analysed("7.22 Parapet\nParapet walls should not be less than 1.0 m high. However on terraces with tanks, a light screen shall be built to hide them.\n")
        x = across(result, "however")[0]
        self.assertEqual((x["role"], x["status"]), ("contrast", "not a qualifier"))
        self.assertEqual(x["targets"], [])

    def test_this_does_not_apply_stays_with_its_own_item(self):
        s, result = analysed("2.17 External stairs should meet all of the following.\n"
                             "c. Fire resisting construction should be provided within 1800mm of the route. This does not apply if there are alternative routes.\n"
                             "e. Glazing should be fixed shut.\n")
        c, e = sentence(s, result, "Fire resisting construction should be provided"), sentence(s, result, "Glazing should be fixed shut")
        x = across(result, "release")[0]
        self.assertEqual((x["role"], targets(x)), ("exception", claim_ids(c)))
        self.assertNotIn(claim_ids(e)[0], targets(x) + x.get("candidates", []))

    def test_a_footnote_qualifies_the_sentence_that_carries_its_mark(self):
        s, result = analysed("7.1 Widths\nThe corridor width shall be 1.0* m.\n*If the unit is above 50 sq.m.\n7.2 Next\nThe stair shall be 0.9 m wide.\n")
        x = across(result, "footnote")
        self.assertEqual(len(x), 1)
        self.assertEqual(targets(x[0]), claim_ids(sentence(s, result, "The corridor width shall be")))

    def test_a_note_after_several_claims_stays_uncertain_with_every_candidate(self):
        s, result = analysed("4.1 Rooms\nRooms shall be 3 m wide. Kitchens shall be 2.4 m wide.\nNote: These widths may be reduced by one tenth.\n4.2 Next\nThe stair shall be 0.9 m wide.\n")
        x = across(result, "note")[0]
        self.assertEqual(x["status"], "uncertain")
        self.assertEqual(sorted(x["candidates"]), sorted(claim_ids(sentence(s, result, "Rooms shall be")) + claim_ids(sentence(s, result, "Kitchens shall be"))))

    def test_a_further_proviso_qualifies_what_the_proviso_before_it_qualifies(self):
        s, result = analysed("6.1 Setbacks\nThe setback shall be 3 m: Provided that the authority may relax it; Provided further that no relaxation exceeds 1 m.\n6.2 Other\nThe stair shall be 1 m wide.\n")
        provisos = [x for x in result["across_units"] if x["kind"] == "proviso"]
        self.assertEqual(len(provisos), 2)
        self.assertEqual(targets(provisos[1]) + provisos[1]["candidates"], targets(provisos[0]) + provisos[0]["candidates"])


class Roles(unittest.TestCase):
    """Each role from its cue AND its grammatical place; the right role and the wrong one."""

    def role_of(self, sentence_text, opening, **more):
        s, result = analysed(sentence_text + "\n", **more)
        r = result["sentences"][0]
        q = qual(s, r, opening)
        return q, r, s

    def test_but_not_is_a_restriction_never_an_exception(self):
        q, r, s = self.role_of("The window shall open to an open space, but not into a shaft.", "but not into a shaft")
        self.assertEqual(q["role"], "restriction")
        self.assertEqual(targets(q), claim_ids(r))

    def test_unless_and_except_are_exceptions(self):
        self.assertEqual(self.role_of("The courtyard shall be 3 m wide unless mechanically ventilated.", "unless")[0]["role"], "exception")
        self.assertEqual(self.role_of("Doors should be fire resisting, except for a single exit door.", "except for")[0]["role"], "exception")

    def test_an_exclusion_is_decided_by_its_place(self):
        self.assertEqual(self.role_of("All rooms except kitchens shall have a window.", "except kitchens")[0]["role"], "restriction")
        self.assertEqual(self.role_of("All rooms shall have a window, except kitchens.", "except kitchens")[0]["role"], "exception")
        self.assertEqual(self.role_of("“window” means an opening other than a door.", "other than")[0]["role"], "definitional limit")
        self.assertEqual(self.role_of("Buildings other than houses shall have two stairs.", "other than")[0]["role"], "restriction")

    def test_purpose_reason_concession_scope_override_selector(self):
        q, r, s = self.role_of("The kitchen is lighted on one side only, so as not to overlook the library.", "so as not to")
        self.assertEqual(q["role"], "purpose")
        neg = [n for n in r["negations"] if n["in"] == q["id"]]
        self.assertEqual(text_of(s, neg[0]["scope"]), "to overlook the library")
        self.assertEqual(self.role_of("Walls shall be 23 cm thick because the load is high.", "because")[0]["role"], "reason")
        self.assertEqual(self.role_of("The sill shall be 0.9 m high although lower sills are common.", "although")[0]["role"], "concession")
        self.assertEqual(self.role_of("The criterion should be met at all times, regardless of whether there are occupants.", "regardless of")[0]["role"], "scope")
        self.assertEqual(self.role_of("Notwithstanding the above, the area shall be one tenth of the floor.", "Notwithstanding")[0]["role"], "override")
        self.assertEqual(self.role_of("The window shall be 1.0 sq.m or one tenth of the floor whichever is more.", "whichever")[0]["role"], "selector")

    def test_lists_details_and_references(self):
        q, r, s = self.role_of("Rooms shall have apertures, such as window, glazed door and fan lights, opening to the air.", "such as")
        self.assertEqual(q["role"], "illustration")
        self.assertEqual(text_of(s, q["at"]), "such as window, glazed door and fan lights")
        self.assertEqual(r["claims"][0]["types"], ["requirement"])          # the requirement stays a requirement
        self.assertNotIn("window", text_of(s, r["claims"][0]["at"]))
        self.assertEqual(self.role_of("Construction should be provided for the building (including doors).", "including")[0]["role"], "inclusion")
        self.assertEqual(self.role_of("The building shall be lockable, i.e. all doors have to be provided.", "i.e.")[0]["role"], "restatement")
        self.assertEqual(self.role_of("Water supply shall be as per table 9.1, 9.2 and 9.14.", "as per")[0]["role"], "dependency")
        self.assertEqual(self.role_of("Use the areas shown in the diagram (see Diagram 5.3).", "see Diagram")[0]["role"], "dependency")
        self.assertEqual(self.role_of("Doors should be fire resisting (minimum E 30).", "minimum E 30")[0]["role"], "detail")

    def test_where_and_when_by_their_place(self):
        self.assertEqual(self.role_of("Screens shall be built, where tanks are installed.", "where")[0]["role"], "condition")
        self.assertEqual(self.role_of("Screens shall be built in the portion where tanks are installed.", "where")[0]["role"], "modifier")
        self.assertEqual(self.role_of("Ventilation is not mandatory in cases where fans are provided.", "where")[0]["role"], "condition")
        self.assertEqual(self.role_of("The rule shall not apply where the roof is not accessible.", "where")[0]["role"], "condition")
        self.assertEqual(self.role_of("Pollutants are only of concern when the dwelling is occupied.", "when")[0]["role"], "condition")
        self.assertEqual(self.role_of("Works shall stop in the period when it rains.", "when")[0]["role"], "modifier")

    def test_cue_words_that_are_no_cue_here(self):
        s, result = analysed("A water tank shall be provided that holds two days of water.\n")
        self.assertEqual(result["sentences"][0]["qualifiers"], [])            # "provided that" after "be" is no proviso
        s, result = analysed("Ramps, if any, shall be 1.2 m wide.\n")
        self.assertFalse([q for q in result["sentences"][0]["qualifiers"] if q["role"] == "condition"])   # "if any"
        s, result = analysed("All rooms shall have for the admission of light one window.\n")
        self.assertEqual(result["sentences"][0]["qualifiers"], [])            # "for" inside a clause is no cue
        self.assertEqual(self.role_of("For buildings above 15 m, the stair shall be 1.5 m wide.", "For buildings")[0]["role"], "condition")
        self.assertEqual(self.role_of("For ventilating the bathrooms, shafts shall be provided.", "For ventilating")[0]["role"], "purpose")


class Targets(unittest.TestCase):
    """A qualifier inside another qualifies it; ambiguity stays uncertain with every candidate; several targets only
    where the source requires them."""

    def test_a_qualifier_inside_a_qualifier_qualifies_it(self):
        s, result = analysed("7.22 Parapet walls should not be less than 1.0 m high (shall not apply where the roof is not accessible by a staircase).\n")
        r = result["sentences"][0]
        exc, cond = qual(s, r, "shall not apply"), qual(s, r, "where the roof")
        self.assertEqual((exc["role"], targets(exc)), ("exception", claim_ids(r)))
        self.assertEqual((cond["role"], targets(cond)), ("condition", [exc["id"]]))
        valid(self, s, result)

    def test_a_parenthesis_after_a_restriction_stays_uncertain(self):
        s, result = analysed("c. At least a window opening to an open space, but not into a shaft (unless mechanically ventilated).\n")
        r = sentence(s, result, "At least a window")        # a lone "c." is no list mark: the tree cuts it off as a fragment
        restriction, unless = qual(s, r, "but not into a shaft"), qual(s, r, "unless")
        self.assertEqual(unless["role"], "exception")
        self.assertEqual(unless["status"], "uncertain")
        self.assertEqual(sorted(unless["candidates"]), sorted([restriction["id"]] + claim_ids(r)))

    def test_a_clause_opening_two_claims_joined_by_and_stays_uncertain(self):
        s, result = analysed("Where the plot is small, the setback shall be 1 m and the coverage shall be 75 percent.\n")
        r = result["sentences"][0]
        self.assertEqual(len(r["claims"]), 2)
        q = qual(s, r, "Where the plot is small")
        self.assertEqual((q["status"], sorted(q["candidates"])), ("uncertain", sorted(claim_ids(r))))

    def test_a_semicolon_sets_claims_apart(self):
        s, result = analysed("For houses, the setback shall be 3 m; for shops the setback shall be 6 m.\n")
        r = result["sentences"][0]
        self.assertEqual(len(r["claims"]), 2)
        self.assertEqual(targets(qual(s, r, "For houses")), [r["claims"][0]["id"]])

    def test_a_qualifier_between_two_claims_joined_only_by_a_comma_stays_uncertain(self):
        s, result = analysed("The open space shall be kept unbuilt except where the requirement is less than 7.5 m, the entire space shall be kept unbuilt.\n")
        r = result["sentences"][0]
        q = qual(s, r, "except where")
        self.assertEqual((q["status"], sorted(q["candidates"])), ("uncertain", sorted(claim_ids(r))))

    def test_a_clause_after_a_phrase_may_narrow_its_words_or_the_whole(self):
        s, result = analysed("“window” means an opening other than a door which provides light to a space.\n")
        r = result["sentences"][0]
        limit, which = qual(s, r, "other than a door"), qual(s, r, "which provides")
        self.assertEqual(which["status"], "uncertain")
        self.assertIn(limit["id"], which["candidates"])
        self.assertIn(r["claims"][0]["id"], which["candidates"])

    def test_a_lead_in_condition_reaches_every_item_that_completes_it(self):
        s, result = analysed("5.1 Where the building is above 15 m in height, the following shall be provided:\na. a lift for twelve persons;\nb. a second stair of 1.5 m width.\n")
        lead = sentence(s, result, "the following shall be provided")
        q = qual(s, lead, "Where the building")
        items = [sentence(s, result, "a lift for twelve")["claims"][0]["id"], sentence(s, result, "a second stair")["claims"][0]["id"]]
        self.assertEqual(targets(q), claim_ids(lead) + items)               # several targets: the source requires them
        self.assertEqual(q["status"], "attached")


class Negations(unittest.TestCase):
    def negations(self, text):
        s, result = analysed(text + "\n")
        r = result["sentences"][0]
        return s, r, [(n["kind"], text_of(s, n["scope"]), n["in"]) for n in r["negations"]]

    def test_each_negation_with_the_words_it_negates(self):
        s, r, negs = self.negations("The window shall open to an open space, but not into a shaft.")
        self.assertIn(("restriction", "into a shaft", qual(s, r, "but not")["id"]), negs)
        s, r, negs = self.negations("The parapet shall not be less than 1.0 m high.")
        self.assertEqual(negs[0][:2], ("bound", "shall not be less than 1.0 m high"))
        self.assertEqual(negs[0][2], r["claims"][0]["id"])
        s, r, negs = self.negations("The rule shall not apply where the terrace is not accessible by a staircase.")
        self.assertIn(("content", "accessible by a staircase", qual(s, r, "where")["id"]), negs)
        s, r, negs = self.negations("No portion of a room shall be assumed to be lighted.")
        self.assertEqual(negs[0][0], "deontic")
        s, r, negs = self.negations("Not only walls but also floors shall be dry.")
        self.assertEqual(negs, [])                                          # "not only" negates nothing

    def test_a_negation_in_a_side_clause_stays_there(self):
        s, result = analysed("Provided further that, for such buildings for which a certificate is not mandatory, the setback shall be as in Table 6.\n")
        r = result["sentences"][0]
        modifier = qual(s, r, "for which a certificate")
        self.assertEqual(modifier["forms"][0]["type"], "no obligation")
        self.assertEqual(r["claims"][0]["types"], ["requirement"])          # the claim is not "no obligation"
        self.assertTrue(any(n["in"] == modifier["id"] and n["kind"] == "deontic" for n in r["negations"]))


class ClaimsAndProse(unittest.TestCase):
    def test_a_claim_keeps_only_its_own_forms(self):
        s, result = analysed("In rooms where there has to be a fire, ceilings should be flat, so that they can be wiped off.\n")
        r = result["sentences"][0]
        self.assertEqual(r["claims"][0]["types"], ["recommendation"])       # "has to" and "can" are in its qualifiers

    def test_a_sentence_break_left_after_etc_splits_claims(self):
        s, result = analysed("A screen shall hide the tanks etc. For buildings above 24 m, the parapet shall be 1.5 m high.\n")
        r = result["sentences"][0]
        self.assertEqual(len(r["claims"]), 2)
        self.assertEqual(targets(qual(s, r, "For buildings")), [r["claims"][1]["id"]])

    def test_units_that_are_not_reliable_prose_stay_visible(self):
        s, result = analysed("Diagram 2.7 Fire resistance near stairs O N L I N E V E R S I O N stairs.\n")
        self.assertFalse(result["sentences"][0]["prose"]["reliable"])
        s, result = analysed("No fire resistance required for door NOTE: 1100mm above 1800mm at 6m max. 9m below.\n")
        self.assertIn("labels", result["sentences"][0]["prose"]["why_not"])
        s, result = analysed("1 Upto 12 2 — 2 More than 12 & less than 15 3 — 3 15 and upto 18 4.5 50%.\n")
        self.assertIn("values", result["sentences"][0]["prose"]["why_not"])
        s, result = analysed("7.2 Kitchen: Every room used as a kitchen shall have\na. An impermeable floor;\nb. a window.\n")
        self.assertTrue(sentence(s, result, "An impermeable floor")["prose"]["reliable"])   # a short item completes its lead-in

    def test_a_caption_inside_a_sentence_ends_the_prose(self):
        s, result = analysed("The setbacks shall be as given in Table No. 6 below: Table No. 6: Minimum setbacks Height (in meters) Coverage\n")
        r = result["sentences"][0]
        self.assertIn("not_read", r["prose"])
        self.assertNotIn("Coverage", " ".join(text_of(s, q["at"]) for q in r["qualifiers"]))


class FaultsFoundByTheFirstSample(unittest.TestCase):
    """Regression tests written AFTER the first random sample of 40 qualifiers (2026-11-16) showed these faults: they
    keep the fixes, and are not a measure (the samples are)."""

    def one(self, text):
        s, result = analysed(text + "\n")
        r = result["sentences"][0]
        return s, r, {text_of(s, q["at"]): q for q in r.get("qualifiers", [])}

    def test_roles(self):
        s, r, qs = self.one("Instructions should say how and when to use the ventilation system.")
        self.assertFalse([q for q in qs.values() if q["role"] == "condition"])          # an embedded question
        s, r, qs = self.one("There is 400mm of worktop beside the fridge where this is taller than the worktop.")
        self.assertEqual(qs["where this is taller than the worktop"]["role"], "condition")
        s, r, qs = self.one("For it is from this revolution that we find the figure.")
        self.assertFalse([q for q in qs.values() if q["role"] == "condition"])          # "For it is": because

    def test_extents(self):
        s, r, qs = self.one("There can be no definite rule, because we cannot obtain the supplies we desire.")
        self.assertIn("because we cannot obtain the supplies we desire", qs)
        s, r, qs = self.one("If the temple is to be more than twenty feet in width, let two columns be placed between the antae.")
        q = qs["If the temple is to be more than twenty feet in width"]
        self.assertEqual((q["status"], q["extent_known"]), ("attached", True))
        s, r, qs = self.one("For Class 2b buildings, provide effective horizontal ties, as described in the Standards.")
        self.assertIn("For Class 2b buildings", qs)
        s, r, qs = self.one("Exit doorways shall open outwards, that is away from the room but shall not obstruct the travel along any exit.")
        self.assertIn("that is away from the room", qs)
        s, r, qs = self.one("The columns which support it, are represented too slender.")
        self.assertIn("which support it", qs)

    def test_units_and_tables(self):
        s, r, qs = self.one("The air permeability should be lower than 3m3/(h·m2) at 50Pa.")
        self.assertEqual(qs, {})                                                      # a unit, not a parenthesis
        s, result = analysed("Cost breakup Item Cost (INR) Foundation 24,878/- Walls 50,169/- Doors 6,500/- Roof 57,164/- Total 1,38,711/-\n")
        self.assertFalse(result["sentences"][0]["prose"]["reliable"])


class FaultsFoundByTheSecondSample(unittest.TestCase):
    """Regression tests written AFTER the second random sample of 40 qualifiers (2026-11-16) showed these faults."""

    def one(self, text):
        s, result = analysed(text + "\n")
        r = result["sentences"][0]
        return s, r, {text_of(s, q["at"]): q for q in r.get("qualifiers", [])}

    def test_phrases_end_before_a_finite_verb_and_labels_are_no_parentheses(self):
        s, r, qs = self.one("King Demetrius, who because of his stubborn courage was called Poliorcetes, brought an architect.")
        self.assertIn("because of his stubborn courage", qs)
        s, r, qs = self.one("Paragraphs (2B) and (2C) do not apply where regulation 20A applies to the work.")
        self.assertNotIn("(2B)", qs)

    def test_places_capitals_and_instructions(self):
        s, r, qs = self.one("The plan is based upon those seen in Western New York, where the farms are large grain farms.")
        self.assertEqual(qs["where the farms are large grain farms"]["role"], "modifier")
        s, result = analysed("APPLICATION TO ERECT, RE-ERECT, DEMOLISH OR TO MAKE ALTERATION IN A BUILDING AS PER DESIGN\n")
        self.assertFalse(result["sentences"][0]["prose"]["reliable"])
        s, r, qs = self.one("Where routes form part of a means of escape, refer to Approved Document B.")
        self.assertIn("refer to Approved Document B", text_of(s, r["claims"][0]["at"]))

    def test_such_as_after_a_condition_and_a_short_list_end(self):
        s, r, qs = self.one("Linings are suitable for use if the flue gas temperature is unlikely to exceed 250°C such as clay liners.")
        q = next(q for t, q in qs.items() if t.startswith("such as"))
        self.assertEqual(q["status"], "uncertain")
        s, r, qs = self.one("A building, when shaken at its base in a certain direction, swings back and forth such that all points move by the same amount.")
        self.assertIn("when shaken at its base in a certain direction", qs)


# ======================================================================= part 2: development pages

_cache = {}


def real(sid, *pages):
    if not (ds.OUT / f"{sid}.structure.json").exists():
        raise unittest.SkipTest(f"no structure tree for {sid}")
    if (sid, pages) not in _cache:
        _cache[(sid, pages)] = aq.attach_document(sid, set(pages))
    return _cache[(sid, pages)]


class DevelopmentCases(unittest.TestCase):
    """The failures of the 24-case development run (T5, T7, T8, A1, A3, A4, A8, T4, T14, T15) and the stage-3 cases
    the owner named, on their own pages. These pages were seen during development: they are regression cases, not an
    independent measure."""

    def test_T7_but_not_unless_and_whichever(self):
        s, result = real("in-dl-ubbl-2016", 55)
        r = sentence(s, result, "At least a window not less than 1.0 sq.m")
        self.assertEqual(r["claims"][0]["types"], ["requirement"])
        self.assertEqual(qual(s, r, "whichever is more")["role"], "selector")
        restriction = qual(s, r, "but not into a shaft")
        self.assertEqual((restriction["role"], targets(restriction)), ("restriction", claim_ids(r)))
        unless = qual(s, r, "unless mechanically ventilated")
        self.assertEqual((unless["role"], unless["status"]), ("exception", "uncertain"))
        self.assertEqual(sorted(unless["candidates"]), sorted([restriction["id"]] + claim_ids(r)))
        self.assertIn(("restriction", "into a shaft"), [(n["kind"], text_of(s, n["scope"])) for n in r["negations"]])
        valid(self, s, result)

    def test_T8_such_as_and_the_courtyard_sentence(self):
        s, result = real("in-dl-ubbl-2016", 67)
        r = sentence(s, result, "All habitable rooms shall have")
        self.assertEqual(r["claims"][0]["types"], ["requirement"])
        self.assertEqual(text_of(s, qual(s, r, "such as")["at"]), "such as window, glazed door and fan lights")
        court = sentence(s, result, "In case light and ventilation")
        self.assertEqual([q["role"] for q in court["qualifiers"]], ["condition", "exception"])
        self.assertTrue(all(targets(q) == claim_ids(court) for q in court["qualifiers"]))
        for x in result["across_units"]:
            self.assertNotIn(claim_ids(r)[0], targets(x) + x.get("candidates", []))

    def test_A4_and_T15_delhi_parapet_and_shaft(self):
        s, result = real("in-dl-ubbl-2016", 67)
        r = sentence(s, result, "Parapet walls and handrails provided on the edges of roof terrace")
        exc, cond = qual(s, r, "shall not apply"), qual(s, r, "where roof terrace")
        self.assertEqual((exc["role"], targets(exc), cond["role"], targets(cond)), ("exception", claim_ids(r), "condition", [exc["id"]]))
        screen = [x for x in result["across_units"] if x["role"] == "contrast"]
        self.assertEqual(len(screen), 1)
        self.assertEqual(screen[0]["set_against"], claim_ids(r))
        shaft = sentence(s, result, "For ventilating the spaces for water closets")
        however = [x for x in result["across_units"] if x["kind"] == "however" and x["role"] == "exception"]
        self.assertEqual(targets(however[0]), claim_ids(shaft))            # across the table and the paragraph

    def test_T5_the_exception_of_item_c(self):
        s, result = real("uk-adb", 29)
        c = sentence(s, result, "Fire resisting construction (minimum RE 30) should be provided for any part")
        e = sentence(s, result, "Glazing in areas of fire resisting construction")
        x = [x for x in result["across_units"] if x["kind"] == "release"]
        self.assertEqual(targets(x[0]), claim_ids(c))
        self.assertNotIn(claim_ids(e)[0], targets(x[0]) + x[0].get("candidates", []))
        self.assertEqual(targets(qual(s, e, "but not insulation")), [qual(s, e, "in terms of integrity")["id"]])
        self.assertEqual(targets(qual(s, e, "minimum E 30")), claim_ids(e))

    def test_A1_the_creche_proviso_stays_in_means_of_access(self):
        s, result = real("in-od-pbs-2020", 39)
        setbacks = sentence(s, result, "The minimum setbacks permissible in a given size of plot")
        creche = [x for x in result["across_units"] if x["kind"] == "proviso" and "u38" in x["id"]]
        self.assertTrue(creche)
        for x in creche:
            self.assertNotIn(claim_ids(setbacks)[0], targets(x) + x.get("candidates", []))

    def test_A3_odisha_provisos(self):
        s, result = real("in-od-pbs-2020", 40)
        r = sentence(s, result, "Provided further that, for such assembly buildings")
        self.assertEqual(r["claims"][0]["types"], ["requirement"])
        modifier = qual(s, r, "for which fire safety certificate is not mandatory")
        self.assertTrue(any(n["in"] == modifier["id"] for n in r["negations"]))
        provisos = [x for x in result["across_units"] if x["kind"] == "proviso"]
        self.assertTrue(provisos and all(x["status"] != "attached" or len(x["targets"]) == 1 for x in provisos))
        self.assertTrue(any(x["role"] == "placement uncertain" for x in result["across_units"]))

    def test_A4_odisha_and_T14_definitions(self):
        s, result = real("in-od-pbs-2020", 11)
        r = sentence(s, result, "“parapet” means a low wall")
        self.assertEqual((r["claims"][0]["types"], r["qualifiers"]), (["definition"], []))
        s, result = real("in-dl-ubbl-2016", 16)
        r = sentence(s, result, "Window: An opening to the outside")
        self.assertEqual(qual(s, r, "other than a door")["role"], "definitional limit")
        self.assertEqual(qual(s, r, "which provides")["status"], "uncertain")
        restriction = qual(s, r, "and not used as a means")
        self.assertEqual(restriction["role"], "restriction")
        self.assertIn(("restriction", "used as a means of egress/ingress"), [(n["kind"], text_of(s, n["scope"])) for n in r["negations"]])

    def test_A8_the_next_paragraphs_criterion_stays_its_own(self):
        s, result = real("uk-adf1", 47)
        b2 = sentence(s, result, "B2 The performance criterion for moisture")
        b3 = sentence(s, result, "B3 Mould can grow")
        self.assertEqual(b2["qualifiers"], [])
        self.assertEqual(len(b3["claims"]), 2)
        self.assertEqual(targets(qual(s, b3, "regardless of")), [b3["claims"][1]["id"]])
        for x in result["across_units"]:
            self.assertNotIn(claim_ids(b2)[0], targets(x) + x.get("candidates", []))

    def test_T4_so_as_not_to(self):
        s, result = real("downing", 227)
        r = sentence(s, result, "The kitchen is lighted on one side only")
        q = qual(s, r, "so as not to")
        self.assertEqual((q["role"], targets(q)), ("purpose", claim_ids(r)))
        self.assertIn(("content", "to overlook the library window"), [(n["kind"], text_of(s, n["scope"])) for n in r["negations"]])


if __name__ == "__main__":
    unittest.main(verbosity=1)
