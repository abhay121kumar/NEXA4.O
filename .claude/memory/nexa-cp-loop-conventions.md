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

2026-09-06 WHERE THE RULES LIVE (owner asked; do not re-search):
- Human-vs-machine division: docs/research/purpose-to-reality/
  MECHANICAL-AUTOMATION-AND-HUMAN-GATE-RULE-2026-08-29.md (DETERMINISTIC/
  FORMALIZABLE -> MACHINE; genuinely non-formalizable / responsibility /
  authority / preference / consent / promotion -> HUMAN; 7 fail-closed
  machine checks before any human session; a human stop must state the exact
  judgment, why the machine cannot, what is judged, what stays blocked).
- Applied in the F-35 track: RUN2-SEMANTIC-GATE-FORMALIZABILITY-AUDIT-v0.1,
  RUN2-TYPED-SEMANTIC-MACHINE-CHECKPOINT-RESULT-v1.0 (11 judgments -> 0
  human residual; Abhay brief v1.2 HELD, never release it). F-35 track is
  TERMINAL at FINAL-GATE-v1.3: HOLD(NO_EVIDENCE_DERIVED_SOLUTION_METHOD);
  Run 2 open pending owner promotion; Stage 10 blocked; Stage 17/P2R-10
  unauthorized. Do NOT redo Run-2 review, Stages 11-16 builders, or F-35
  acquisition.
- Founding roadmap's only standing rule (docs/charter/EXECUTION-ROADMAP.md):
  a stage ends when its completion condition is met AND Nandha approves;
  approval never converts a hypothesis into a fact.
- Stool human role list: nexa/contract/NEXA-LOOP-CONTRACT-v1.0.json
  allowed_inputs.human / forbidden_from_human.
- Roles: Nandha = owner/decider; Abhay = independent human reviewer (Stage 7
  C4, F-35 recheck); root assistant = producer; a machine-written owner
  quote is NOT authority without an independent receipt
  (AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23 finding 1.1).
- Anti-infinite-loop rules are cited by NUMBER in six R-records (2 freeze
  expected behaviour before code; 3 failed run stays failed; 4(c) explicit
  HOLD naming the trade beats a frozen example number; 5 machine work never
  overrides an owner verdict; 7 three failures of one assertion -> stop
  tuning, architecture review; 9 no checkpoint closes without owner
  approval) but the numbered LIST is written in no file - it exists only in
  the owner's 2026-09-05 chat roadmap. Gap flagged to owner 2026-09-06.

2026-09-06 owner decisions: Unreal's unavoidable engine profile/state files
on C: are EXPLICITLY ALLOWED; toolchain temporaries allowed as "unavoidable
OS/tool temporary"; project files stay on D:. CLAUDE_CONFIG_DIR =
D:\claude-config APPLIED and VERIFIED live (this session's transcript is
written there). Harness scratchpad/task output under %TEMP%\claude is a tool
temporary inside the owner's exception. Owner committed: HEAD 5ed296d
("better ui of stool but still work is pending"), tree clean -> R0 item 4
done; supersession hashes must be recomputed against 5ed296d before
approval. Contract v1.1 APPROVED by owner 2026-09-06 -> frozen as
nexa/contract/NEXA-LOOP-CONTRACT-v1.1.json (sha 6AEA1775...9C2D1, pinned);
GOVERNING from that date; draft left as history. R0 mechanical pass done by
nexa/tools/r0-mechanical-verification.ps1 (results JSON in nexa/docs; never
name a PowerShell function `Git` - it shadows git.exe; never pipe specs into
`cat-file --batch-check` from PS 5.1 - the first spec gets an encoding
preamble; use per-path ls-tree). Supersession v1.2 PROPOSED bound to 5ed296d.
Genuine owner decisions left for R0: D1 supersession v1.2, D3 approve the
package. D2 DECIDED 2026-09-06 ("yes put the log file inside the gitignore"):
evidence logs stay git-ignored, hash-only custody; explicit .gitignore line
added for Saved/NexaTests/logs/. Never claim those logs are recoverable
from git.
Owner rule in force: machine does ALL deterministic checks; never ask the
owner to certify hashes/paths/counts/git.

=== 2026-09-06 PRODUCT RESET (owner): "we move away from the goal ... work exact
in this order ... complete till phase 1 then only stop." NEXA is now a GENERIC
PROMPT-TO-ANYTHING 4D CREATION APPLICATION (plan of 2026-09-06; contract draft
nexa4d/contract/NEXA-4D-CREATION-CONTRACT-v0.1-DRAFT-UNAPPROVED.json, owner
approval PENDING). The STOOL PROGRAMME IS FROZEN AS HISTORICAL RESEARCH
(stool/docs/STOOL-HISTORICAL-FREEZE-2026-09-06.md): no stool features, no
R-series, no governance expansion; R0 finalised with D1/D3 UNDECIDED (HOLD).
Do NOT reopen any of it without a new owner instruction.
2026-09-06 (later) OWNER ISSUED THE FULL ROADMAP PF-0 -> Phase 1A -> 2 -> ... ->
11 (verbatim copy: nexa4d/docs/roadmap/OWNER-ROADMAP-2026-09-06.md; NEVER
modify it). Owner corrected my Phase 0/1 overclaims (record appendix). State:
PF-0 PASS (contract v0.2 nexa4d/docs/specifications, hardware+workload
profiles, directory+dependency contract, CMake presets, check-dependencies.ps1,
pf0-verify.ps1). Phase 1A PASS (libs/foundation, world, behaviour, constraints,
transactions; v1->v2 migration; 96 checks, 9 controls; gate phase1a-verify.ps1).
Phase 2 PASS (libs/runtime kernel/scheduler/dispatcher/clock; transaction log
rewritten O(touched) fragments; local edit 0.10 ms on 50k; tick p95 0.018 ms
during background generation; gate phase2-verify.ps1). Build: tools/build/
configure-and-build.ps1 -Preset windows-x64-release (CMake+Ninja+GCC16 from
repo w64devkit; builds/ git-ignored). Records in nexa4d/docs/results/. Every
failed run is preserved as *-RUN1-*-FAILED.json; retries name the check and
the change; assertions are never edited. NEXT: Phase 3 Unreal projection
adapter (adapters/rendering/unreal), then 4..11. Owner rules: no C:, no git
commit, roadmap untouched; HOLD (never fake) when a phase needs owner-only
inputs (model credentials, signing certs).

Phase 0 DONE. Phase 1 DONE (nexa4d/docs/PHASE1-UNIVERSAL-4D-REPRESENTATION-
RECORD-v1.0.md): nexa4d/NexaWorld/include/nexa/world.hpp, header-only C++20,
domain-free by scan; one generic proof over stool/room/piston/skeleton: 66/66
checks, 7/7 fault-injection controls red, single run 2026-09-06 17:23 UTC.
Build: nexa4d/tools/build-and-test.ps1 (w64devkit GCC 16 from the repo FIRST
on PATH; TMP/TEMP -> nexa4d/.build/tmp so nothing hits C:). Tests are written
BEFORE implementation and never edited after a run. Phase 2 (real-time world
kernel) NOT started - wait for the owner. Code order: NexaWorld -> NexaRuntime
-> NexaCreation -> NexaIntent -> NexaInteraction -> NexaBehavior ->
NexaGeneration -> NexaLearning. Header must stay free of category words
(stool, seat, piston, engine, skeleton, bone, room, wall, door, window, house,
car [also as substring: discard/carry/scarce], motorcycle, stadium, anatomy,
furniture).
OWNER CORRECTIONS 2026-09-06 (do not repeat): (1) rejecting a proposal is
NOT reverting files - reversion is a separate explicit recorded action;
(2) owner approval is ONE of five R0 pass conditions - closure = machine
verifies all five against the recorded D1/D2/D3 state, never "D3 closes
R0"; (3) never cite a stale porcelain count or call modified files "new" -
always read a fresh `git status --porcelain -uall` and screen the commit
set for product source / frozen files / unrelated work. Order: D1 -> record
& verify -> D3 -> record & closure verification
(nexa/tools/r0-closure-verification.ps1) -> fresh manifest -> owner commits
-> receipt run (-Receipt) tied to commit -> R1. Decisions live in
nexa/docs/R0-OWNER-DECISIONS-2026-09-06.json (verbatim words + receipt).

ABSOLUTE RULE (owner, 2026-09-06, repeated angrily after I violated it):
NEVER touch Claude's own context on C: - never Read, Write, Glob or Grep
anything under C:\Users\Lenovo\AppData\Local\Temp\claude\ or
C:\Users\Lenovo\.claude\. NEVER use run_in_background (its only output
channel is a C: task file). Long commands: run in the foreground, redirect
their output to a D: log (Tee-Object into nexa4d\builds\... or docs\results),
and read only that D: log. If a foreground command times out, re-run with
output to a D: file and read the file; do not read the harness task file.

Standing owner constraints: never git commit/push; never write outside
`D:\personal project\NEXA-4` (logs go to `NexaStool4D/Saved/NexaTests/logs/`,
NOT C: scratchpad); never modify frozen artifacts (supersede with new
versions); diagnose from logs before changing code; prohibited claims list in
the contract (no "safe/certified/production-ready/general intelligence").
The owner's CP7 expression must never appear in source. See
[[nexa-owner-working-style]].

=== 2026-09-07 OWNER CORRECTION: PROGRAMME NOT COMPLETE. The "all phases PASS"
claim is WITHDRAWN (nexa4d/docs/results/PROGRAMME-STATUS-CORRECTION-2026-09-07.md
is the governing status). Phase 9 was a circular proof (frozen provider ignored
the prompt; generic provider copied prepared part names into identical boxes).
Honest status: PF-0/1A/2 useful foundations; 3 projection plumbing only; 4 real
prompt understanding NOT EXECUTED; 5 placeholder copier, not a planner; 6 staging,
not synthesis; 7 structured commands, not conversation; 8 partial; 9 INVALID;
10 debug UI; 11 no runnable packaged app. Rules now in force:
- FRAMEWORK GATE vs PRODUCT GATE: only "ordinary prompt entered through the app ->
  recognizable editable 4D thing on screen -> modified by ordinary words" is a
  phase pass. Never feed an evaluation its expected answer.
- Model credentials, UI quality, installer, signing, commit, C: and approvals are
  NOT reasons to stop; they are engineering until the final external step. Owner's
  only role: final real-use test.
- DRIVE RULE (owner wording): everything inside D: except what Unreal writes to
  default locations that cannot be changed. Assistant context/scratch on C: is the
  fault to never repeat (CLAUDE_CONFIG_DIR=D:\claude-config; never touch
  C:\Users\Lenovo\.claude or Temp\claude; no background tasks).
- Roadmap directory structure (roadmap section 3) must be followed: apps/studio,
  apps/cli, apps/runtime-player, adapters/{rendering/unreal,models,...},
  schemas/, tests/{unit,integration,acceptance,performance,compatibility,prompts},
  tools/{build,validation,migration,profiling}, docs/{product,architecture,
  decisions,specifications,roadmap,results}, packaging/windows, third_party.
- Work order: fully working code per phase, tested, then next phase; at the end
  self-test like a human with unseen prompts and report any blockage in chat.
- Code must be robust, secure, low memory/CPU, lightweight on any machine; never
  blame hardware. Check all dependencies before any change.
