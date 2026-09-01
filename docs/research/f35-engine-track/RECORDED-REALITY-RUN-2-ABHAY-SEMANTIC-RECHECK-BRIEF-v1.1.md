# Recorded-reality Run 2 — Abhay semantic recheck brief v1.1

**Status:** PREPARED — NOT YET RELEASED  
**Scope:** Run 2 only; 11 bounded judgments  
**Purpose:** acceptance-independent predicate-to-evidence review  
**Stage 10:** blocked regardless of this brief until a later owner closure decision

## What is being reviewed

Review the non-promotable candidate package:

`experiments/stage9/recorded-reality-run-2/run-v1.1/RUN2-SEMANTIC-CORRECTION-CANDIDATE-v1.1.json`

SHA-256:
`4D80C81DD2EC4B5035DCE6E2F448D922563ACDEF9EDD0F712CFB5B586A81CB94`

The mechanical controls already rechecked source hashes, 8 exact quotations against
fresh PDF extraction or retained HTML bytes, and 4 declared corpus scans. They do not
decide whether a predicate follows from its evidence. That semantic judgment is the
work requested here.

## Source boundary

Use only these retained D-drive source bytes:

1. `evidence/stage-9/recorded-reality-run-2/source-custody/approved-sources/R2-S01-AIR-COMBAT-COMMAND-F35-LIGHTNING-II-MAR-2023.pdf`
2. `evidence/stage-9/recorded-reality-run-2/source-custody/approved-sources/R2-S02-RTX-PRATT-WHITNEY-F135-PAGE.html`
3. `evidence/stage-9/recorded-reality-run-2/source-custody/approved-sources/R2-S03-GAO-22-104678-F35-ENGINE-SUSTAINMENT.pdf`

Do not search the internet, add sources, infer restricted status, or ask an AI to make
the judgments. Keep the material private and disclose any new conflict or prior
exposure before reviewing.

## Judgment rule

For every assertion, record exactly one:

- `ACCEPT` — the predicate is a bounded material restatement of the cited evidence,
  and its limitations prevent a stronger meaning;
- `CORRECT` — identify the unsupported wording and provide the smallest bounded
  correction; or
- `REVIEWER_HOLD` — identify what prevents a responsible judgment.

Candidate labels in the JSON are not expected answers. They remain blocked until this
review and a separate owner decision.

## Eleven checks

For `R2A-001` through `R2A-008`, check the predicate against every cited exact quote,
page, source role, time boundary and stated limitation. In particular, do not collapse
the F135 family into one exact configuration across F-35A/F-35B/F-35C.

For `R2A-009`, check that the assertion reports only the exact zero-hit scan results
and leaves the presence or absence of design-grade data `UNDETERMINED`.

For `R2A-010`, check that the phrase scan and MIME composition do not become a claim
that a virtual working model does not exist or is absent.

For `R2A-011`, check that omission of a legal-access authority supports only
`LEGAL_ACCESS_STATUS_UNDETERMINED`, never permission or restriction.

Finally check that source date, family/variant, present-state, design-grade,
feasibility, manufacturability, legal-access and release boundaries remain visible.

## Reply template

```text
R2A-001 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-002 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-003 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-004 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-005 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-006 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-007 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-008 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-009 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-010 — ACCEPT | CORRECT | REVIEWER_HOLD — reason
R2A-011 — ACCEPT | CORRECT | REVIEWER_HOLD — reason

Boundary check — PASS | HOLD — reason
I used only the three retained sources, made no edits, and made these judgments myself.
```

This reply will not close Run 2. After it is preserved and checked against the frozen
candidate hash, the owner separately decides whether Run 2 closes, needs correction,
or remains underdetermined. No later-stage conclusion is inherited from v1.0.
