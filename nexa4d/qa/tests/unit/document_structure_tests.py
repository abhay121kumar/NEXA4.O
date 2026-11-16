"""Tests of the document structure tree (correction stage 1 of the reading tool, 2026-11-16).

machine-learning/knowledge/tools/document_structure.py builds one tree per document from its extracted pages. These
tests hold it to the forms documents really use, with the right reading AND the wrong one for each rule (the rule of
mistake 265): list marks only as sequences ("m." in "2.4 m. In case" is never an item), clause numbers only in
sequence ("2.4 m" at a line start is never a clause), notes, provisos, footnote marks, captions, inline titles,
group headings, table-like runs, furniture, sentence ends, units that run over a page break, and complete coverage
(every non-blank character of a page in exactly one leaf unit).

Part 1 builds trees from pages written here, so it needs nothing else. Part 2 reads real pages extracted on this
machine (builds/knowledge/document-text, not in git); each real test is skipped when its pages are missing. Its
expectations were written from the raw lines of those pages before the tests were run.

    D:\\personal project\\NEXA-4\\.tools\\python-knowledge\\python.exe qa/tests/unit/document_structure_tests.py
"""

import importlib.util
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TOOL = ROOT / "machine-learning" / "knowledge" / "tools" / "document_structure.py"
spec = importlib.util.spec_from_file_location("document_structure", TOOL)
ds = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ds)
TEXT = ROOT / "builds" / "knowledge" / "document-text"


def made(*page_texts):
    return ds.structure_of("test", [{"page": k + 1, "text": t} for k, t in enumerate(page_texts)])


def words(s, node):
    return " ".join(s.text(node["id"]).split())


def of(s, kind, label=None):
    return [n for n in s.nodes.values() if n["type"] == kind and (label is None or n["label"] == label)]


def one(s, kind, label):
    found = of(s, kind, label)
    assert len(found) == 1, f"expected one {kind} {label!r}, found {len(found)}"
    return found[0]


def parent(s, node):
    return s.nodes[node["parent"]]


def sentences_under(s, node):
    out = []

    def walk(n):
        for c in n["children"]:
            child = s.nodes[c]
            if child["type"] == "sentence":
                out.append(words(s, child))
            elif child["type"] not in ("clause", "item", "section"):
                walk(child)

    walk(node)
    return out


def complete(test, s):
    c = s.data["coverage"]
    test.assertEqual((c["characters_in_no_leaf"], c["characters_in_two_leaves"]), (0, 0), f"coverage: {c}")


class Synthetic(unittest.TestCase):

    def test_lists_nest_only_by_style(self):
        s = made("1.1 General\nThe following apply:\na. First thing.\nb. Second thing:\n(i) sub one;\n(ii) sub two.\nc. Third thing.\n"
                 "1.2 Next\nMore text here.\n")
        clause = one(s, "clause", "1.1")
        for label in ("a.", "b.", "c."):
            self.assertIs(parent(s, one(s, "item", label)), clause)
        for label in ("(i)", "(ii)"):
            item = one(s, "item", label)
            self.assertEqual(item["attrs"]["style"], "roman-lower")
            self.assertIs(parent(s, item), one(s, "item", "b."))
        self.assertEqual(sentences_under(s, clause), ["The following apply:"])
        complete(self, s)

    def test_a_unit_letter_is_never_a_list_mark(self):
        s = made("2.1 Rooms\nEach room shall be at least 2.4 m. In case of two rooms, one shall be at least 9.5 m2 and\n"
                 "m. In case the room is small, it may be less.\n2.2 Doors\nText.\n")
        self.assertEqual(of(s, "item"), [])
        self.assertIn("m.", [r["label"] for r in s.data["rejected_marks"]])
        self.assertIn("Each room shall be at least 2.4 m.", sentences_under(s, one(s, "clause", "2.1")))
        complete(self, s)

    def test_i_is_a_letter_after_h_and_roman_when_it_starts(self):
        s = made("3.1 List\na. one\nb. two\nc. three\nd. four\ne. five\nf. six\ng. seven\nh. eight\ni. nine\nj. ten\n"
                 "3.2 Other\ni. first\nii. second\n")
        under_31 = [n for n in of(s, "item", "i.") if parent(s, n)["label"] == "3.1"]
        under_32 = [n for n in of(s, "item", "i.") if parent(s, n)["label"] == "3.2"]
        self.assertEqual([(n["attrs"]["style"], n["attrs"]["ordinal"]) for n in under_31], [("letter-lower", 9)])
        self.assertEqual([(n["attrs"]["style"], n["attrs"]["ordinal"]) for n in under_32], [("roman-lower", 1)])
        self.assertEqual(one(s, "item", "ii.")["attrs"]["ordinal"], 2)
        complete(self, s)

    def test_clause_numbers_only_in_sequence_and_never_before_a_unit(self):
        s = made("4.11\nChimneys\nThe chimneys shall be built at least 0.9 m above flat roofs.\n4.12\nParapet\nParapet walls shall not be less than\n"
                 "1.0 m and not more than 1.2 m in height.\n2.4 m wide passages are needed.\n4.13\nCabin\nThe size of cabins shall not be less than 3.0 m2.\n")
        self.assertEqual([n["label"] for n in sorted(of(s, "clause"), key=lambda n: n["locations"][0][1])], ["4.11", "4.12", "4.13"])
        self.assertEqual([one(s, "clause", c)["attrs"].get("heading") for c in ("4.11", "4.12", "4.13")], ["Chimneys", "Parapet", "Cabin"])
        refused = {r["label"] for r in s.data["rejected_marks"] if r["kind"] == "clause"}
        self.assertTrue({"1.0", "2.4"} <= refused, refused)
        complete(self, s)

    def test_a_number_out_of_sequence_is_refused(self):
        s = made("5.1 Scope\nText one.\n0.5 of the area shall be open.\n5.2 Next\nText two.\n")
        self.assertEqual(sorted(n["label"] for n in of(s, "clause")), ["5.1", "5.2"])
        self.assertIn("0.5", [r["label"] for r in s.data["rejected_marks"]])
        complete(self, s)

    def test_furniture_is_kept_visible_and_never_read(self):
        bodies = ["Walls carry the roof.", "Doors open inwards.", "Floors are laid on a bed.", "Stairs rise from the hall."]
        pages = [f"Model Code 2016\nPage {k + 1}\n{body}\n" for k, body in enumerate(bodies)]
        s = made(*pages)
        furniture = [words(s, n) for n in of(s, "furniture")]
        self.assertEqual(furniture.count("Model Code 2016"), 4)
        self.assertEqual(sum(1 for f in furniture if f.startswith("Page ")), 4)
        self.assertEqual(sorted(words(s, n) for n in of(s, "sentence")), sorted(bodies))
        complete(self, s)

    def test_provisos_and_notes_are_units_where_the_document_puts_them(self):
        s = made("6.1 Setbacks\nThe setback shall be 3 m: Provided that the authority may relax it; Provided further that no relaxation exceeds 1 m.\n"
                 "Note:\ni. The above shall not apply where the roof is not accessible.\nii. However screens may be built.\n6.2 Other\nText.\n")
        clause = one(s, "clause", "6.1")
        provisos = of(s, "proviso")
        self.assertEqual(len(provisos), 2)
        self.assertTrue(all(parent(s, p) is clause for p in provisos))
        note = one(s, "note", "Note:")
        self.assertIs(parent(s, note), clause)
        self.assertEqual([parent(s, one(s, "item", l)) is note for l in ("i.", "ii.")], [True, True])
        complete(self, s)

    def test_footnote_marks_and_footnotes(self):
        s = made("7.1 Widths\nCorridor width 0.9 m or 1.0* m.\n*If the unit is above 50 sq.m.\n7.2 Next\nText.\n")
        self.assertEqual(one(s, "footnote", "*")["attrs"]["mark"], "*")
        marked = [n for n in of(s, "sentence") if n["attrs"].get("marks")]
        self.assertEqual([words(s, n) for n in marked], ["Corridor width 0.9 m or 1.0* m."])
        complete(self, s)

    def test_sentence_ends(self):
        s = made("8.1 Rules\nThe relevant provisions contained in the Factory Act. 1948 shall apply. Doors are kept in the rooms.Usually the sill is "
                 "0.9 m high. See Fig. 2 for details. The width shall be at least 2.4 m. In case of two rooms the width shall be 2.1 m.\n8.2 Next\nText.\n")
        self.assertEqual(sentences_under(s, one(s, "clause", "8.1")), [
            "The relevant provisions contained in the Factory Act. 1948 shall apply.", "Doors are kept in the rooms.",
            "Usually the sill is 0.9 m high.", "See Fig. 2 for details.", "The width shall be at least 2.4 m.",
            "In case of two rooms the width shall be 2.1 m."])
        complete(self, s)

    def test_a_table_laid_out_one_cell_a_line_is_set_aside(self):
        s = made("9.1 Shafts\nThe size shall not be less than the values given below:\nHeight in m\n9.0\n1.5\n1.0\n15.0\n3.0\n1.2\n"
                 "However, it is not mandatory where mechanical ventilation is provided.\n9.2 Next\nText.\n")
        clause = one(s, "clause", "9.1")
        tables = of(s, "table-like")
        self.assertEqual(len(tables), 1)
        self.assertIs(parent(s, tables[0]), clause)
        self.assertIn("However, it is not mandatory where mechanical ventilation is provided.", sentences_under(s, clause))
        self.assertFalse(any("1.5" in words(s, n) for n in of(s, "sentence")))
        complete(self, s)

    def test_headings_stand_alone_and_broken_lines_are_not_headings(self):
        s = made("The door sizes are given here.\nSizes\nThe size of the door is closely related to its location. The doors within the house can be smaller to provide\n"
                 "connectivity\nbetween rooms. Quite a bit of effort.\nThe right door will\n0 provide design focus.\n")
        self.assertEqual([n["label"] for n in of(s, "section")], ["Sizes"])
        complete(self, s)

    def test_inline_titles_head_their_rules_and_rules_are_siblings(self):
        s = made("Means of access.— (1) Every plot shall abut a road. (2) The width shall be 6 m.\n"
                 "Minimum setbacks for low risk\nbuildings.— (1) The minimum setbacks shall be as in the table.\n")
        first = one(s, "section", "Means of access")
        second = one(s, "section", "Minimum setbacks for low risk buildings")
        self.assertIs(parent(s, first), parent(s, second))
        self.assertEqual(sorted(parent(s, n)["label"] for n in of(s, "item", "(1)")), sorted([first["label"], second["label"]]))
        self.assertIs(parent(s, one(s, "item", "(2)")), first)
        complete(self, s)

    def test_a_caption_is_a_label_and_the_text_after_it_stays_with_its_block(self):
        s = made("10.1 Setbacks\nThe minimum setbacks shall be as in Table No. 5 below:\nTable No. 5: Minimum setbacks for buildings\n"
                 "The width of a setback shall be kept along the whole side.\n10.2 Next\nText.\n")
        clause = one(s, "clause", "10.1")
        self.assertIs(parent(s, one(s, "caption", "Table No. 5: Minimum setbacks for buildings")), clause)
        self.assertIn("The width of a setback shall be kept along the whole side.", sentences_under(s, clause))
        complete(self, s)

    def test_group_headings_hold_the_clauses_after_them(self):
        s = made("Glazing in small panes\n5.6 In the context of this document, a small pane is an isolated pane.\n5.7 Small panes should be provided as follows.\n"
                 "a. Use 6 mm glass.\nb. You may use 4 mm glass.\nPermanent screens\n5.8 A screen should be provided.\n")
        glazing, screens = one(s, "section", "Glazing in small panes"), one(s, "section", "Permanent screens")
        self.assertEqual([parent(s, one(s, "clause", c)) is glazing for c in ("5.6", "5.7")], [True, True])
        self.assertIs(parent(s, one(s, "clause", "5.8")), screens)
        self.assertIs(parent(s, glazing), parent(s, screens))
        complete(self, s)

    def test_a_sentence_runs_over_a_page_break_with_a_location_on_each_page(self):
        s = made("Header Text\n11.1 Scope\nThis sentence starts on the first page and\n", "Header Text\ncontinues on the second page.\n11.2 Next\nText.\n",
                 "Header Text\nMore words here.\n")
        sentence = next(n for n in of(s, "sentence") if words(s, n).startswith("This sentence"))
        self.assertEqual(words(s, sentence), "This sentence starts on the first page and continues on the second page.")
        self.assertEqual(sorted({loc[0] for loc in sentence["locations"]}), [1, 2])
        self.assertEqual([words(s, n) for n in of(s, "furniture")], ["Header Text"] * 3)
        complete(self, s)

    def test_locations_are_spans_of_the_original_page_text(self):
        pages = ["12.1 Spans\nThe  original   spacing  is kept in the page.\n12.2 Next\nMore text follows here.\n", "Other words."]
        s = made(*pages)
        for n in s.nodes.values():
            for page, start, end in n["locations"]:
                original = pages[page - 1]
                self.assertTrue(0 <= start < end <= len(original))
                self.assertEqual(original[start:end], original[start:end].strip())
        sentence = next(n for n in of(s, "sentence") if "spacing" in words(s, n))
        page, start, end = sentence["locations"][0]
        self.assertEqual(pages[page - 1][start:end], "The  original   spacing  is kept in the page.")

    def test_segments_are_units_to_point_at_not_claims(self):
        s = made("13.1 Shafts\nThe shaft shall be 1.5 m wide, except where mechanical ventilation is provided, unless the authority decides otherwise.\n")
        sentence = of(s, "sentence")[0]
        segments = [s.nodes[c] for c in sentence["children"]]
        self.assertTrue(all(g["type"] == "segment" for g in segments))
        self.assertEqual([g["attrs"].get("cue") for g in segments], [None, "except where", "unless"])
        self.assertTrue(all(set(g.keys()) == {"id", "type", "label", "parent", "children", "locations", "attrs"} and "claim" not in g["attrs"] for g in segments))


def real(sid):
    file = TEXT / f"{sid}.pages.jsonl"
    if not file.exists():
        raise unittest.SkipTest(f"{file} is not on this machine")
    return ds.Structure(ds.build(sid), ds.load_pages(sid)[0])


class RealPages(unittest.TestCase):
    """Expectations written from the raw lines of each page (third_party/ai_agent_debugging/scratch/knowledge-foundation/
    raw_page_lines.py) before the tests were run."""

    @classmethod
    def setUpClass(cls):
        cls.cache = {}

    def doc(self, sid):
        if sid not in self.cache:
            self.cache[sid] = real(sid)
        return self.cache[sid]

    @staticmethod
    def on(s, kind, page, label=None):
        return [n for n in s.nodes.values() if n["type"] == kind and n["locations"] and n["locations"][0][0] == page
                and (label is None or n["label"] == label)]

    def test_model_bye_laws_page_73(self):
        s = self.doc("in-mbbl")
        clauses = {n["label"]: n for n in self.on(s, "clause", 73)}
        self.assertTrue({"4.11", "4.12", "4.13", "4.14"} <= set(clauses), clauses.keys())
        self.assertEqual([clauses[c]["attrs"].get("heading") for c in ("4.11", "4.12", "4.13", "4.14")], ["Chimneys", "Parapet", "Cabin", "Boundary Wall"])
        note = [n for n in self.on(s, "note", 73) if parent(s, n) is clauses["4.12"]]
        self.assertEqual(len(note), 1)
        self.assertEqual([s.nodes[c]["label"] for c in note[0]["children"] if s.nodes[c]["type"] == "item"], ["i.", "ii."])
        self.assertEqual([n["label"] for n in self.on(s, "item", 73) if parent(s, n) is clauses["4.14"]], ["a)", "b)", "c)"])
        self.assertEqual(sentences_under(s, clauses["4.14"]), ["The requirements of the boundary wall shall be as follows:"])
        self.assertEqual(self.on(s, "item", 73, "m."), [])
        self.assertIn("Model Building Bye-Law, 2016, TCPO", [words(s, n) for n in s.of_type("furniture", 73)])

    def test_delhi_page_67(self):
        s = self.doc("in-dl-ubbl-2016")
        c = {n["label"]: n for n in self.on(s, "clause", 67)}
        self.assertTrue({"7.20", "7.20.1", "7.20.2", "7.21", "7.22"} <= set(c))
        self.assertEqual(c["7.20"]["attrs"].get("heading"), "Lighting and Ventilation of Habitable Rooms")
        self.assertIs(parent(s, c["7.20.1"]), c["7.20"])
        first = sentences_under(s, c["7.20.1"])
        self.assertEqual(len(first), 2)
        self.assertTrue(first[0].endswith("not more than 2.40 m in width.") and first[1].startswith("In case light and ventilation"))
        self.assertTrue(any(n["type"] == "table-like" for n in (s.nodes[k] for k in c["7.21"]["children"])))
        self.assertIn("However, it is not mandatory in case of buildings where mechanical ventilation is provided.", sentences_under(s, c["7.21"]))
        self.assertIn("66", [words(s, n) for n in s.of_type("furniture", 67)])

    def test_england_page_43(self):
        s = self.doc("uk-adk")
        group = [n for n in s.of_type("section", 43) if n["label"] == "Glazing in small panes"]
        self.assertEqual(len(group), 1)
        c57 = [n for n in self.on(s, "clause", 43, "5.7")][0]
        self.assertEqual([parent(s, n) is group[0] for n in (self.on(s, "clause", 43, "5.6")[0], c57)], [True, True])
        self.assertEqual([n["label"] for n in self.on(s, "item", 43) if parent(s, n) is c57], ["a.", "b.", "c."])
        self.assertEqual(sentences_under(s, c57), ["Small panes should be provided in accordance with all of the following."])
        item_a = [n for n in self.on(s, "item", 43, "a.") if parent(s, n) is c57][0]
        self.assertEqual(len(sentences_under(s, item_a)), 1)          # "described in b." does not cut it
        self.assertEqual(len([n for n in self.on(s, "caption", 43) if n["label"] == "Diagram 5.3"]), 1)

    def test_ndma_page_56(self):
        s = self.doc("in-ndma-eq-guidelines")
        clause = self.on(s, "clause", 56, "3.2")[0]
        self.assertEqual(self.on(s, "clause", 56, "2.4"), [])
        self.assertEqual(self.on(s, "item", 56, "m."), [])
        self.assertIn("In case of a two-room habitat, area of one room should be at least 9.5 m2 (with room width of at least 2.4 m) "
                      "and of the other at least 7.5 m2 (with room width of at least 2.1 m).", sentences_under(s, clause))
        self.assertIn("National Disaster Management Authority", [words(s, n) for n in s.of_type("furniture", 56)])

    def test_odisha_definitions_pages_10_and_11(self):
        s = self.doc("in-od-pbs-2020")
        romans = {n["label"]: n for n in s.nodes.values() if n["type"] == "item" and n["attrs"].get("style") == "roman-lower"
                  and n["locations"] and n["locations"][0][0] in (10, 11)}
        for label, value in (("(c)", 100), ("(ci)", 101), ("(cii)", 102), ("(ciii)", 103), ("(civ)", 104)):
            self.assertEqual(romans[label]["attrs"]["ordinal"], value)
        open_space = romans["(ci)"]
        letters = [s.nodes[c] for c in open_space["children"] if s.nodes[c]["type"] == "item"]
        self.assertEqual([(n["label"], n["attrs"]["style"]) for n in letters], [("(a)", "letter-lower"), ("(b)", "letter-lower"), ("(c)", "letter-lower")])
        self.assertEqual(sorted({loc[0] for loc in letters[0]["locations"]}), [10, 11])
        self.assertEqual(romans["(ciii)"]["attrs"].get("begins_with_term"), "parapet")

    def test_odisha_rules_pages_38_to_40(self):
        s = self.doc("in-od-pbs-2020")
        access = [n for n in s.of_type("section") if n["label"] == "Means of access"]
        low = [n for n in s.of_type("section") if n["label"] == "Minimum setbacks for low risk buildings"]
        other = [n for n in s.of_type("section") if n["label"].startswith("Minimum setbacks and maximum ground coverage for other than low risk")]
        self.assertEqual((len(access), len(low), len(other)), (1, 1, 1))
        self.assertTrue(parent(s, access[0]) is parent(s, low[0]) is parent(s, other[0]))
        crèche = [n for n in s.of_type("proviso") if "pre-primary school" in words(s, n)]
        self.assertEqual(len(crèche), 1)
        self.assertIn(access[0], s.ancestors(crèche[0]["id"]))
        self.assertNotIn(low[0], s.ancestors(crèche[0]["id"]))
        self.assertEqual(len([p for p in s.of_type("proviso", 40) if other[0] in s.ancestors(p["id"])]), 4)

    def test_bmtpc_digest_page_4(self):
        s = self.doc("in-hbd-06")
        two = self.on(s, "item", 4, "2.")
        self.assertEqual(len(two), 1)
        self.assertEqual(two[0]["attrs"].get("heading"), "Types ofDoorlWindow")
        sizes = [n for n in s.of_type("section", 4) if n["label"] == "Sizes"]
        self.assertEqual(len(sizes), 1)
        self.assertIs(parent(s, sizes[0]), two[0])
        self.assertFalse(any(n["label"] in ("connectivity", "I", "The right door will") for n in s.of_type("section")))

    def test_web_chapter_page_3(self):
        s = self.doc("in-rsd-02")
        f = self.on(s, "item", 3, "(f)")
        self.assertEqual((len(f), f[0]["attrs"]["ordinal"]), (1, 6))
        kitchen = [n for n in s.of_type("paragraph", 3) if "kitchen should be on E-aspect" in words(s, n)]
        self.assertEqual(kitchen[0]["attrs"].get("follows_item"), f[0]["id"])
        self.assertTrue({"Prospect.", "Privacy"} <= {n["label"] for n in s.of_type("section", 3)})

    def test_textbook_page_30(self):
        s = self.doc("in-ncert-gen-mason-11")
        self.assertIn("Brick Masonry", [words(s, n) for n in s.of_type("furniture", 30)])
        self.assertTrue({"Mortar", "Trowel"} <= {n["label"] for n in s.of_type("section", 30)})

    def test_scanned_digest_page_4(self):
        s = self.doc("in-hbd-05")
        self.assertIn("Normally, the thickness of the walls should be kept as 23 cm (9”) for upto two to three storeyed constructions.",
                      [words(s, n) for n in s.of_type("sentence", 4)])

    def test_every_page_of_these_documents_is_covered_once(self):
        for sid in ("in-mbbl", "in-dl-ubbl-2016", "uk-adk", "in-ndma-eq-guidelines", "in-od-pbs-2020", "in-hbd-06", "in-rsd-02",
                    "in-ncert-gen-mason-11", "in-hbd-05"):
            complete(self, self.doc(sid))


if __name__ == "__main__":
    result = unittest.main(argv=sys.argv[:1], exit=False, verbosity=1).result
    sys.exit(0 if result.wasSuccessful() else 1)
