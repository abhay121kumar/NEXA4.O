# Stage 7 decision register

**Status:** OPEN — planning decisions only  
**Date opened:** 11 August 2026

| ID | Decision | Current state | Required by | Owner/action |
|---|---|---|---|---|
| D1 | Acceptance-independent reviewer route | **CLOSED — ROUTE H; ABHAY READY** | complete | Abhay confirmed independence/confidentiality and targeted-panel readiness on 11 August 2026; AI-only review is excluded |
| D2 | Private-current-record completion rule | **CLOSED FOR C1 — RECORDED IN UNSEALED PROTOCOL** | complete for C1; controls still require C8/C9 review and seal | public result is separate; Stage 7 cannot close without 3 authorized trials unless an owner-approved pre-seal amendment changes the condition |
| D3 | Implementation/external-service boundary | **OPEN** | before technology selection and C7 build | identify/pin components, data exposure and private-record eligibility |
| D4 | Final truth-set size above the minimum 200 | **OPEN** | before C3 completion | justify size and interval method without looking at evaluated output |
| D5 | Human recruitment channel and compensation | **OPEN** | before C8 readiness | identify reachable pools, permissions, attrition reserve and conflicts |
| D6 | Human evidence-review interface | **TARGETED PANEL REVIEW SELECTED** | before C3 authoring and C4 review | supply source-hashed evidence panels; human judges claims; originals remain available for exceptions and spot checks |

## Change rule

Every decision records its evidence, decider, date and effect. After C9, a material
decision change invalidates the sealed evaluation version; it cannot be edited in
place or used to reinterpret observed results.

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
the Route H review or sign-off. Route selection is complete; reviewer acceptance and
screening remain open, so C1 has not yet passed.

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
closed. Before C1 passes, the D2 private-record rule must still appear in the
human-protocol draft.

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
