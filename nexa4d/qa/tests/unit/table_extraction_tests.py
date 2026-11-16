"""Tests of table extraction (correction stage 4 of the reading tool, 2026-11-16).

machine-learning/knowledge/tools/extract_tables.py finds the tables of a document's pages and keeps two things apart:
the raw table (every cell's printed words from the page, its box, its row and column, its span, blank or not, its
marks and its places in the page text) and the normalized table (header paths, row labels, values with units, bounds,
ranges, conditions, footnotes, joins across pages, proposed corrections), every part of which points back to raw
cells. These tests hold it to the owner's stage-4 instruction (2026-11-16, night): nothing corrected silently, nothing
invented, continuation only on several signals, doubt given to the cells it touches, the library's table taken as a
candidate and checked against the page's words.

Part 1 draws tables on pages made here (a PDF in memory), one behaviour each, without a model. Part 2 measures the
extraction against cell-level expected answers written from pictures of seven real tables BEFORE this stage's
extraction ran on them (qa/tests/fixtures/knowledge/table-ground-truth.json): cell text, row and column association,
header inheritance, units, conditions, footnotes, missing cells and false cells are counted apart, with blanks,
merges, dashes, the join across pages and proposed corrections; the counts are written to
builds/knowledge/tables/ground-truth-measure.json. Part 2 is skipped when the real documents are not on the machine.
Passing these tests does not prove that tables are read rightly in general: the seven real tables are development
pages (seen while the tool was written); the independent evaluation comes after the tool is frozen (stage 8).

    D:\\personal project\\NEXA-4\\.tools\\python-knowledge\\python.exe qa/tests/unit/table_extraction_tests.py
"""

import difflib
import importlib.util
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TOOL = ROOT / "machine-learning" / "knowledge" / "tools" / "extract_tables.py"
spec = importlib.util.spec_from_file_location("extract_tables", TOOL)
et = importlib.util.module_from_spec(spec)
spec.loader.exec_module(et)
pymupdf = et.pdf_library()
GROUND_TRUTH = ROOT / "qa" / "tests" / "fixtures" / "knowledge" / "table-ground-truth.json"
MEASURE = ROOT / "builds" / "knowledge" / "tables" / "ground-truth-measure.json"


# ---------------------------------------------------------------- pages made here

def ruled(page, x0, y0, widths, heights, rows, merges=None, size=8, line_width=0.6):
    """Draws a ruled table. rows: lists of cell texts (None where a merged cell covers the place, "\\n" breaks a line);
    merges: (row, column) -> (rows, columns) spanned."""
    merges = merges or {}
    xs, ys = [x0], [y0]
    for w in widths:
        xs.append(xs[-1] + w)
    for h in heights:
        ys.append(ys[-1] + h)
    for r, row in enumerate(rows):
        for c, text in enumerate(row):
            if text is None:
                continue
            rs, cs = merges.get((r, c), (1, 1))
            box = pymupdf.Rect(xs[c], ys[r], xs[c + cs], ys[r + rs])
            page.draw_rect(box, color=(0, 0, 0), width=line_width)
            for k, line in enumerate(text.split("\n")):
                if line:
                    page.insert_text((box.x0 + 3, box.y0 + size + 3 + (size + 2) * k), line, fontsize=size)
    return pymupdf.Rect(xs[0], ys[0], xs[-1], ys[-1])


def write(page, x, y, *lines, size=8):
    for k, line in enumerate(lines):
        page.insert_text((x, y + (size + 3) * k), line, fontsize=size)


def extracted(doc):
    stored = {p.number + 1: {"page": p.number + 1, "text": p.get_text("text")} for p in doc}
    return et.extract_pages(pymupdf, doc, "test", stored, {})


def only_table(result):
    assert len(result["tables"]) == 1, [t["id"] for t in result["tables"]]
    return result["tables"][0]


def cell(t, text):
    found = [c for c in t["raw"]["cells"] if " ".join(c["text"].split()) == text]
    assert found, f"no cell reads {text!r}: {[c['text'] for c in t['raw']['cells']]}"
    return found[0]


def entry(t, raw_cell):
    return next(c for c in t["normalized"]["cells"] if c["cell"] == raw_cell["id"])


def simple_table(rows=None, widths=(110, 80, 80), heights=None, page_height=842, y0=100, **more):
    doc = pymupdf.open()
    page = doc.new_page(width=595, height=page_height)
    rows = rows or [["Room", "Width (m)", "Height (m)"], ["Kitchen", "1.5", "2.75"], ["Bathroom", "1.2", "2.2"]]
    ruled(page, 60, y0, widths, heights or [16] * len(rows), rows, **more)
    return doc, page


class RawTable(unittest.TestCase):
    def test_raw_cells_keep_the_printed_words_their_box_row_column_and_place(self):
        doc, _ = simple_table()
        t = only_table(extracted(doc))
        raw = t["raw"]
        self.assertEqual((raw["rows"], raw["columns"]), (3, 3))
        c = cell(t, "1.5")
        self.assertEqual((c["row"], c["column"], c["row_span"], c["column_span"], c["blank"]), (1, 1, 1, 1, False))
        page_text = doc[0].get_text("text")
        self.assertEqual([page_text[a:b] for _, a, b in c["at"]], ["1.5"], "the cell points at its own words in the page text")
        self.assertTrue(raw["cells"][0]["box"][0] < c["box"][0], "each cell keeps its box in PDF points")
        self.assertEqual(t["checks"]["words_inside_the_table_but_in_no_cell"], [])
        self.assertEqual(t["checks"]["grid_positions_in_no_cell"], [])

    def test_a_box_of_one_row_is_no_table(self):
        doc = pymupdf.open()
        page = doc.new_page(width=595, height=842)
        ruled(page, 60, 100, [150, 150, 150], [40], [["Requirement B1", "Means of warning", "and escape"]])
        result = extracted(doc)
        self.assertEqual(result["tables"], [])
        self.assertTrue(any("1 row(s)" in x["why"] and "no table" in x["why"] for x in result["not_tables"]), result["not_tables"])

    def test_a_merged_cell_is_one_cell_over_its_columns_and_takes_both_headers(self):
        rows = [["Part", "Up to 50 sq.m", "Above 50 sq.m"], ["Kitchen", "3.3", "4.5"], ["Projections", "Permitted up to 0.75 m", None]]
        doc, _ = simple_table(rows, merges={(2, 1): (1, 2)})
        t = only_table(extracted(doc))
        c = cell(t, "Permitted up to 0.75 m")
        self.assertEqual((c["row_span"], c["column_span"]), (1, 2))
        self.assertEqual(t["raw"]["grid"][2][1], t["raw"]["grid"][2][2], "both places of the grid point at the one merged cell")
        self.assertEqual(entry(t, c)["header_path"], ["Up to 50 sq.m", "Above 50 sq.m"])

    def test_blank_and_dash_cells_are_kept_as_printed(self):
        rows = [["Height (m)", "Setback (m)", "Coverage (%)"], ["Upto 12", "2", "-"], ["More than 40", "9", ""]]   # the test font has no long dash
        doc, _ = simple_table(rows)
        t = only_table(extracted(doc))
        dash = cell(t, "-")
        self.assertEqual(entry(t, dash)["kind"], "dash")
        self.assertEqual(entry(t, dash)["values"][0]["meaning"], "not stated by the table")
        blank = next(c for c in t["raw"]["cells"] if c["row"] == 2 and c["column"] == 2)
        self.assertTrue(blank["blank"])
        self.assertEqual(entry(t, blank)["values"], [], "nothing is filled into a blank cell")

    def test_a_word_crossing_a_line_makes_only_the_cells_it_touches_doubtful(self):
        doc = pymupdf.open()
        page = doc.new_page(width=595, height=842)
        ruled(page, 60, 100, [40, 80, 80], [16, 16, 16], [["No.", "Width (m)", "Height (m)"], ["1", "1.5", "2.75"], ["2", "1.2", "2.2"]])
        page.insert_text((63, 143), "Overlongwordhere", fontsize=8)      # starts in the first column, runs over its line
        t = only_table(extracted(doc))
        touched = [c for c in t["raw"]["cells"] if c["row"] == 2 and c["column"] in (0, 1)]
        untouched = [c for c in t["raw"]["cells"] if c["row"] < 2 or c["column"] == 2]
        self.assertTrue(any(any("crosses a line" in d for d in c["doubts"]) for c in touched))
        self.assertEqual([c["id"] for c in untouched if c["doubts"]], [])

    def test_words_drawn_over_each_other_leave_the_cell_in_doubt(self):
        doc, page = simple_table([["Item", "Cost (INR)"], ["Total", "4168.69"]], widths=(110, 80))
        page.insert_text((60 + 110 + 3, 100 + 16 + 11), "4168", fontsize=8)   # under "4168.69", as on Pahal page 23
        t = only_table(extracted(doc))
        c = next(c for c in t["raw"]["cells"] if c["row"] == 1 and c["column"] == 1)
        self.assertIn("4168.69", c["text"])
        self.assertTrue(any("drawn over each other" in d for d in c["doubts"]))
        self.assertEqual(entry(t, c)["status"], "uncertain")

    def test_a_ruled_grid_with_no_words_is_no_table(self):
        doc = pymupdf.open()
        page = doc.new_page(width=595, height=842)
        ruled(page, 60, 100, [30, 30, 30], [12, 12, 12], [["", "", ""], ["", "", ""], ["", "", ""]])     # a brick-bond drawing
        write(page, 60, 150, "Fig. 1.4: English bond")
        result = extracted(doc)
        self.assertEqual(result["tables"], [])
        found = [x for x in result["not_tables"] if "no words in its cells" in x["why"]]
        if not found:
            self.assertEqual(doc[0].find_tables(strategy="lines_strict").tables, [], "the library itself gave no table here")

    def test_a_word_drawn_twice_in_one_place_is_read_once_and_recorded(self):
        doc, page = simple_table([["Item", "Quantity"], ["Room", "376.00"]], widths=(110, 80))
        page.insert_text((60 + 3, 100 + 16 + 11), "Room", fontsize=8)          # every word of Pahal page 15 is drawn twice
        t = only_table(extracted(doc))
        c = cell(t, "Room")
        self.assertEqual([x["word"] for x in c["drawn_twice"]], ["Room"])
        self.assertEqual(c["doubts"], [], "the page shows the word once: nothing is in doubt")

    def test_only_different_words_on_one_line_are_drawn_over_each_other(self):
        def w(t, box):
            return {"t": t, "box": box}
        same_line = [w("4168", (393.1, 294.2, 408.7, 301.2)), w("4168.69", (391.9, 294.6, 412.7, 300.9))]
        two_lines = [w("Excavation", (440.0, 120.0, 490.0, 134.0)), w("of", (445.0, 127.0, 455.0, 141.0))]   # tall boxes, one line apart
        self.assertEqual(len(et.overprinted(same_line)), 1)
        self.assertEqual(et.overprinted(two_lines), [])

    def test_two_readings_of_a_cell_agree_across_ligatures_control_marks_and_edge_letters(self):
        self.assertTrue(et.texts_agree("Specifi c Comments", "Speciﬁ c Comments"))
        self.assertTrue(et.texts_agree("ϱĂ\x03", "ϱĂ"))
        self.assertTrue(et.texts_agree("100 MM THIC", "100 MM THICK"), "one letter over the cell's line")
        self.assertFalse(et.texts_agree("erial Cost R", "Material Cost"), "letters lost at one edge and taken from the next cell")
        self.assertFalse(et.texts_agree("QualEitxyc aovf asttioonne", "Excavation"), "two texts printed in one place")

    def test_letters_from_a_font_with_no_character_map_are_unreadable(self):
        self.assertTrue(et.unreadable("ǆƚĞŶƐŝŽŶ ĞĚ ƌŽŽŵ ϯ͘ ϬϬ ŵƚƐ"))
        self.assertFalse(et.unreadable("Cost EsƟ mate for ZONE-B"), "ligature letters have their own proposals")
        self.assertFalse(et.unreadable("Open platform"))

    def test_a_text_alignment_grid_is_refused_when_it_cuts_words_or_leaves_its_run(self):
        def raw(cells):
            return {"cells": [{"text": text, "at": [[1, a, b]], "doubts": ["the word \"x\" crosses a line of this cell"] * cut} for text, a, b, cut in cells]}
        tabular = raw([("Purpose group", 0, 13, 0), ("90 min", 14, 20, 0), ("60 min", 21, 27, 0), ("Not permitted", 28, 41, 0)])
        self.assertIsNone(et.text_grid_refused(tabular, (0, 50)))
        prose_round_the_run = raw([("Chisels are used to dress the stones", 100, 137, 0), ("Fig.1.6: Chisel", 0, 15, 0)])
        self.assertIn("outside the stage-1 table-like run", et.text_grid_refused(prose_round_the_run, (0, 20)))
        cut_through = raw([("T he ribs a re", 0, 14, 2), ("precast, prefer", 15, 30, 1)])
        self.assertIn("cut through", et.text_grid_refused(cut_through, (0, 50)))

    def test_a_table_inside_one_cell_of_a_frame_is_kept_and_the_cell_is_marked(self):
        doc = pymupdf.open()
        page = doc.new_page(width=595, height=842)
        ruled(page, 40, 60, [500], [60, 200], [["ZONE-B"], ["Cost breakup"]])                      # a frame of two boxes
        ruled(page, 80, 160, [120, 100], [16, 16, 16], [["Item", "Cost (INR)"], ["House", "137,472/-"], ["Total", "142,090/-"]])
        result = extracted(doc)
        inner = [t for t in result["tables"] if any(" ".join(c["text"].split()) == "House" for c in t["raw"]["cells"])]
        self.assertEqual(len(inner), 1, "the table inside the frame is kept on its own")
        frames = [t for t in result["tables"] if t["checks"].get("tables_inside")]
        for f in frames:
            self.assertTrue(any("stands inside this cell" in d for c in f["raw"]["cells"] for d in c["doubts"]))


class TurnedPages(unittest.TestCase):
    """A page printed sideways (rotation 90): the library gives the words unturned and the tables turned."""

    @staticmethod
    def turned_page():
        doc = pymupdf.open()
        page = doc.new_page(width=595, height=842)
        page.set_rotation(90)
        return doc, page

    @staticmethod
    def unturned(page, x0, y0, x1, y1):
        """A box given on the page as shown, in the page's own (unturned) coordinates: shown x = 842 - y, shown y = x."""
        return pymupdf.Rect(y0, page.mediabox.height - x1, y1, page.mediabox.height - x0)

    def text_at(self, page, x, y, text, size=7):
        """Text that reads left to right on the page as shown, with its base line at (x, y) as shown."""
        page.insert_text((y, page.mediabox.height - x), text, fontsize=size, rotate=90)

    def fill(self, page, box, grey):
        page.draw_rect(self.unturned(page, *box), color=None, fill=(grey, grey, grey), width=0)

    def test_words_on_a_turned_page_meet_their_cells(self):
        doc, page = self.turned_page()
        xs, ys = [100, 200, 260, 320], [100, 116, 132, 148]
        for x in xs:
            self.fill(page, (x - 0.15, ys[0], x + 0.15, ys[-1]), 0.1)
        for y in ys:
            self.fill(page, (xs[0], y - 0.15, xs[-1], y + 0.15), 0.1)
        for r, row in enumerate([["Item", "quantity", "unit"], ["RCC stub", "42.00", "cft"], ["RCC post", "168.00", "cft"]]):
            for c, text in enumerate(row):
                self.text_at(page, xs[c] + 3, ys[r] + 11, text)
        t = only_table(extracted(doc))
        self.assertEqual((t["raw"]["rows"], t["raw"]["columns"]), (3, 3))
        self.assertEqual([" ".join(c["text"].split()) for c in t["raw"]["cells"] if c["row"] == 1], ["RCC stub", "42.00", "cft"])

    def test_hairlines_and_a_mark_beside_a_shaded_column_do_not_merge_two_columns(self):
        """Pahal page 23: hairline rules either side of a shaded column and a small mark between them, on a turned
        page, were chained by the library's snapping into one rule in the middle of the shaded column; the column
        before it had no cells and its words fell in none."""
        doc, page = self.turned_page()
        left, right = [100, 160, 220.65], [227.95, 290, 350]
        ys = [100, 116, 132, 148, 164]
        self.fill(page, (220.8, ys[0], 227.8, ys[-1]), 0.86)                       # the shaded column
        self.fill(page, (223.6, ys[-2] + 2, 225.0, ys[-2] + 9.7), 0.86)            # a small mark inside it
        for x in left + right:
            self.fill(page, (x - 0.15, ys[0], x + 0.15, ys[-1]), 0.1)              # hairline rules
        for y in ys:
            self.fill(page, (left[0], y - 0.15, left[-1] + 0.15, y + 0.15), 0.1)
            self.fill(page, (right[0] - 0.15, y - 0.15, right[-1], y + 0.15), 0.1)
        for y in (ys[0], ys[-1]):                                                   # the top and foot rules run across
            self.fill(page, (left[0], y - 0.15, right[-1], y + 0.15), 0.1)
        rows = [["Item", "amount", "quantity", "amount"], ["RCC stub", "129.36", "49.00", "150.92"], ["RCC post", "517.44", "", ""], ["Stub", "1390.77", "5.47", "542.24"]]
        places = [left[0], left[1], right[0], right[1]]
        for r, row in enumerate(rows):
            for c, text in enumerate(row):
                if text:
                    self.text_at(page, places[c] + 3, ys[r] + 11, text)
        t = only_table(extracted(doc))
        self.assertEqual(t["checks"]["words_inside_the_table_but_in_no_cell"], [])
        self.assertEqual(t["checks"]["grid_positions_in_no_cell"], [])
        self.assertIn("517.44", [" ".join(c["text"].split()) for c in t["raw"]["cells"]], "the amount column has its own cells")
        # the page reproduces the fault: the library left alone (its own reading of the drawings) loses the column
        alone = doc[0].find_tables(strategy="lines_strict").tables
        edges = sorted({round(x[k], 1) for tab in alone for x in tab.cells if x for k in (0, 2)})
        texts = [" ".join((v or "").split()) for tab in alone for row in tab.extract() for v in row]
        print(f"\n  turned page, the library alone: {[(tab.row_count, tab.col_count) for tab in alone]}; column edges {edges}; "
              f"\"517.44\" alone in a cell: {'517.44' in texts}")


class NormalizedTable(unittest.TestCase):
    def test_units_from_a_column_header_and_label_columns(self):
        doc, _ = simple_table()
        t = only_table(extracted(doc))
        n = t["normalized"]
        self.assertEqual(n["header_rows"], [0])
        self.assertEqual(n["stub_columns"], [0])
        v = entry(t, cell(t, "2.75"))["values"][0]
        self.assertEqual((v["number"], v["unit"], v["unit_from"]), (2.75, "m", "the column's header"))
        self.assertEqual(n["rows"][0]["label_path"], ["Kitchen"])

    def test_no_unit_is_taken_from_letters_inside_a_word(self):
        rows = [["Item", "Room", None], ["", "quantity", "rate"], ["RCC stub", "42.00", "3.08"]]
        doc, _ = simple_table(rows, merges={(0, 1): (1, 2)})
        t = only_table(extracted(doc))
        v = entry(t, cell(t, "42.00"))["values"][0]
        self.assertNotIn("unit", v, "\"Room\" ends with the letter m and is no unit")

    def test_a_merged_header_over_two_columns_heads_both(self):
        rows = [["Height (m)", "Setback (m)", None], ["", "Front", "Rear"], ["Upto 12", "2", "1.5"]]
        doc, _ = simple_table(rows, merges={(0, 1): (1, 2), (0, 0): (2, 1)})
        t = only_table(extracted(doc))
        n = t["normalized"]
        self.assertEqual(n["header_rows"], [0, 1])
        e = entry(t, cell(t, "1.5"))
        self.assertEqual(e["header_path"], ["Setback (m)", "Rear"])
        self.assertEqual((e["values"][0]["unit"], e["values"][0]["unit_from"]), ("m", "the column's header"))

    def test_ranges_are_read_only_from_the_words_that_bound_them(self):
        rows = [["Height of building (m)", "Setback (m)"], ["Above 9.0 and below 15", "3"], ["15 and upto 18", "4.5"], ["Brickwork above plinth", "6"]]
        doc, _ = simple_table(rows, widths=(140, 80))
        t = only_table(extracted(doc))
        rows_out = {r["label_path"][0]: r for r in t["normalized"]["rows"]}
        self.assertEqual(rows_out["Above 9.0 and below 15"]["conditions"][0]["range"],
                         {"lower": 9.0, "lower_inclusive": False, "upper": 15.0, "upper_inclusive": False})
        r = rows_out["15 and upto 18"]["conditions"][0]["range"]
        self.assertEqual((r["lower"], r["lower_inclusive"], r["upper"], r["upper_inclusive"]), (15.0, None, 18.0, True),
                         "the words do not say whether 15 itself is in")
        self.assertNotIn("conditions", rows_out["Brickwork above plinth"], "\"above plinth\" bounds no number")

    def test_a_misprint_is_kept_as_printed_with_a_proposal_beside_it(self):
        rows = [["Height of Building in m", "Size of shaft in sq.m"], ["Upton 9.0", "1.5"], ["Above 9.0 and below 15m", "3.0"]]
        doc, _ = simple_table(rows, widths=(140, 120))
        t = only_table(extracted(doc))
        c = cell(t, "Upton 9.0")
        self.assertEqual(c["text"], "Upton 9.0", "the raw cell keeps the printed word")
        pr = [p for p in t["normalized"]["corrections"] if p["cell"] == c["id"]]
        self.assertEqual([(p["printed"], p["proposed"], p["status"]) for p in pr], [("Upton", "Up to", "proposed, not applied")])
        row = next(r for r in t["normalized"]["rows"] if c["id"] in r["from"])
        self.assertNotIn("conditions", row, "no range is read from a misprinted word")
        reading = row["readings_under_proposed_corrections"][0]
        self.assertEqual(reading["range"]["upper"], 9.0)
        self.assertIn("uncertain", reading["status"])

    def test_font_ligatures_get_proposals_that_keep_real_spaces(self):
        """The PDF's font gives a ligature as an unrelated letter and a space (Pahal); the test font cannot draw those
        letters, so the rule is tested on the texts as stored."""
        def corrected(text):
            for pr in et.proposals_for(text):
                self.assertEqual((pr["kind"], pr["status"]), ("font ligature", "proposed, not applied"))
                text = text.replace(pr["printed"], pr["proposed"])
            return text
        self.assertEqual(corrected("Open plaƞ orm"), "Open platform")
        self.assertEqual(corrected("Cost EsƟ mate for ZONE-B"), "Cost Estimate for ZONE-B")
        self.assertEqual(corrected("the loŌ  – in"), "the loft  – in", "a space before a dash is a real space")
        self.assertEqual(corrected("speciﬁ caƟ ons"), "specifications")

    def test_an_amount_mark_is_no_unit(self):
        doc, _ = simple_table([["Item", "Cost (INR)"], ["House", "137,472/-"], ["Total", "142,090/-"]], widths=(110, 80))
        t = only_table(extracted(doc))
        v = entry(t, cell(t, "137,472/-"))["values"][0]
        self.assertEqual((v["number"], v["unit"], v["unit_from"], v["printed_after"]), (137472.0, "INR", "the column's header", "/-"))

    def test_footnotes_below_the_table_one_several_or_none(self):
        doc = pymupdf.open()
        for below in (["* For high-rise buildings see clause 8.4.3."], ["* first note", "* second note"], []):
            page = doc.new_page(width=595, height=842)
            box = ruled(page, 60, 100, [110, 80], [16, 16], [["Part", "Width"], ["Staircases", "1.0* m"]])
            write(page, 60, box.y1 + 14, *below)
        result = extracted(doc)
        notes = [t["normalized"]["footnotes"] for t in result["tables"]]
        self.assertEqual([(n[0]["status"], n[0].get("where")) for n in notes][0], ("linked", "below the table"))
        self.assertTrue(notes[0][0]["note"].startswith("For high-rise buildings"))
        self.assertTrue(notes[1][0]["status"].startswith("uncertain"))
        self.assertTrue(notes[2][0]["status"].startswith("not found"))
        v = entry(result["tables"][0], cell(result["tables"][0], "1.0* m"))["values"][0]
        self.assertEqual((v["number"], v["mark"], v["unit"]), (1.0, "*", "m"), "the mark between a number and its unit keeps both")

    def test_labels_inside_a_column_group_leave_their_values_uncertain(self):
        rows = [["Item", "Open platform", None], ["", "quantity", "amount"], ["RCC stub", "49.00", "150.92"],
                ["RCC post", "min 3\" dia bamboo posts", None], ["Brickwork", "40.00", "320.00"]]
        doc, _ = simple_table(rows, merges={(0, 1): (1, 2), (3, 1): (1, 2)}, widths=(110, 90, 90))
        t = only_table(extracted(doc))
        before = entry(t, cell(t, "150.92"))
        self.assertEqual(before["status"], "read", "before the group's first label the row's label stands")
        after = entry(t, cell(t, "320.00"))
        self.assertEqual(after["status"], "uncertain")
        self.assertEqual(after["label_inside_its_column_group"]["text"], "min 3\" dia bamboo posts")
        self.assertEqual(after["label_inside_its_column_group"]["row_label"], "Brickwork")
        label = entry(t, cell(t, "min 3\" dia bamboo posts"))
        self.assertIn("label inside the column group", label["role"])
        self.assertEqual([g["header"] for g in t["normalized"]["column_groups"]], ["Open platform"])


class Continuation(unittest.TestCase):
    @staticmethod
    def two_pages(second_caption=None, second_rows=None, first_y0=640, second_x0=60):
        doc = pymupdf.open()
        p1 = doc.new_page(width=595, height=842)
        ruled(p1, 60, first_y0, [40, 110, 80], [16] * 4, [["No.", "Item", "Width (m)"], ["1", "Kitchen", "1.5"], ["2", "Bathroom", "1.2"], ["3", "W.C.", "0.9"]])
        p2 = doc.new_page(width=595, height=842)
        if second_caption:
            write(p2, second_x0, 52, second_caption, size=9)
        rows = second_rows or [["4", "Store", "1.0"], ["5", "Garage", "2.7"]]
        ruled(p2, second_x0, 60, [40, 110, 80], [16] * len(rows), rows)
        return extracted(doc)

    def test_a_table_runs_on_when_several_signals_agree_and_takes_the_header(self):
        result = self.two_pages()
        link = result["continuations"][0]
        self.assertEqual(link["status"], "continues")
        self.assertGreaterEqual(len(link["signals"]), 2)
        second = result["tables"][1]
        col = second["normalized"]["columns"][2]
        self.assertEqual((col["header_path"], col["inherited_from"]), (["Width (m)"], result["tables"][0]["id"]))
        v = entry(second, cell(second, "2.7"))
        self.assertEqual(v["header_path"], [], "the cell's own header stays as found; the column carries the inherited one")

    def test_a_new_caption_leaves_the_join_uncertain(self):
        link = self.two_pages(second_caption="Table 2: Parking")["continuations"][0]
        self.assertEqual(link["status"], "uncertain")
        self.assertTrue(link["against"])

    def test_position_and_one_signal_leave_the_join_uncertain(self):
        rows = [["1", "Car", "2.5", "5.0"], ["2", "Cycle", "0.6", "1.8"]]
        doc = pymupdf.open()
        p1 = doc.new_page(width=595, height=842)
        ruled(p1, 60, 640, [40, 110, 80], [16] * 4, [["No.", "Item", "Width (m)"], ["1", "Kitchen", "1.5"], ["2", "Bathroom", "1.2"], ["3", "W.C.", "0.9"]])
        p2 = doc.new_page(width=595, height=842)
        ruled(p2, 80, 60, [30, 90, 60, 60], [16, 16], rows)
        link = extracted(doc)["continuations"][0]
        self.assertEqual(link["status"], "uncertain", link)

    def test_no_join_when_the_first_table_does_not_reach_its_page_foot(self):
        result = self.two_pages(first_y0=200)
        self.assertEqual(result["continuations"], [])


class ScannedTables(unittest.TestCase):
    def test_a_lead_in_and_a_rule_are_set_aside_and_a_missing_word_stays_missing(self):
        def word(t, x, line, conf=95):
            return {"t": t, "box": (x, 100 + 40 * line, x + 10 * len(t), 130 + 40 * line), "key": (1, 1, line, x), "confidence": conf, "a": None, "b": None}
        words = [word("is", 100, 0), word("as", 130, 0), word("follows", 160, 0), word(":-", 250, 0),
                 word("Foundation", 300, 1), word("10%", 900, 1), word("Walls", 300, 2), word("30%", 900, 2),
                 word("__________", 300, 3), word("Finishing", 300, 4)]
        raw, checks = et.raw_from_recognition("test:p1t1", 1, words, 2480)
        whys = [x["why"] for x in checks["lines_set_aside"]]
        self.assertEqual(len(whys), 2)
        self.assertTrue(whys[0].startswith("the lead-in sentence") and whys[1].startswith("a rule or a mark"), whys)
        self.assertEqual(raw["rows"], 3)
        last = [c for c in raw["cells"] if c["row"] == 2]
        self.assertEqual([(c["text"], c["blank"]) for c in sorted(last, key=lambda c: c["column"])], [("Finishing", False), ("", True)],
                         "a value the recognition did not read is a blank place, never filled")


# ---------------------------------------------------------------- the real pages: measured against the expected answers

def norm(text):
    return " ".join(str(text).split()).lower()


def gt_text(x):
    return x["text"] if isinstance(x, dict) else x


def similar(a, b):
    return difflib.SequenceMatcher(None, norm(a), norm(b)).ratio()


class Measure:
    """One ground-truth table held against the extracted tables of its pages."""

    def __init__(self, gt, result):
        self.gt, self.result = gt, result
        self.counts = {}
        self.notes = []
        self.parts = self.find_parts()
        self.rows = self.align_rows()
        self.map = self.map_columns()

    def count(self, category, outcome, detail=None):
        self.counts.setdefault(category, {}).setdefault(outcome, 0)
        self.counts[category][outcome] += 1
        if detail and outcome not in ("right", "exact"):
            self.notes.append(f"{category}: {outcome}: {detail}")

    # which extracted tables hold this table, page by page
    def find_parts(self):
        parts = {}
        for page in self.gt["pages"]:
            expected = [" ".join(norm(gt_text(c)) for c in r["cells"] if c is not None) for r in self.gt["rows"] if r["page"] == page]
            best, score = None, 0
            for t in self.result["tables"]:
                if t["pages"][0] != page:
                    continue
                texts = [self.row_text(t, r) for r in range(t["raw"]["rows"])]
                s = sum(1 for e in expected if any(similar(e, x) > 0.8 for x in texts))
                if s > score:
                    best, score = t, s
            if best:
                parts[page] = best
        return parts

    @staticmethod
    def row_text(t, r):
        cells = sorted((c for c in t["raw"]["cells"] if c["row"] == r), key=lambda c: c["column"])
        return " ".join(norm(c["text"]) for c in cells if not c["blank"])

    def align_rows(self):
        """Each expected row to one extracted data row of its page's part, in order."""
        out = {}
        for page, t in self.parts.items():
            data = [row["row"] for row in t["normalized"]["rows"]]
            k = 0
            for i, r in enumerate(self.gt["rows"]):
                if r["page"] != page:
                    continue
                e = " ".join(norm(gt_text(c)) for c in r["cells"] if c is not None and gt_text(c))
                best = max(((similar(e, self.row_text(t, x)), j) for j, x in enumerate(data) if j >= k), default=(0, None))
                if best[0] >= 0.6:
                    out[i] = (t, data[best[1]])
                    k = best[1] + 1
        return out

    def map_columns(self):
        """Each logical column of the expected table to a column of each part's grid, by the agreement of cell texts."""
        maps = {}
        for page, t in self.parts.items():
            n = len(self.gt["rows"][0]["cells"])
            votes = [dict() for _ in range(n)]
            pairs = [(r["cells"], x) for i, r in enumerate(self.gt["rows"]) if i in self.rows and self.rows[i][0] is t for x in [self.rows[i][1]]]
            for k, hr in enumerate(self.gt.get("header_rows", [])):
                if k < len(t["normalized"]["header_rows"]):
                    pairs.append((hr, t["normalized"]["header_rows"][k]))
            for cells, r in pairs:
                for j, x in enumerate(cells):
                    text = gt_text(x) if x is not None else ""
                    if not text:
                        continue
                    for c in range(t["raw"]["columns"]):
                        cid = t["raw"]["grid"][r][c]
                        if cid and similar(text, self.raw(t, cid)["text"]) > 0.85 and self.raw(t, cid)["column"] == c:
                            votes[j][c] = votes[j].get(c, 0) + 1
            m = []
            for j in range(n):
                if votes[j]:
                    m.append(max(votes[j], key=lambda c: (votes[j][c], -c)))
                else:
                    m.append((m[-1] + 1) if m else 0)
            maps[page] = m
        return maps

    @staticmethod
    def raw(t, cid):
        return next(c for c in t["raw"]["cells"] if c["id"] == cid)

    @staticmethod
    def norm_cell(t, cid):
        return next((c for c in t["normalized"]["cells"] if c["cell"] == cid), None)

    def at(self, i, j):
        """The extracted raw cell at expected row i, logical column j (None if missing)."""
        if i not in self.rows:
            return None, None
        t, r = self.rows[i]
        m = self.map[self.gt["rows"][i]["page"]]
        if j >= len(m) or m[j] >= t["raw"]["columns"]:
            return t, None
        cid = t["raw"]["grid"][r][m[j]]
        return t, (self.raw(t, cid) if cid else None)

    def expected_header(self, j, columns=1):
        """The header path of logical column j; a merged cell over several columns takes all of theirs."""
        path = []
        for hr in self.gt.get("header_rows", []):
            for jj in range(j, j + columns):
                k = jj
                while k > 0 and hr[k] is None:
                    k -= 1
                if hr[k] and norm(hr[k]) not in path:
                    path.append(norm(hr[k]))
        return path

    def label_matches(self, t, r, i):
        """The row's label as extracted equals the expected label, as printed or under a proposed correction."""
        row = next(x for x in t["normalized"]["rows"] if x["row"] == r)
        if norm(" ".join(row["label_path"])) == self.expected_label(i):
            return "as printed"
        if any(norm(x["label"]) == self.expected_label(i) for x in row.get("readings_under_proposed_corrections", [])):
            return "under a proposed correction"
        return None

    def expected_label(self, i):
        out = []
        for j in self.gt["stub_columns"]:
            k = i
            while k > 0 and self.gt["rows"][k]["cells"][j] is None:
                k -= 1
            text = gt_text(self.gt["rows"][k]["cells"][j])
            if text:
                out.append(norm(text))
        return " ".join(out)

    def run(self):
        gt = self.gt
        stubs = set(gt["stub_columns"])
        in_group = set()
        rhl = gt.get("right_hand_list")
        if rhl:
            spans = gt.get("header_spans", [])
            group = next(s for s in spans if s["text"] == "Open platform")
            in_group = set(range(group["column"], group["column"] + group["columns"]))
        for i, row in enumerate(gt["rows"]):
            for j, x in enumerate(row["cells"]):
                if x is None:
                    continue
                t, c = self.at(i, j)
                where = f"row {i} column {j} (page {row['page']})"
                text = gt_text(x)
                if c is None:
                    self.count("missing cells", "missing", f"{where}: expected {text!r}")
                    continue
                if text == "":
                    self.count("blanks", "right" if c["blank"] else "wrong", f"{where}: expected a blank, found {c['text']!r}")
                    continue
                self.count("missing cells", "present")
                got = norm(c["text"])
                if c["blank"]:
                    self.count("cell text", "blank where text is printed", f"{where}: expected {text!r}")
                elif got == norm(text):
                    self.count("cell text", "exact")
                else:
                    fixed = c["text"]
                    for pr in et.proposals_for(c["text"]):
                        fixed = fixed.replace(pr["printed"], pr["proposed"])
                    if norm(fixed) == norm(text):
                        self.count("cell text", "matches under a proposed correction", f"{where}: {c['text']!r}")
                    elif sorted(got.split()) == sorted(norm(text).split()):
                        self.count("cell text", "same words in another order", f"{where}: {c['text']!r}")
                    else:
                        self.count("cell text", "wrong", f"{where}: expected {text!r}, found {c['text']!r}")
                if isinstance(x, dict):
                    m = self.map[row["page"]]
                    covered = {k for k in range(len(m)) if c["column"] <= m[k] < c["column"] + c["column_span"]}
                    right = c["row_span"] == x["rows"] and covered == set(range(j, j + x["columns"]))
                    self.count("merges", "right" if right else "wrong", f"{where}: {x['rows']}x{x['columns']} expected, found {c['row_span']}x{c['column_span']} over logical columns {sorted(covered)}")
                if j in stubs:
                    continue
                e = self.norm_cell(t, c["id"])
                if e is None:
                    self.count("row and column association", "wrong", f"{where}: the value cell is read as a label")
                    continue
                # column: the header path of the cell, or of its column (inherited across pages)
                col = t["normalized"]["columns"][c["column"]]
                header = [norm(h) for h in (e["header_path"] or col["header_path"])]
                expected_header = self.expected_header(j, x["columns"] if isinstance(x, dict) else 1)
                header_right = header == expected_header
                if len(expected_header) > 1:
                    self.count("header inheritance (merged header cells)", "right" if header_right else "wrong", f"{where}: {header} vs {expected_header}")
                if row["page"] != gt["pages"][0]:
                    self.count("header inheritance (across pages)", "right" if header_right else "wrong", f"{where}: {header} vs {expected_header}")
                label = norm(" ".join(next(r["label_path"] for r in t["normalized"]["rows"] if r["row"] == self.rows[i][1])))
                if rhl and norm(text) == norm(rhl["label_of_row_9"]):
                    # the right-hand list's own label: a label of its column group, not a value of its row
                    self.count("row and column association", "right" if "label inside the column group" in e.get("role", "") else "wrong",
                               f"{where}: the right-hand list's label; role {e.get('role')!r}")
                    continue
                if rhl and j in in_group and i >= 9:
                    group_label = e.get("label_inside_its_column_group", {}).get("text")
                    if i == 9 and group_label and norm(group_label) == norm(rhl["label_of_row_9"]):
                        outcome = "right"
                    elif e["status"] == "uncertain":
                        outcome = "uncertain"
                    else:
                        outcome = "wrong"
                    self.count("row and column association", outcome, f"{where}: the right-hand list's own label; found row label {label!r}, group label {group_label!r}")
                    continue
                label_right = self.label_matches(t, self.rows[i][1], i)
                if header_right and label_right == "under a proposed correction":
                    self.count("row and column association", "right, its row label under a proposed correction", f"{where}: {label!r}")
                elif header_right and label_right:
                    self.count("row and column association", "right" if e["status"] == "read" else "right, held uncertain")
                else:
                    self.count("row and column association", "uncertain" if e["status"] == "uncertain" else "wrong",
                               f"{where}: header {header} vs {expected_header}; label {label!r} vs {self.expected_label(i)!r}")
        self.false_cells()
        self.units_and_values()
        self.conditions()
        self.footnotes()
        self.joins_dashes_corrections()
        return {"id": gt["id"], "parts": {p: t["id"] for p, t in self.parts.items()}, "rows_matched": f"{len(self.rows)} of {len(gt['rows'])}",
                "counts": self.counts, "notes": self.notes}

    def false_cells(self):
        self.counts.setdefault("false cells", {"false": 0})
        scope_rows = {i for i in self.rows}
        for page, t in self.parts.items():
            mine = sorted(r for i, (tt, r) in self.rows.items() if tt is t)
            if not mine:
                continue
            m = set(self.map[page])
            last = max(mine) if self.gt.get("scope") else t["raw"]["rows"] - 1
            n = t["normalized"]
            inside = set((n["caption_row"] or {}).get("cells", [])) | {x["cell"] for x in n["note_rows"]}   # measured on their own
            for r in range(min(mine), last + 1):
                for c in t["raw"]["cells"]:
                    if c["row"] != r or c["blank"] or r in n["header_rows"] or c["id"] in inside:
                        continue
                    if r not in mine or c["column"] not in m:
                        self.count("false cells", "false", f"page {page}: {c['id']} {c['text'][:40]!r} answers no expected cell")
        if not scope_rows:
            self.count("false cells", "table not found")

    def value_cell(self, row, column):
        t, c = self.at(row, column)
        return (t, c, self.norm_cell(t, c["id"])) if c else (t, None, None)

    def units_and_values(self):
        where_map = {"header": "the column's header", "caption": "the table's caption"}
        for u in self.gt.get("units", []):
            j = u["column"]
            if j in self.gt["stub_columns"]:
                t = next(iter(self.parts.values()), None)
                col = t["normalized"]["columns"][self.map[self.gt["pages"][0]][j]] if t else None
                ok = bool(col and col.get("unit") and norm(col["unit"]["unit"]) == norm(u["unit"]))
                self.count("units", "right" if ok else "wrong", f"label column {j}: {col.get('unit') if col else None} vs {u['unit']}")
                continue
            for i, row in enumerate(self.gt["rows"]):
                x = row["cells"][j]
                if x is None or not gt_text(x) or not re.search(r"\d", gt_text(x)):
                    continue
                _, c, e = self.value_cell(i, j)
                if not e:
                    self.count("units", "missing", f"row {i} column {j}")
                    continue
                for v in e["values"]:
                    if "number" not in v:
                        continue
                    ok = (norm(v.get("unit", "")) == norm(u["unit"]) and v.get("unit_from") in (where_map[u["from"]], "the cell")) or \
                         (norm(v.get("column_unit", "")) == norm(u["unit"]) and v.get("column_unit_from") == where_map[u["from"]])
                    self.count("units", "right" if ok else "wrong", f"row {i} column {j}: {v.get('number')} {v.get('unit')} ({v.get('unit_from')}) vs {u['unit']} ({u['from']})")
        for want in self.gt.get("values", []):
            _, c, e = self.value_cell(want["row"], want["column"])
            found = [v for v in (e["values"] if e else []) if v.get("number") == want["number"] and (not want["label"] or v.get("label") == want["label"])]
            if not found:
                self.count("units", "missing", f"value {want}")
                continue
            v = found[0]
            ok = v.get("unit") == want["unit"]
            if want.get("bound") == "max.":
                ok = ok and v.get("bound") == "at most"
            self.count("units", "right" if ok else "wrong", f"value {want}: found {v.get('unit')} bound {v.get('bound')}")

    def conditions(self):
        for want in self.gt.get("conditions", []):
            t = self.parts.get(self.gt["pages"][0])
            col = t["normalized"]["columns"][self.map[self.gt["pages"][0]][want["column"]]] if t else {}
            ok = any(norm(c["words"]).endswith(norm(want["words"])) and c["range"] for c in col.get("conditions", []))
            self.count("conditions", "right" if ok else "wrong", f"column {want['column']}: {want['words']!r} vs {col.get('conditions')}")
        for want in self.gt.get("ranges", []):
            if want["row"] not in self.rows:
                self.count("conditions", "missing", f"range row {want['row']}")
                continue
            t, r = self.rows[want["row"]]
            row = next(x for x in t["normalized"]["rows"] if x["row"] == r)
            bounds = {k: want[k] for k in ("lower", "lower_inclusive", "upper", "upper_inclusive") if k in want}
            if not bounds:                       # "Upton 9.0": no range is to be read as certain
                ok = "conditions" not in row and bool(row.get("readings_under_proposed_corrections"))
                self.count("conditions", "right" if ok else "wrong", f"row {want['row']}: no certain range expected; found {row.get('conditions')}")
                continue
            got = row.get("conditions", [{}])[0].get("range", {}) if row.get("conditions") else {}
            if "lower" in bounds and "lower_inclusive" not in bounds:
                bounds["lower_inclusive"] = None   # the words do not say
            ok = all(got.get(k) == v for k, v in bounds.items())
            self.count("conditions", "right" if ok else "wrong", f"row {want['row']} {want['words']!r}: {got} vs {bounds}")

    def footnotes(self):
        for want in self.gt.get("footnotes", []):
            t, c = self.at(want["row"], want["column"])
            notes = [f for f in (t["normalized"]["footnotes"] if t else []) if c and f["cell"] == c["id"] and f["mark"] == want["mark"]]
            ok = bool(notes) and notes[0]["status"] == "linked" and norm(notes[0].get("note", "")).startswith(norm(want["note_begins"])[:40])
            self.count("footnotes", "right" if ok else "wrong", f"row {want['row']} column {want['column']}: {notes[0] if notes else None}")

    def joins_dashes_corrections(self):
        cont = self.gt.get("continuation")
        if cont:
            a, b = self.parts.get(cont["from_page"]), self.parts.get(cont["to_page"])
            links = [x for x in self.result["continuations"] if a and b and x["from"] == a["id"] and x["to"] == b["id"]]
            ok = bool(links) and (links[0]["status"] == "continues") == cont["is_continuation"]
            self.count("continuation", "right" if ok else "wrong", f"{links}")
        for want in self.gt.get("dashes", []):
            _, c, e = self.value_cell(want["row"], want["column"])
            self.count("dashes", "right" if e and e["kind"] == "dash" else "wrong", f"{want}: {e['kind'] if e else None}")
        inside = self.gt.get("inside_the_table")
        if inside:
            t = next(iter(self.parts.values()), None)
            n = t["normalized"] if t else {}
            self.count("caption and note rows inside the table", "right" if n.get("caption_row") and norm(n["caption_row"]["text"]) == norm(inside["caption_row"]) else "wrong", str(n.get("caption_row")))
            self.count("caption and note rows inside the table", "right" if n.get("note_rows") and norm(n["note_rows"][0]["text"]) == norm(inside["note_row"]) else "wrong", str(n.get("note_rows")))
        for want in self.gt.get("corrections", []):
            proposals = [p for t in self.parts.values() for p in t["normalized"].get("corrections", [])]
            if want["row"] is None:
                ok = any(p["printed"] == want["printed"] and p["proposed"] == want["proposed"] for p in proposals)
            else:
                t, c = self.at(want["row"], want["column"])
                ok = bool(c) and want["printed"] in c["text"] and any(p["cell"] == c["id"] and p["printed"] == want["printed"] and p["proposed"] == want["proposed"]
                                                                      and p["status"] == "proposed, not applied" for p in proposals)
            self.count("corrections", "right" if ok else "wrong", f"{want}")
        applied = [c["id"] for t in self.parts.values() for p in t["normalized"].get("corrections", []) for c in t["raw"]["cells"]
                   if c["id"] == p["cell"] and p["printed"] not in c["text"]]
        self.count("corrections never applied", "right" if not applied else "wrong", f"{applied}")
        for want in self.gt.get("uncertain_by_nature", []):
            if want["row"] not in self.rows:
                continue
            t, r = self.rows[want["row"]]
            values = [e for e in t["normalized"]["cells"] if e["row"] == r and e["values"]]
            self.count("held uncertain where the page is ambiguous", "right" if values and all(e["status"] == "uncertain" for e in values) else "wrong", want["why"][:60])


def other_tables(gts, results):
    """Tables found on the expected tables' pages that answer none of them."""
    out = []
    for (sid, pages), result in results.items():
        claimed = {m for g in gts if g["source"] == sid for m in g.get("_parts", [])}
        out += [t["id"] for t in result["tables"] if t["pages"][0] in pages and t["id"] not in claimed]
    return out


@unittest.skipUnless(GROUND_TRUTH.exists() and (ROOT / "builds" / "knowledge" / "document-text").exists(), "the real documents are not on this machine")
class GroundTruth(unittest.TestCase):
    """The seven real tables, measured cell by cell (development pages)."""

    @classmethod
    def setUpClass(cls):
        gts = json.loads(GROUND_TRUTH.read_text(encoding="utf-8"))["tables"]
        by_source = {}
        for g in gts:
            by_source.setdefault(g["source"], set()).update(g["pages"])
        cls.results = {}
        for sid, pages in by_source.items():
            cls.results[(sid, frozenset(pages))] = et.extract_document(sid, pages)
        cls.measures = {}
        for g in gts:
            result = next(r for (sid, _), r in cls.results.items() if sid == g["source"])
            m = Measure(g, result)
            cls.measures[g["id"]] = m.run()
            g["_parts"] = [t["id"] for t in m.parts.values()]
        totals = {}
        for m in cls.measures.values():
            for cat, outcomes in m["counts"].items():
                for o, n in outcomes.items():
                    totals.setdefault(cat, {}).setdefault(o, 0)
                    totals[cat][o] += n
        cls.report = {"what_this_is": "Stage-4 table extraction measured against qa/tests/fixtures/knowledge/table-ground-truth.json (written from page pictures before extraction); development pages, not an independent evaluation.",
                      "totals": totals, "tables": list(cls.measures.values()), "other_tables_on_these_pages": other_tables(gts, cls.results)}
        MEASURE.parent.mkdir(parents=True, exist_ok=True)
        MEASURE.write_text(json.dumps(cls.report, ensure_ascii=False, indent=1), encoding="utf-8")
        print("\nground truth measure (development pages):")
        for cat, outcomes in totals.items():
            print(f"  {cat}: {outcomes}")
        print(f"  other tables on these pages: {cls.report['other_tables_on_these_pages']}")

    def test_every_expected_table_is_found(self):
        for gid, m in self.measures.items():
            self.assertTrue(m["parts"], f"{gid}: no extracted table holds it")
            self.assertEqual(len(m["parts"]), len(json.loads(GROUND_TRUTH.read_text(encoding="utf-8"))["tables"][[x["id"] for x in json.loads(GROUND_TRUTH.read_text(encoding="utf-8"))["tables"]].index(gid)]["pages"]), gid)

    def test_no_proposed_correction_is_ever_applied(self):
        self.assertNotIn("wrong", self.report["totals"]["corrections never applied"])

    def test_delhi_table_7_1_runs_on_to_page_55_and_its_three_footnotes_are_linked(self):
        m = self.measures["delhi-7.1"]["counts"]
        self.assertEqual(m["continuation"], {"right": 1})
        self.assertEqual(m["footnotes"], {"right": 3})

    def test_the_pahal_right_hand_list_is_never_read_as_its_rows_room_items(self):
        m = self.measures["pahal-cost-estimate"]["counts"]["row and column association"]
        notes = [n for n in self.measures["pahal-cost-estimate"]["notes"] if "right-hand list" in n and ": wrong:" in n]
        self.assertEqual(notes, [])
        self.assertGreater(m.get("right", 0), 0)

    def test_dashes_merges_and_blanks_are_kept(self):
        t = self.report["totals"]
        self.assertNotIn("wrong", t.get("dashes", {}))
        self.assertNotIn("wrong", t.get("merges", {}))


@unittest.skipUnless((ROOT / "builds" / "knowledge" / "document-text" / "in-ncert-gen-mason-11.pages.jsonl").exists(), "the NCERT book is not on this machine")
class RealDrawings(unittest.TestCase):
    def test_the_brick_bond_drawings_of_an_ncert_page_are_no_tables(self):
        result = et.extract_document("in-ncert-gen-mason-11", {40})          # six bonds drawn as ruled grids, no words in them
        self.assertEqual(result["tables"], [])
        self.assertEqual(sum(1 for x in result["not_tables"] if "no words in its cells" in x["why"]), 6)


if __name__ == "__main__":
    unittest.main(verbosity=1)
