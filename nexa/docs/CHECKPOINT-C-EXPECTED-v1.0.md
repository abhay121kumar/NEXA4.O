# CHECKPOINT C — VISIBLE PROCESSING LIFECYCLE — EXPECTED BEHAVIOUR (frozen before implementation)

Date frozen: 2026-09-02. Owner finding: no processing model is visible -
interpretation runs synchronously inside submission so the UI can never
paint an intermediate state; only one dim sentence appears while a task is
in flight; there is no elapsed time, no owner-of-wait, no cancel, no
visible failure state.

## Expected behaviour (pass conditions, fixed now)

1. One explicit operation state, visible at all times:

   ```text
   READY / RECEIVED / RESOLVING_REFERENCE / UNDERSTANDING /
   WAITING_FOR_CLARIFICATION / REASONING / WAITING_FOR_AUTHORITY /
   EXECUTING / VERIFYING / WAITING_FOR_ACCEPTANCE / COMPLETED / HELD /
   FAILED
   ```

   (RESOLVING_REFERENCE exists in the vocabulary now; it is entered only
   when spatial references exist - checkpoint D. Until then it is declared
   and unused, never faked.)
2. A state change is COMMITTED (and paintable) before the work of that
   state begins: submission enqueues and returns; interpretation,
   reasoning, evaluation and verification each start on a later frame than
   the state they announce.
3. The UI shows: the state in plain language; an animated activity
   indicator while NEXA or an executor works; elapsed time in the state;
   who is being waited on (NEXA / the executor / you); a Cancel control
   while an executor task is cancellable; and an explicit FAILED or HELD
   reason when that is the outcome.
4. Cancelling an in-flight task is recorded (who cancelled, when); the
   discarded result is never evaluated into an acceptance.
5. Every state transition is written to the run log with its timestamp, so
   a session's lifecycle is reconstructible without the UI.

## Required tests (deliberate delay so states are observable)

- Engine-level: the loop passes through a distinct VERIFYING stage between
  the executor completing and the verdict, provable by pumping frame by
  frame (the verdict must NOT appear on the same pump that drains the
  result).
- Subsystem-level: a submission does not produce an understanding on the
  same tick it was received (RECEIVED is a real, separate state).
- A hanging executor (the existing Hang behaviour) ends in a visible FAILED
  state carrying the timeout reason, not in silence.
- Cancel during flight: the record shows the cancellation actor and the
  task never reaches WAITING_FOR_ACCEPTANCE.

## Failure ledger (append-only; a failed run stays failed)

- 2026-09-02 owner audit: FAILED — no visible processing model; synchronous
  interpretation; single dim in-flight sentence. Permanent entry.
- 2026-09-02 (later): machine-side assertions PASS: VERIFYING is a real
  stage - the verdict never lands on the drain pump
  (VerifyingIsARealStage); RECEIVED and UNDERSTANDING are real deferred
  states at the REAL subsystem, the owner's exact sentence flowing through
  them verbatim (ReceivedIsARealState); cancel-in-flight records who
  cancelled and the result is never evaluated
  (CancelledTaskIsNeverEvaluated); every transition lands in the run log
  with elapsed time. Live drill trail: Reasoning -> WaitingForAuthority ->
  Executing -> Verifying -> WaitingForAcceptance -> Completed
  (`drill-cpC-2.log`). The drill also EXPOSED a real defect: per-session
  task ids collided in the shared workspace and the no-physical-writes
  check refused the previous session's files - fixed by session-scoped
  workspace paths (`nexa/workspace/proposals/session-<epoch>/`), check
  unchanged; the failed drill run stays on this ledger:
- 2026-09-02 drill (pre-fix): FAILED - workspace collision between
  sessions; verification honestly rejected leftover files. Permanent
  entry.
  CHECKPOINT C REMAINS OPEN until the owner sees the states live.
