"""Tests of knowledge classification (correction stage 2 of the reading tool, 2026-11-16).

machine-learning/knowledge/tools/classify_units.py gives every sentence unit of a document's structure tree three
separate records: its provision type (what its words do), its discourse role (what it is in its text) and its legal
status (the source's standing and the part's status by the document's own conventions, with every open legal
question). These tests hold it to the owner's Requirement 13, decision 4, with the right reading AND the wrong one for
each rule (the rule of mistake 265):
  - "such as" inside a requirement never makes the requirement an example;
  - no form outranks another: a sentence with several forms keeps several types;
  - a document's own stated convention comes before the plain reading of a word;
  - a legal question the words and the document leave open is asked, with who the document says decides it.

Part 1 classifies pages written here (and a PDF drawn here, for the green boxes of England's approved documents), so it
needs nothing else. Part 2 classifies real pages extracted on this machine (builds/knowledge, not in git); each real
test is skipped when its document's tree is missing. Part 2's expectations were written from the pages' own words (the
development test's sentences and twenty-three sentences of other documents) before the classifier was run on them.

    D:\\personal project\\NEXA-4\\.tools\\python-knowledge\\python.exe qa/tests/unit/knowledge_classification_tests.py
"""

import importlib.util
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TOOL = ROOT / "machine-learning" / "knowledge" / "tools" / "classify_units.py"
spec = importlib.util.spec_from_file_location("classify_units", TOOL)
cu = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cu)
ds = cu.document_structure
WORK = ROOT / "builds" / "tmp" / "classification-tests"     # on D:, never the system's temporary folder


def source(standing):
    return {"id": "test", "standing": standing, "publisher": "a test", "country": "India", "region": "", "year": 2020, "status": ""}


def convention(kind, **more):
    c = {"documents": ["test"], "stated": [], "default_part": {"status": f"a test part ({kind})", "kind": kind, "basis": "the test"},
         "definitions_part": None, "interpretation_by": None}
    c.update(more)
    return c


def classified(*page_texts, standing="law", kind="binding", **more):
    s = ds.structure_of("test", [{"page": k + 1, "text": t} for k, t in enumerate(page_texts)])
    return s, cu.classify(s, source(standing), convention(kind, **more))


def find(s, result, words):
    """The record of the sentence whose text holds these words (white space ignored)."""
    wanted = " ".join(words.split())
    for r in result["sentences"]:
        if wanted in " ".join(s.text(r["id"]).split()):
            return r
    raise AssertionError(f"no sentence holds: {wanted!r}")


def types(r):
    return r["provision"]["types"]


def roles(r):
    return [x["role"] for x in r["role"]["roles"]]


def questions(r):
    return [q["question"] for q in r["legal_status"]["unresolved"]]


def one_sentence(text, **kw):
    s, result = classified(text, **kw)
    return find(s, result, text.split("\n")[0][:40]) if result["sentences"] else None


# ======================================================================= part 1: pages written here

class SuchAsNeverMakesARequirementAnExample(unittest.TestCase):
    def test_a_requirement_with_a_list_of_examples_stays_a_requirement(self):
        s, result = classified("7.20.1 All habitable rooms shall have one or more apertures, such as window, glazed door and fan lights, opening directly to the external air.\n")
        r = find(s, result, "All habitable rooms shall have")
        self.assertEqual(types(r), ["requirement"])
        self.assertNotIn("example", roles(r))                       # the wrong reading
        lists = r["role"]["lists_inside"]
        self.assertEqual([x["marker"] for x in lists], ["such as"])
        self.assertEqual(lists[0]["kind"], "examples of a term (not a complete list)")

    def test_a_sentence_that_opens_as_an_example_is_an_example(self):
        s, result = classified("For example, a store room may be provided with a smaller window.\n")
        r = find(s, result, "store room")
        self.assertIn("example", roles(r))
        self.assertEqual(types(r), ["permission"])


class NoFormOutranksAnother(unittest.TestCase):
    def test_a_requirement_and_a_permission_in_one_sentence_are_both_kept(self):
        for text in ("The window shall be 1.0 m wide but may be reduced to 0.9 m in a store room.\n",
                     "A window may be reduced to 0.9 m in a store room but shall be 1.0 m wide elsewhere.\n"):
            s, result = classified(text)
            r = result["sentences"][0]
            self.assertEqual(set(types(r)), {"requirement", "permission"}, text)
            self.assertTrue(r["provision"]["several"])
            self.assertIn("no form outranks another", r["provision"]["several_why"])

    def test_a_word_of_usual_practice_qualifies_a_form_and_marks_practice_only_alone(self):
        r = one_sentence("Normally, the thickness of the walls should be kept as 23 cm.\n", standing="government guidance", kind="guidance")
        self.assertEqual(types(r), ["recommendation"])              # not "usual practice" as well
        self.assertEqual(r["provision"]["forms"][0]["qualified_by"], ["normally"])
        r = one_sentence("The window sill is usually kept 0.75 m above the floor.\n", standing="government guidance", kind="guidance")
        self.assertEqual(types(r), ["usual practice"])
        r = one_sentence("This mortar contains a binding material which is usually cement (although lime can also be used).\n", standing="government guidance", kind="guidance")
        self.assertEqual(set(types(r)), {"usual practice", "possibility or permission"})


class PhrasesAreReadWhole(unittest.TestCase):
    def check(self, text, expected, kind="binding"):
        s, result = classified(text + "\n", kind=kind)
        self.assertEqual(types(result["sentences"][0]), expected, text)

    def test_negations_and_bounds(self):
        self.check("The parapet shall not be less than 1.0 m high.", ["requirement"])        # never a prohibition
        self.check("The parapet should not be less than 1.0 m high.", ["recommendation"])
        self.check("Good bricks should not absorb water more than 20% of their dry weight.", ["recommendation"])
        self.check("Asbestos sheets shall not be used in a kitchen.", ["prohibition"])
        self.check("Glass should not be used in a stair balustrade.", ["recommendation against"])
        self.check("The rule shall not apply where the terrace is not accessible.", ["applicability"])
        self.check("Ramps are not mandatory in residential buildings.", ["no obligation"])
        self.check("Electrical fitting shall not be mandatory.", ["no obligation"])          # never a prohibition
        self.check("Ventilators need not be provided in a store.", ["no obligation"])
        self.check("It is mandatory to provide a ladder to the tank.", ["requirement"])
        self.check("In no case less than one W.C. shall be provided.", ["requirement"])       # never a prohibition

    def test_may_and_can_are_read_by_the_words_beside_them_or_left_open(self):
        self.check("Cracks may appear in the plaster.", ["possibility"])
        self.check("Glass of 4 mm may be used in leaded lights.", ["permission"])
        self.check("You may use 4mm glass.", ["permission"])
        self.check("Mould can grow on cold walls.", ["possibility"])
        s, result = classified("The Authority may decide the width.\n")
        r = result["sentences"][0]
        self.assertEqual(types(r), ["permission or possibility"])
        self.assertEqual(r["provision"]["ambiguous"][0]["readings"], ["permission", "possibility"])
        self.check("Lime can be used as a binder.", ["possibility or permission"])

    def test_phrases_that_are_no_form(self):
        s, result = classified("Such other documents as may be prescribed shall be attached.\n")
        r = result["sentences"][0]
        self.assertEqual(types(r), ["requirement"])
        self.assertEqual([f["form"] for f in r["provision"]["not_forms"]], ["as may be (decided elsewhere)"])
        s, result = classified("It should be remembered that the guidance is not exhaustive.\n")
        self.assertEqual(types(result["sentences"][0]), ["statement"])
        self.check("Mortar may be defined as a mixture of cement, sand and water.", ["definition"])

    def test_a_suspected_misprint_is_flagged_never_corrected(self):
        s, result = classified("Where the staircase is 900 mm wide, the same maybe adopted for upper floors.\n")
        r = result["sentences"][0]
        self.assertNotIn("permission", types(r))
        self.assertEqual(len(r["provision"]["doubts"]), 1)


class Definitions(unittest.TestCase):
    def test_the_legislative_form(self):
        s, result = classified("(ciii) “parapet” means a low wall built along the edge of a roof;\n")
        self.assertEqual(types(result["sentences"][0]), ["definition"])

    def test_a_term_and_colon_is_a_definition_only_in_the_part_the_document_names(self):
        s, result = classified("1.4 Definitions\n1.4.1 Window: An opening to the outside other than a door.\n"
                               "1.5 General requirements\n1.5.1 Kitchen: Every room used as a kitchen shall have a window.\n",
                               definitions_part={"clause": "1.4", "basis": "the test"})
        self.assertEqual(types(find(s, result, "An opening to the outside")), ["definition"])
        self.assertEqual(types(find(s, result, "Every room used as a kitchen")), ["requirement"])   # not a definition

    def test_means_of_escape_is_no_definition(self):
        s, result = classified("Every floor shall have two means of escape.\n")
        self.assertEqual(types(result["sentences"][0]), ["requirement"])


class ListsTakeTheirLeadIn(unittest.TestCase):
    def test_items_take_the_force_of_the_lead_in_just_before_them(self):
        s, result = classified("5.7 Small panes should be provided in accordance with all of the following.\n"
                               "a. In a small pane, use glass with a minimum 6mm thickness.\n"
                               "b. In leaded lights, you may use 4mm glass.\n"
                               "c. Use the dimensions shown in Diagram 5.3.\n", standing="official guidance to a law", kind="guidance")
        self.assertEqual(types(find(s, result, "use glass with a minimum")), ["recommendation"])
        self.assertEqual(set(types(find(s, result, "you may use 4mm"))), {"permission", "recommendation"})
        c = find(s, result, "Use the dimensions")
        self.assertEqual(types(c), ["recommendation"])
        self.assertEqual(c["provision"]["mood"]["mood"], "imperative")

    def test_a_list_after_a_heading_takes_nothing_from_a_paragraph_above_the_heading(self):
        s, result = classified("4.1 Stairs should be safe for people moving between levels.\n"
                               "Performance\n"
                               "a. The standard of provision may need to be higher in a public building.\n"
                               "b. A lower standard may be acceptable where access is only for maintenance.\n",
                               standing="official guidance to a law", kind="guidance")
        a = find(s, result, "may need to be higher")
        self.assertNotIn("recommendation", types(a))
        self.assertEqual(a["provision"]["from_the_lead_in"], [])


class Roles(unittest.TestCase):
    def test_roles_from_the_words(self):
        cases = [("Explanation.— For removal of doubt it is declared that this rule shall be applicable to all buildings.", "explanation"),
                 ("Is it mandatory to comply with the code in a new house?", "question"),
                 ("These values are indicative only for the information of the common man.", "remark on the standing of other text"),
                 ("We are persuaded that the family home is the best social form.", "the author's own view"),
                 ("Clause 12 of NBC 2016 (Part 3) requires the area of a single-room habitat to be at least 9.5 m2.", "report of another document's provision"),
                 ("See paras 5.6–5.7", "cross-reference")]
        for text, role in cases:
            s, result = classified(text + "\n")
            self.assertIn(role, roles(result["sentences"][0]), text)

    def test_a_note_is_a_note_and_its_remark_is_kept(self):
        s, result = classified("1.1 Stairs should have a going of 250 mm.\nNote: Two examples of tread profiles have been shown together for illustrative purposes only.\n",
                               standing="official guidance to a law", kind="guidance")
        r = find(s, result, "Two examples of tread")
        self.assertIn("note", roles(r))
        self.assertIn("remark on the standing of other text", roles(r))
        self.assertNotIn("example", roles(r))           # "examples" in the words does not make it an example


class LegalStatus(unittest.TestCase):
    DECIDES = {"who": "the committee of clause 1.8", "words": "the test", "pages": [16]}

    def test_a_should_in_a_law_is_an_open_question_with_who_decides(self):
        s, result = classified("7.22 Parapet walls should not be less than 1.0 m high (shall not apply where the roof is not accessible).\n",
                               interpretation_by=self.DECIDES)
        r = result["sentences"][0]
        self.assertEqual(set(types(r)), {"recommendation", "applicability"})
        q = r["legal_status"]["unresolved"]
        self.assertTrue(q[0]["question"].startswith("The words advise"))
        self.assertIn("the committee of clause 1.8", q[0]["decided_by"])

    def test_open_questions_by_the_kind_of_part(self):
        self.assertTrue(questions(one_sentence("The parapet shall be 1.0 m high.", standing="model code", kind="model"))[0].startswith("A model"))
        self.assertTrue(questions(one_sentence("Bands are mandatory in masonry buildings.", standing="government guidance", kind="guidance"))[0].startswith("An obliging form"))
        self.assertEqual(questions(one_sentence("A kitchen should face east.", standing="educational material", kind="not a rule")), [])
        self.assertTrue(questions(one_sentence("Car lifts can be provided in place of ramps."))[0].startswith("In a law,"))
        self.assertTrue(questions(one_sentence("The height of a room is 2.75 m."))[0].startswith("A statement without a verbal form"))
        self.assertEqual(questions(one_sentence("The parapet shall be 1.0 m high.")), [])       # a requirement of a law: nothing open

    def test_a_document_that_states_its_convention_is_read_by_it(self):
        stated = {"may": {"reads_as": ["permission"], "words": "The word may indicates permission.", "page": 1},
                  "should": {"reads_as": ["requirement"], "words": "In this law should means shall.", "page": 1}}
        r = one_sentence("The Authority may decide the width.", forms_stated=stated)
        self.assertEqual(types(r), ["permission"])
        self.assertIn("the document's own words", r["provision"]["forms"][0]["basis"])
        r = one_sentence("Rooms should be 3 m wide.", forms_stated=stated)
        self.assertEqual(types(r), ["requirement"])
        self.assertEqual(questions(r), [])                    # its own convention settles the "should" of this law
        r = one_sentence("Rooms should be 3 m wide.")
        self.assertIn("plain English reading", r["provision"]["forms"][0]["basis"])

    def test_the_green_boxes_a_document_names_as_law(self):
        sys.path.insert(0, str(ROOT.parent / ".tools" / "pymupdf"))
        import pymupdf
        WORK.mkdir(parents=True, exist_ok=True)
        path = WORK / "green-boxes.pdf"
        pdf = pymupdf.open()
        page = pdf.new_page(width=595, height=842)
        page.draw_rect(pymupdf.Rect(57, 200, 538, 222), color=None, fill=(0.0, 0.52, 0.25))
        page.insert_text((60, 215), "Requirement", fontsize=11, color=(1, 1, 1))
        page.draw_rect(pymupdf.Rect(57, 222, 538, 300), color=None, fill=(0.87, 0.92, 0.88))
        page.insert_textbox(pymupdf.Rect(60, 226, 535, 298), "K1. Stairs shall be so designed as to be safe for people moving between levels.", fontsize=10)
        page.insert_textbox(pymupdf.Rect(60, 320, 535, 400), "1.1 Stairs should have a steepness of no more than 42 degrees.", fontsize=10)
        page.draw_rect(pymupdf.Rect(57, 420, 538, 440), color=None, fill=(0.87, 0.92, 0.88))      # a caption bar: not law
        page.insert_text((60, 434), "Diagram 1 Measuring rise and going", fontsize=10)
        page.draw_rect(pymupdf.Rect(0, 780, 595, 842), color=None, fill=(0.84, 0.907, 0.854))     # a page band: not law
        page.insert_text((60, 800), "Approved Document K", fontsize=9)
        pdf.save(str(path))
        pdf.close()
        with pymupdf.open(str(path)) as pdf:
            text = pdf[0].get_text("text")
        pages = [{"page": 1, "text": text, "read_by": cu.OWN_TEXT}]
        conv = convention("guidance", marked_parts=[{"status": "law: an extract", "kind": "binding", "basis": "the test",
                                                     "found_by": {"filled_box": {"colour": "green", "light_at_least": 0.75, "dark_below": 0.6,
                                                                                 "headed_by_words": ["Requirement", "Regulation"]}}}])
        marked, facts = cu.marked_parts_in_pdf(path, conv, pages)
        self.assertEqual(facts["words_not_aligned"], 0)
        s = ds.structure_of("test", pages)
        result = cu.classify(s, source("official guidance to a law"), conv, marked)
        self.assertEqual(find(s, result, "Stairs shall be so designed")["legal_status"]["part"]["kind"], "binding")
        self.assertEqual(find(s, result, "Stairs should have a steepness")["legal_status"]["part"]["kind"], "guidance")
        for words in ("Diagram 1", "Approved Document K"):
            at = text.find(words)
            self.assertFalse(any(a <= at < b for a, b, _ in marked.get(1, [])), words)


class FaultsFoundByRandomSamples(unittest.TestCase):
    """Regression tests written AFTER random samples of the classified collection showed these faults (2026-11-16):
    they keep the fixes, and are not a measure of the classifier (the samples are)."""

    def check(self, text, expected, kind="binding"):
        s, result = classified(text + "\n", kind=kind)
        self.assertEqual(types(result["sentences"][0]), expected, text)

    def test_no_x_is_allowed_forbids_and_no_less_than_is_a_bound(self):
        self.check("No construction is allowed on wetland and water bodies.", ["prohibition"])   # was read as a permission
        self.check("No portion of a room shall be assumed to be lighted beyond 7.5 m.", ["prohibition"])
        self.check("No less than two exits shall be provided.", ["requirement"])
        self.check("There is no need to provide a ventilator in a store.", ["no obligation"])

    def test_necessity_and_need(self):
        self.check("Adequate anchoring of steel links with steel bars is necessary.", ["requirement"])
        self.check("A very important factor needs to be taken into consideration.", ["requirement"])
        self.check("Where necessary, louvers may be provided.", ["permission"])          # "where necessary" obliges no one

    def test_phrases_of_discourse_are_no_form(self):
        self.check("It may be added that this is at variance with the text.", ["statement"])
        self.check("False ceilings may not only pull out but also swing.", ["possibility"])

    def test_imperatives_exercises_and_views(self):
        s, result = classified("Let four parts be set off from the perpendicular.\n", standing="historical book", kind="not a rule")
        self.assertEqual(types(result["sentences"][0]), ["instruction"])
        s, result = classified("Let us consider the walls first.\n", standing="historical book", kind="not a rule")
        self.assertEqual(types(result["sentences"][0]), ["statement"])
        s, result = classified("Stones are resistant to ________________.\n", standing="educational material", kind="not a rule")
        self.assertIn("question", roles(result["sentences"][0]))
        s, result = classified("We are forced also to attribute the want of health to sedentary habits.\n", standing="historical book", kind="not a rule")
        self.assertIn("the author's own view", roles(result["sentences"][0]))

    def test_third_sample(self):
        self.check("Protection is necessary to allow occupants to escape should they choose to do so.", ["requirement"])   # no recommendation
        self.check("Hydraulic lime is always used in this concrete.", ["usual practice"])
        s, result = classified("Always keep the door closed.\n", standing="educational material", kind="not a rule")
        self.assertEqual(types(result["sentences"][0]), ["instruction"])          # the opener is the imperative, not a hedge
        self.check("This relates to time in a test and should not be confused with real time.", ["statement"])
        self.check("Every house which may be considered architectural has a style.", ["permission or possibility"])
        s, result = classified("4.1 Approach routes, defined as the route to the door, should meet all of the following.\n"
                               "a. All paved areas have a suitable ground surface.\n", standing="official guidance to a law", kind="guidance")
        self.assertEqual(types(find(s, result, "All paved areas")), ["recommendation"])    # not a definition
        s, result = classified("A. Fill in the blanks. You should answer each.\n1. Tee square is used to draw __________ lines.\n",
                               standing="educational material", kind="not a rule")
        self.assertNotIn("recommendation", types(find(s, result, "Tee square")))
        s, result = classified("The stair should be such as to afford the quickest service.\n", standing="educational material", kind="not a rule")
        self.assertEqual(result["sentences"][0]["role"]["lists_inside"], [])
        s, result = classified("[Illustration: CARYATIDES]\n", standing="historical book", kind="not a rule",
                               role_markers=[{"pattern": "^\\W*\\[Illustration:", "role": "caption", "basis": "the test"}])
        r = result["sentences"][0]
        self.assertIn("caption", roles(r))
        self.assertNotIn("example", roles(r))

    def test_fourth_sample(self):
        s, result = classified("We advise those of our readers interested in this subject to call at the warehouse.\n", standing="historical book", kind="not a rule")
        self.assertEqual(types(result["sentences"][0]), ["recommendation"])


class TheCollectionHasConventions(unittest.TestCase):
    def test_every_source_has_one_drafting_convention_entry(self):
        by_source = cu.conventions()                # raises if a source has two
        self.assertEqual(set(cu.sources()) - set(by_source), set())
        for sid, entry in by_source.items():
            self.assertIn(entry["default_part"]["kind"], cu.POLICY["part_kinds"], sid)


# ======================================================================= part 2: real pages

_cache = {}


def real(sid, *pages):
    if not (ds.OUT / f"{sid}.structure.json").exists():
        raise unittest.SkipTest(f"no structure tree for {sid}")
    key = (sid, pages)
    if key not in _cache:
        _cache[key] = cu.classify_document(sid, set(pages))
    return _cache[key]


def at(sid, pages, words):
    s, result = real(sid, *pages)
    return find(s, result, words)


class DevelopmentSetSentences(unittest.TestCase):
    """The sentences of the 24-case development test, each with the nature the agent judged right."""

    def test_delhi_page_67(self):
        r = at("in-dl-ubbl-2016", (67,), "All habitable rooms shall have for the admission of sun")
        self.assertEqual(types(r), ["requirement"])
        self.assertNotIn("example", roles(r))
        self.assertIn("such as", [x["marker"] for x in r["role"]["lists_inside"]])
        r = at("in-dl-ubbl-2016", (67,), "should not be less than 1.0 m. and more than 1.5 m.")
        self.assertEqual(set(types(r)), {"recommendation", "applicability"})
        q = [x for x in r["legal_status"]["unresolved"] if x["question"].startswith("The words advise")]
        self.assertEqual(len(q), 1)
        self.assertIn("Grievance Redressal Committee", q[0]["decided_by"])
        self.assertEqual(types(at("in-dl-ubbl-2016", (67,), "it is not mandatory in case of buildings where mechanical ventilation")), ["no obligation"])

    def test_delhi_pages_16_and_55(self):
        r = at("in-dl-ubbl-2016", (55,), "At least a window not less than 1.0 sq.m")
        self.assertEqual(types(r), ["requirement"])
        self.assertTrue(r["provision"]["from_the_lead_in"])
        r = at("in-dl-ubbl-2016", (55,), "same maybe adopted for upper floors")
        self.assertNotIn("permission", types(r))
        self.assertTrue(r["provision"]["doubts"])
        self.assertEqual(types(at("in-dl-ubbl-2016", (16,), "Window: An opening to the outside")), ["definition"])

    def test_model_bye_laws_page_73(self):
        r = at("in-mbbl", (73,), "Parapet walls and handrails provided on the edges of roof terraces")
        self.assertEqual(types(r), ["requirement"])
        self.assertTrue(any(q.startswith("A model") for q in questions(r)))

    def test_england_k_pages_13_and_43(self):
        r = at("uk-adk", (43,), "In a small annealed glass pane, use glass")
        self.assertEqual(types(r), ["recommendation"])
        self.assertEqual(r["legal_status"]["part"]["kind"], "guidance")
        self.assertIn("permission", types(at("uk-adk", (43,), "you may use 4mm glass")))
        self.assertEqual(at("uk-adk", (13,), "Stairs, ladders and ramps shall be so designed")["legal_status"]["part"]["kind"], "binding")

    def test_england_b_page_29(self):
        r = at("uk-adb", (29,), "Glazing in areas of fire resisting construction should be fixed shut")
        self.assertIn("recommendation", types(r))
        self.assertEqual(r["legal_status"]["part"]["kind"], "guidance")

    def test_brick_digest_page_4(self):
        self.assertEqual(types(at("in-hbd-05", (4,), "the thickness of the walls should be kept as 23 cm")), ["recommendation"])
        self.assertEqual(types(at("in-hbd-05", (4,), "Good quality bricks are normally available")), ["usual practice"])
        self.assertEqual(types(at("in-hbd-05", (4,), "made out of soils, are bright red")), ["statement"])
        self.assertEqual(types(at("in-hbd-05", (4,), "Good bricks should not absorb water more than 20%")), ["recommendation"])

    def test_doors_and_windows_digest_page_4(self):
        r = at("in-hbd-06", (4,), "the window sillis kept between 0.75 m")
        self.assertIn("usual practice", types(r))
        self.assertNotIn("requirement", types(r))
        self.assertEqual(types(at("in-hbd-06", (4,), "The window sills should be higher for rooms where privacy is required")), ["recommendation"])

    def test_ndma_page_56(self):
        r = at("in-ndma-eq-guidelines", (56,), "requires the area of a single-room habitat")
        self.assertIn("report of another document's provision", roles(r))
        self.assertEqual(types(r), ["statement"])
        self.assertEqual(types(at("in-ndma-eq-guidelines", (56,), "In case of a two-room habitat, area of one room should be at least")), ["recommendation"])

    def test_odisha_pages_11_and_39(self):
        self.assertEqual(types(at("in-od-pbs-2020", (11,), "“parapet” means a low wall")), ["definition"])
        r = at("in-od-pbs-2020", (39,), "The minimum setbacks permissible in a given size of plot for low risk building shall be")
        self.assertEqual(types(r), ["requirement"])
        self.assertEqual(r["legal_status"]["part"]["kind"], "binding")
        self.assertIn("State Government", r["legal_status"]["interpretation_by"]["who"])

    def test_sources_that_do_not_bind(self):
        r = at("in-compendium-bt-2021", (78,), "The components of the structure shall be designed for loads")
        self.assertEqual(types(r), ["requirement"])
        self.assertTrue(questions(r)[0].startswith("An obliging form"))
        r = at("in-rsd-02", (3,), "a kitchen should be on E-aspect")
        self.assertEqual(types(r), ["recommendation"])
        self.assertEqual(questions(r), [])
        r = at("uk-adf1", (47,), "there should be no visible mould")
        self.assertEqual(types(r), ["recommendation"])
        self.assertEqual(r["legal_status"]["part"]["kind"], "guidance")

    def test_historical_book(self):
        r = at("downing", (227,), "The kitchen is lighted on one side only")
        self.assertEqual(types(r), ["statement"])
        self.assertEqual(r["legal_status"]["standing"], "historical book")
        self.assertIn("the author's own view", roles(at("downing", (76,), "so much do we value the mullion")))


class SentencesOfOtherDocuments(unittest.TestCase):
    """Twenty-three sentences outside the development test, from laws, a model, guidance, standards' extracts,
    textbooks and a historical book."""

    def test_delhi(self):
        r = at("in-dl-ubbl-2016", (58,), "ramps are not mandatory")
        self.assertEqual(types(r), ["no obligation"])
        self.assertEqual(questions(r), [])
        self.assertEqual(types(at("in-dl-ubbl-2016", (61,), "It is mandatory to provide a ladder")), ["requirement"])
        r = at("in-dl-ubbl-2016", (77,), "car lift/s can be provided in place of ramp/s")
        self.assertEqual(types(r), ["possibility or permission"])
        q = [x for x in r["legal_status"]["unresolved"] if x["question"].startswith("In a law,")]
        self.assertEqual(len(q), 1)
        self.assertIn("Grievance Redressal Committee", q[0]["decided_by"])
        r = at("in-dl-ubbl-2016", (30,), "electrical fitting shall not be mandatory")
        self.assertIn("no obligation", types(r))
        self.assertNotIn("prohibition", types(r))
        r = at("in-dl-ubbl-2016", (30,), "Building shall be lockable, i.e. all external door")
        self.assertEqual(types(r), ["requirement"])
        self.assertIn("the same thing said again", [x["kind"] for x in r["role"]["lists_inside"]])

    def test_model_bye_laws(self):
        r = at("in-mbbl", (85,), "it is not mandatory in case of buildings where ventilation is mechanized")
        self.assertEqual(types(r), ["no obligation"])
        self.assertTrue(any(q.startswith("A model") for q in questions(r)))
        r = at("in-mbbl", (105,), "Use of bus ducts/solid rising mains instead of cables is preferred")
        self.assertEqual(types(r), ["recommendation"])
        self.assertNotIn("mood", r["provision"])

    def test_ndma(self):
        r = at("in-ndma-eq-guidelines", (75,), "Reinforced Concrete Bands are mandatory in Masonry Buildings")
        self.assertEqual(types(r), ["requirement"])
        self.assertTrue(questions(r)[0].startswith("An obliging form"))
        self.assertIn("question", roles(at("in-ndma-eq-guidelines", (26,), "Is it mandatory to comply with the requirements of NBC 2016")))

    def test_remarks_on_the_standing_of_other_text(self):
        self.assertIn("remark on the standing of other text", roles(at("uk-ada", (12,), "the diagrams are only illustrative")))
        self.assertIn("remark on the standing of other text", roles(at("in-hbd-04", (4,), "are indicative only and both will be governed")))
        self.assertIn("remark on the standing of other text", roles(at("uk-adk", (14,), "for illustrative purposes only")))

    def test_england_law_and_guidance(self):
        r = at("uk-adf1", (20,), "any automatic controls must also ensure that the ventilation provided meets")
        self.assertEqual(types(r), ["requirement"])
        self.assertEqual(r["legal_status"]["part"]["kind"], "guidance")
        self.assertTrue(questions(r)[0].startswith("An obliging form"))
        r = at("uk-adm1", (11,), "Reasonable provision should be made for people to")
        self.assertEqual(r["legal_status"]["part"]["kind"], "binding")
        self.assertIn("recommendation", types(r))
        self.assertTrue(any(q.startswith("The words advise") for q in questions(r)))
        r = at("uk-ado", (12,), "Reasonable provision must be made in respect of a dwelling")
        self.assertEqual(r["legal_status"]["part"]["kind"], "binding")
        self.assertIn("requirement", types(r))
        self.assertFalse(any(q.startswith("The words advise") for q in questions(r)))

    def test_odisha(self):
        r = at("in-od-pbs-2020", (47,), "For removal of doubt it is hereby declared that this provision shall be applicable")
        self.assertIn("explanation", roles(r))
        self.assertEqual(types(r), ["applicability"])
        q = [x for x in r["legal_status"]["unresolved"] if "explanation" in x["question"]]
        self.assertEqual(len(q), 1)
        self.assertIn("State Government", q[0]["decided_by"])
        self.assertEqual(types(at("in-od-pbs-2020", (87,), "the decision of the State Government shall be final")), ["requirement"])

    def test_textbooks_and_course_chapters(self):
        r = at("in-ncert-plumber-10", (51,), "In case of any doubt, the full length of the damaged pipe should be replaced")
        self.assertEqual(types(r), ["recommendation"])
        self.assertEqual(questions(r), [])
        r = at("in-rsd-05", (2,), "Proper planning is mandatory for a strong and everlasting construction")
        self.assertEqual(types(r), ["requirement"])
        self.assertTrue(questions(r)[0].startswith("An obliging form"))
        self.assertEqual(types(at("in-ncert-asst-mason-9", (37,), "Mortar may be defined as a plastic mixture")), ["definition"])
        self.assertEqual(types(at("in-ncert-gen-mason-11", (46,), "is known as cement plaster")), ["definition"])
        self.assertEqual(set(types(at("in-hbd-05", (5,), "which is usually cement"))), {"usual practice", "possibility or permission"})

    def test_an_authors_own_view(self):
        self.assertIn("the author's own view", roles(at("downing", (1,), "we are persuaded that, in America")))


if __name__ == "__main__":
    unittest.main(verbosity=1)
