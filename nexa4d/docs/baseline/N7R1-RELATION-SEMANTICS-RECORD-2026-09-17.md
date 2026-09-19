# N7R.1 — Relation semantics

Date 2026-09-17, 21:41 to 21:56. Evidence: `builds/bench/n7r1-20260917/` (16 files, SHA256SUMS).

## 1. What was wrong, from the saved answers

Four 7B runs of the frozen home said, verbatim, `doors intersects walls_2`, `entrance attached_to walls_2`,
`structural_frame_2 supports floors_2`. The product held sixteen relation names as unrelated strings. Direction was
walked by hand in three places. A derivation rule silently rewrote `attached_to` into `opens_through` when an opening
touched a structural element, which is the one thing the owner's N7R.2 rule forbids. Meaning leaked through wording.

## 2. What was built

`libs/knowledge/include/nexa/knowledge/relations.hpp`, in the knowledge module because neither knowledge nor planning
may include the other and the graph types live in knowledge.

| Requirement | How it is met |
|---|---|
| Direction documented once | `relationSpecs()`: one row per stored predicate with `subject_role -> object_role`. `supports(supporter, supported)`, `opens_through(opening, host)`, `above(upper, lower)`, `connects(connector, endpoint)`, `attached_to(part, host)` symmetric |
| Model wording cannot change graph meaning | `relationAliases()` maps 60 words to a stored predicate and a swap flag: `supported_by(A,B)` becomes `supports(B,A)`, `hosts(A,B)` becomes `opens_through(B,A)`. The B2 schema's `type` enum and the repair enum are now **generated from the one table**; the duplicated `kRelationTypes` list is gone |
| No evaluator-specific names in product code | the stored names predate the evaluator (schema v2, checkpoint N2); a control test scans every meaning string for `relation_`, `criterion`, `evaluator` |
| Existing valid relations remain unchanged | the diagnostic's 27 relations pass through `normalizeRelations()` byte-identical and in order; normalising twice is a no-op |
| Contradictory inverse pairs are rejected | a one-way predicate stated both ways between the same two parts removes **both** and names them; `above(A,B)` with `below(A,B)` is caught through the canonical orientation; `below(B,A)` after `above(A,B)` is the same edge twice and collapses to one |
| Tests use saved real responses | `tests/fixtures/relations/`: the diagnostic's raw B2 response and request, the three N7 baseline raw B2 responses, the diagnostic understanding, the 3B understanding, all copied unaltered |

The silent conversion in `derivations.hpp` is **removed**. `front_door attached_to walls` now stays exactly as the model
said it. The unsettled hosting is raised as an **open question** (`openRelationQuestions`): the opening, and as its only
allowed hosts the parts it actually touches. That question is what N7R.2 asks the model. Nothing guesses.

## 3. The exit gate, measured

*The existing response's foundation/frame/floor chain is interpreted consistently, without inventing structural
members.* `supportChain()` walks `supports(supporter -> supported)` from a part down to whatever nothing carries:

| From | Chain, on the diagnostic answer | Ends because |
|---|---|---|
| `floors_2` | floors_2 → structural_frame_2 → foundation_2 | nothing is said to carry the foundation |
| `first_floor` | first_floor | **nothing is said to carry the first floor** |
| `first_floor`, baseline run 1 | first_floor → floor_joists | nothing is said to carry the joists |

Every id in every chain is a part the model named. No member is invented; the gap is reported as a frontier.
`openRelationQuestions` turns that gap into a bounded question: source `first_floor`, destination `foundation_2`,
allowed intermediates `floors_2, structural_frame_2, walls_2, ...`, never the source and never the destination. **Met.**

| | |
|---|---|
| Relation suite | 22 checks, 3 detection controls, all green |
| Application suite | 57 checks, 8 controls, all green |
| Enabled suites | 36 of 36 (37 registered, `models_smoke` disabled) |
| Dependency contract | 119 files, 0 violations |
| Gate on the diagnostic answer, before and after | identical: one unmet requirement, the openings' hosting |

## 4. Two of my own assertions were wrong, and one defect of mine was caught

- `R3` asserted three aliased words where the code correctly reported four: `mounted_on -> attached_to` is a word change
  even though the edge is symmetric. The assertion was corrected; the behaviour was right.
- `A16` asserted two relations where the answer has three (the model's two plus the derived storey order).
- **A real defect:** with no `supports` edge at all, my load-path logic picked an arbitrary "bottom" and asked the model
  about it. `R9b` now pins that an answer that states no chain raises no load-path question.

`A16` was rewritten because its old form asserted the silent conversion this checkpoint removes. It is recorded here
and it is stricter than before: attachment stays as stated, no `opens_through` appears, the storey order is still
derived, and exactly one bounded question is raised, to `walls` alone.
