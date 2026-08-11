# Engine Probe Run 1 — aircraft engine part (CFM56-7B fan blade)

> **RETRACTED VERDICT - retained as failed history.** The claimed "five genuine gaps" and "10/10 predictions correct" are not valid experimental conclusions. The apparatus hard-coded one failure, accepted a false gap after identifying a valid representation, and used invalid date/cycle arithmetic. The corrected independent result is reported in [`AIRCRAFT-ENGINE-CROSS-STAGE-RUN-1.md`](AIRCRAFT-ENGINE-CROSS-STAGE-RUN-1.md). Raw output remains unchanged.

**Date:** 7 August 2026 · **Result: 5/10 checks pass · 5 genuine design gaps found · 10/10 matched pre-registered prediction**
**Spec (frozen before the run, with predictions):** [`../ENGINE-PROBE-SPEC.md`](../ENGINE-PROBE-SPEC.md) · **Code:** [`engine_probe.py`](../../../experiments/engine_probe.py) · **Output:** [`ENGINE-PROBE-RUN-1-output.txt`](ENGINE-PROBE-RUN-1-output.txt)

**Classification:** DECLARED PROBE — not an eighth Stage 4 experiment, not a Stage 2 anchor case, not evidence for E1–E7, and **not a product-domain selection** (Stage 6 alone owns that). It does not change any Stage 4 verdict.

## Why this probe was worth running

It targeted the one region of the v0.4 design that **no Stage 4 experiment exercised**: effectivity, configuration, release gating, and legally-binding authority. Unlike the synthetic bolt probe, the material is real, public, dated, and legally enforceable: a genuine **four-link supersession chain of a mandatory requirement in eight months**, plus a withdrawn proposal, an emergency directive, a live open proposal (comments due 31 Aug 2026), and an independent accident investigation.

## Results

| # | Scenario | Predicted | Actual |
|---|---|---|---|
| P-A | Represent the whole chain in the **unchanged** envelope | PASS | **PASS** — 9 assertions, zero new fields |
| P-B | Compound deadline: *20,000 cycles since new **or** effective + 113 days, whichever later* | FAIL | **FAIL** |
| P-C | Compliance credit transfers across supersession | FAIL | **FAIL** |
| P-D | Per-party differential effectivity | FAIL | **FAIL** |
| P-E | Prohibition vs obligation | UNCERTAIN | **FAIL** |
| P-F | "Recommend, cannot compel" authority | UNCERTAIN | **FAIL** |
| P-G | Honest absence (*"if cycles since new is unknown"*) | PASS | **PASS** |
| P-H | Withdrawn proposal never becomes a decision | PASS | **PASS** |
| P-I | Firewall — engine nouns stay out of the schema | PASS | **PASS** |
| P-J | Operator cannot self-authorise past a compliance deadline | PASS | **PASS** |

## The five gaps — verified against the design document, not just the toy model

Each was checked against [`STAGE-3-PROVISIONAL-DESIGN.md`](../../design/STAGE-3-PROVISIONAL-DESIGN.md) so a limitation of the reduced implementation is not misreported as a design defect.

**1. P-B — validity has no usage dimension (underspecification).** The AD's deadline is `max(20,000 flight cycles since new, effective date + 113 days)`. The calendar half computes fine (due 2018-09-04). The usage half cannot: `valid-time` and `record-time` are clocks, and the design has no counter-based validity. The word `effectivity` appears at design lines 294, 298, 321, 331 and rule 7 — **always as an undefined placeholder**; it is never said whether effectivity may be a usage threshold. A compliance deadline measured in engine cycles is therefore unrepresentable in computable form.

**2. P-C — no satisfaction-transfer link (absence).** AD 2018-10-11 contains a literal *"Credit for Previous Actions"* clause: an inspection performed under the superseded AD legally satisfies the successor. The design has `revises`, `derives_from`, `depends_on` — lineage only. Nothing states whether *satisfaction* survives supersession. Searching the design for "credit": **no match.** Consequence: the record cannot distinguish "this requirement was re-satisfied" from "an earlier act is legally credited."

**3. P-D — effectivity is per configuration, never per party (underspecification).** The emergency AD is *"effective June 7, 2018 to all persons **except** those persons to whom it was made immediately effective by Emergency AD 2018-09-51, issued on April 20, 2018."* One requirement, two lawful start dates, split by *who you are*. Stored today it degrades to free text — a machine cannot answer "when did this bind operator X?"

**4. P-E — no deontic modality (absence).** *"Do not install any replacement fan blade unless…"* is a prohibition. Polarity offers only `normative`/`factual`; there is no obligation-vs-prohibition distinction. The design covers obligation through the `responsibility` kind (line 172) but has **no** prohibition construct. A checker cannot mechanically tell "must" from "must not" — in a safety domain that is the difference between compliance and violation.

**5. P-F — no non-binding-recommendation authority (absence).** NTSB may establish findings of fact and issue formal recommendations, yet **cannot compel anyone**; the FAA can. The authority kinds are assert-normative / report-factual / approve / authorize-execution / evaluate-certify. Searching for "recommend": **no match.** The available workaround — record it as a `proposal` from a party lacking `assert-normative` — conflates *"proposed a rule"* with *"issued a formal recommendation that legally binds no one."*

## What passed, and why it matters

The **firewall held**: nine assertions covering directives, an emergency order, proposals, a withdrawal, and accident findings went into the envelope with **zero new fields**, and an attempt to add `flight_cycles` to the schema was rejected. Engine vocabulary stayed in content and scope. The supersession chain, the withdrawn 2017 proposal, the still-open 2026 proposal, honest unknown-cycles absence, and the safety gate all behaved correctly.

So the core survived a third, unlike, safety-critical domain — while five *specific, nameable* things it cannot yet say were exposed.

## Scenario-bounded statement

Tested with one engine type, one unsafe condition, one regulator, one accident, at principal-assertion depth, on 7 August 2026. **No airworthiness conclusion is asserted** — the FAA and NTSB records are used as evidence of what those bodies stated, never as our own safety finding. Not tested: multi-regulator conflict (FAA vs EASA), fleet-scale effectivity across thousands of engines, or the manufacturing/design-change side of engine work.

## Disposition

These five gaps are **inputs to Stage 5**, where contracts get written and every clause must trace to evidence or be marked an open risk. They do not alter any Stage 4 verdict, and they are not a reason to add engine concepts to the core — three of the five (P-C, P-E, P-F) are domain-neutral absences that would bite equally in medicine, construction, or finance, and two (P-B, P-D) are underspecifications of `effectivity`, a concept the design already claims.
