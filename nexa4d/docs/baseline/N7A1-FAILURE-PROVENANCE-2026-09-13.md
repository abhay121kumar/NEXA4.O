> **CORRECTION, 2026-09-18, by the owner's challenge. THE CENTRAL CLAIM OF THIS RECORD IS WRONG.**
>
> This record said pass A2's rule *"A system is never a part"* blocked the wall, so walls, roof and floors "could never
> become parts". **The saved answers refute that.** In all three runs the model's A2 answer begins:
>
> ```json
> {"parts": [{"name": "Foundation", "system": "foundation"}, {"name": "Floor Joists", "system": "structural_frame"},
>            {"name": "Siding", "system": "walls"}, ...]}
> ```
>
> It named **Foundation as a part, under the system called Foundation**. The rule stopped nothing; the model did not
> follow it. Under `walls` it chose **Siding** freely. That was a choice, not a block.
>
> **What was actually true.** The 7B, with nothing in front of it, lists the materials a builder orders (siding, joists,
> trusses, sheathing, shingles, flooring) instead of the parts a person names (wall, door, window, stairs). It never
> proposed a wall, so **NEXA lost nothing - there was nothing to lose.** The fix that worked was showing it candidates,
> which is why the run of 22:02 produced all eight essential parts.
>
> **What survives.** Naming "Walls" as a system is a real if weaker signal that a house has walls, and the
> representation repair that records such a system as an unmaterialised thing is still worth having. But it is a
> smaller finding than this record claimed, and on the 22:02 run it **did not fire at all**: every system there came out
> `materialized`, and the wall arrived through the candidate list instead.
>
> The rule itself is correct and stays. A model that lists "Structural system" as a part does produce rubbish, and the
> frozen evaluator checks for exactly that. Writing a question the model answers well is NEXA's job, not the rule's fault.

# N7A.1 — Failure provenance: why each required fact of the frozen home is missing

Date 2026-09-13. Ordered by the owner's review of the N7 failure. For every fact the frozen home acceptance requires,
this names the source that was absent or the processing stage that never ran. **No row is allowed to say only "the
model did not know."** Produced by `tools/validation/failure-provenance.py` (v1-2026-09-13) from the saved runs; it
exits non-zero if any failing fact lacks a named stage. It exits 0 on all five runs below.

Inputs, unchanged: the three N7 acceptance runs (7B, 17:40 to 18:07), the N2 integration run (3B, 14:45) and the
owner's live run (3B, 09:14). No model was run for this report.

## 1. The headline finding, which changes the diagnosis

The saved runs differ in their system and part decompositions. This comparison does not isolate a single cause.
Correction on 2026-09-19: the table describes observed answers, not which answers the contract made possible.

| Run | Systems the model named (pass A1) | Parts it could then name (pass A2) |
|---|---|---|
| 7B ×3 (identical) | Foundation, Structural Frame, Roof, **Walls**, Floors | siding, joists, sheathing, shingles, flooring, studs, purlins, rafters |
| 3B ×2 | structural, plumbing, electrical | **walls, roof, windows, doors**, pipes, wiring, fixtures |

The 7B named building elements as systems; the 3B named functional systems. This does not prove a slotting block:
the 7B also named the part `Foundation`, surviving as `foundation_2` under the `foundation` system. That is a
counterexample to the original claim that system names could never become parts. System-only names are useful
evidence of an incomplete representation, not proof of why the model omitted a part.

Consequence for the diagnosis: **walls, door, window and the hosting relation are within reach of the models NEXA
already has** - the 3B supplied all four in one run. Their absence on the 7B does not establish either a model
knowledge limit or a deterministic contract block. Three facts were missed in every run in this historical sample.

| Required fact | 7B run 1 | 7B run 2 | 7B run 3 | 3B N2 | 3B live |
|---|---|---|---|---|---|
| exterior walls | MISSING (named as a system) | MISSING (system) | MISSING (system) | supplied | supplied |
| entrance door | MISSING | MISSING | MISSING | supplied | MISSING |
| windows | MISSING | MISSING | MISSING | supplied | MISSING |
| vertical circulation (staircase) | MISSING | MISSING | MISSING | MISSING | MISSING |
| opening hosted by a wall | MISSING | MISSING | MISSING | supplied | MISSING |
| staircase connects the storeys | MISSING | MISSING | MISSING | MISSING | MISSING |
| upper floor's load reaches the foundation | MISSING | MISSING | MISSING | MISSING | MISSING |

## 2. The matrix (identical on all three 7B acceptance runs)

Stage vocabulary, fixed in the tool:

| | Stage | What is absent |
|---|---|---|
| S1 | retrieval | no knowledge store is configured for the product, so no external candidate can be offered |
| S2 | system-only signal | named as a system but not a part; causal explanation remains unestablished |
| S3 | completeness | no stage compares the answer with what knowledge says a thing of this kind must have |
| S4 | completion request | no stage asks the model a bounded question for a requirement found missing |
| S5 | structural validation | no graph-level check requires hosting, circulation between storeys or a load path |
| S6 | latency architecture | six sequential model passes run before anything is shown |

| Required fact | Type | Why required | Model | Retrieval | Provider | Validator detected absence | Repair attempted | Gate detected | Missing source / stage |
|---|---|---|---|---|---|---|---|---|---|
| a dwelling has exterior walls | part / completeness | `essential_parts_present`; gate "exterior walls" | no - named as the SYSTEM `walls` | no - no store configured | yes, as generated wall runs belonging to the storeys (pieces, not an understood part) | no - the sentence does not name it (so no `REQUESTED_PART_MISSING`) and no source exists (so no `EXTERNAL_PART_MISSING`) | no - repair acts only on diagnostics, and none was raised | yes, **after the defect found here was fixed** (§2b) | **S2, S1, S3, S4** |
| a dwelling normally has an entrance door | part / function | `essential_parts_present`; gate "door" | no | no | yes, as an assumed door (`provider_assumption`, `assumed-openings`) - never an understood part | no - same two reasons | no | yes | **S1, S3, S4** |
| a habitable dwelling normally has windows | part / function | `essential_parts_present`; gate "windows" | no | no | yes, as assumed windows | no - same two reasons | no | yes | **S1, S3, S4** |
| a multi-storey dwelling needs vertical circulation | part / function | `essential_parts_present`, `connects_staircase_ground_first`; gate "staircase joining the storeys" | no | no | no - the envelope adds no stair | no - same two reasons | no | yes | **S1, S3, S4** |
| a door or window is hosted by a wall | spatial / functional relation | `relation_door_opens_through_wall`, `relation_window_opens_through_wall`; gate "every opening hosted by a wall" | no | no | it hosts its own assumed openings; it cannot host one the understanding never named | no - `OPENING_WITHOUT_HOST` fires only when an opening part exists, and none does | no | yes | **S1, S3, S4, S5** |
| a staircase connects two storeys | circulation relation | `connects_staircase_ground_first` | no | no | no | **no check of any kind exists for this** | no | yes | **S1, S3, S4, S5** |
| an upper floor's load reaches the foundation | structural relation | `load_path_first_reaches_foundation`; gate "support path" | no - the chain stops at the joists | no | no | **no check of any kind exists at understanding time**; only the N7 gate, after planning | no | yes | **S1, S3, S4, S5** |

Read the last column as: retrieval could have offered it (S1), a completeness stage should have noticed it was absent
(S3), a bounded question should have asked for it (S4), a structural check should have required it (S5), and in the
walls' case the answer supplied a system-only signal (S2). Stage labels are investigation leads, not causal proof.

## 2b. A defect in NEXA's own gate, found by this report and fixed

Writing the matrix exposed an overstatement in the N7 construction gate: it counted a structural **member** as the
walls. In all three 7B runs `floor_joists supports first_floor`, and the gate's wall test accepted anything that
carries a storey, so it reported "exterior walls: present" when no wall part existed. The storey planner has excluded
members (joist, beam, truss, rafter, stud, purlin, column, post) from wall candidates since N1; the gate did not agree
with it.

Fixed under the anti-loop rule: the failure was frozen as a test first (`G7_a_structural_member_that_carries_a_storey_is_not_the_walls`,
plus `G7_a_real_wall_that_carries_a_storey_still_counts` so the fix cannot hide a real wall), then the gate was given
the planner's member rule. All 33 native suites pass. Re-gating the three saved runs with no model run:

| Run | Gate present, before | Gate present, after |
|---|---|---|
| 1, 2, 3 (identical) | foundation, 2 storeys, **exterior walls**, roof | foundation, 2 storeys, roof |

The verdict does not change - the gate was NOT PASSED before and after - but the report is now truthful, and "missing:
exterior walls" is stated where it was silently claimed present. This is the kind of defect the matrix exists to find:
a completeness judgement that flattered itself.

## 3. What the repair loop did, and why it is not the gap

The repair loop ran in every run and worked: "Asking again for parts: 2 problems" each time, because the sentence
names *ground floor* and *first floor* and the first answer omitted them (`REQUESTED_PART_MISSING`). Both were added
and both appear in the final graph. Repair acts on diagnostics; no diagnostic was raised for wall, door, window,
staircase, hosting or load path, so nothing was asked. The loop is not broken; **nothing told it these were required.**

## 4. Latency: a separate cause, not a knowledge failure

| Run | Outline | Total | Passes |
|---|---|---|---|
| 7B run 1 | 75 s | 450 s | six sequential |
| 7B run 2 | 90 s | 547 s | six sequential |
| 7B run 3 | 73 s | 457 s | six sequential |
| 3B (both) | 42 to 47 s | 274 to 366 s | six sequential |

`outline_within_target` fails against the 30 s target on every run of both models. Stage **S6**: nothing is retrieved
or shown before the six model passes. This is N7A.6 / N10 work and no amount of knowledge changes it.

## 5. Exit gate of N7A.1

| Requirement | Result |
|---|---|
| Every N7 failure has one identified missing source or processing stage | met: the tool exits 0 on all five runs; every failing row carries stages |
| No failure is merely labelled "the model did not know" | met: the tool fails the report if a row has no stage; and the 3B comparison shows four of the seven facts are within model reach today |

## 6. What this changes for N7A

1. **S3 and S4 identify missing completion mechanisms.** They do not establish that implementing one stage solves
   every failure. Grounding, relation semantics, representation and construction must each be verified independently.
2. **S2 is an observation, not a proven causal defect.** A physical element named only as a system can trigger a
   qualified completion request. Do not materialise every system automatically or call the original prohibition the
   cause: the Foundation counterexample disproves that claim.
3. **S5 is cheap and independent of any source**: hosting, circulation between storeys and a support path are checks
   on the graph NEXA already has. They would have turned three silent absences into named findings in every run.
4. **S1 needs qualified sources** - N7A.2, not a guess.
5. **S6 is separate** and must not be conflated with correctness.

## 7. Evidence

`builds/bench/n7a-20260913/`: `provenance-run1..3.json` and `.txt`, `provenance-3b-n2.json`,
`provenance-3b-live.json`, the two rebuilt comparison worlds with their selections, and `SHA256SUMS.txt`. The tool is
`tools/validation/failure-provenance.py`. The three 7B runs and their 42 raw transcripts remain in
`builds/bench/n7-20260913/`.
