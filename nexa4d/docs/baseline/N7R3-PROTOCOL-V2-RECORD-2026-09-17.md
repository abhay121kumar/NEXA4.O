# N7R.3 — Remove evaluation leakage: model-instruction protocol v2

Date 2026-09-17, 22:24 to 22:34. Evidence: `builds/bench/n7r3-20260917/` (21 files, SHA256SUMS).

## 1. What leaked

A mechanical scan (`tools/validation/scan-prompt-leakage.py`) reads the frozen home expectations from the frozen prompt
file, extracts every string the model can be shown from the product's source, and looks for three things: a frozen
expected part word, an answer phrase (two expected parts joined by a relation word), and a prescribed relation (the
instruction telling the model which stored relation to give). Under protocol v1 it found **18 blocking** items:

| Where | What |
|---|---|
| pass B2 instruction | *"what opens through what (a door through a wall), what connects what (a staircase connects two floors)"* — two answer phrases, verbatim from the frozen expectations |
| pass B3 instruction and its schema | role examples *"structural_element (wall, slab, beam, foundation) … opening (a door or window), circulation (a staircase) … coarse (a building), fitted (… a door)"* — eleven expectation words |
| relationship repair prompt | *"an opening must pass through something: use opens_through"* — a prescribed relation |

The scan report before the change is `leakage-scan-protocol-v1-before.json`. The v1 instruction texts themselves are
frozen, hashed one by one, in `builds/bench/n7r0-20260917/04-pass-instructions.json` and again in this folder. **No v1
evidence was altered or overwritten.** The pre-change schema files are in `schemas-before/`.

## 2. Protocol v2

Every predicate and role is now **defined by what it means**, and every example comes from a category the frozen
evaluation does not cover (a vehicle, a ship):

- B2: *"what opens through what (an aperture first, then the part it is cut into), what connects what (a part that
  joins two others is stated once per thing it reaches)"*, with the direction rule spelled out for carriers.
- B3: *"structural_element (a part that carries load or encloses, such as a chassis rail or a hull plate) … level (one
  of the stacked heights of a thing, such as a deck of a ship) … opening (an aperture cut into another part, such as a
  hatch or a porthole), circulation (a part people use to move between levels, such as a ladder or a gangway)"*.
- Repair: *"A part with the role opening is an aperture in some other part: say which part it is cut into, or leave it
  out if you cannot tell."* No stored relation name is prescribed.
- The bounded relation-completion instructions of N7R.2 were written to this rule from the start.

`kModelProtocolVersion = "v2"` in `contracts.hpp`. Every understanding now records `protocol_version`, and a document
saved before today loads as *"v1 (saved before the protocol was versioned)"*.

**Scores under v1 and v2 are not directly comparable.** The N7 runs (8/14 ×3) and the N7A diagnostic (10/14) were
answers to instructions that contained the expected answers; a v2 run answers a different question. The first v2
benchmark is the new baseline, and no v1 number may be quoted against it as an improvement or a regression.

## 3. Exit gate

*A mechanical scan shows no frozen home expectation or equivalent answer phrase in model instructions.* The scan is
registered as suite `unit_prompt_leakage` and runs with every build.

| | before | after |
|---|---|---|
| Blocking findings | 18 | **0** |
| Expectation words checked | 13 | 13 |
| Files scanned | 4 | 4 |

One thing the scan caught that a person would not have: my own explanatory comment in `contracts.hpp` quoted the v1
phrases, and the scanner treats quoted text in a comment as text. The comment now paraphrases. The verbatim v1 phrases
live only in the frozen evidence, which is where they belong.

## 4. What else had to change, and what did not

- The embedded B3 schema's `description` fields changed, so `schemas/intent/physical-dimensions.v2.json` was
  regenerated from the embedded text; the other five schema files came out identical. `K10` holds the two in step.
  The schema `$id` values are unchanged: the structure of every answer is the same, only the wording the model reads.
- The frozen prompt file, both evaluators and the model are untouched.
- The evaluator has never been shown to the model and is not now.

| | |
|---|---|
| Enabled suites | 38 of 38 (39 registered, `models_smoke` disabled) |
| Dependency contract | 120 files, 0 violations |
