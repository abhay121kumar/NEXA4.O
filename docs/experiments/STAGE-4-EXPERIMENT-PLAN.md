# Stage 4 — Falsification Experiment Plan

**Status:** STAGE 4 APPROVED AND CLOSED BY NANDHA · 9 AUGUST 2026 · Stage 5 eligible but not started.

> **Custody correction:** the original statement that every condition was frozen before
> its run is not fully provable from the retained artifacts. The prerequisite tracker
> remained `OPEN`, this plan changed after runs, the executed order changed without a
> recorded reason, and E4 runs 1–2 lack retained code versions. Historical entries below
> remain unchanged evidence; current verdicts are in
> [`STAGE-4-CORRECTIVE-AUDIT.md`](STAGE-4-CORRECTIVE-AUDIT.md).

**Governing:** [`../charter/FOUNDING-CHARTER.md`](../charter/FOUNDING-CHARTER.md) · [`../charter/EXECUTION-ROADMAP.md`](../charter/EXECUTION-ROADMAP.md) · approved design [`../design/STAGE-3-PROVISIONAL-DESIGN.md`](../design/STAGE-3-PROVISIONAL-DESIGN.md) (v0.4).

**Rules of this stage (from the roadmap):** success and failure conditions are pre-written; experiment code is throwaway; verdicts are honest, including failures; the stage completes when all seven have run and Nandha reviews the results. A passing experiment never converts a hypothesis into a fact.

**Layout:** specifications live here · throwaway code in [`../../experiments/`](../../experiments/) · run reports in [`runs/`](runs/) · supplemental Stage 4 evidence in [`../../evidence/stage-4/`](../../evidence/stage-4/) with hashes (Stage 2's closed package is never modified).

**Run order and why:** E3 first (all fixtures retained, no open prerequisites) → E5 (needs only pre-written partitions, below) → E7 → E4 (both blocked on the frozen CalculationSpecification) → E2 → E1 (both blocked on the ~20 real briefs) → E6 (blocked on the manipulation apparatus). Order may change; any change is recorded here with a reason.

---

## Prerequisite tracker

| # | Prerequisite | Blocks | Definition of done | Status |
|---|---|---|---|---|
| P1 | ~20 real briefs | E1, E2 | Real, dated, sourced documents expressing a party's desired outcomes/constraints; ≥8 per family (buildings/physical facilities · software-runtime/governance); restatements and synthetic prompts do not count; each listed with source, date, and hash or access date | OPEN |
| P2 | CalculationSpecification + QuantitativeDecisionRule frozen | E4, E7 | Household-load channel list traced to the BSC scope sentence; aggregation topology with overlap check; cumulative-counter and DST/25-hour-day treatment; missing/invalid-sample policy incl. 2–6 Aug gap; uncertainty method; decision interval | OPEN |
| P3 | E2 synthetic counterfactual | E2 | One hard constraint ("achieve maximum unshaded winter solar gain through the four porch-shaded windows") + frozen context (recorded porch geometry/decision), explicitly labeled synthetic, never attributed to NIST/BSC, never counted as a brief | OPEN |
| P4 | E6 manipulation apparatus | E6 | Minimal provisional workspace (throwaway) over retained content; stimulus admits ≥2 plausible readings; one deliberately wrong default; correction chain recorded end to end | OPEN |
| P5 | E5 expected impact partitions | E5 | Pre-written below (§E5); includes the documented sensible-heat coupling | **DONE (in this file)** |

**Corrective current prerequisite state:** P1 is done through
[`P1-V2-VERIFIED-REGISTRY.md`](P1-V2-VERIFIED-REGISTRY.md); P2 is done through
[`P2-CORRECTED-FROZEN-SPEC-v2.0.md`](P2-CORRECTED-FROZEN-SPEC-v2.0.md); P3 is done
through [`P3-CORRECTED-FROZEN-SPEC-v2.0.md`](P3-CORRECTED-FROZEN-SPEC-v2.0.md); P4
was exercised by E6 run 2 with immutable fields and retained synthetic labels; P5 is
done above. The original tracker remains visible as historical custody evidence.

---

## E3 — Mixed epistemic statuses (FIRST RUN)

**Roadmap objective:** store intended, assumed, simulated, measured and disputed assertions simultaneously, without flattening.

### Fixtures (all pinned)

| # | Category | Assertion | Source artifact (sha256 prefix) |
|---|---|---|---|
| F1 | intended | A-NZ-001: normal-household electricity over the test year must not exceed roof-PV generation (party NIST; authority facility owner) | `bsc-rr-1401-view-snapshot` `b8f06fc8` — sentence verified verbatim |
| F2 | assumed | A-NZ-ASM-01: a virtual family of four occupies the facility on the published schedule | `nist-data-portal-snapshot` `53424a33` |
| F3 | simulated | A-NZ-SIM-01: the original detailed energy model predicted 0 kWh heat-pump defrost energy for Year 1 (the article records 423 kWh measured; total energy predicted within 4 %) | stage-4 `pmc6506832…snapshot` `51ad30f3` |
| F4 | measured | A-NZ-OBS-0001: Elec_EnergyHRV = 53.63433074951172 Wh at 2013-07-01 00:00:00-04:00 | `electrical-hourly-year1` `6f85c746` — matches NIST's published hash |
| F5 | disputed | A-CP-014 (5–6 % overhead, Intel Skylake / AMD Zen 3, pyperformance 1.0.6, baseline 018be4c) · A-CP-020 (11 % Cascade Lake; 14 % after cycle-GC adjustment; 15 % best estimate) · D-CP-001 challenging A-CP-014's generality, proposed alternative A-CP-020, resolution `not-established-in-bounded-corpus` | pinned PEP 703 rst `8dfe19b2`/`5dfac740` commit file · `discussion-26503 snapshot` |

### Procedure

Throwaway Python: implement the v0.4 record model minimally (Assertion, Evidence, Dispute, LifecycleEvent as immutable records; standing as a projection over events). Load F1–F5. Run checks C1–C6. Print a per-check report; save raw output to `runs/`.

### Pre-written pass conditions

- **C1 — simultaneity:** A-CP-014 simultaneously carries benchmark evidence, an attached dispute, standing `recorded`, and **no** borrowed acceptance or criterion verdict; all four facts retrievable at once.
- **C2 — flattening loss:** projecting each fixture onto the single Charter-H4 enum (`proposed·assumed·derived·simulated·tested·measured·proven·disputed`) demonstrably loses ≥1 fact on ≥1 fixture (predicted: A-CP-014 must drop measured or disputed; A-NZ-001 has **no** legal value at all — the enum has no word for an accepted requirement).
- **C3 — separation:** the five roadmap categories are stored as distinct records and each dimension query (by kind, by evidence method-class, by dispute presence) returns exactly the expected disjoint sets.
- **C4 — immutability:** records cannot be edited in place (by construction); superseding F1 via a new LifecycleEvent changes projected standing while the original record and its history remain intact and queryable.
- **C5 — coexistence:** A-CP-014 and A-CP-020 coexist on the same subject with no deduplication and no equivalence link.
- **C6 — v0.4 discipline:** D-CP-001's resolution is `not-established-in-bounded-corpus`; no Evaluation record links the 2023 observations to the 2025 Council criterion.

### Pre-written fail conditions

E3 **fails** if any dimension must be discarded or merged to store F1–F5; if a dispute forces a lifecycle change; if the categories collapse into one enumeration; if history is lost on supersession; or if the fixtures can only be stored by comparing scope-incompatible records.

**Falsifies the design if:** C2 shows **zero** loss — then the single-status field is sufficient after all and the five-dimension model is unjustified complexity. This outcome must be reported as a design failure, not spun as a pass.

---

## E5 — Requirement change with identity (second run)

**Roadmap objective:** change one requirement and preserve identity while updating the affected state.

**Fixtures:** R1→R2 dehumidification rule (Year 1: heat-pump dedicated mode; Year 2: mode disabled, whole-house dehumidifier when heat pump idle and humidistat unsatisfied) with both years' HVAC/indoor/electrical/metadata/anomaly files retained · C1→C2 CPython criteria revision (PEP 779's proposed 15 % hard target → Council's 10 % target with 15 % discussion trigger + memory <15 %, hard 20 %) · declared synthetic bolt probe for semantics only.

**Pre-written expected impact partitions (P5 — fixed now, so the run cannot select a convenient subset):** for R1→R2: (a) control-state expectations; (b) dehumidifier energy records (`HVAC_DehumidifierPower`: Year 1 all-blank/8,761 rows; Year 2 8,671 populated + 89 missing); (c) heat-pump/HVAC energy expectations; (d) indoor-humidity records (7 RH channels per metadata); **(e) the documented sensible-heat coupling: indoor temperature and space-conditioning load (the Year 2 unit rejects its heat indoors — NIST equipment-performance publication), meaning cooling-season load expectations are affected candidates**; (f) stale evaluations that consumed R1.

**Pass:** stable SubjectIds survive; R1 intact and superseded by event; affected candidates each carry an explainable path; traversal declares graph-relative completeness with counts; blank≠zero semantics respected; C1→C2 re-evaluation produces drift-linked verdicts; sample-state distinctions preserved.
**Fail:** identity breaks; history lost; a candidate treated as an approved change; stale/proposed/accepted/released collapse; completeness presented as world-complete; partition (e) missing from the affected set.

---

## E7 — Capability invocation with independent evaluation (blocked on P2)

**Fixture:** Year 1 energy-balance calculation over retained electrical/PV/metadata/known-gaps artifacts (hashes pinned). **Pass:** frozen CalculationSpecification + QuantitativeDecisionRule applied; producer and evaluator identities separated; output is an estimate **with uncertainty basis**; verdict from the decision rule (interval overlap → `undetermined`); replayability labeled; re-evaluation drift-linked. **Fail:** execution success treated as outcome proof; channel selection untraceable to the requirement scope; overlap check absent; confident verdict without established uncertainty; in-place verdict edit.

## E4 — Intended vs observed (blocked on P2)

**Fixtures:** A-NZ-001 vs the E7-derived balance · NIST published-hash vs served Year 2 files (integrity/version discrepancy, live as of 6 Aug 2026) · Council 2025 criterion vs scope-compatible 3.14 observation (~1 % aarch64 – 8 % x86-64) · F3's defrost prediction (0 kWh) vs the 423 kWh measurement via an ApplicabilityDeclaration. **Pass:** comparability/applicability gate enforced; discrepancies created with both sides intact; `undetermined` where scopes don't bridge; resolution paths authority-checked; the mismatch does not auto-blame a side. **Fail:** scope-incompatible comparison yields a verdict; either side overwritten; unauthorized resolution.

## E2 — Conflicting constraints and infeasibility (blocked on P1, P3)

**Fixtures:** porch-vs-winter-solar-gain trade-off (RR-1401 §3.1.3.1, retained) as the **soft/trade-off** exhibit · P3's synthetic counterfactual as the **hard infeasible** exhibit · CPython parallelism-vs-overhead/memory as quantified benefit/cost · breadth reporting across the P1 briefs. **Pass:** trade-off ≠ infeasible; infeasibility verdict names the hard set and fixed context; explanation identifies a sufficient conflict in the parties' own terms; minimality and human-usefulness get separate verdicts. **Fail:** soft tension labeled infeasible; synthetic constraint attributed to a source party; machine core presented as human explanation without the separate test.

## E1 — One core model, both cases (blocked on P1)

**Pass:** both anchors and all P1 briefs representable with the shared envelope and kinds; domain-private terms stay private; every admission-rule verdict re-audited against the briefs. **Fail:** any brief unrepresentable without core surgery or domain leakage. Coverage is reported per brief — no silent sampling.

## E6 — Direct interaction to correct assertion (blocked on P4)

**Fixtures:** declared synthetic manipulation over retained content (threshold drag 15→10 in a criteria view; or humidity-mode toggle in an operating-strategy view); the real issue-open event serves the *expression* chain only. **Pass:** event→interpretation→typed record→confirmation/correction round-trip with a corrected wrong default; ambiguity honestly ≥2 readings; high-impact manipulation yields a ChangeProposal, never an accepted requirement. **Fail:** single-reading stimulus; correction loses history; synthetic event counted as evidence; gate bypassed.

---

## Run log

| Run | Experiment | Date | Verdict | Report |
|---|---|---|---|---|
| 1 | E3 | 2026-08-06 | **ALL SIX CHECKS PASS** — C2 found 4 lost facts (predicted 2); H4 single-field falsified by construction | [`runs/E3-RUN-1.md`](runs/E3-RUN-1.md) |
| 2 | E1 | 2026-08-06 | ALL PASS — 2 anchors + 20 briefs, 96 assertions, 8/8 kinds both families, firewall holds (principal-assertion depth) | [`runs/E1-RUN-1.md`](runs/E1-RUN-1.md) |
| 3 | E2 | 2026-08-06 | ALL PASS — trade-off ≠ infeasible; CF-1 minimal core; control sat; governed exception; 0 hard conflicts in briefs | [`runs/E2-RUN-1.md`](runs/E2-RUN-1.md) |
| 4 | E3 run 2 | 2026-08-06 | ALL PASS — evidence-dispute, superseded+disputed, proven-relative-to-premises, withdrawal, bitemporal | [`runs/E3-RUN-2.md`](runs/E3-RUN-2.md) |
| 5 | E4 run 1 | 2026-08-06 | **FALSE PASS (documented)** — weak checks passed garbage (0 complete days; PV double-count) | output retained |
| 6 | E4 run 2 | 2026-08-06 | **CORRECT FAIL** — strengthened acceptance caught 53 % generation overcount; median guard itself wrong | output retained |
| 7 | E4 run 3 | 2026-08-06 | ALL PASS — balance verdict honestly UNDETERMINED [−3,081, +678] kWh; new real discrepancy recorded (panel 11,057 vs documented 13,523 kWh) | [`runs/E4-RUN-3.md`](runs/E4-RUN-3.md) |
| 8 | E5 | 2026-08-06 | ALL PASS — R1→R2 with sensible-heat partition; drift; cycle-safe traversal; concurrent revisions coexist; multi-cause staleness | [`runs/E5-RUN-1.md`](runs/E5-RUN-1.md) |
| 9 | E6 | 2026-08-06 | ALL PASS — wrong default corrected end-to-end; gates hold; channel ≠ kind; H7 bounded to record semantics | [`runs/E6-RUN-1.md`](runs/E6-RUN-1.md) |
| 10 | E7 | 2026-08-06 | ALL PASS — full chain reproduces E4; producer≠evaluator; failed run yields no verdict; drift + replayability labels | [`runs/E7-RUN-1.md`](runs/E7-RUN-1.md) |

**Historical execution note:** scripts labelled E1–E7 all ran, but subsequent review
showed that this did not mean all seven experiment obligations were completed.

### Corrective run log

| Run | Experiment | Date | Current verdict | Report |
|---|---|---|---|---|
| 11 | E1 run 2 | 2026-08-06 | **FAIL** — P1, provenance, envelope, and S1 entry coverage open | [`runs/E1-RUN-2.md`](runs/E1-RUN-2.md) |
| 12 | E2 run 2 | 2026-08-06 | Core scenarios pass; **full experiment fails** with P1 | [`runs/E2-RUN-2.md`](runs/E2-RUN-2.md) |
| 13 | E3 run 3 | 2026-08-06 | **PASS, narrowed** — singular status loses exactly one fact | [`runs/E3-RUN-3.md`](runs/E3-RUN-3.md) |
| 14 | E4 run 4 | 2026-08-06 | **PASS, corrected** — interval `[+288.1,+1150.4]`, `SATISFIED`; old PV discrepancy retracted | [`runs/E4-RUN-4.md`](runs/E4-RUN-4.md) |
| 15 | E5 run 2 | 2026-08-06 | **PASS, bounded** — added negative control and source-state test | [`runs/E5-RUN-2.md`](runs/E5-RUN-2.md) |
| 16 | E6 run 2 | 2026-08-06 | **PASS for scripted semantics**; H7 unproven | [`runs/E6-RUN-2.md`](runs/E6-RUN-2.md) |
| 17 | E7 run 2 | 2026-08-06 | **PASS, corrected** | [`runs/E7-RUN-2.md`](runs/E7-RUN-2.md) |
| 18 | E1 run 3 | 2026-08-06 | **PASS, corrected** — 20 retained sources, 80 exact markers, complete envelope and S1 entries | [`runs/E1-RUN-3.md`](runs/E1-RUN-3.md) |
| 19 | E2 run 3A | 2026-08-06 | **FAIL** — wrong dash literal in source check; original output accidentally overwritten, terminal reconstruction labelled honestly | [`runs/E2-RUN-3.md`](runs/E2-RUN-3.md) |
| 20 | E2 run 3 final | 2026-08-06 | **PASS, corrected** — geometric core, explanation, CPython exception and all-20 breadth | [`runs/E2-RUN-3.md`](runs/E2-RUN-3.md) |

**Current completion finding:** the execution side is complete and all seven valid
bounded verdicts are ready for Nandha's roadmap-required review. Stage 4 remains open,
and Stage 5 must not start, until that approval is given.

### Supplemental aircraft stress log

The following runs add scenarios to E1-E7; they do not create an eighth experiment or replace the two anchors.

| Run | Experiment mapping | Date | Current verdict | Report |
|---|---|---|---|---|
| 21 | aircraft supplement AE-E1 to AE-E7, run 1 | 2026-08-08 | **INVALID FALSE PASS** - million-record fixture used a lazy range and timed only the 12-record affected traversal | [`runs/AIRCRAFT-ENGINE-CROSS-STAGE-RUN-1.md`](runs/AIRCRAFT-ENGINE-CROSS-STAGE-RUN-1.md) |
| 22 | aircraft supplement AE-E1 to AE-E7, run 2 | 2026-08-08 | **PARTIALLY RETRACTED** - AE-E1 through AE-E6 retain bounded results; AE-E7 withdrawn for undeclared equal-flow assumption and inadequate term-completeness/detectability logic | [`runs/AIRCRAFT-ENGINE-CROSS-STAGE-RUN-2.md`](runs/AIRCRAFT-ENGINE-CROSS-STAGE-RUN-2.md) |
| 23 | authoritative E1-E7 regression rerun | 2026-08-08 | **PASS 7/7** - every script exited 0 and every historical output remained byte-identical | [`runs/AIRCRAFT-ENGINE-CROSS-STAGE-RUN-2.md`](runs/AIRCRAFT-ENGINE-CROSS-STAGE-RUN-2.md#regression-rerun) |

The frozen supplemental specification is [`AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md`](AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md). Its pass does not establish representative scale, a real workspace, airworthiness or a product domain. Stage 4 remains open pending owner review.

### Supplemental cognitive-simulation methodology audit

This is not an eighth roadmap experiment. It audits eleven later synthetic suites that attempted to extend Stage 1–4 learning into human cognition and interface behavior.

| Run | Scope | Date | Current verdict | Report |
|---|---|---|---|---|
| 24 | frozen cross-stage learning-gap audit, 20 integrity checks | 2026-08-08 | **AUDIT PASS; OLD BEHAVIORAL CLAIMS REJECTED OR DOWNGRADED** — constructive pairwise counterexample; projection lower bound; candidate-writing judge; conflict unidentifiability; self-comparison defect; 40x attention mismatch; category and coherence assumptions exposed | [`runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md`](runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md) |

The run was byte-identical across two executions. Its pass validates the frozen audit calculations, not a cognitive theory or interface. The eleven old suites remain failed/provisional history. Human learnability, intuition, trust, steering and usability remain untested; H7 remains unproven. Stage 4 remains open.

### Corrective supplemental execution gate

The audit learning is now converted into the frozen [`STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md`](STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md), SHA-256 `8AB214E08D16F2800D478C937C4BF1B3D1DEF35EB2176C83E5C57C49794E13C5`. It maps additional scenarios and mutations into E1-E7; it does not create an eighth experiment or change an earlier bounded verdict.

The separate [`STAGE-4-FUTURE-REPRESENTATIVE-USER-PROTOCOL-v0.1.md`](STAGE-4-FUTURE-REPRESENTATIVE-USER-PROTOCOL-v0.1.md), SHA-256 `F3E519DE3AB7FCA330A4880EA918A11CD5D7DCF7609BF6B2EF0EC54E4C954FF1`, records the future evidence needed for human-facing claims. It is not authorized, not run and not evidence.

Freezing the specification does not approve the Stage 3 candidate rules.

### Corrective supplemental execution log

| Run | Scope | Date | Current verdict | Report |
|---|---|---|---|---|
| 25 | corrective supplemental suite: every §5–§12 authored scenario plus all sixteen mandatory §13 mutation rows | 2026-08-08 | **HISTORICAL CONFORMANCE PASS 99/99; NOT CLEAN AFTER RUN 28** — normalized output reproducible (`9423E376…`); the run missed ten apparatus/runner counterexamples | [`runs/SUPP-RUN-1.md`](runs/SUPP-RUN-1.md) |
| 26 | authoritative E1–E7 regression rerun under the supplemental run | 2026-08-08 | **PASS 7/7** — every script exited 0 and every historical output remained byte-identical; `core_model.py` unmodified | [`runs/SUPP-RUN-1.md`](runs/SUPP-RUN-1.md#7-independence-determinism-regression) |
| 27 | adversarial fault injection into the supplemental suite (not required by the specification) | 2026-08-08 | **12/12 current faults turn named rows red** — bounded to those twelve faults; diagnostic predicate is too weak because it also accepts exceptions | [`runs/SUPP-RUN-1.md`](runs/SUPP-RUN-1.md#5-fault-injection--the-part-the-specification-did-not-ask-for) |
| 28 | frozen independent adversarial review of run 25 | 2026-08-08 | **REVIEW VALID; ORIGINAL SUPPLEMENT NOT CLEAN** — 17/17 review discriminators reproduced twice; 15 original claims rejected (10 apparatus/runner, 5 reporting/bookkeeping), 2 limits recorded | [`runs/SUPP-RUN-1-INDEPENDENT-REVIEW.md`](runs/SUPP-RUN-1-INDEPENDENT-REVIEW.md) |

Run 25 supersedes nothing and admits nothing. Run 28 shows that “behaved as specified” was itself overstated: several requirements were displayed but not enforced. The aircraft v0.5 addendum and the Stage 3 supplemental learning candidates remain **candidates awaiting owner decision**. Human intuitiveness, learnability, trust, steering resistance and usability were not tested; the representative-user protocol remains unauthorized and unrun, and **H7 remains unproven**.

The next supplemental execution was gated by [`STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1-REQUIRED-CORRECTIONS.md`](STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1-REQUIRED-CORRECTIONS.md). It has now been implemented and run as runs 29–31 below.

| Run | Scope | Date | Current verdict | Report |
|---|---|---|---|---|
| 29 | independent verification of run 28's claims against the unmodified hash-pinned v1 code | 2026-08-09 | **15/15 CONFIRMED** — every counterexample reproduced; none refuted, none underdetermined; the review is accepted on reproduced evidence, not on trust | [`runs/SUPP-RUN-2.md`](runs/SUPP-RUN-2.md#1-i-verified-the-review-before-accepting-it) |
| 30 | v1.1 corrected suite: C1–C10 with positive/negative/boundary/scope per rule and R02–R10 as named regression rows | 2026-08-09 | **PASS 60/60** — two runs byte-identical over original stdout bytes (`95E60377…`), both exit codes 0, both stderr empty; evidence classes now separate 1 documentary row from 7 composite rows | [`runs/SUPP-RUN-2.md`](runs/SUPP-RUN-2.md) |
| 31 | v1.1 detection-power check under the corrected predicate (red rows only; a crash is not detection) | 2026-08-09 | **11/11 detected by red row, 0 crashes** — the stricter predicate immediately exposed one genuinely undetected fault and one contaminated by a crash, both caused by rows indexing a key present on only one result shape; fixed before the formal run | [`runs/SUPP-RUN-2.md`](runs/SUPP-RUN-2.md#5-detection-power--and-the-defect-the-stricter-rule-caught) |

Run 30 fixed all ten apparatus/runner defects and applied all five reporting corrections. The authoritative E1–E7 regression reran at **7/7 with zero changed rows**, under a runner that now treats any output change as requiring a versioned amendment rather than absorbing it silently. v1 code and output remain unmodified as historical evidence.

Run 30 also exposed a gap in the frozen v1.0 fixture itself: §5.1 recorded `M17-O1` at Cell-A and `M17-O2` at Cell-B with **no relation between them**, so under the corrected rule it cannot distinguish "the machine moved" from "two witnesses disagree." v1.1 states the transition explicitly rather than inferring it from valid-time order.

What remains underdetermined is unchanged by runs 29–31: every fixture is still authored by agents that have read the design, so none of this separates "the structure is adequate" from "the scenarios were written to fit it." The design-blind corpus described in the v1.1 reporting corrections would be a new, stronger test — not payment of the S1 obligation, which run 28 established was already completed by `E1-RUN-3` and `P1-V2-VERIFIED-REGISTRY`.

Runs 27–28 produce the corrected methodological consequence: for a machine checker or analysis pipeline, representative injected faults or a justified equivalent must make named assertions fail for the intended reason; a crash is not a pass. This qualifies the checker but does not complete an empirical or human experiment. The earlier universal claim that no prior suite had detection-power controls is retracted.

Stage 4 remains open pending Nandha's review. Stage 5 must not start without explicit approval.

### Corrective supplemental second-audit and final hardening log

| Run | Scope | Date | Current verdict | Report |
|---|---|---|---|---|
| 32 | frozen second independent audit of v1.1 | 2026-08-09 | **AUDIT PASS 13/13; v1.1 NOT CLEAN** - 10 implementation and 3 verification/evidence counterexamples reproduced | [`runs/SUPP-RUN-2-SECOND-AUDIT.md`](runs/SUPP-RUN-2-SECOND-AUDIT.md) |
| 33 | computed verification repair plus v1.2 C11-C17 formal run | 2026-08-09 | **FROZEN-SCOPE PASS** - verifier 3/3, suite 36/36, detection 7/7 with 0 crashes, exact v1.1 bytes, E1-E7 unchanged | [`runs/SUPP-RUN-3.md`](runs/SUPP-RUN-3.md) |
| 34 | post-v1.2 exploratory boundary probe | 2026-08-09 | **SIX ADDITIONAL GUARD FAMILIES REQUIRED** - blank proposal/checklist release, truth coercion, invalid presence vocabulary, invalid/non-finite quantities, unqualified temporal request | [`runs/SUPP-RUN-3.md`](runs/SUPP-RUN-3.md#later-boundary-finding) |
| 35 | final bounded v1.3 C18-C23 hardening | 2026-08-09 | **PASS** - 19/19, detection 6/6 with 0 crashes, exact v1.2 and v1.1 bytes, E1-E7 unchanged 7/7 | [`runs/SUPP-RUN-4.md`](runs/SUPP-RUN-4.md) |

Runs 32-35 do not change the seven roadmap verdicts and do not create an eighth experiment. They correct and qualify the supplemental apparatus. The design-blind corpus is a proposed stronger future test, not an unpaid S1 obligation; the representative-user protocol is explicitly not a Stage 4 experiment and cannot run without a versioned prototype, selected population/tasks, consent/privacy controls, frozen thresholds and owner authorization.

**Final closure finding:** no locked Stage 4 experiment remains unrun. Nandha explicitly approved the bounded deliverable on 9 August 2026, satisfying the locked completion condition. Stage 4 is closed. Stage 5 is eligible but has not started.
