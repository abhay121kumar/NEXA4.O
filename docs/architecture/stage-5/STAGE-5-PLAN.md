# Stage 5 plan

> **Historical v0.1 record — superseded for approval.** Use the
> [v0.2 plan](v0.2/STAGE-5-PLAN-v0.2.md) and current architecture baseline.
> This file is retained below for provenance, not current approval.

**Status:** FROZEN BASELINE v0.1 - Stage 5 open pending owner review
**Generated from:** [`STAGE-5-MACHINE-RESULT.json`](STAGE-5-MACHINE-RESULT.json) (SHA-256 `6CD6E3A855E6D83F6EBF09E65C575E64`)
**Run package:** [`STAGE-5-RUN-PACKAGE.json`](STAGE-5-RUN-PACKAGE.json)

> Every figure in this document is read out of the machine result. It is not transcribed by hand.


## 1. Opening record

Created only on the owner's instruction to start Stage 5.

| Item | Value |
|---|---|
| Stage 4 status | APPROVED AND CLOSED BY NANDHA, 9 August 2026 |
| Stage 5 purpose | design the real architecture from what Stage 4 proved and disproved, and write versioned component contracts |
| Completion condition | contracts and architecture reviewed and approved by the owner, with every contract clause traced to evidence, a charter principle, or an explicit open-risk marker |
| Stage 6 status | not started; product-domain selection has not begun |
| Benchmark policy | benchmark questions are written now; most benchmarks run later, when implementation choices exist |

**Stage 5 is architecture and contracts, not production implementation.** Explicitly excluded: production implementation, database/language/UI selection, product-domain selection, the BRD, human usability research, exchange testing.

## 2. Frozen working plan

### Inputs

- docs/charter/FOUNDING-CHARTER.md (locked, unmodified)
- docs/charter/EXECUTION-ROADMAP.md (locked, unmodified)
- docs/research/STAGE-1-FOUNDATIONAL-RESEARCH.md
- docs/cases/STAGE-2-*.md
- docs/design/STAGE-3-PROVISIONAL-DESIGN.md (v0.4 approved)
- docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md and runs/

### Outputs required

- findings and failed-assumptions register
- revised architecture
- contract catalogue
- benchmark-question list
- clause-level traceability matrix
- open-risk register
- Stage 5 review

### Review order

evidence ledger -> failed assumptions -> candidate decisions -> responsibilities -> architecture -> contracts -> invariants -> walkthroughs -> adversarial review -> benchmarks -> traceability -> integrity audit -> freeze -> owner review

### Traceability rule

every clause traces to a charter principle, Stage 1-4 evidence, or an explicit open risk; an untraced clause is removed, justified, or marked open risk

### Acceptance

all walkthroughs pass with zero boundary bypasses; all adversarial cases hold; all integrity conditions pass; every clause traced; every injected fault turns a named check red without crashing

### Rejection

any integrity condition fails, any clause is untraced, any benchmark lacks a numeric failure threshold, or any fault goes undetected

### Versioning

contracts carry an explicit version field; the baseline is v0.1; no locked charter or roadmap file is edited

### Boundaries that may not be pulled forward

- Stage 6 domain selection
- Stage 7 exchange
- technology selection
- human usability research
- scale and concurrency claims

## 3. Candidate-design decisions

A candidate does not enter the baseline merely because it survived a test. Each decision carries evidence and a written reason.

| Candidate | Decision | Reason | Evidence | Owner decision |
|---|---|---|---|---|
| aircraft v0.5 additions | **keep domain-private** | the additions are expressed in aircraft vocabulary (bulletins, blades, effectivity). The generic behaviour they exercise -- applicability predicates, previous-action credit, structured normative effect -- is already carried generically by C09/C12/C15. Admitting the vocabulary would violate the entry-domain firewall. | P1, FA-09 | True |
| later Stage 3 learning candidates | **defer as open risk** | they survived authored fixtures only. FA-09 forbids inferring adequacy from a passing authored fixture, so survival is not admission. | FA-09, UD-03 | True |
| supplemental authority and release machinery | **admit into baseline** | scoped, time-bounded authority and enumerated release criteria are the direct replacement rules for two independently reproduced failures (FA-06 partial-checklist release, FA-07 field-only authority). | FA-06, FA-07, CF-05 | False |
| formula and applicability records | **admit into baseline** | the versioned term registry is the only mechanism shown to catch a same-dimension missing term (FA-04), and the execution gate is what makes refusal-without-output real (CF-09). | FA-04, CF-06, CF-09 | False |
| candidate projection and interval structures | **admit into baseline** | bitemporal projection with named relations is the replacement for implicit latest-wins (FA-02) and was exercised by every walkthrough that asked a current-state question. | CF-03, FA-02 | False |
| proposed simple/expert projection rules | **defer as open risk** | any claim that a simplified view is usable is a human claim, and no person has used anything. The only rule admitted is mechanical: a simplified view may not hide a release-blocking condition. | UD-01, UD-02, FA-11 | True |
| Charter H4 single-status wording | **reject for the baseline, escalate to owner governance** | Stage 5 uses the evidence-supported multi-dimensional contract because FA-01 reproduced the loss of a real simultaneous fact. Stage 5 does NOT amend the charter: the wording change is a separate owner decision and the locked file is untouched. | FA-01, CF-01 | True |

The Charter H4 row is the one to read twice: Stage 5 uses the evidence-supported multi-dimensional contract, and does **not** amend the charter. The locked file is untouched; any wording change is a separate owner governance decision.
