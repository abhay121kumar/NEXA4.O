# CHECKPOINT F.2 - RECORD: the directed change, complete loop (v1.0)

Status: machine-side complete, 2026-09-03. **REMAINS OPEN** - the owner's
live walkthrough decides, per the standing rule that green tests never
close a checkpoint. Expected behaviour was frozen BEFORE implementation in
`CHECKPOINT-F2-DIRECTED-CHANGE-EXPECTED-v1.0.md`; its ledger carries every
failure and discrepancy, none deleted.

## What was proven, on one existing action (the footring height)

human intent -> precise modification -> visible before/after ->
consequences -> independent verification -> acceptance -> iterative
refinement -> undo/history

## Architecture (the parts that outlive the stool)

1. **Effective-context overlay** (`NexaOccupantSubsystem`): the declared
   `FWorkContext` is a record and is NEVER mutated. Accepted proposal
   values live in an overlay; `GetEffectiveContext()` = declared +
   overrides, rebuilt on every change, and ALL computation (posture, fit,
   assessments, catalogue, sweep, the scene ring, the red legs) reads the
   effective context. Clearing the overlay restores the declared world.
   Per-session only; the versioned proposal-state files are the history.
2. **One loop, no bypass**: a human-directed value travels the SAME chain
   as a derived one - understanding (with the unit assumption said aloud)
   -> judgement -> purpose (carries target/value/note) -> reasoning ->
   authority -> bounded task -> executor -> independent verification ->
   human acceptance.
3. **Rule D8** (`NexaReasoner`): an admissible directed value is CHOSEN
   (authority still required) and wins over derived alternatives; an
   inadmissible one, or one that would break a previously-satisfied
   finding, is an exact HOLD naming the range or the finding - decided
   BEFORE any authority request, so nothing is ever dispatched.
4. **Verification changes meaning** (`FVerifier::VerifyDirected`):
   FIDELITY (the executor copied the instruction exactly - the
   instruction is not the executor's to change), ADMISSIBLE (declared
   range), TRUTHFUL (before/after recomputed over EVERY assessment -
   improved, worsened and unchanged all named), PROTECTIVE (a worsened
   previously-satisfied finding is a rejection). The independent derived
   requirement is reported FOR REFERENCE, never as a veto.
5. **Undo/redo are loop runs**: each creates a NEW version through the
   full chain; nothing is deleted; with only one accepted version, undo
   offers the declared value; redo is honestly refused after any new
   change ("your last change replaced the undone one"). Versions live in
   `Engine.AcceptedVersions()` and as `proposal-state-vN.json` files.

## Machine evidence

- Tests: 86/86 green (`Saved/NexaTests/logs/f2-run5.log`), including
  `NexaDirectedTests.cpp`: parsing (0.31 / 310 mm / 31 cm / deltas /
  vague / undo / redo / non-adjustable), D8 admissible-chosen /
  out-of-range-held / worsens-protected-held, the full engine iteration
  v1->v2->undo->redo with four state files retained and declared+baseline
  bytes checked, and the overlay-never-mutates test.
- Render check: PASSED (render_check_v11).
- Live drill (`stool/logs/nexa-run-1788418313.log`, session history
  `nexa/workspace/history/nexa-session-1788418313.jsonl`):
  derived 0.330 accepted (v1) -> "set the footring to 0.31" HELD with
  "D8-refused: at 0.310 m, 'AS-FEET-SUPPORT' would become unsatisfied:
  her feet hang unsupported (floor 330 mm away; the footring is 20 mm
  too low)" -> "set the footring to 0.35" verified with before/after
  lines and accepted (v2, ring at 0.350 in the scene) -> "undo" restores
  0.330 as v3. DECLARED footring 0.200 unchanged throughout.

## Real defects found by running it (all on the F.2 ledger)

1. Verb-as-target: "raise it by 2 cm" resolved to the seat-travel absence
   because "raise" was in its vocabulary. Fix: directed verbs are
   stripped before target matching - the verb is the instruction.
2. "make the footring a bit higher" missed the verb table ("make it" was
   there, "make <thing> higher" was not). Fix: "make" + comparatives.
3. The frozen script's 0.31 example collided with the domain's
   foot-contact tolerance (a ring below the hanging soles cannot catch
   them). Frozen rule 4(c) governed: an explicit HOLD naming the trade,
   which is now ALSO a frozen unit test (d8-worsen) and a live drill
   probe. The script text stands unedited; the ledger records it.

## What the owner's walkthrough decides (still open)

Smoothness of undo/redo in the hand; whether the before/after card reads
clearly; whether the 0.31 hold's wording is a help or an obstacle. The one
command: `& "D:\personal project\NEXA-4\stool\nexa-stool.cmd"`.

## Addendum 2026-09-04: lettered options (owner instruction)

The owner's live run produced a reply he could not act on ("increase
footring by 1m" -> a paragraph of prose). His instruction: "write like
option a this, option b this and pick which option you wanted".

NEXA now answers an instruction it cannot carry out as given with a short
block of concrete, pickable options:

```text
That would put the footring height at 1.330 m. It only goes between
0.050 and 0.580 m, so I cannot do that - and I will not quietly do
something smaller instead.
Here is what I can actually do. Pick one by typing its letter:
   A)  set the footring height to 0.580 m - the highest it goes
   B)  set the footring height to 0.050 m - the lowest it goes
        [but then: her feet hang unsupported (floor 330 mm away; the
        footring is 280 mm too low)]
   C)  leave the footring height at 0.330 m
Type the letter, or give me a different number instead.
```

Rules this follows, and why each one is there:

1. **No option is invented.** Each is a real value: the derived
   requirement with its own derivation named, the ends of the declared
   adjustable range, or the value the quantity already holds.
2. **Every option carries its own consequence**, recomputed through the
   domain's own what-if before the human picks. An option offered without
   its cost is a trap, and leading someone into a foreseeable hold is a
   failure even when the hold itself is correct.
3. **"Leave it as it is" is always offered**, and picking it runs no loop,
   asks no authority and writes nothing.
4. **A pick is a closed answer, not a new guess.** NEXA offered exactly
   those values, so the letter resolves to one of them - then the
   ORDINARY loop runs: understanding, the human's judgement, authority,
   verification, acceptance. A pick skips no stage and applies nothing
   automatically.
5. **The offer lapses if the human says something else.** Anything that is
   not a pick is read normally; NEXA never traps the conversation inside
   its own question.

Two defects fixed in the same reply: NEXA printed the internal evidence id
to the human, and it called a word meaningless ("increase") while acting
on it - the latter had swallowed the whole turn, so the out-of-range value
never reached its range check.

88/88 tests green (f2-run8.log); live drill f2-drill7 replays the owner's
sentence verbatim and then picks a letter. Still REMAINS OPEN for the
owner's walkthrough.
