# Stage 7 decision register

**Status:** OPEN — planning decisions only  
**Date opened:** 11 August 2026

| ID | Decision | Current state | Required by | Owner/action |
|---|---|---|---|---|
| D1 | Acceptance-independent reviewer route | **ROUTE 2 — FOUR-PANEL POC; FULL C4 CLAIM WITHDRAWN; POOJA BACKUP QUALIFIED** | before C4 | Abhay committed 4/75 panels and 4/105 judgments, all recorded PASS. The owner intentionally ended the run and withdrew its full 105-judgment acceptance claim. The artifact demonstrates only the bounded panel-review workflow; C4 and C9 did not pass. |
| D2 | Private-current-record completion rule | **CLOSED FOR C1 — RECORDED IN UNSEALED PROTOCOL** | complete for C1; controls still require C8/C9 review and seal | public result is separate; Stage 7 cannot close without 3 authorized trials unless an owner-approved pre-seal amendment changes the condition |
| D3 | Implementation/external-service boundary | **LOCAL-ONLY/NO-NETWORK BOUNDARY SELECTED; EVALUATED IDENTITIES OPEN** | before C7 build and C9 | public inventory complete; evaluated build/model/config/dependency lock and OCR parity identities must be created and pinned; all current components are private-record ineligible |
| D4 | Final truth-set size above the minimum 200 | **CLOSED — EXACTLY 250; REVIEW LOAD FROZEN** | complete before first truth row | expect 60-70 critical; review all critical plus deterministic 20% non-critical sample, minimum 32; use two-sided 95% Wilson intervals |
| D5 | Human recruitment channel and compensation | **PLAN AUTHORED; OWNER AUTHORIZATION/REAL CANDIDATES OPEN** | before C8 readiness | 18-screen/12-eligible funnel, 3+3+3 plus perspective reserves and replacement rules drafted; channels, window, compensation, custodians, enrolment and private-record permissions still require approval/evidence |
| D6 | Human evidence-review interface | **TARGETED PANEL REVIEW SELECTED** | before C3 authoring and C4 review | supply source-hashed evidence panels; human judges claims; originals remain available for exceptions and spot checks |
| D7 | Truth-set author versus implementation separation | **INCIDENT HOLD — REPLACEMENT IMPLEMENTATION CONTEXT REQUIRED** | before evaluated implementation/run | current Codex context was exposed to held-out authoring material on 12 August 2026 and is removed from evaluated implementation; EC-01 must reseal under incident custody |
| D8 | Stage 7 implementation depth | **SAMPLE-LEVEL PROOF OF CONCEPT; DEEP HARDENING DEFERRED** | before further C6 implementation | prove the smallest end-to-end evidence, relationship, authority and honest-HOLD behavior on the frozen sample; do not build production-scale, distributed or scenario-general infrastructure now; existing thresholds and blocked states remain visible |

## Change rule

Every decision records its evidence, decider, date and effect. After C9, a material
decision change invalidates the sealed evaluation version; it cannot be edited in
place or used to reinterpret observed results.

## D8 proof-of-concept proportionality decision — 12 August 2026

The owner directed Stage 7 to remain a proof of concept over the selected sample.
Future samples and scenarios may change the required graph shape, authority model,
integration boundary and performance profile, so deeper implementation now risks
overfitting and throwaway work.

Accordingly:

- preserve the frozen truth, scoring, custody and anti-bias controls;
- prove only the smallest complete path from question through evidence and
  relationships to a bounded answer, including explicit missing-evidence and
  authority/closure HOLD behavior;
- do not presently implement the one-million/ten-million scale paths, distributed
  delivery/partition architecture, hard process containment, or an invented
  "typical" graph population;
- retain the Phase 2A contract and seal for later use, but do not start its
  component implementation or measured run under this decision;
- keep C6 `OPEN / NOT PASS` and C9 fail closed. Deferral is not a benchmark pass and
  does not weaken or delete any Stage 5 threshold; and
- treat any later sample/scenario as a new versioned evaluation package. A Herschel
  proof does not establish general production readiness.

## D1 decision record — 11 August 2026

Nandha explicitly selected **"Route H (separate human reviewer) not ai"**.

The acceptance-independent reviewer must therefore be a human who:

- did not author the truth set, prompts, expected answers, scorer or evaluated slice;
- is not Nandha and is not the implementation lead;
- can inspect the relevant retained primary evidence and judge source-to-row fidelity;
- declares prior exposure, conflicts and any relationship to the project;
- receives no evaluated NEXA output before completing the sealed review record;
- agrees to the project-local confidentiality, access and retention rules; and
- signs the critical-row review and the pre-seal acceptance-review record.

AI may assist with non-authoritative mechanical checks, but no AI output can replace
the Route H review or sign-off. Route selection, reviewer acceptance and targeted-
panel readiness are complete; C1 has passed.

## D1 staffing update — 11 August 2026

Nandha named **Abhay** as the separate human reviewer and directed that every request
to him remain short, simple and robust. The approved reviewer brief is
`STAGE-7-HUMAN-REVIEWER-BRIEF-ABHAY-v0.1.md`.

Naming is not acceptance. Abhay has now confirmed the four declaration items in that
brief. His review must use `PASS`, `FIX` or `HOLD`, cite the supplied panel ID, and
avoid unsupported narrative.

## D1 declaration received — 11 August 2026

Abhay confirmed all four required conditions:

> YES — I confirm all four conditions. I did not author the truth set, prompts,
> scorer, or NEXA implementation; I have not seen evaluated NEXA answers; I will keep
> the supplied material private and disclose any conflict or prior exposure; and I
> will personally perform the review without delegating judgment to AI.

The declaration is accepted. Independence, prior-output exposure, confidentiality and
human-only judgment are confirmed. Abhay subsequently confirmed that he can review
prepared evidence panels and open the original source only when necessary. D1 is
staffed for the original C1 route decision, and the D2 private-record rule was
subsequently recorded. C4 qualification remains separately open.

That declaration establishes honesty and availability, not task skill or informed
consent to the now-known workload. Before C4, Abhay must pass four calibration panels,
freshly accept 105 judgments in 75 panels (estimated 5-9 active hours), and have a
named qualified backup. Pooja's declaration and workload consent are accepted. Her
first fresh calibration established 4/4 substantive skill but bypassed timing; the
non-reused second set then passed timed qualification at 3/4, caught the subtle
authority/status overclaim, made zero unsafe critical PASS judgments and raised no
rapid/uniform timing flags. Pooja now counts as the qualified backup. Route H remains
selected; C4 still requires Abhay's main review and remaining pre-open controls.

## D6 targeted-review decision — 11 August 2026

Nandha rejected a process that would require Abhay to reopen the corpus, find every
passage and manually read all PDFs or all truth rows. Stage 7 therefore applies the
NEXA operating principle during evaluation preparation:

> NEXA does the searching and evidence assembly. The human does the judgment.

For acceptance review, the evaluation custodian—not the evaluated NEXA build—must
prepare deterministic, source-hashed evidence panels under
`STAGE-7-TARGETED-HUMAN-REVIEW-PACKET-SPEC-v0.1.md`. Abhay reviews all critical rows
and only the pre-registered non-critical sample, grouped by unique source passage.
The original PDF remains authoritative and is opened for ambiguity, contradiction,
missing context and pre-registered fidelity spot checks.

## D2 protocol record — 11 August 2026

The unsealed `STAGE-7-HUMAN-PROTOCOL-v0.1-DRAFT.md` now states that the public proof
is separately reportable, three authorized private-record trials remain required for
Stage 7 completion, private results cannot repair a public failure, and unavailable
records leave Stage 7 `BLOCKED/INCOMPLETE`. Only an owner-approved amendment made
before sealing may change that condition; no post-result waiver is allowed. D2 is
closed for C1. The draft does not pass C8 or authorize any human or private-data run.

## D4 size, interval and review-load record — 11 August 2026

D4 is frozen at exactly 250 unique atomic units. Expected critical content is 60-70
rows (24-28%), with a 50-75 alert band; this is not a cap. Abhay reviews every critical
row plus a deterministic 20% non-critical sample, minimum 32. The report uses two-
sided 95% Wilson score intervals without continuity correction; the exact-count gate
still controls pass/fail. Full details are in
`STAGE-7-D4-TRUTH-SET-SIZE-AND-REVIEW-LOAD-v0.1.md`.

## D7 separation decision — 11 August 2026

Nandha approved the recommendation that the current Codex context remain
implementation-side. A separate clean-context actor authors the held-out truth set;
Abhay remains the human acceptance-independent reviewer. The implementation-side
context declares that it selected the 14-file C2 package and authored the neutral
navigation index, but has seen no truth rows or evaluated output. To prevent that
curation from becoming the answer-key scope, the truth author must perform a full pass
over all ten semantic PDFs before receiving the index and must satisfy the outside-
locator diversity gate. The four XLS files are exchange fixtures, not semantic truth
sources.

## D7 exposure incident — 12 August 2026

A repository search attempted to exclude `held-out/**`, but the glob did not exclude
Windows backslash paths. Truncated output exposed held-out candidate-discovery snippets
and authoring-tool fragments to the current Codex context. The material fact is the
held-out authoring exposure; the state of evaluated output is not mitigating evidence.
EC-01 classified the implementation context as contaminated.

This context is removed from NEXA implementation, tuning, debugging, scoring and
evaluated execution. The existing C3 package is preserved in external quarantine under
`STAGE-7-HELD-OUT-RELOCATION-MAP-v0.1.md`. The quantified audit found zero overlap
between the 11 known printed draft candidates and the frozen 250 rows; chronology
shows the public controls and clean-authored candidate predated IR-01. The candidate
therefore survives without re-authoring, but a clean replacement implementation
context remains required before evaluated work resumes.
