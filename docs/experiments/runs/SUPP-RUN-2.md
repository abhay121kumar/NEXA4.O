# Stage 4 corrective supplemental run 2 (v1.1)

> **LATER REVIEW NOTICE - DO NOT TREAT v1.1 AS CLEAN.** A frozen second audit
> reproduced 13/13 counterexamples: 10 implementation defects and 3
> verification/evidence defects. The immutable v1.1 output remains historical.
> See [`SUPP-RUN-2-SECOND-AUDIT.md`](SUPP-RUN-2-SECOND-AUDIT.md), corrected v1.2
> [`SUPP-RUN-3.md`](SUPP-RUN-3.md), and final bounded hardening v1.3
> [`SUPP-RUN-4.md`](SUPP-RUN-4.md).

**Date:** 9 August 2026
**Status:** EXECUTED — corrected apparatus; Stage 4 remains open
**Basis:** [`../STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1-REQUIRED-CORRECTIONS.md`](../STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1-REQUIRED-CORRECTIONS.md) · [independent review](SUPP-RUN-1-INDEPENDENT-REVIEW.md)
**Process:** review verified first → corrections implemented → single formal submission → this document written afterwards.

---

## 1. I verified the review before accepting it

The standing rule is never to accept a review's result on trust. Before writing any v1.1 code I reproduced every claim against the **unmodified, hash-pinned v1 modules**: [`verify_review_claims_v1.py`](../../../experiments/verify_review_claims_v1.py), output [`SUPP-RUN-1-REVIEW-VERIFICATION.json`](SUPP-RUN-1-REVIEW-VERIFICATION.json).

**All fifteen claims CONFIRMED. None refuted, none underdetermined.** The review was right, including where it corrected me. Two are worth stating precisely because they sharpen rather than merely reject:

- **R05** — pairing bulletin `72-1033` with `June 13, 2017` was admitted by v1. That date belongs to **`72-1019` Revision 1**. v1 searched for the identifier and the date as independent substrings anywhere in the clause, so any bulletin could borrow any other bulletin's date.
- **REP1** — my claim that *no* earlier suite could detect a broken implementation was **false**. `e5_change_identity_run2.py:86-87` removes the sensible-heat edge and requires the missing effect to be detected; `exp_bitemporal_scale.py:85` runs a deliberately wrong `project_wrong` projector and requires it to differ. I had searched only for `setattr`/`__code__`/module reload — one technique — and generalised from its absence. **That is the same error shape as the original defect: concluding from a negative search.**

## 2. Outcome, in the three verdicts

**Refuted (v1 claims that did not survive).** Ten apparatus defects and five reporting claims, all reproduced. The v1 `99/99` is reclassified as *formal conformance to an incomplete authored fixture set*. In particular, my "three independent routes to 34,712 N" was two implementations plus a stored literal, and my rejection of structural term checking over-rejected: only its **dimensional half** is false.

**Confirmed (survives unchanged from v1, re-executed here).** The frozen arithmetic — 34,712 N; the 1,512 N equal-flow difference; identical force dimensions for the full and truncated equations; the independent-input and covariance variance figures. The retained clause text. The E1–E7 hash regression. The twenty-record S1 breadth run, which the review established was **already complete** — I had wrongly listed it as owed.

**Underdetermined, and unchanged by this run.** Whether the record structure is adequate for material nobody authored against the design. Every fixture here is still authored. v1.1 makes the apparatus honest; it does not make the fixtures independent.

## 3. What v1.1 corrects, with the counterexample that forced it

Ten corrections, each with a positive, negative and boundary case plus an explicit scope statement, and each R-row now behaving correctly:

| Rule | v1 defect | v1.1 behaviour |
|---|---|---|
| C1/**R02** | `SourceEntry` had no assertion link and the suite constructed **zero** of them | link field present, objects constructed, round-trip traversal both ways; an unsourced assertion reports `unsourced`; a dangling link is caught |
| C2/**R03** | `propose-change` in a `committed` mode returned `writes_state_directly=true` | no operation in any mode writes state; across 3 modes × 7 operations, **zero** writing paths, 3 distinct effect kinds |
| C3/**R04** | `ThresholdEvent.unit` was stored and never read | kind and unit validated as a pair *before* applicability; swapped units return `invalid`, not `due` |
| C4/**R05** | identifier and date matched as independent substrings | clause parsed into structured `(procedure, revision, date)` entries; `72-1033` + `June 13, 2017` is now refused |
| C5/**R06** | a formula missing `pressure-area` still executed and emitted 32,112 N | required-term registry gates execution: `executed=false`, no result, no verdict, no assertion |
| C6/**R07** | a declared assumption silently overwrote supplied inputs | conflict returned explicitly; execution requires an authorized resolution, which is recorded in the result |
| C7/**R08** | `temperature measured 0 °C` made the subject "absent" | observation carries the measured property; absence requires a declared bearing rule; an undeclared property yields `unknown` and is listed as ignored |
| C8/**R09** | incompatible claims at different valid times silently selected the later | selection requires an explicit relation, named in the answer; without it the same pair returns a conflict set |
| C9/**R10** | a washer-only pass reported whole-assembly `release_blocked=false` | the clearance verdict is scoped to the washer; whole release is `undetermined` with **6 of 7** criteria unevaluated |
| C10/**R11** | runner checked one exit code, no stderr, and hashed normalized text | both exit codes gated, both stderr streams gated, determinism over the **original stdout bytes** with the basis stated |

**Reporting corrections applied.** Evidence classes now separate a documentary observation from a composite row: **1** row is a pure `authoritative external record` (the clause parse) and **7** are `external rule applied to synthetic state (composite)` — previously 6 of these were mislabelled as pure documentary.

## 4. Results

**60 rows, 60 passed, 0 failed.** Two runs byte-identical over the original stdout streams (`95E60377…`), both exit codes 0, both stderr streams empty.

| Rule | Rows | Rule | Rows |
|---|---:|---|---:|
| C1 source linkage | 4 | C7 presence | 8 |
| C2 interaction | 4 | C8 state relations | 7 |
| C3 thresholds | 8 | C9 release scope | 4 |
| C4 credit | 5 | core (retained) | 9 |
| C5 term gate | 4 | integrity | 4 |
| C6 assumption conflict | 3 | | |

Instrumentation shows nothing is a dead input: 68 source events read, 9 transition relations consumed, 11 unit-pair checks, 7 execution gates applied, 7 link traversals, 132 graph edges, 12 formula terms, 45 dimensional checks, 8 witnesses displayed against 56 suppressed.

**Authoritative E1–E7 regression: 7/7, zero rows with changed output.** The runner is now written to treat any change as requiring a versioned amendment rather than absorbing it silently; nothing needed amending.

## 5. Detection power — and the defect the stricter rule caught

The review's limit 2 was that v1's fault-injection counted an **exception** as detection. The corrected predicate is: a fault counts as detected only when named rows turn **red**; a crash is recorded as `crashed` and counts as **not detected**.

That change immediately found a real defect. On the first run of eleven injected faults:

- the **C5** fault turned `R06` red **but also crashed**; and
- the **C6** fault turned **zero** rows red and crashed — **genuinely undetected**.

Cause: rows read `result["reason"]`, a key that exists only on the refusal shape, so a fault that made execution *succeed* raised `KeyError` before the assertion could fail. This is the same defect class I fixed in v1 — an assertion that dies instead of failing — and the v1 predicate would have scored it 11/11 and hidden it. Fixed by reading result fields defensively.

After the fix: **11 faults injected, 11 detected by red row, 0 crashes.** Every corrected rule C1–C9 has its named regression row turn red under a targeted fault, plus two core faults (`display claims complete`, `covariance discarded`).

## 6. A fixture gap this run exposed

Enforcing C8/R09 revealed that the **frozen v1.0 §5.1 fixture was under-specified**: it recorded `M17-O1` at Cell-A and `M17-O2` at Cell-B with no relation between them. Under the corrected rule that is a conflict, not a move. The v1.0 required projection to `Cell-B/C5` is reproducible in v1.1 only because v1.1 **adds** an explicit `REL-T1` transition and models the correction as `REL-C1`.

This is a gap in the frozen fixture, not a defect in the corrected rule — but it is load-bearing and I am recording it rather than quietly adding the record: **the v1.0 fixture could not distinguish "the machine moved" from "two witnesses disagree."**

## 7. Custody

| Artifact | SHA-256 (first 16) |
|---|---|
| `supp_impl_v1_1.py` | `EFE779C36E363B7C` |
| `supp_oracle_v1_1.py` | `4999B9070460E149` |
| `supp_suite_v1_1.py` | `40AE5BBF7F892CD5` |
| `supp_diagnose_v1_1.py` | `7243EAEC4610F8B1` |
| `supp_run_v1_1.py` | `6C78E2572E2405C9` |
| raw suite output | `95E60377250976BF` |

All three retained source hashes verified before execution. Full hashes in [`SUPP-RUN-2-package.json`](SUPP-RUN-2-package.json). Artifacts: [`SUPP-RUN-2-output.json`](SUPP-RUN-2-output.json) · [`SUPP-RUN-2-detection-power.json`](SUPP-RUN-2-detection-power.json).

**v1 code and output remain unmodified as historical evidence.** v1.1 is a new versioned module set, not an edit.

## 8. What this does not establish

A corrected apparatus conforming to authored fixtures is still conformance. This run establishes **no** design adequacy, no physical validity beyond the declared equation and inputs, no representative scale, no concurrency, no storage, no real workspace, no external exchange, no compliance, no certification and no airworthiness.

No person participated in any part of it. **H7 remains unproven**, and intuitiveness, learnability, effort, trust, expertise neutrality and steering resistance have no evidence of any kind. The [representative-user protocol](../STAGE-4-FUTURE-REPRESENTATIVE-USER-PROTOCOL-v0.1.md) remains unauthorized and unrun.

The aircraft v0.5 addendum and the Stage 3 supplemental learning candidates remain **candidates awaiting owner decision**. Surviving these scenarios does not admit them.

**Stage 4 remains open. Stage 5 has not started and must not start without Nandha's explicit approval.**
