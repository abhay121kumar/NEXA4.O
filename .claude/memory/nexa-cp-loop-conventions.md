---
name: nexa-cp-loop-conventions
description: "NEXA-4 CP0-CP7 loop architecture, standing constraints, and where the proof records live"
metadata: 
  node_type: memory
  type: project
  originSessionId: cdc3433e-5c41-4c99-a279-097521a0eca0
  modified: 2026-09-03T06:55:04.099Z
---

NEXA-4 (owner "Nandha", branch `updated_vision`). 2026-09-02: the owner
AUDITED and REOPENED CP0-CP6 (see nexa/docs/CP-STATUS-CORRECTION-AND-REOPENING-v1.0.md
— the governing status record). Machine-correctable corrections done same
day (65/65 tests): actor integrity (OWNER_NANDHA only from real keys/clicks;
MACHINE_TEST_ACTOR for drills; session kind enforces), purpose relevance
(purposes carry relevant_evidence_ids; reasoner examines only those),
executor containment (executors PROPOSE writes, FProposalBroker writes —
hostile files never exist), independent verification (IIndependentCheck,
disjoint code path, must agree with production), STRUCTURAL_FALLBACK
labelling, Slate product surface (buttons, input box, drawers; legacy HUD
only in capture modes). Second owner audit (same day) reopened everything again with a finite
roadmap: checkpoints A-H (nexa/docs/CHECKPOINT-A/B/C-EXPECTED-v1.0.md are
FROZEN specs with append-only failure ledgers). A (input integrity:
GameplayDebugger plugin disabled in uproject, Slate focus = typing
protection), B (16px+ fonts as pinned constants in SNexaConversationPanel.h,
status card on top, message cards), C (ENexaOperationState machine, states
commit BEFORE work, VERIFYING is a real engine stage, session-scoped
workspaces nexa/workspace/proposals/session-<epoch>/) are machine-side done
(72/72) but REMAIN OPEN pending owner walkthrough. D (pen), G (OS sandbox), H (held-out human proof) NOT started:
HOLD - CAPABILITY_MISSING. E (intent ops) and F.1 (explain the pointed
subject, ISubjectCatalog + one shared word-boundary rule
NormaliseForWordMatch, newest-words-first routing) machine-side done.
F.2 (2026-09-03, directed change on the footring) machine-side done,
86/86: effective-context overlay in NexaOccupantSubsystem (declared
FWorkContext NEVER mutated; EffectiveContext = declared + accepted
overrides; ALL computation reads it), rule D8 in the reasoner (admissible
directed value CHOSEN, out-of-range or worsens-a-satisfied-finding =
exact HOLD pre-dispatch), FVerifier::VerifyDirected (fidelity/admissible/
truthful before-after over every assessment/protective), undo/redo as
full loop runs creating new versions (Engine.AcceptedVersions, nothing
deleted; redo refused after a new change). Record:
CHECKPOINT-F2-DIRECTED-CHANGE-RECORD-v1.0.md; ledger in the frozen
EXPECTED doc carries 3 live-found defects incl. the 0.31-vs-contact-
tolerance discrepancy (rule 4(c): explicit HOLD naming the trade governs
over a frozen example number - record on the ledger, never edit the
frozen script). Directed-verb words are stripped before target matching
(the verb is the instruction, never the target). Actor gate: automation records only
AUTOMATION_FIXTURE (GIsAutomationTesting branch). CP7 BLOCKED. Never close
a checkpoint on green tests alone; a failed run stays on its ledger; the
owner's launcher stool/nexa-stool.cmd is THE run command - never print raw
engine commands to the owner.

Key conventions (source: `stool/experiments/ps8-experience/NexaStool4D/Source/NexaStool4D/`):
- `Nexa/Core/` is domain-free (test-enforced); `Nexa/Evidence/` is the only
  stool-aware layer; executors live in `Nexa/Executors/` + `nexa/executors/local_executor.py`.
- Loop engine `Nexa/Core/NexaLoopEngine.*`: Reasoned → AwaitingAuthority →
  InFlight → AwaitingAcceptance/Correction → Concluded/Held. F7=Proceed,
  F8=Decline. No dispatch without GRANTED authority; proposals only under
  `nexa/workspace/proposals/<task>/`; verifier recomputes from the domain
  model (tolerance 1e-9) and never reads executor-supplied evidence text.
- Store gap `EvidenceIds` are DOMAIN catalogue refs (data), never DAG parents;
  route/task id lists ARE store parents. Documented on the record fields.
- Physical gates carry stated tolerances (`KContactToleranceM = 0.0005` in
  `Occupant/OccupantPosture.h`) — a live verification rejection at an exact
  float `>=` boundary forced this; never "fix" such a case by loosening the verifier.
- Proof records: `nexa/docs/CP1..CP7-*-RECORD-v1.0.md`, contract
  `nexa/contract/NEXA-LOOP-CONTRACT-v1.0.json` (sha-pinned, frozen).
- Tests run headless: `UnrealEditor-Cmd.exe <uproject> -ExecCmds="Automation
  RunTests NexaStool4D; Quit" -unattended -nullrhi -NexaNoNetProbe`; live
  machine drill: `-game -NexaQualifySession`. UE 5.8 at
  `E:\dekstop application\software\UE_5.8`.

2026-09-05 the owner issued an R-SERIES ROADMAP (R0-R8) to be followed
verbatim and audited the project: three checkpoint systems must never be
mixed (founding Stages 1-7; P2R-01..10 with P2R-10 BLOCKED; stool A-H).
Machine tests never close a checkpoint - the 88-test suite passed while
the product contradicted itself on screen, which the owner found from one
screenshot. R0 (governance: freeze supersession PROPOSED not approved,
254 pruned logs explained+recoverable, C-drive boundary measured in three
classes, stool/nexa-env.cmd is now the ONE place the boundary lives -
direct engine invocations used to bypass it), R1 (option-pick
contradiction: a pick must replace the WHOLE reading - Standing,
RefusalReason, Ambiguities, assumptions - while PRESERVING standing
constraints), R2a (Fit was Home; toolbar was under the panel; view
presets are now pure functions in Interaction/NexaViewPresets.h) and R2
(the spatial pen: Nexa/Core/NexaSpatialReference.h, stroke records in the
accountable state, occupant limbs + overlay anchors referenceable) are
MACHINE-SIDE COMPLETE and OWNER-OPEN. R2's rule took three correction
cycles ending in rule 7 (stop tuning, review architecture): geometry
ratios cannot rank nested things; LAYERS decide - anchor-resolved
subjects are annotations drawn to be pointed at, traced subjects are the
geometry underneath. Always build/test through the D:-pinned env
(UE-LocalDataCachePath, TMP/TEMP) or the boundary is silently broken.

2026-09-05 (later) R2 was FALSIFIED by the owner's live session
(nexa-session-1788603223): the pen resolved a circle to overlay.combined_com
at 1.0, the owner said "may it is seat", and NEXA silently dropped its own
reference and answered about the seat. FIXED: a tentative/demonstrative
naming that disagrees with the pointed subject sets
bSubjectReferenceConflict, keeps BOTH candidates, forces Tentative standing
(the standing block used to overwrite it with Confident - same shape as R1),
and the subsystem offers A/B and stops with 0 answers/tasks/authorities.
LESSON, recurring: source authored but never built/run cannot support a
status claim - the R3 regression test itself failed, then passed for the
wrong reason, because a bare UGameInstance fixture has NO custody-verified
package and therefore no `seat` subject; end-to-end spatial proofs must run
in the qualify drill, not a bare fixture. R5's "no footring redirect" claim
was false live until fixed (dimension word now recorded and honoured;
geometry -> capability HOLD, no substitute target offered).
Drive boundary reality: every Unreal launch writes ~7-10 engine profile
files to C: (editor prefs, trace server, Zen runcontext, analytics); NOT
redirectable (project config and LOCALAPPDATA override both TESTED and
failed - engine uses the Windows known-folder API). Only
`nexa-stool.cmd offload-profile` (a machine-wide junction) removes them and
that is the owner's call. Refusing to build over those files leaves worse
harm (unverified code) - state the tradeoff, keep R0 open.

Standing owner constraints: never git commit/push; never write outside
`D:\personal project\NEXA-4` (logs go to `NexaStool4D/Saved/NexaTests/logs/`,
NOT C: scratchpad); never modify frozen artifacts (supersede with new
versions); diagnose from logs before changing code; prohibited claims list in
the contract (no "safe/certified/production-ready/general intelligence").
The owner's CP7 expression must never appear in source. See
[[nexa-owner-working-style]].
