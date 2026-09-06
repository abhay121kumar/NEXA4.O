# CAPABILITY F.1 — "EXPLAIN THE THING I AM POINTING AT" — RECORD v1.0

Date: 2026-09-02. Owner decision: build this capability second (after the
footring proposal), because it is read-only, carries no risk, and makes the
3D view answerable. Status: **machine-side complete, OWNER REVIEW OPEN.**

## 1. Why this, and what it attacks

Wall 2 (NEXA knew only 13 numbers) and wall 3 (NEXA could perform exactly
one action). This capability is READ-ONLY: no purpose, no authority, no
executor, no writes. It cannot endanger anything that already works, and it
builds the semantic-identity layer the spatial pen (checkpoint D) needs.

## 2. What was built

| Layer | File | Role |
|---|---|---|
| Universal interface | `Nexa/Core/NexaSubjectCatalog.h/.cpp` | a SUBJECT = id, name, terms, what-it-is, CATEGORY, parent, related evidence ids, provenance, clickable-or-not. No domain word appears in it. |
| Category honesty | same | `VERIFIED / DECLARED / COMPUTED / PRESENTATION / MODELLED_PERSON`, each with the plain sentence a human reads |
| Stool subjects | `Nexa/Evidence/StoolSubjectCatalog.h/.cpp` | 20+ entries: the three verified components, the floor, the declared footring and bench, five analytical overlays, the modelled person and her legs/arms, and eight presentation-shell pieces |
| Answering | `Nexa/Core/NexaAnswerComposer.cpp` | `ComposeSubjectExplanation` and `ComposeSubjectInventory` - domain-free (test-enforced) |
| Pointing | `NexaOperatingSubsystem::SetPointedSubject` + both click paths in the controller | a click gives the word "this" a referent; NEXA says what is pointed at, and the panel's status line shows it |
| Routing | `Nexa/Core/NexaIntentInterpreter.cpp` | new `ExplainSubject` intent, ordered before value questions, guarded so a size question is never stolen |
| Accountability | `FAnswerRecord` | every explanation is a record naming the subject explained and the evidence it rested on |

## 3. Two REAL defects this work exposed (both live, both fixed)

Both were the same root cause - substring matching - in two different
places, and both were caught by running the application, not by tests:

1. **`"declared"` contains `"red"`.** The probe sentence "treat the bench as
   declared and answer on that basis" triggered
   `HOLD [CAPABILITY_MISSING]: changing the colour of anything`. The cue
   tables were still using plain `Contains`.
2. **An earlier sentence's size word reclassified a later question.** The
   conversation was read cumulatively, so "what is this?" inherited the word
   "height" from a previous probe, was classed as a size question, and was
   answered with four numbers instead of an explanation.

Fixes, made once and shared rather than patched per site:

- `NexaCore::NormaliseForWordMatch` + `ContainsWholeTerm` in
  `NexaCoreTypes` - ONE word-boundary matching rule, used by the evidence
  catalogue, the subject catalogue and every interpreter cue table.
  Punctuation becomes whitespace on BOTH sides, so "doesn't work" still
  matches and "declared" never matches "red".
- **Newest-words-first routing**: classification and target resolution come
  from the newest utterance; the whole conversation gets a vote only when
  the newest words say nothing on their own - which preserves the earlier
  fix where answering a follow-up question must not lose the original
  request.
- A correction ("wrong / I meant / I asked") is detected, so the newest
  words can beat the sentence they correct.
- The body-mass quantity gained the ordinary words for it (weight, mass,
  how heavy, kilos, weigh, weight of human) - the owner asked for it and
  the handle had no vocabulary to be found by.

## 4. Evidence

Automation: **82 tests, 82 passed** (`Saved/NexaTests/logs/suite-traps.log`),
including `NexaSubjectTests.cpp`:

- `PointedThingIsExplained` - a click resolves; the explanation names the
  thing, states VERIFIED, says the calculations use it, quotes 0.680 m and
  its custody source.
- `PresentationOnlyIsDisclosed` - pointing at the backrest is told
  "PRESENTATION … no calculation uses it", NEXA refuses to quote a number,
  and the gap is on the record.
- `MatchingIsWholeWordAndRoutingIsStable` - "seating" never resolves to the
  seat; "human" finds the modelled person; "how tall is the seat" stays a
  value question; a NAMED thing beats a stale click; "what is this" with
  nothing pointed at lists what CAN be explained and asks.
- `OverlaysAndPersonAreExplainable` - an overlay is explained as a computed
  result, and says clicking it is not possible yet.
- `WordBoundaryAndNewestWordsWin` - both live traps above, plus the owner's
  two-turn correction sequence.
- `CoreSubjectCodeIsDomainFree` - the core files contain no stool word.
  (This test failed first on my own comment and the comment was reworded;
  the test was NOT weakened.)

Live in the application (`drill-final.log`, session
`nexa-session-1788352023.jsonl`): clicking a part and asking "what is this?"
returns *"the column - the upright between the base and the seat; it carries
the load down to the base. Standing: VERIFIED … I hold no measurement of my
own for this one, so I will not quote a number for it."* recorded with
`(explained subject: column)`. The false colour-HOLD is gone.

Frozen render check: **PASSED** after all changes (`render-final.log`).

## 5. Honest limits

- **Pointing is clicking.** The pen (circle/lasso, stroke records,
  ambiguity resolution) is checkpoint D and remains `HOLD -
  CAPABILITY_MISSING`.
- **The occupant and the overlays cannot be clicked** - their collision was
  deliberately NOT changed (the owner forbade touching physical collision to
  enable pointing). They are reachable by NAME, and every explanation of one
  says so out loud. Selection proxies belong to checkpoint D.
- No highlight is drawn on the selected subject yet; the panel names it
  instead.
- This capability explains. It still cannot CHANGE anything - colour, size
  and movement remain honest HOLDs.
