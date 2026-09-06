# CP3 — NEXA orchestration core

Date: 2026-09-02 · Checkpoint: **CP3 (NEXA controls the work)**

---

## 1. What now exists

```text
NEXA accountable state
  -> FTaskContractRecord            (CP2 store; bounded or refused)
  -> FExecutorRequest               (NEXA composes every field)
  -> FTaskDispatcher                (producer/consumer, off the game thread,
                                     one task in flight, timeout enforced
                                     from OUTSIDE the executor)
  -> IExecutorAdapter
       -> FMockExecutor             (in-process, deterministic)
       -> FLocalProcessExecutor     (a REAL separate python process,
                                     file-based channel, terminated by NEXA
                                     if it overruns)
  -> FExecutorResponse              (claims only - no approval field exists)
  -> FResultEvaluator               (form and scope; claims vs. disk)
```

## 2. The boundary, enforced not promised

**A3 is impossible by construction.** `FExecutorResponse` has no field that
could carry an approval or a verification verdict — there is nowhere to put
the claim. A test reads the actual header and fails if such a field ever
appears.

**Claims are checked against the disk, both directions.** A file written but
never claimed is a rejection (silent writes are how a workspace stops being a
boundary). A claim with no file behind it is a rejection. A file outside the
allowed paths is a rejection, and `..` traversal collapses under path
normalisation before the check.

**The timeout is NEXA's, not the executor's.** The dispatcher cuts off the
mock's hang; the process adapter terminates the real process. A result that
arrives late is discarded unread.

**Availability is a fact, not a failure.** A provider that cannot run
(missing interpreter, missing credentials) reports why up front and the
dispatch is refused — it can never masquerade as a bad result.

## 3. Provider independence, measured

The same task ran through the in-process mock and through a genuinely
external python process (`nexa/executors/local_executor.py` — separate
interpreter, file-based channel, no shared code). Both produced the same
proposal value; both passed the same evaluation; and the same **silent-write
attack from the real process** was rejected with the same named failure as
from the mock. A network model provider (Codex/Claude) is a third adapter
behind this same interface; it requires credentials only the owner can
supply and must report unavailable without them.

## 4. A defect the test caught

The real-process provider was initially rejected for
*"task-response.json was written but never claimed"* — the evaluator was
blaming the executor for the file channel NEXA itself uses to talk to it. The
transport files are now excluded from executor-write accounting, with the
incident recorded in the code comment.

## 5. Evidence and pass conditions

**48 tests, 48 passed** (44 prior + 4 new: misbehaviour rejection ×7 attacks,
no-self-approval-field, dispatcher bounds, provider swap).

| CP3 pass condition | Status |
|---|---|
| Same task works through mock and at least one real provider | **Met** — mock + external python process, same value, same verdicts |
| Changing provider changes no core state model | **Met** — one `IExecutorAdapter`; no core type mentions any provider |
| Malformed, irrelevant and over-scoped responses rejected | **Met** — A1, A2, A5, A6, silent-write, phantom-claim, refusal, hang |
| Human never creates or copies a prompt | **Met** — `FExecutorRequest` is composed from the accountable state; no API accepts human-authored prompt text |
