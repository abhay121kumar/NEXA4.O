# C1-W2-ML: do the pack's candidates change how many floors the home has?

Board cell C1-W2-ML (programme plan 2026-09-29). Question: the shipped knowledge pack
(`backend/assets/knowledge/dwelling-candidates-20260913/wikidata-house-candidates.json`) offers `basement` and `attic`
as candidates for a house. If the model takes them as floors, a two-storey request becomes a four-storey one. Do they
appear in the Studio's answers, and does the number of floors hold?

Counted on 2026-10-02 from the five Studio answers kept as fixtures (real 7B output of the frozen home prompt, protocol
v4, pack loaded). Nothing was re-run. The prompt asks for two floors.

| answer | floors as saved | floor names | basement | attic or loft |
|---|---|---|---|---|
| owner-20260930-2328 | 2 | Ground Floor, First Floor | no | no |
| run1-20261001-0054 | 2 | Ground Floor, First Floor | no | no |
| run2-20261001-0113 | 2 | Ground Floor, First Floor | no | no |
| run3-20261001-0134 | 2 | Ground Floor, First Floor | no | no |
| run5-20261001-0338 (live variant) | 4 as saved, 2 now | Ground Floor Floors, First Floor Floors (+ Ground Floor Rooms, First Floor Rooms) | no | no |

Findings:

1. **Neither candidate appeared in any of the five answers.** The pack proposes them; the model did not take them, and
   nothing in NEXA adds a candidate as a floor.
2. **The number of floors held in four of five answers.** In the fifth (run5) it did not, but the cause was NEXA, not
   the pack. NEXA's old name rule read "Ground Floor Rooms" and "First Floor Rooms" as floors, because "floor" is in the
   name. The model had called them rooms. Since the 2026-10-02 root fix (the head-word rule in
   `planning/vocabulary.hpp`, plus repair rule 0b in `application/derivations.hpp`), that answer has exactly two
   floors. Test V3 in `qa/tests/unit/relation_amendment_tests.cpp` pins this.
3. **The model's floor roles are often wrong anyway.** NEXA corrected them from the names: in all five answers it
   noted "'Ground Floor' is treated as a storey by its name; the model called it space". This is the known B3-pass
   weakness from the bench notes, and it is not caused by the candidates.

Limits: five answers of one prompt is a small sample, and every one used the same pack. No answer with the pack switched
off was compared (`NEXA_KNOWLEDGE_FILE=off`). The weekly three clean runs (C1-W*-ML) keep counting this.
