# CHECKPOINT STATUS CORRECTION AND REOPENING — v1.0 (append-only)

Date: 2026-09-02. Trigger: owner audit of the live application (screenshots)
and of the code, 2026-09-02. This record SUPERSEDES the completion claims in
the CP0–CP6 records dated 2026-09-01/02. Those records are NOT rewritten;
they remain as evidence of what was wrongly claimed. This record is
append-only: later status changes are appended in §5, never edited in place.

## 1. Corrected status

```text
CP0: REOPENED
CP1: REOPENED
CP2: FALSIFIED AS A USABLE CONVERSATION SURFACE
CP3: PARTIAL — PROCESS PLUMBING ONLY
CP4: FALSIFIED — PURPOSE RELEVANCE NOT IMPLEMENTED
CP5: PARTIAL — PROPOSAL FILE ONLY; ACTION CONTAINMENT NOT ENFORCED
CP6: PARTIAL — NUMERIC MODEL RECHECK ONLY
CP7: BLOCKED
```

## 2. CP0 freeze recomputation against CURRENT files (2026-09-02)

Recipe: per file `path NUL bytes NUL sha256`; recomputed from
`stool/experiments/`. Result: **83 checked, 8 changed, 0 missing.**
The aggregate stored inside the manifest reproduces itself, but that only
proves the manifest was not edited — it says nothing about the tree. The
tree does NOT match the freeze:

| Frozen file | Frozen sha256 | Current sha256 |
|---|---|---|
| ps8-experience/NexaStool4D/Config/DefaultEngine.ini | A715714B128015F13AC3A1C1C07A9C577AD0948EF7365D70191B92A8496CA8A6 | B6F6CD0FB4062BE79D28B41C668950C6B0AFD87A038A3A0F4A57805A7936485A |
| ps8-experience/NexaStool4D/Config/DefaultInput.ini | D91446558095815EF7F015BC5D83EB120F4AB4EB227FEBDCDE18B3629473371B | 2D2C5F1A3AF7E7FC736D56ACE9093BFF3C28F9845E0A21A4B254BC05CA68C761 |
| ps8-experience/NexaStool4D/Source/NexaStool4D/Interaction/NexaStoolHud.cpp | 65B07D81B10229D2F0A786051C9D8879180FCABCF81A75797A1B481F6C129B85 | A2E749EE845E0F9964E44BEBD7EEE3D90B215A4C86A435C118381B19A6CEB6D3 |
| ps8-experience/NexaStool4D/Source/NexaStool4D/Interaction/NexaStoolHud.h | FF47A43766F44D1379F3623C75F6E3A5E08999CAB5BC18FFC4442E7A7E782260 | 6819CB6DB8EF2FFE5F30E9289F77D42FE0334576215F780F64EE313734467A9E |
| ps8-experience/NexaStool4D/Source/NexaStool4D/Interaction/NexaStoolPlayerController.cpp | 7FC6755CAC6DA0B810A1BD6E5A8769249D255974553B324AE75FF688E00F060A | 3F766C8EA274E3977CDDC6952020A295FCCB0CD8B2726A97C338A6ACE149E898 |
| ps8-experience/NexaStool4D/Source/NexaStool4D/Interaction/NexaStoolPlayerController.h | 1D048FD3046FB1DDC025CA07D12E755615F558E695E82AA25D83E8792FCDC2A8 | 425014CDF41CDA6ADF40A394155965AF2D1FC665CBC155EF1D3FDDC6AFC4171E |
| ps8-experience/NexaStool4D/Source/NexaStool4D/Occupant/OccupantPosture.cpp | 97625A1A805C9FD027B30848132777607E1D4DC741FB9AA2BA59A8048559070C | 488F7F645836B3935C46FEF760BCDCD8497D4AC26CB800A2731DAD6FAAA7A242 |
| ps8-experience/NexaStool4D/Source/NexaStool4D/Occupant/OccupantPosture.h | 4CB3E89C23E61F4F44FA4FE9DD230634FC54975F763D4394F89714A71CF2052F | 139C7D4B1A203C88BD1033D5FF718F975B991EA94C755285227DD0967A63ACAB |

Preservation: all 8 frozen versions were re-hashed from `git show HEAD:<path>`
on 2026-09-02 and every one matches its frozen sha256 — the frozen bytes are
fully recoverable; nothing is lost. The uncommitted working tree carries the
modifications. The freeze CLAIM ("later work must not silently alter these
files") was violated by the CP2–CP6 work; this record makes the violation
explicit instead of silent.

## 3. Findings being corrected (owner audit, accepted in full)

1. CP0 was closed without the owner's explicit confirmation, and 8 frozen
   files were modified without a supersession record.
2. The v1.0 contract omitted owner approval gates, usability criteria,
   purpose-to-evidence relevance, executor containment, visible proposal
   preview, and protection against a machine recording itself as the owner.
3. The conversation surface is debug text panels with hidden modal keys, a
   lazily built catalogue that contradicts the evidence panel, and no
   persistent input, buttons, or timeline.
4. There is no Codex/Claude executor; the python executor is unsandboxed and
   the out-of-scope attack WRITES the forbidden file before detection.
5. `RelevantAssessments` returns everything — the accepted purpose does not
   select evidence; the footring answer is privileged by being the only
   adjustable.
6. Action is a JSON file; no versioned proposal state, no scene change, no
   before/after; the boundary is detection, not containment.
7. The verifier re-runs the SAME production assessment path; independence is
   structural only at the include level.
8. The machine qualification flow recorded grants and acceptances as
   `"owner"` — false human-authority evidence in
   `nexa-session-1788324920.jsonl` and `nexa-session-1788325280.jsonl`.
   Those two sessions are hereby marked: every `granted_by:"owner"` and
   author `"owner"` entry in them was produced by automation, not by Nandha.

## 4. Rules in force for the corrective work

Actors: `OWNER_NANDHA` only from direct owner interaction; `MACHINE_TEST_ACTOR`
for the in-app qualification driver; `AUTOMATION_FIXTURE` for unit tests.
No checkpoint closes on green tests alone: each needs code evidence,
adversarial evidence, live application evidence, a human-readable result, and
owner review where specified. CP7 stays BLOCKED until CP0–CP6 corrections are
done AND the owner explicitly approves.

## 5. Status appendix (append below this line only)

- 2026-09-02: record created; corrective work begun (Correction 0 complete).
- 2026-09-02 (later): machine-correctable corrections implemented and tested.
  Suite: 65 tests, 65 passed, 0 failed (`Saved/NexaTests/logs/suite-final.log`).
  The frozen render check still PASSES after all changes
  (`render_check_v11.py`: PASSED, log `rendercheck-regression.log`).
  - Correction 7 (actors): canonical actors in `NexaCoreTypes.h`
    (OWNER_NANDHA / MACHINE_TEST_ACTOR / AUTOMATION_FIXTURE); every
    subsystem entry point takes the actor; the session kind ENFORCES that a
    machine session cannot record the owner (`ActorAllowed`). Live drill
    session `nexa-session-1788335655.jsonl`: every author and every grant is
    MACHINE_TEST_ACTOR; the run log labels acceptance "test scope, NOT owner
    acceptance".
  - Correction 4 (relevance): `RelevantAssessments` placeholder removed;
    purposes record `relevant_evidence_ids` from the human's own words
    (goal + constraints); reasoning narrates "Examining X because your words
    referred to: ..." per assessment; nothing relevant -> clarification +
    exact HOLD. Test `PurposeSelectsWhatIsExamined`: one world, three
    purposes, three different reasonings; the configured repair is not
    privileged.
  - Correction 5 (containment): executors return CANDIDATE writes
    (`FProposedWrite`); the evaluator validates paths BEFORE anything
    exists; only `FProposalBroker` writes, with independent re-validation
    and no partial writes. The outside-write attack now passes by the
    forbidden file NEVER existing - mock, real python process, and direct
    broker attack (`BrokerRefusesHostileBatchOutright`). local_executor.py
    performs no filesystem writes beyond its response file.
  - Correction 6 (verification): `IIndependentCheck` +
    `StoolIndependentCheck` re-derive requirements from frozen inputs on a
    code path disjoint from the production model (source-scan enforced);
    production, independent and proposal must all agree; new attacks
    wrong-unit, wrong-target, missing/lying independent check all caught
    (`AttackWrongUnitAndWrongTargetCaught`,
    `NoAcceptanceWithoutIndependentAgreement`). Acceptance now writes a
    versioned `proposal-state-vN.json` via the broker with a read-back
    check (`AcceptanceCreatesVersionedProposalState`); the proposed footring
    is drawn in the scene (ProposedChangeColor, palette-disjoint) before
    and after acceptance.
  - Correction 3 (interpretation): interpreter interface takes the full
    request (expression, history, purpose, constraints); readings carry
    standing CONFIDENT/TENTATIVE/REFUSED, ambiguities, and an explicit
    refusal; the matcher is labelled STRUCTURAL_FALLBACK in every reading
    (`FallbackInterpreterHonestAboutItself`, probed with unseen paraphrases
    and an unrelated request).
  - Correction 2 (surface): Slate conversation panel (persistent history,
    always-visible input + Send, per-decision buttons, authority preview
    with what/why/where/executor/verification, proposal review with
    before/after and consequences, evidence drawer closed by default);
    camera buttons Home/Top/Side/Fit; legacy debug dump hidden by default
    (F9 toggles); catalogue built at custody verification, ending the
    "0 verified" contradiction; screenshots at 1280x720 / 1600x900 /
    1920x1080 in `Saved/NexaTests/ui/`. Capture modes keep the frozen HUD
    and framing exactly (render check passed).
  - Correction 1 (contract): v1.1 DRAFT written as
    `nexa/contract/NEXA-LOOP-CONTRACT-v1.1-DRAFT-UNAPPROVED.json` -
    presented, NOT frozen, NOT hashed; owner decision PENDING.
  Remaining owner-only gates (work stops at these): approve or revise
  contract v1.1; walkthrough of the new surface (the seven questions in the
  contract's usable_interface section); decide on OS-level executor
  sandboxing and on Codex/Claude credentials/network authorisation; then,
  and only then, CP7. CP0's freeze supersession also awaits the owner's
  word on how the 8 modified files are to be recorded (supersession
  manifest v1.1 proposed, not written without approval).

- 2026-09-02 (second owner audit, live use): the owner typed a real sentence
  ("i don't know the name of the stool part...") and the apostrophe opened
  UNREAL'S GAMEPLAY DEBUGGER over the product; the corrections above did NOT
  legitimately close the reopened checkpoints. New counter-evidence accepted
  in full. The status in force is now:

  ```text
  CP0: REOPENED
  CP1: REOPENED — v1.1 remains an unapproved draft
  CP2: FALSIFIED — unreadable UI and input leakage into Gameplay Debugger
  CP3: PARTIAL — fixed mechanical executor only; no general command execution
  CP4: PARTIAL — catalogue relevance exists, but natural and spatial relevance does not
  CP5: PARTIAL — candidate-write broker exists; process is not OS-sandboxed
  CP6: PARTIAL — verification covers a narrow numerical stool adjustment
  CP7: BLOCKED
  ```

  The 65 passing tests remain evidence only for their narrow assertions.
  None proves: the owner's actual prompt works; apostrophes are safe;
  processing is visible; the UI is readable; pen selection exists; colour
  changes work; size changes work; visible objects can be explained.
  Contract v1.1 stays a draft and is NOT to be approved or frozen.

  Corrective roadmap now in force (owner, 2026-09-02): checkpoints
  A (input integrity), B (accessible conversation surface), C (visible
  processing lifecycle), D (spatial pen + semantic grounding), E (intent
  and capability routing), F (real action capabilities), G (executor OS
  containment), H (held-out human proof). Immediate work: A, then B, then
  C, in order, each with its expected behaviour FROZEN before
  implementation (`nexa/docs/CHECKPOINT-A/B/C-EXPECTED-v1.0.md`).
  Anti-infinite-loop rules apply: one test uses the owner's exact failing
  sentence, another uses unseen wording; a failed run stays failed in this
  history; every retry names the failed assertion and the intended code
  change; unit tests never override a failed human walkthrough; a missing
  capability is recorded as HOLD — CAPABILITY_MISSING, never polished
  around. Capabilities NOT yet implemented, recorded as such: spatial pen
  (D: HOLD — CAPABILITY_MISSING), intent operations beyond the structural
  cue set (E: HOLD — CAPABILITY_MISSING), presentation/dimension change
  executors and object explanation (F: HOLD — CAPABILITY_MISSING),
  OS sandbox (G: owner-gated design pending).

- 2026-09-02 (checkpoints A/B/C, machine-side): implemented against the
  frozen expected-behaviour records; 72/72 tests
  (`Saved/NexaTests/logs/suite-cpABC-final.log`). A: GameplayDebugger
  disabled in the uproject (NEW 9th freeze mismatch, sha
  80D5A382...E840E4 -> 58AD5223...D091F5, recorded here, not silent);
  Slate focus drives typing protection; verbatim round trips proven with
  the exact failing sentence and unseen unicode. B: surface rebuilt to the
  style floors (16/19 px, 44 px buttons, responsive 35% panel, status on
  top, message cards, input under the conversation); drag-resize NOT
  implemented (three width presets instead - recorded). C: explicit
  operation states committed before their work runs; VERIFYING and
  RECEIVED proven as real paintable states; cancel-in-flight recorded with
  its actor; transitions logged with elapsed time; live drill trail clean.
  The pre-fix drill failure (session workspace collision, honestly
  refused by the no-physical-writes check, fixed with session-scoped
  workspaces) is on checkpoint C's ledger. A, B and C all REMAIN OPEN
  pending the owner's live walkthrough - machine assertions close nothing.

- 2026-09-02 (checkpoint E, machine-side): the owner's live session
  `nexa-session-1788343536.jsonl` showed NEXA answering a plain question
  ("i want to know what is the length of stool") with "these words meant
  nothing to me" while holding 8 verified quantities, and the human's own
  message rendering as an empty card. Both accepted as failures and both
  now on checkpoint E's ledger. Built: intent ROUTING (question /
  inventory / unsupported-capability / evaluate-improve), a domain-free
  answer composer in Nexa/Core, an accountable FAnswerRecord (an answer
  with no evidence and no named gap is refused by the store), the exact
  capability-missing HOLD sentence, wider catalogue vocabulary, and the
  scroll-after-layout fix. 76/76 tests; render check PASSED; live drill
  answered "what is the height of the seat?" with the verified 0.680 m and
  its provenance. Perf still reports budget_met=false on this machine
  after back-to-back builds (min 21.72 fps) - reported, not hidden.
  CP2/CP3/CP4 remain as reopened above; checkpoints A, B, C and E are all
  machine-side done and ALL REMAIN OPEN pending the owner's live
  walkthrough. D, F, G, H not started: HOLD - CAPABILITY_MISSING.

- 2026-09-02 (launcher + surface): the owner objected that a PARAMETER was
  being asked of him (`nexa-stool.cmd verify`) after he had said
  everything must come under the one command. Accepted: the launcher's
  plain invocation now does EVERYTHING - build, launch, wait while the
  session is used, and then run the full verification on the now-idle
  machine (which also removes the machine-state noise that kept making
  perf report budget_met=false). The optional words remain for machine
  use and are documented as never needed. Panel rebuilt to a phone-chat
  shape (see checkpoint B's ledger) with a drag-resizable edge; a real
  defect (panel covering 60% of the screen from a construct-time viewport
  size) was caught by screenshot and fixed. 76/76 tests.

- 2026-09-02 (walls 2 and 3, capability F.1): the owner chose "explain the
  thing I am pointing at" as the second capability. Built read-only:
  universal `ISubjectCatalog` in Core, the stool's 20+ visible subjects with
  honest categories, `ExplainSubject` routing, pointing wired from both
  click paths, and every explanation recorded as an accountable answer.
  Full record: `nexa/docs/CHECKPOINT-F1-EXPLAIN-SUBJECT-RECORD-v1.0.md`.
  Two REAL defects were exposed by running it and are recorded there: the
  substring trap ("declared" containing "red" produced a false colour HOLD)
  and cumulative conversation reading (an old size word reclassified a new
  question). Both fixed through ONE shared word-boundary matching rule in
  `NexaCoreTypes` plus newest-words-first routing. 82/82 tests; render check
  PASSED; live drill explains a clicked part correctly. Checkpoint F.1
  REMAINS OPEN pending the owner's live review, as do A, B, C and E.

- 2026-09-03 (capability F.2, directed change with undo/history): one
  existing action - the footring height - now proves the complete loop:
  human intent -> precise modification -> visible before/after ->
  consequences -> independent verification -> acceptance -> iterative
  refinement -> undo/history. Architecture: a never-mutated declared
  context plus an effective-context overlay carrying accepted proposal
  values; ALL computation reads the effective context; the declared
  record and baseline bytes never move. A directed value runs the SAME
  loop as a derived one; verification changes meaning (fidelity,
  admissibility, truthful before/after over every assessment,
  protective hold). Undo/redo are full loop runs creating NEW versions -
  nothing is ever deleted. Full record:
  `nexa/docs/CHECKPOINT-F2-DIRECTED-CHANGE-RECORD-v1.0.md`. Three REAL
  defects/discrepancies were exposed by running it and are on the F.2
  ledger: verb-as-target ("raise it" landed on the seat-travel absence),
  the missing "make ... higher" verb form, and the frozen script's 0.31
  example number colliding with the domain's foot-contact tolerance -
  answered, per frozen rule 4(c), by an explicit HOLD naming the trade,
  which the live drill now proves alongside the accepted 0.35 and the
  undo to 0.330. 86/86 tests; render check PASSED; live drill
  f2-drill2 (nexa-run-1788418313). Checkpoint F.2 REMAINS OPEN pending
  the owner's live walkthrough, as do A, B, C, E and F.1.

## Appendix 2026-09-05 (checkpoint R0.1): the status this record was missing

The owner's audit of 2026-09-05 found this record stale: it stated D, F, G
and H as not started, later appended F.1 and F.2 work, and then stopped at
the 2026-09-03 F.2 entry - so the 2026-09-04 lettered-options work existed
only in the separate F.2 record. This appendix closes that gap. It does not
rewrite anything above it.

THE THREE CHECKPOINT SYSTEMS ARE SEPARATE AND ARE NOT TO BE MIXED:

1. Founding roadmap Stages 1-7. Stage 7 is NOT complete under its own
   definition, which requires measured results across a predefined real-user
   sample. What exists is a bounded, non-evaluated proof of concept. That is
   not founding Stage 7.
2. Purpose-to-reality P2R-01..10. P2R-03..09 have research closures, some
   explicitly UNDERDETERMINED, ending in an accountable HOLD. P2R-10 remains
   NOT STARTED - BLOCKED. The stool implementation has entered
   proposal/action/reconciliation territory as a BOUNDED EXPERIMENT; that is
   NOT a P2R-10 closure and must never be recorded as one.
3. Stool corrective checkpoints A-H, below.

STOOL CHECKPOINT STATUS, 2026-09-05:

  A  input integrity           machine-side done - OWNER-OPEN
  B  conversation surface      machine-side done - OWNER-OPEN
  C  visible operation state   machine-side done - OWNER-OPEN
  D  spatial pen               NOT IMPLEMENTED. Pointing means clicking.
                               No stroke record, no lasso, no subject
                               highlight, the occupant and overlays cannot
                               be clicked. Roadmap checkpoint R2.
  E  intent operations         machine-side done - OWNER-OPEN
  F1 explain the pointed thing machine-side done - OWNER-OPEN
  F2 directed change + undo    machine-side done - OWNER-OPEN, including the
                               2026-09-04 lettered-options work (an
                               out-of-reach instruction is answered with
                               concrete pickable options, each carrying its
                               own consequence; a pick runs the ordinary
                               loop). Record:
                               CHECKPOINT-F2-DIRECTED-CHANGE-RECORD-v1.0.md
                               and its addendum.
  G  OS containment            NOT IMPLEMENTED. Roadmap checkpoint R6.
  H  held-out human proof      NOT IMPLEMENTED. Roadmap checkpoint R8.
  CP7                          BLOCKED.

WHAT THE MACHINE EVIDENCE DOES AND DOES NOT ESTABLISH: 88/88 tests pass
(2026-09-05, with the drive boundary applied). That is a NARROW,
STOOL-SPECIFIC MACHINE PROOF. It does not establish general language
understanding, spatial communication, general action, real-world
reconciliation, or human usability. A concrete demonstration of why: the
88/88 suite did NOT detect a user-visible self-contradiction in the option
flow that the owner found by reading one screenshot (roadmap checkpoint R1).
That is the standing reason machine tests never close a checkpoint.

KNOWN DEVIATIONS FROM THE FOUNDING VISION, accepted as stated in the
owner's 2026-09-05 roadmap: (1) the stool became the centre rather than one
bounded domain workspace; (2) action plumbing was demonstrated before the
human-facing middle; (3) general interaction is a labelled word-matching
fallback; (4) governance and implementation drifted apart. The R-series
checkpoints exist to correct these in order.

GOVERNANCE: see CHECKPOINT-R0-TRUTHFUL-GOVERNANCE-RECORD-v1.0.md for the
freeze recomputation (83 checked, 0 missing, 16 mismatched, 16 of 16
recoverable), the deleted-log explanation (254 files, all in stool/logs,
all recoverable, pruned by the application's own documented 2-day
retention), and the measured C-drive boundary. R0 is PREPARED, NOT CLOSED:
it awaits the owner's approval, the contract v1.1 decision, and a source
checkpoint that only the owner may commit.

## Appendix 2026-09-05 (second): the R-series, machine-side

The owner's roadmap of 2026-09-05 set the immediate order as R0, then R1,
then R2, and said explicitly not to go further yet - no observation
provider, no external executor, no additional stool actions. All three are
machine-side complete and NONE is closed: each one's own pass condition
needs the owner.

  R0  truthful governance     PREPARED - awaits owner approval, the
                              contract v1.1 decision, and a source
                              checkpoint only the owner may commit.
                              Record: CHECKPOINT-R0-TRUTHFUL-GOVERNANCE-
                              RECORD-v1.0.md. Freeze recomputed (83
                              checked, 0 missing, 16 mismatched, 16 of 16
                              recoverable from git HEAD); a PROPOSED v1.1
                              supersession written without touching v1.0;
                              the 254 deleted logs explained (the
                              application's own documented 2-day
                              retention) and all 254 recoverable; the
                              C-drive boundary MEASURED and resolved in
                              three classes, with one real violation
                              recorded (direct builds bypassed the
                              launcher's redirection) and one C: write
                              that was ours found and stopped (the Epic
                              Online Services plugins, which this
                              application has no use for: ~50 C: files per
                              run became 10).
  R1  the pick contradiction  MACHINE-SIDE COMPLETE - the option pick no
                              longer announces an option and calls it
                              unreadable in the same breath. Three new
                              tests whose assertions are mostly NEGATIVE,
                              because the 88-test suite had passed while
                              the product contradicted itself on screen.
                              Standing constraints survive a pick; a bare
                              letter inside a longer sentence is no longer
                              read as a choice. Owner must confirm the
                              transcript reads clearly.
  R2a the bottom-left buttons MACHINE-SIDE COMPLETE - Fit was identical to
                              Home (it reframed and then threw the angle
                              away), the toolbar sat UNDER the panel in Z
                              order, and the buttons ignored checkpoint
                              B's size floors. All three fixed; the preset
                              rules are now pure functions with tests.
                              Owner must click each of the four.
  R2  the spatial pen         MACHINE-SIDE COMPLETE - checkpoint D, never
                              built, now exists: pen mode, a visible
                              persistent stroke, an accountable stroke
                              record (normalised coordinates, actor, time
                              and the full view), ray/region resolution
                              with confidence and ambiguity, a visible
                              subject highlight, clear/undo, and NEXA
                              ASKING when a stroke covers more than one
                              thing. The occupant's limbs and the
                              analytical overlays are referenceable for
                              the first time - both were listed as
                              honest limits in the F.1 record. All six
                              frozen held-out cases pass. THREE
                              correction cycles are recorded, including
                              rule 7 being invoked to stop tuning and
                              review the architecture. Owner must draw
                              with it live.

101/101 tests pass; render check PASSED. Per rule 5 that closes nothing.

- 2026-09-05 (owner live R2 counter-evidence): session
  `nexa-session-1788603223.jsonl` records a stroke resolved as the combined
  centre of mass, followed by the owner's tentative suggestion that the
  circled orange part might be the seat. NEXA silently replaced the spatial
  result with the word-matched seat and explained it. R2 is therefore
  **REOPENED / FALSIFIED BY OWNER LIVE USE**. R3 starts by making conflicting
  spatial and language references visible and requiring clarification; the
  failed session remains evidence and no machine count supersedes it.
R3 to R8 are NOT started, in line with the roadmap's own instruction to
resolve R0-R2 first.

## Appendix 2026-09-05 (third): owner directed continuation through R8

The owner subsequently directed that work must not pause at R0-R3 and must
continue in order through R8. This authorizes continued machine-side
engineering; it does not authorize a machine to approve a contract, impersonate
the owner, close a human walkthrough, or bypass a safety HOLD.

The superseding status is recorded in
`R0-R8-CORRECTED-ROADMAP-AND-STATUS-2026-09-05.md`. In summary: R0 OPEN; R1
and R2a prior machine evidence only; R2 REOPENED/FALSIFIED; R3 PARTIAL source
authored; R4 PARTIAL source authored with a newly exposed missing
reconciliation-record defect; R5 PARTIAL capability inventory with colour and
seat-size honestly unavailable; R6 SAFE HOLD because the unsandboxed process
adapter is now unavailable to product use; R7 interface authored but no
provider integrated; R8 prepared, unapproved and not run.

No newer test count is asserted. The latest 103/103 evidence predates these
source changes, and Unreal was not launched because its measured residual
C-drive writes violate the owner's literal boundary.

## Appendix 2026-09-06: contract v1.1 APPROVED by the owner; R0 mechanical pass

- Owner decision (verbatim, chat, 2026-09-06): *"My decision on Contract v1.1 is:
  APPROVE."* Receipt: one owner-authored line in the harness transcript
  `D:\claude-config\projects\d--personal-project-NEXA-4\7e3fb645-949f-4572-9ed6-d942286b715e.jsonl`.
- Executed by machine per the draft's own approval note: frozen as
  `nexa/contract/NEXA-LOOP-CONTRACT-v1.1.json`, sha256
  `6AEA1775EF40B26533F6F53881B2F06BA4E1703D3DD430BDBB2AF6F27B29C2D1`, pin
  `NEXA-LOOP-CONTRACT-v1.1.sha256`; draft left unchanged; `added_requirements`,
  `carried_forward_from_v1_0` and `supersession` verified identical to the draft.
  v1.1 is the governing contract from 2026-09-06; v1.0 (`88BDE005…21C68`) is history.
- Owner also explicitly allowed Unreal's unavoidable engine profile/state files on C:,
  moved the Claude store to D: (`CLAUDE_CONFIG_DIR`, verified live), and committed
  `5ed296d` (parent = frozen source `f7c60cd`).
- R0 mechanical pass complete (`nexa/tools/r0-mechanical-verification.ps1` →
  `nexa/docs/R0-MECHANICAL-VERIFICATION-2026-09-06.json`): 16/16 frozen files and
  254/254 frozen-era logs recoverable from `f7c60cd`; manifest self-reproduces;
  supersession v1.2 proposed, bound to `5ed296d`, unapproved. Remaining genuine owner
  decisions: D1 supersession v1.2, D2 evidence-log custody (`Saved/` is git-ignored),
  D3 approve the R0 package. R0 stays `HOLD — GOVERNANCE_NOT_APPROVED` until then.
  Record: `CHECKPOINT-R0-GOVERNANCE-PACKAGE-FOR-OWNER-DECISION-v1.0.md`.

## Appendix 2026-09-06 (Phase 0 product reset — terminal for this record)

The owner redirected the programme: *"we move away from the goal … work exact in this
order … complete till phase 1 then only stop."* Phase 0 of the new plan: finish the
minimum R0 record, freeze the stool as historical research, stop stool features and
governance expansion, write the generic 4D creation contract, define real time /
generic / editable / 4D measurably.

- R0 finalised in its honest state: D2 decided (hash-only); D1 and D3 **not decided**;
  verdict `HOLD — GOVERNANCE_NOT_APPROVED`. No decision inferred.
- R1–R8 not executed. The whole stool programme (PS0–PS11, A–H, R0–R8, loop contracts
  v1.0/v1.1) is FROZEN AS HISTORICAL RESEARCH:
  `stool/docs/STOOL-HISTORICAL-FREEZE-2026-09-06.md`, bound to commit `5ed296d`.
- This record receives no further appendices. Work continues in `nexa4d/` under the
  generic 4D creation contract (draft, owner approval pending).
