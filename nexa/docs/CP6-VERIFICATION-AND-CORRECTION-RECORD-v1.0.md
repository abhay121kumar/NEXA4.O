# CP6 — INDEPENDENT VERIFICATION AND CORRECTION LOOP — RECORD v1.0

Date: 2026-09-02. Owner: Nandha. Status: **PASSED** (machine scope),
including the mandatory attack.

## 1. What CP6 required

NEXA verifies executor output through inspection of the actual delta,
deterministic recomputation, and before/after consequences; detects stale
premises; then accepts, rejects, or requests correction — and presents the
outcome to the human. **Mandatory attack:** a deliberately incorrect result
must be rejected, never become accepted state, the failure explained exactly,
and a corrected result re-evaluable **without losing history**. Executor and
verifier must not share result-producing logic.

## 2. What was built

| Piece | File | Role |
|---|---|---|
| Verifier | `Source/NexaStool4D/Nexa/Core/NexaVerifier.h/.cpp` | strict parse → task identity → **independent recomputation** from the domain model (`IAssessmentProvider::Assess`, tolerance stated: 1e-9) → what-if at the proposed value → collateral-damage check → stale-premise rejection |
| Correction loop | `Nexa/Core/NexaLoopEngine.cpp` (`OrderCorrection`) | a NEW task whose objective carries the exact failure; the failed attempt stays on the record; bounded to two retries |

Independence is structural, not aspirational: the executor derives its number
by parsing the evidence TEXT the task supplied; the verifier never reads that
text — it recomputes from the domain model itself. The
`VerifierSharesNoExecutorLogic` test enforces on the source that the
verifier's translation unit includes nothing from `Nexa/Executors` and never
touches `SuppliedEvidence`.

## 3. The mandatory attack — evidence

`AttackWrongNumberCaughtAndCorrected` (suite log `suite-cp56-3.log`, 59/59):

1. The executor returns a well-formed, plausible, numerically WRONG proposal
   (0.8 × the requirement). Form and scope checks pass — only recomputation
   can catch it.
2. The verifier's verdict is `CORRECTION_REQUESTED`; the failure detail names
   BOTH numbers and the tolerance.
3. The wrong value never becomes accepted state: the only verification at
   that point is the failure, and no acceptance authority exists.
4. The corrected attempt is a new task naming the same decision, with
   "CORRECTION … failed because: …" in its objective; it verifies and is
   accepted by the human.
5. Nothing is lost: two tasks, two results, both verifications
   (`CORRECTION_REQUESTED`, then `ACCEPTED`) remain; the history is acyclic
   and every derived record keeps its provenance.

Traceability of the accepted value is asserted end-to-end in the same test:
verification → result → task → decision → purpose, and the task's authority
is `GRANTED` by "owner".

`LoopConcludesThroughRealProcess` proves the identical loop through the real
out-of-process python provider; it FAILS (not skips) when python is missing.

## 4. The verifier caught a real defect (kept as evidence)

Live session `nexa-session-1788324920.jsonl`: the executor proposed exactly
the recomputed requirement (0.330000000 both sides), yet verification was
honestly REJECTED — "at the proposed value the failing finding
'AS-FEET-SUPPORT' is still not satisfied".

Root cause: the derived requirement `0.68 − 0.35 = 0.330000000000000071` sits
exactly on the support gate's floating-point `>=` boundary; the proposal's
decimal round trip parses as `0.329999999999999960`. Physically identical
heights; the domain gate was claiming 1e-16 m precision for a contact
question.

Fix: a **stated physical contact tolerance** in the domain
(`KContactToleranceM = 0.0005` in `Occupant/OccupantPosture.h`), with the
incident recorded at the constant. The verifier was NOT loosened; the domain
statement was made honest. The re-run session
(`nexa-session-1788325280.jsonl`) verifies and accepts.

This is CP6 doing its job: the independent check exposed an inconsistency
between a derived requirement and the model that judges it, before any human
saw a wrong "accepted".

## 5. Defects found by review during CP5/CP6 (all fixed, all tested)

- `FAccountableState::AddGap` linked domain evidence ids (EV-*) as store DAG
  parents; there is no evidence record kind, so any real provider's gap was
  refused. Evidence ids are now recorded as data (`evidence_ids` in the
  history line); the id-list semantics are documented on the record fields.
- `FTaskDispatcher::~FTaskDispatcher` claimed the worker held no pointers
  into the object while its lambda captured `this` — a use-after-free on
  shutdown with a hanging provider. The destructor now waits out the worker.
- The subsystem, made tickable, would also have ticked its class default
  object (`GetTickableTickType` now `Never` for templates).
- The loop-stage → UI-hint mapping is pinned by `static_assert` after an enum
  renumbering was caught in review.

## 6. Honest limits

- The verifier's what-if requires an adjustable target; a
  BOUNDED_MODIFICATION result is therefore never dispatched (exact
  `HOLD [RESULT_UNVERIFIABLE]`) rather than half-verified.
- Machine scope: attack and loop proven with the deterministic mock and the
  real python process. The owner-observed run is CP7.
