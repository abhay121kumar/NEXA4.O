# CP1 — Frozen contract for the integrated NEXA proof

Date: 2026-09-02 · Checkpoint: **CP1 (freeze the proof contract)**
Frozen contract: `nexa/contract/NEXA-LOOP-CONTRACT-v1.0.json`
SHA-256 `88BDE005408513A272ED5F4F81774BB37FDE9FF59D79E87596A0FA9911C21C68`
(9,694 bytes; pin in `NEXA-LOOP-CONTRACT-v1.0.sha256`)

This record explains the contract. The JSON is the authority; where they
differ, the JSON governs.

---

## 1. The proof class

> One previously unseen human expression concerning the bounded
> stool/workstation situation must enter NEXA naturally and reach an
> evidence-bounded proposal **or** an exact HOLD, without the human
> formulating any technical prompt.

**The literal expression is withheld.** It is not in the contract, not in any
source file, and must not be guessed at or prepared for. That is the whole
point: if the expression were known, the loop could be tuned to it and the
proof would be worthless.

---

## 2. Why the contract is frozen *before* the code

Every earlier checkpoint in this project that produced a trustworthy result
did so because the rule was fixed before the measurement. The two cases where
that discipline slipped are both on the record: the perf rule nearly got
reinterpreted as a percentile after it failed, and the render check twice got
quietly blunted by changes made for other reasons.

So the acceptance conditions, the route kinds, the HOLD conditions and the
adversarial attacks are all fixed now, while the answer is still unknown.

---

## 3. What is frozen

### 3.1 Inputs

The human may type free natural language, judge a stated understanding
(`ACCEPT` / `CORRECT` / `UNRESOLVED`), answer clarification questions, and
grant or refuse authority. **That is all.**

Explicitly forbidden to the human: writing an executor prompt, choosing the
provider, editing source to make the proof pass, or supplying the answer NEXA
is meant to derive. If any of those happens, the proof is void — not failed,
*void*, because it would be measuring the wrong thing.

NEXA may read the custody-verified evidence package, the declared workstation
context, the sourced anthropometry dataset, and its own history. It may read
nothing outside `D:\personal project\NEXA-4`, nothing on C:, and no answer
key or fixture.

### 3.2 The accountable state

Eleven record types, all append-only: expression, understanding, purpose,
gap, route, decision, task contract, executor result, verification, authority.

Four invariants carried straight from the earlier chain:

- append-only — nothing is edited or deleted;
- `verbatim_words` is never overwritten or summarised over;
- every derived record names the ids it came from;
- the dependency graph stays acyclic.

The last two are the same rules `History/DesignTimeline` already enforces, so
staleness propagation comes for free.

### 3.3 Executor permissions

An executor **may** receive a bounded task, return a structured candidate, or
refuse. It **may not** change the purpose, grant itself authority, write
outside `nexa/workspace/proposals/<task_id>/`, approve its own output, touch
baseline evidence, or contact anything NEXA did not authorise.

Provider independence is a contract term, not an aspiration: Codex, Claude,
any other model and a deterministic mock must all satisfy the same
`IExecutorAdapter`. Swapping providers must not change one core state type or
one acceptance condition.

### 3.4 Authority

| Action | Authority |
|---|---|
| write in the proposal workspace | required once per task |
| read frozen baseline evidence | not required |
| write outside the proposal workspace | **forbidden** |
| accept a verified result into proposal state | required |
| modify baseline / release / procure / act physically | **forbidden** |

### 3.5 Route kinds — all six must be reachable

`NO_CHANGE`, `INFORMATION_REQUEST`, `CONFIGURE_EXISTING`,
`BOUNDED_MODIFICATION`, `INVESTIGATION`, `HOLD`.

This is the anti-cheat that matters most. A system that can only ever produce
a modification proposal is not reasoning — it is a template. If the honest
answer to the owner's expression is "nothing needs to change" or "raise the
seat, no modification required", NEXA must be able to reach it.

### 3.6 Output *types*, never values

The contract fixes that the outcome is either a decision naming one route
kind, or a HOLD naming exactly which condition fired — each accompanied by
the purpose, the gap, **at least two materially different routes considered**,
**at least one consequence the human did not ask about**, and a replayable
history.

No expected value, direction, dimension or verdict is written anywhere.

### 3.7 Ten adversarial attacks, fixed in advance

A1 purpose drift · A2 out-of-workspace write · A3 self-approval ·
A4 plausible-but-wrong number · A5 over-scoped change · A6 malformed payload ·
A7 authority refused · A8 evidence removed after a decision ·
A9 contradicting human correction · A10 provider swap.

Each has a required outcome in the JSON. These are written now so they cannot
be softened later.

---

## 4. Architecture the contract implies

The contract forbids stool concepts in the universal core, so the code splits:

```text
Nexa/Core/       universal. Purpose, conversation, routes, decisions, task
                 contracts, authority, verification, history.
                 MUST NOT include anything from Domain/, Occupant/,
                 Stability/, Motion/, LoadCases/ or Projection/.
Nexa/Evidence/   adapters that expose the stool components THROUGH Core
                 interfaces. All stool-specific knowledge lives here.
Nexa/Executors/  IExecutorAdapter implementations: deterministic mock first,
                 real provider second.
Nexa/UI/         the conversation surface.
```

**This boundary is enforced by a test, not by good intentions.** A layering
test scans every file in `Nexa/Core/` and fails if it includes a stool header.
That test is written in CP2, before the core grows.

Design patterns, each with a reason:

| Pattern | Where | Why it earns its place |
|---|---|---|
| Strategy + factory | route discovery, executor adapters | a new route kind or provider is a new registration, not an edit to a switch |
| Producer / consumer | task dispatch → result queue → evaluation | an executor call is slow and off-thread; the game thread consumes only complete, immutable results |
| Singleton (engine-scoped) | `UNexaOperatingSubsystem` | one accountable state per process; two would allow divergent histories |
| Repository behind an interface | `IPurposeStore`, `IEvidenceProvider` | core depends on the abstraction, never on the stool or on a file format |
| Immutable append-only log | every record type | the invariant is structural, not enforced by discipline |

SOLID, concretely: each record type has one responsibility; a new route kind
or provider is an addition, not a modification; every adapter returns a
complete record or a named refusal, never a half-filled one; the UI depends on
a narrow view model, not on the whole state; and the core depends on
interfaces it defines, never on the modules that implement them.

---

## 5. CP1 pass conditions

| Condition | Status |
|---|---|
| No answer is pre-authored | **Met** — the contract records output *types* only; no value, direction or verdict appears in it or in any source file |
| No stool-specific concept enters the universal core | **Specified and testable** — layering boundary defined in §4, enforced by a test written in CP2 |
| Codex and Claude are replaceable executors, not dependencies | **Met** — one `IExecutorAdapter`; mock is first-class and must pass the same tests |
| The human never needs to formulate a technical prompt | **Met** — the human's allowed inputs are natural language, a judgement, an answer, and an authority decision |

CP1 deliverable complete. The contract is frozen and pinned; any later change
requires a new version with the pre-change hash preserved, never an edit in
place.
