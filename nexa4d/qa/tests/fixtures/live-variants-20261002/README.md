# Live answers of 2026-10-02 (frozen)

Real 7B answers of the frozen home prompt ("Create a small two-storey family home with a ground floor and a first
floor."), protocol v4 and the shipped knowledge pack, as the Studio saved them. Hashes are in `SHA256SUMS`. Never edit
these files: `.gitattributes` keeps their bytes (`-text`).

| file | from | what it shows |
|---|---|---|
| `live1-20261002-0407.json` | acceptance run 1 (`docs/results/cycle-1/week-5/acceptance-20261002-035314/run1/understanding-0.json`, the model's own answer before any sentence) | a support circle (the Roof holds up the Structural Frame, which holds up the Walls, which hold up the Roof); the Windows and Doors given the role equipment. With the code of that run, the planner refused it (SUPPORT_CYCLE), and none of the three corrections could make it buildable. |
| `live2-20261002-0525.json` | acceptance round 2, run 1 (`docs/results/cycle-1/week-5/acceptance-20261002-051012/run1/understanding-0.json`) | the model gave its "Floors" (the floor structure) the role level beside the Ground Floor and the First Floor, so a two-storey request had three floors and the staircase joined nothing. The understanding was saved as degraded although nothing was removed (`removed_information` empty), which refused it for good with the untrue reason "required information was removed". |

Used by `qa/tests/unit/relation_amendment_tests.cpp`:
- L0 to L4 (live1): NEXA must break the circle by knowledge, read the Windows and Doors as openings in the only wall,
  and build the home without a sentence and after each correction.
- L5 to L7 (live2): NEXA must read "Floors" as the floor structure, must not treat an answer that lost nothing as
  degraded, and must build the home without a sentence and after each correction.
