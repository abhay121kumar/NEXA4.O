# CP5 — GOVERNED PROPOSAL ACTION — RECORD v1.0

Date: 2026-09-02. Owner: Nandha. Status: **PASSED** (machine scope).

## 1. What CP5 required

Action strictly bounded to **proposal state**: project-local D-drive files
only; no baseline overwrite; no release, procurement or physical action; no
autonomous source self-modification. **No action occurs before the required
approval.** A rejected proposal leaves the prior state fully intact.
Out-of-scope writes are blocked. Every accepted change is traceable to
purpose, decision, task, executor result and verification.

## 2. What was built

| Piece | File | Role |
|---|---|---|
| Loop engine | `Source/NexaStool4D/Nexa/Core/NexaLoopEngine.h/.cpp` | the governed stage machine: Reasoned → AwaitingAuthority → InFlight → AwaitingAcceptance/AwaitingCorrection → Concluded/Held. Plain C++, headlessly tested; the subsystem is a thin shell |
| Subsystem wiring | `Nexa/NexaOperatingSubsystem.h/.cpp` | `Proceed`/`Decline` (keys F7/F8), per-frame `Tick` pump, executor selection (`-NexaExecutor=`, `-NexaExecBehaviour=`), workspace root `nexa/workspace/proposals/` |
| Surface | `Nexa/UI/NexaConversationView.cpp`, `Interaction/NexaStoolHud.cpp` | loop-stage hints; the stage mapping is pinned by `static_assert` at the call site |

## 3. The action boundary, by construction

- The engine composes paths ONLY under `<workspace-root>/<task-id>/`; no code
  path in `FLoopEngine` writes anywhere else.
- `ComposeAndDispatch` refuses unless the authority record for THIS task is
  `GRANTED` — not requested, not refused.
- The executor's writes are compared against its claims in both directions
  by `FResultEvaluator` (CP3), and `..` traversal is collapsed before the
  prefix check.
- Accepting a verified result into proposal state is a HUMAN act recorded as
  its own authority record with `granted_by`.
- The required value is recomputed FRESH at composition time: a decision made
  stale by a changed world is refused, not dispatched
  (`StaleDecisionIsNotDispatched`).
- A chosen direction with no adjustable the domain can re-run is not
  dispatched at all — it is an exact `HOLD [RESULT_UNVERIFIABLE]`, because a
  result nobody could verify must never be produced.

## 4. Pass evidence

Automation (`Tests/NexaLoopTests.cpp`, suite log `suite-cp56-3.log`, 59/59):

- `NoActionBeforeAuthority` — before the grant: no task record, no task
  directory, no file; premature accept/correct refused; refusal produces
  `HOLD [AUTHORITY_REFUSED]` with the workspace still empty.
- `RejectionLeavesBaselineUntouched` — a granted, verified, then rejected
  result: a sentinel outside the workspace is byte-identical, the live
  context value was never applied, the rejected proposal file remains inside
  its one task directory as the record.
- `StaleDecisionIsNotDispatched` — the world moves between decision and
  grant → composition refuses, engine holds, nothing written.
- `OpenQuestionBlocksNewReasoning` — a new purpose cannot silently abandon a
  loop the human is inside.

Live (session `nexa-session-1788325280.jsonl`, run log
`stool/logs/nexa-run-1788325280.log`): AWAITING_AUTHORITY → grant via the
same call F7 makes → task TSK-0042 → real out-of-process python executor →
verified → ACCEPTED into proposal state → CONCLUDED. The proposal lives at
`nexa/workspace/proposals/TSK-0042/proposals/proposal.json`; the declared
context file (baseline input, footring 0.20 m) is untouched — `git status`
shows no data file modified.

## 5. Honest limits

- "Baseline" here means the frozen evidence package and declared context
  files; the proof shows they are never written. Applying an accepted
  proposal to a NEW baseline version is future work, deliberately outside
  CP5.
- The correction loop is bounded to two retries (`CorrectionLoopIsBounded`);
  the honest exit after that is rejection.
