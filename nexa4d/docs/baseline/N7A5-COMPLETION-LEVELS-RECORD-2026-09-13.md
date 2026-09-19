# N7A.5 — Completion levels

Date 2026-09-13, night. Ordered by the owner's N7A programme: replace `GEOMETRY_BUILT` with completion levels.

## 1. What was wrong

`Generation` had two values: `CONCEPT_ONLY` and `GEOMETRY_BUILT`. So the moment a construction gate passed and any
geometry was raised, the system said **built** — and "built" read the same for a coarse box of roughly the right size
as it would for an engineered object. There was no way to say *how far this actually got*, which is exactly the claim
the owner has twice had to correct.

## 2. The ladder

`Generation` in `libs/knowledge/.../validator.hpp` is now seven levels, each implying the ones below it:

| Level | What it means | Can a NEXA run award it? |
|---|---|---|
| `SEMANTIC_OUTLINE` | a subject, its systems and its parts are named | yes |
| `CONCEPT_COMPLETE` | what was understood is complete for the chosen capability's scope: its gate passed | yes |
| `GEOMETRY_GENERATED` | geometry was raised from that understanding | yes |
| `CONSTRAINTS_SATISFIED` | the constraints the capability declared are all satisfied, none traded away | yes |
| `PHYSICALLY_SIMULATED` | it was simulated and behaved | no — nothing in a run simulates it |
| `REFERENCE_VALIDATED` | it was checked against an independent reference | **never** |
| `ENGINEERING_VERIFIED` | an engineering method verified it | no — NEXA has no such method |

`kHighestAtRuntime` is `CONSTRAINTS_SATISFIED`, and `notAtRuntime()` gives the reason for each level above it, in
ordinary words, so the distance is visible in the code rather than implied by its absence.

**`REFERENCE_VALIDATED` can never be awarded by a run at all.** A reference check is a finding of *evaluation*, and the
evaluation separation rule forbids evaluation truth from touching run time. Only a separate evaluation may record it.
Building that into the enum means a future change cannot quietly make a run grade its own homework.

## 3. What the wording says now

The status line no longer says "is built". It names the level reached and, in the same sentence, what has **not** been
established:

> Your two-storey family home reached GEOMETRY_GENERATED: the construction gate for a storeyed dwelling envelope
> passed and geometry was raised. It is not simulated, not checked against a reference and not engineering-verified.

## 4. Compatibility

`generationFrom()` reads the old names: a document written before today with `CONCEPT_ONLY` loads as
`SEMANTIC_OUTLINE`, and `GEOMETRY_BUILT` loads as `GEOMETRY_GENERATED`. Every understanding saved before this change
still loads.

The frozen outcome evaluator (`tools/validation/evaluate-outcome.py`) **does not read `generation_status` at all** —
checked before changing anything — so this touches no evaluator and no frozen expectation. Two of NEXA's own test
files asserted the old names and were updated to the new ones; that is a rename, and it is recorded here rather than
made quietly.

## 5. A test I changed after it went red, and why that is not fitting the evaluator

`G1_the_status_line_says_built_only_now` failed on the first run. It asserted the line began *"Your small two-storey
family home is built"* — the exact phrase this checkpoint exists to delete. I changed it, and the change is recorded
here rather than made quietly, because changing a test after seeing it fail is the thing this programme forbids.

Why it is legitimate: the test's **purpose** was that the strong wording appears only when the gate passes, and that
purpose is intact and now stricter. The replacement,
`G1_the_status_line_names_the_level_reached_and_never_says_more_than_that`, runs in the same place on the same passing
graph and asserts more than the old one did: the line names the level, states all three things that were **not**
established, and **must not contain the phrase "is built" at all**. A future change that reinstated the overclaim
would fail this test, where the old test would have passed it.

This is NEXA's own test, not the frozen evaluator. No evaluator, frozen prompt or reference expectation was touched.

## 6. What is not claimed

`CONSTRAINTS_SATISFIED` is settled by a capability's own constraint report. The storey solver (N6) produces one, but
wiring it to award the level is not done here, so today a successful run reports at most `GEOMETRY_GENERATED`. That is
the honest state: the level exists, the rung above the ladder's current top is visible, and nothing awards itself
anything it has not done.
