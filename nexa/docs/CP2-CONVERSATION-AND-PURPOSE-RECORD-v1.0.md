# CP2 — Human–NEXA conversation inside the application

Date: 2026-09-02 · Checkpoint: **CP2 (conversation and purpose formation)**
Scope: conversation and purpose only. **No routes, no decisions, no
delegation, no action.** The subsystem deliberately exposes nothing that
would let a caller skip ahead and fake a later checkpoint.

---

## 1. What now exists

A conversation surface inside the running application. `N` opens it, you type
a sentence, press Enter, and NEXA states back what it thinks you want before
doing anything with it. `F5` accepts that understanding, `F6` says you cannot
tell yet, and typing instead of pressing either is treated as a correction.

The panel is drawn on the right of the screen, so it never overlaps the
existing evidence panel on the left.

### 1.1 Files, and why each exists

| File | Responsibility |
|---|---|
| `Nexa/Core/NexaCoreTypes.*` | ids, UTC stamps, the six route kinds, the six HOLD conditions, JSON escaping |
| `Nexa/Core/NexaRecords.*` | the eleven append-only record types the frozen contract names |
| `Nexa/Core/NexaAccountableState.*` | the one class that owns every record and enforces every invariant |
| `Nexa/Core/NexaEvidenceCatalog.*` | the interface through which the core asks about a domain it does not know |
| `Nexa/Core/NexaIntentInterpreter.*` | `IIntentInterpreter` + the CP2 deterministic implementation |
| `Nexa/Evidence/StoolEvidenceCatalog.*` | **the only stool-aware file in the loop** |
| `Nexa/NexaOperatingSubsystem.*` | the singleton that owns the state and wires the pieces |
| `Nexa/UI/NexaConversationView.*` | composes every line the human reads; renders nothing |
| `Nexa/UI/NexaGameViewportClient.*` | character input, via the engine's own `InputChar` |
| `Tests/NexaCoreTests.cpp` | 8 tests, most of which prove a refusal |

### 1.2 The layering rule is a test, not an intention

`NexaStool4D.Nexa.CoreIsDomainFree` reads the actual source files in
`Nexa/Core/` and fails if any includes from `Domain/`, `Occupant/`,
`Stability/`, `Motion/`, `LoadCases/`, `Projection/`, `Interaction/` or
`Nexa/Evidence/`. Custody is permitted, because byte integrity is not domain
meaning and the core legitimately needs strict JSON and SHA-256.

The core tests drive a **fabricated** catalogue defined inside the test file.
That the core can be driven with no stool present at all is the real evidence
the boundary holds.

### 1.3 Patterns, each with a reason

| Pattern | Where | Why it earns its place |
|---|---|---|
| Strategy behind an interface | `IIntentInterpreter` | CP2 ships a deterministic interpreter so a broken loop can be told apart from a bad model; CP3 substitutes a model-backed one without touching the core |
| Dependency inversion | `IEvidenceCatalog` | the core defines the question, the domain answers it |
| Singleton (engine-scoped) | `UNexaOperatingSubsystem` | exactly one accountable state per process; two would allow two divergent histories of one session |
| Immutable append-only log | every record | no accessor returns a mutable record, so the invariant is structural |
| View model split from renderer | `NexaConversationView` | every line the human reads is composable and testable headlessly |

---

## 2. The invariants, and how they are enforced

**Append-only.** There is no mutable accessor. Judging an understanding
appends a judged copy; the original stays exactly as stated, forever.

**Verbatim words are never overwritten.** Proved by test through escaping and
a file round trip, with quotes and backslashes in the sentence.

**Every derived record names its sources.** A record naming a non-existent
source is refused. A route with no derivation is refused, because a route that
cannot be audited can never be found stale.

**The graph stays acyclic.** Checked on every dependent write and again over
whole sessions.

Additional refusals the store makes, each with a reason:

- a decision considering fewer than **two** routes — one route is not a choice, it is a template;
- a HOLD that names no condition — the contract requires the exact condition;
- a decision that both chooses and holds;
- a task with no allowed paths — that would be unbounded;
- a task with no acceptance conditions — how it will be judged must be fixed **before** it runs;
- a verification with no verdict, or a rejection with no detail.

---

## 3. Three defects found, and how

Two were found by **tests**, one by **running the thing**.

**a) The same understanding could be answered twice.** Because judging appends
rather than edits, the original correctly stays `Pending` — which meant it
could be accepted *and* corrected, leaving two contradictory judgements of one
sentence in the history. A test caught it. Fixed with an `AnsweredUnderstandings`
set: the original stays `Pending` for the record, and a second answer is
refused.

**b) A constraint stated once was silently dropped.** The live qualification
run said *"is the bench height right for a shorter person, without making
stability worse?"*, then answered a follow-up question. The purpose formed
from the answer alone and **the protect clause vanished** — precisely the
failure the frozen contract forbids. Fixed: purpose formation now re-scans
every expression in the conversation, and protect-clause extraction moved
into the core so both places use one implementation. Locked by
`ConstraintSurvivesLaterInstructions`.

**c) Understanding was of the last utterance, not the conversation.** After
answering a question, NEXA read only the answer and reported *"I have not
understood what you want yet"* — having a moment earlier understood the
original request. Fixed: the interpreter now receives the earlier words and
reads the conversation cumulatively, while each expression stays separately
recorded and verbatim. Unmapped-word reporting still comes only from the
newest utterance, so answered questions are not raised again.

A fourth, cosmetic: the protect clause ran to the end of the joined
conversation and swallowed the next sentence into the constraint. It now stops
at its own sentence terminator, and a test asserts it.

---

## 4. On the CP2 interpreter, stated plainly

`FStructuralInterpreter` is **not language understanding**. It lower-cases the
conversation, matches words against the *catalogue's own* human terms,
classifies the intent from a list of language-level cues, and reports every
content word it could not account for.

It contains **no domain vocabulary**. The words "seat", "bench" and "person"
appear nowhere in the core; the catalogue supplies them.

Its honesty rule: anything it cannot map becomes a visible unmapped phrase or
an open question. During the live run it correctly reported `UNCLEAR` for a
phrasing its cue list did not cover, rather than guessing. Reporting that was
right; the cue list being that narrow was not, and it was widened.

**Only questions whose answer would change the outcome are asked.** It does
not manufacture questions to look thorough.

---

## 5. Evidence

**Automation: 44 tests, 44 passed, 0 failed** — the 36 existing plus 8 new.

**Live run** (`-NexaQualifySession`, which drives the *real* handlers):

```
purpose formed: You want a judgement on whether stability margin threshold,
bench height and smallest user's knee-to-floor height is adequate, not a
change. You also asked me to protect this: "without making stability worse?".
(constraints 1, standing goals 1)
```

Two things worth noting in that line: the request was read as an
**evaluation, not a change** — so `NO_CHANGE` remains reachable — and the
constraint survived.

**The session file replays.** 25 lines, every one valid JSON:

```
record kinds : transcript 18, expression 2, understanding 2,
               understanding_judged 2, purpose 1
verbatim     : both sentences preserved exactly as typed
constraint   : from your own words [EXP-0003]: "without making stability worse?"
provenance   : derived records with no source: none
```

The constraint cites **EXP-0003** — the *first* sentence — even though the
purpose formed after EXP-0012. That is the fix from §3b, visible in the file.

**The probe sentence is machine qualification, not the owner's expression.**
The owner's expression is withheld until CP7 and appears in no source file. A
probe exists only to show a typed sentence reaches an understanding, a
judgement and a purpose.

---

## 6. CP2 pass conditions

| Condition | Status |
|---|---|
| Original words are never overwritten | **Met** — no mutable accessor; proved through escaping and file round trip |
| NEXA asks only materially useful questions | **Met** — questions arise only from an absent referenced quantity, an unclear intent, or unmapped words |
| A correction changes the purpose state | **Met** — a correction is re-interpreted and supersedes the prior purpose, which is retained as `REVISED` |
| Restarting the application can replay the conversation | **Met** — 25-line session file replays; a corrupt line is refused, never skipped |
| No solution is produced prematurely | **Met** — the subsystem has no route, decision or task API; on accepting a purpose it says outright that working out what to do is not built yet |

CP2 deliverable complete. Nothing about action, delegation or verification is
claimed.
