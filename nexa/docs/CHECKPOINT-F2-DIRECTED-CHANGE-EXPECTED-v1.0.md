# CAPABILITY F.2 — ONE COMPLETE MODIFICATION LOOP — EXPECTED BEHAVIOUR (frozen before implementation)

Date frozen: 2026-09-03. Owner instruction: do not build twenty random
actions - take ONE existing action (the footring height, the domain's only
declared adjustable) and prove the complete loop:

```text
human intent -> precise modification -> visible before/after ->
consequences -> independent verification -> acceptance ->
iterative refinement -> undo/history
```

## Architecture rules (fixed now, before code)

1. **The declared context is a record and is never mutated.** Accepted
   proposals live in an EFFECTIVE context = declared + accepted overrides,
   held separately. `GetContext()` keeps returning the declared record;
   everything that computes (posture, fit, assessments, catalogues, sweep)
   reads the EFFECTIVE context.
2. **The frozen baseline is never written.** Proposal state stays in
   `nexa/workspace/proposals/session-<epoch>/`, versioned v1, v2, ...
   append-only. The overlay is per-session; a fresh session starts from
   the declared record with the files as the historical record.
3. **One loop, not a parallel path.** A directed change flows through the
   SAME machinery as a derived one: understanding -> judgement -> purpose
   -> reasoning -> authority -> bounded task -> executor -> independent
   verification -> human acceptance. Nothing bypasses a stage.
4. **Verification changes meaning for a human-chosen value.** It is no
   longer "does the value equal the derived requirement"; it becomes:
   (a) ADMISSIBLE - inside the declared adjustable range;
   (b) TRUTHFUL - every consequence independently recomputed;
   (c) PROTECTIVE - a previously-satisfied finding that the value would
       break is a refusal (or an explicit HOLD naming the trade), never a
       silent pass.
5. **NEXA never guesses an amount.** "a bit higher" is answered with a
   question offering the derived value - not an invented number.

## The acceptance script (pass conditions)

1. "raise the footring so her feet are supported" -> derived proposal
   0.330 m with a BEFORE/AFTER diff (value, the finding it repairs, and
   what does NOT change - stability, with the reason) -> grant -> verify
   -> accept -> the ring moves in the scene and the occupant re-solves
   (the red lower legs stop being red); proposal-state v1 on disk.
2. "set the footring to 0.31" (a HUMAN value, not the derived one) ->
   understood and echoed with both numbers (current and requested) ->
   the loop runs -> verified ADMISSIBLE + feet still supported -> accept
   -> v2 supersedes v1; the diff is against v1, not against the original.
3. "undo" -> NEXA proposes restoring the previous version's value,
   says which version it restores, runs the same loop -> v3 = v1's value.
   Nothing is deleted; v2 remains on the record.
4. "redo" after an undo -> restores the undone value as v4. After any NEW
   directed change, redo is honestly refused ("there is nothing to redo -
   your last change replaced the undone one").
5. ATTACK: "set the footring to 0.60" -> REFUSED before any dispatch,
   naming the admissible range and the reason; nothing written.
6. VAGUE: "make it a bit higher" -> a question offering the derived value;
   no number invented; nothing dispatched.
7. Throughout: every version is an accountable record; the baseline
   package hash is unchanged; the declared context record is unchanged;
   replay of the session shows the full chain for every version.

## Required tests (exact + unseen wording + attacks)

- unit: value/delta/unit parsing (0.31, 0.31 m, 310 mm, 31 cm, "by 20 mm",
  "20 mm lower"), vague detection, undo/redo detection;
- reasoner: a directed value produces a DIRECTED route with what-if
  consequences; inadmissible -> refused; worsens-protected -> HOLD;
- engine: full directed loop with the mock executor; version sequence
  v1(derived) -> v2(directed) -> undo(v3) -> redo(v4) with values checked;
  redo refused after a new change; attack value refused pre-dispatch;
- the declared context and baseline bytes unchanged after everything;
- live drill: the directed change + undo run in the real application with
  the state trail in the run log.

## What machine tests cannot prove (owner walkthrough)

Smoothness of undo/redo in the hand, and whether the before/after reads
clearly. The owner's live run decides; this file's ledger records it.

## Failure ledger (append-only; a failed run stays failed)

- 2026-09-03 FAILED then fixed: "raise it by 2 cm" resolved its TARGET to
  EV-SEAT-TRAVEL because the verb "raise" is also in that absence handle's
  vocabulary. Assertion: 'raise it by 2 cm' targets the footring
  (NexaDirectedTests.cpp). Fix: the verb is the instruction, never the
  target - directed-verb words are stripped before target matching.
  Retest 86/86 green (f2-run3.log).
- 2026-09-03 FAILED then fixed: "make the footring a bit higher" was not
  recognised as a directed change - the verb table had "make it" but not
  "make <thing> higher". Assertion: a vague amount is flagged, not
  guessed. Fix: "make" and the comparatives higher/taller/shorter added
  to the directed-verb cues. Retest 86/86 green (f2-run3.log).
- 2026-09-03 RECORDED DISCREPANCY (live drill f2-drill1): the script's
  step-2 example number 0.31 conflicts with the domain's contact
  tolerance once the derived 0.330 m is accepted - a ring below where
  her soles hang cannot catch her feet (OccupantPosture.cpp
  FootringSupports, tolerance 0.5 mm), so 0.31 would break the
  now-satisfied AS-FEET-SUPPORT. The frozen RULE 4(c) governs the
  conflict: NEXA answered with an explicit HOLD naming the trade
  ("D8-refused: at 0.310 m, 'AS-FEET-SUPPORT' would become unsatisfied:
  her feet hang unsupported (floor 330 mm away; the footring is 20 mm
  too low)"). That hold IS the specified behaviour; the example number
  was the wrong assumption. The live pass value is 0.35 (admissible AND
  keeps her feet supported); the worsen case is frozen as a unit test
  (d8-worsen) so the protection can never silently regress. The script
  text above is NOT edited - this entry is the record.
- 2026-09-03 drill f2-drill1 stayed failed as run: probe 0.31 HELD, undo
  (to declared 0.200) HELD naming the same trade; no version was written.
  Drill f2-drill2 (with 0.35): v1 0.330 derived -> 0.31 HELD with exact
  reason -> 0.35 accepted v2 -> undo accepted v3=0.330; declared 0.200
  unchanged throughout; before/after lines logged for every version.

- 2026-09-03 OWNER LIVE FAILURE (screenshot), stays failed as run: the
  owner typed "increase the stool height means the black part in color
  that inc. by 1mm". NEXA answered "You are asking for changing the
  colour of anything" and held CAPABILITY_MISSING. Two defects in one
  sentence: (1) the word "color" was only a DESCRIPTOR of which part was
  meant, but the unsupported-cue scan claimed the whole sentence ahead of
  the directed-change route; (2) "stool height" was not in any handle's
  vocabulary, so even a correct reading had no target. Fix: an
  unsupported cue can only claim a sentence when there is NO change verb
  with an explicit amount - a verb plus an amount is a quantity
  instruction, and colour/size words in it are descriptors; and "stool
  height"/"overall height"/"column height" now resolve to EV-SEAT-HEIGHT.
  The honest answer is now that stool height is not adjustable here (only
  the footring is), not that colours cannot be changed. Frozen as three
  assertions: the owner's exact sentence, an unseen wording ("raise the
  stool height by 1 mm"), and a real colour ask still refusing honestly.
  The sentence is now ALSO replayed verbatim by the live drill (step 28)
  and its reply recorded, so a unit test alone can never certify it.
- 2026-09-03 two further defects the replay exposed, both fixed:
  (a) the refusal named only what NEXA could not do, leaving the human
  stuck; it now also names what IS adjustable, read from the catalogue
  ("What I CAN change here: footring height (now 0.330 m, between 0.050
  and 0.580)"). (b) ONE protection was recited FOUR times: constraints
  were carried forward from the previous purpose with Append while also
  being re-extracted from the human's words each turn, doubling the list
  every turn. Fixed with AddUnique on both paths, plus never re-adopting
  the interpreter's own "still in force from earlier" echo as a new
  constraint. Carrying a constraint forward is required; repeating it is
  not. Verified live in f2-drill5: one constraint line, and the F.2 loop
  unaffected (0.31 HELD -> 0.35 accepted v2 -> undo v3 = 0.330, declared
  0.200 unchanged). 86/86 green (f2-run7.log).
  Retest 86/86 green (f2-run6.log). The owner's live re-run decides.

- 2026-09-04 OWNER LIVE FAILURE (screenshot), stays failed as run: the
  owner typed "increase footring by 1m". NEXA replied with a wall of
  prose the owner could not act on - and inside it, three defects:
  (1) it printed the internal id ("You want EV-FOOTRING-HEIGHT moved
  by +1.000 m"), which is bookkeeping, not accountability;
  (2) it acted on the word "increase" and in the same breath said
  "These words meant nothing to me and may matter: increase" - and that
  false question pushed the turn into clarification, so the value NEVER
  REACHED ITS RANGE CHECK; (3) 1.200 m is far outside the ring's
  declared range, and instead of saying so NEXA asked a vague question.
  The owner's instruction: "write like option a this, option b this and
  pick which option you wanted".
  Fixes, all frozen as tests:
  - human words, never an evidence id, in everything NEXA says
    (DirectedTargetName carried from the catalogue handle);
  - the F.2 cue sets and unit words count as ACCOUNTED FOR in the
    unmapped-word scan: a word NEXA acts on is never a word it calls
    meaningless;
  - an out-of-reach value is answered IMMEDIATELY with the arithmetic,
    the declared limits, and an explicit refusal to substitute something
    smaller ("I will not quietly do something smaller instead");
  - LETTERED OPTIONS (BuildChoicesFor/OfferChoices/ResolveChoicePick):
    the derived requirement with its derivation, the reachable ends, and
    always "leave it as it is". Each option carries its own consequence
    from the domain's own what-if, so an option is never a trap - live:
    "B) set the footring height to 0.050 m - the lowest it goes [but
    then: her feet hang unsupported (floor 330 mm away; the footring is
    280 mm too low)]". A pick ("b", "option b", "the second one") is a
    CLOSED answer that rewrites the reading and then runs the ORDINARY
    loop - understanding, the human's judgement, authority, verification,
    acceptance. No stage is skipped and nothing is auto-applied.
  Verified live in f2-drill7 (steps 30-33 replay the owner's sentence
  verbatim and then pick a letter). 88/88 green (f2-run8.log). The
  owner's live re-run decides.

## Machine-side status (owner walkthrough still decides)

- 2026-09-03: unit+integration 86/86 green (f2-run5.log); render check
  PASSED; live drill f2-drill2 shows the full chain in
  stool/logs/nexa-run-1788418313.log and the session history at
  nexa/workspace/history/nexa-session-1788418313.jsonl. REMAINS OPEN for
  the owner's walkthrough - smoothness of undo/redo in the hand and the
  readability of the before/after are the owner's call, not a test's.
