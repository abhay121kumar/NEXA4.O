# CP0 — Reclassification of the PS8 application, and the integrated NEXA gap

Date: 2026-09-02 · Checkpoint: **CP0 (stop, preserve, reclassify)**
Freeze manifest: `stool/experiments/ps8-experience/PS8-RECLASSIFICATION-FREEZE-v1.0.json`
(83 files, aggregate SHA-256 `9AFC91707E817E5202C9E367904D0DB8C1399F76289E7B90B052F31C32CCDE9C`)

---

## 1. The reclassification

The application built under PS8–PS10 is hereby classified as:

> **PS8 EVIDENCE / PROJECTION PROTOTYPE**

It is **not** a NEXA proof of concept, and no document, receipt or message may
describe it as one.

### 1.1 The four things that are absent, stated plainly

**Conversation is absent.** There is no chat surface, no human input field, no
NEXA response area. A search of all 13,579 lines of the module for `Chat`,
`Prompt`, `LLM`, `Completion`, `Anthropic`, `OpenAI`, `Executor` or
`TaskContract` returns **nothing**. The only outbound network calls in the
whole application are a reachability probe and a throughput probe in
`Diagnostics/NexaRunLogSubsystem.cpp`.

**Intent solving is absent.** The application has no representation of what
the human wants. It has a *view state* — which article, which scenario, which
person, which activity, what time — and it recomputes projections of frozen
evidence against that view state. A view state is not a purpose. Nothing in
the code preserves a human expression, interprets an intended outcome, holds
an evolving understanding of it, or asks a clarifying question.

**Delegation is absent.** There is no task contract, no executor interface, no
provider adapter, no authority gate, no result inspection. NEXA never
formulates work and hands it to anything.

**Governed action is absent.** The application writes only logs, screenshots,
receipts and a session-event ledger. It never proposes a change to the
article, never seeks approval for one, and never applies one.

### 1.2 The correction that matters most

Every improvement to this application — the occupant layer, the derived load
cases, the stability field, the travel sweep, the camera framing, the
lighting, the run logging, the render-check and performance fixes — was
produced by **the owner instructing an external coding model, and that model
editing the source**.

That is precisely the arrangement the vision forbids. The human was the
technical coordinator and the external model was the builder. **NEXA authored
none of it.** Any claim that the system corrected itself would be false.

Recorded so it cannot be quietly forgotten: in this project to date, the role
NEXA is meant to perform has been performed by a human plus an external
coding model.

---

## 2. What is genuinely reusable

These are real, tested parts. They are components, not the product.

| Component | Where | What it gives the integrated proof |
|---|---|---|
| Byte-level custody | `Custody/` | strict JSON that refuses duplicates/NaN, SHA-256, pinned manifests |
| Typed evidence records | `Domain/` | fail-closed records built only from verified artifacts |
| Deterministic recomputation | `Domain/MarginProjector` | margins recomputed live, independent of any stored answer |
| Baseline / proposal separation | `Domain/StoolRecords` | a proposal is a distinct article with its own hash, never the baseline |
| Occupant model | `Occupant/` | postures solved from a cited public dataset; refuses without it |
| Derived load cases | `LoadCases/` | forces derived from a person and an activity, with `Underdetermined` as a first-class outcome |
| Stability field | `Stability/` | margin over 360 directions; isotropic when only a radius is declared |
| Envelope sweep | `Motion/` | governing combination across a declared travel |
| Staleness graph | `History/DesignTimeline` | conclusions declare dependencies; a change marks dependents stale, transitively; acyclicity enforced |
| Accountable run log | `Diagnostics/` | epoch-named log, telemetry, guarded retention |
| Projection and interaction | `Projection/`, `Interaction/` | a working 3D surface with an evidence HUD |
| Adversarial test practice | `Tests/` | 36 tests, most of which prove a **refusal** rather than a result |

**The single most reusable idea** is the one the whole chain enforced: a result
that cannot be traced to verified inputs is refused, and *absent* is kept
distinct from *zero*. The integrated loop inherits that rule directly.

---

## 3. What is missing, expressed as the loop that does not exist

```text
human expression                      ABSENT
  -> preserve original words          ABSENT
  -> interpret intended outcome       ABSENT
  -> show its understanding           ABSENT
  -> ask only material clarification  ABSENT
  -> inspect accountable state        PARTIAL - records exist, no inspector
  -> establish the actual gap         ABSENT
  -> discover multiple routes         PARTIAL - one authored proposal exists
  -> evaluate evidence/consequences   PARTIAL - calculations exist
  -> choose a direction or HOLD       ABSENT - HOLD is vocabulary, not a decision
  -> request approval where required  ABSENT
  -> create a bounded executor task   ABSENT
  -> delegate to an executor          ABSENT
  -> inspect the returned change      ABSENT
  -> run independent verification     PARTIAL - verifiers exist, nothing to verify
  -> accept / reject / correct        ABSENT
  -> update proposal state            ABSENT
  -> explain and preserve history     PARTIAL - session events exist
```

Nine of eighteen stages are entirely absent. None of the present stages is
driven by a human purpose.

### 3.1 On PS9

PS9 was closed as "direct interaction". Its retained session consists of view
changes, timeline scrubs, a baseline/proposal switch and an acceptance
*request*. That is genuine accountable UI history and the closure stands as
what it actually measured — **but it is not NEXA understanding and acting on
human purpose**, and it must not be cited as evidence of the product
relationship.

---

## 4. Honest status

```text
NEXA foundations           : PARTIALLY DEMONSTRATED
Integrated NEXA application: NOT DEMONSTRATED
Human -> NEXA -> action    : ABSENT
```

---

## 5. What CP0 stops

Stopped until the integrated proof reaches CP7:

- camera framing, lighting and legibility work;
- occupant appearance and additional populations;
- render-measurement and performance tuning beyond keeping the existing gates
  honest;
- any further engineering features of the stool itself.

The prototype is preserved exactly as frozen. Nothing is deleted. Its existing
gates (36 automation tests, the render check, the perf receipt) remain runnable
so its evidence stays reproducible.

**Known-open item carried forward, not hidden:** inside the chained `verify`
sequence the performance gate still fails intermittently on this machine
(min ~27 fps) while standalone runs pass consistently (min 34–48). The cause
was diagnosed to machine state, not application cost. It is recorded, not
resolved, and it is not a reason to touch the prototype further.

---

## 6. CP0 pass conditions

| Condition | Status |
|---|---|
| Record states conversation, intent solving, delegation and action are absent | **Met** — §1.1 |
| No claim that NEXA produced the current corrections | **Met** — §1.2 states the opposite explicitly |
| Current evidence remains reproducible | **Met** — prototype frozen, gates untouched and runnable |
| Nothing deleted | **Met** — freeze manifest lists all 83 files as they stand |

CP0 deliverable complete. Awaiting owner confirmation or correction of the
reclassification; work proceeds to CP1 on the owner's standing instruction to
continue through the checkpoints.
