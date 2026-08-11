# Stage 5 open-risk register

> **Historical v0.1 record — superseded for approval.** Use the
> [v0.2 open-risk register](v0.2/OPEN-RISK-REGISTER-v0.2.md). This file is
> retained below for provenance, not current approval.

**Status:** FROZEN BASELINE v0.1 - Stage 5 open pending owner review
**Generated from:** [`STAGE-5-MACHINE-RESULT.json`](STAGE-5-MACHINE-RESULT.json) (SHA-256 `6CD6E3A855E6D83F6EBF09E65C575E64`)
**Run package:** [`STAGE-5-RUN-PACKAGE.json`](STAGE-5-RUN-PACKAGE.json)

> Every figure in this document is read out of the machine result. It is not transcribed by hand.


Every ledger finding is either cited by a contract clause or carried here. Findings orphaned between the two: **none**.

## 1. Architecture-wide risks

| ID | Risk | Classification | Carried as | Closes when | Owner decision |
|---|---|---|---|---|---|
| FA-09 | Passing authored fixtures proves general design adequacy | refuted | open risk | The baseline may claim conformance on named scenarios only; adequacy is an open risk carried into Stage 5. | True |
| FA-10 | A large synthetic identity list demonstrates representative scale | refuted | open risk | Scale and concurrency are benchmark questions, not architecture claims. | False |
| UD-03 | Design adequacy on material selected without reference to the design | underdetermined | open risk | Carried as the principal open risk of the baseline. | True |
| UD-04 | Scale, concurrency and storage behaviour | underdetermined | open risk | Becomes the benchmark-question list; no baseline clause may assume a result. | False |
| UD-05 | Domain certification, airworthiness and exchange | underdetermined | open risk | Explicitly out of scope for the Stage 5 baseline. | True |

## 2. Clause-level risks

| Clause | Risk |
|---|---|
| `C02.1` | adequacy of candidate enumeration is unproven |
| `C06.2` | unknown dependencies remain unknown until observed |
| `C13.1` | no human evidence exists for any view; H7 unproven |
| `C14.1` | exchange formats are a Stage 7 decision |

## 3. The principal open risk

**Design adequacy on material selected without reference to the design (`UD-03`, with `FA-09`).** Every fixture used in Stage 4 and Stage 5 was authored by parties who had read the design. Conformance therefore cannot distinguish *the structure is adequate* from *the scenarios were written to fit it*. No Stage 5 activity can close this. The discriminating test is a design-blind corpus with pre-registered expected misfit criteria, which is a new stronger test and not an outstanding obligation.
