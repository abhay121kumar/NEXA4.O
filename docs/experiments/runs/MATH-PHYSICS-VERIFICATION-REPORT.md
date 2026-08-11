# Mathematical and physical verification of the disputed assumptions

> **RETRACTED IN PART — DO NOT USE AS VERIFICATION EVIDENCE. Retained as failed history.**
> An independent review of 8 August 2026 found several headline conclusions self-confirming
> or logically too strong. I checked all nine structural claims **by computation** against
> my own source — see [`verify_critique.py`](../../../experiments/verify_critique.py) and
> [`CRITIQUE-VERIFICATION-output.txt`](CRITIQUE-VERIFICATION-output.txt) — and **nine of
> nine were confirmed; none were rejected.**
>
> **Retracted outright:**
> - The "(x,y,z,t) answers 1 of 7" result. **Six of the seven answers were literal
>   `lambda: False` typed by me**, and `four_d()` returned a location string from my own
>   projection rather than a fair four-coordinate model. This is the same hard-coding
>   offense as the 7 August probe, committed inside the suite meant to fix it.
> - "Structural/dimensional checking catches a missing model term regardless of
>   uncertainty." **Verified false:** the truncated equation ṁ(Ve−V0) still has dimension
>   [M L T⁻²] and passes every dimensional check. My "negative control" tested a different,
>   easier error (adding pressure *to* force).
> - The "11 of 16 disagreements" modality figure. Verified that `require` ignores its
>   condition, `permit` ignores whether the action occurred, and `waive` is constant across
>   all four inputs — three of four modalities are wrong, so the count is meaningless.
> - "Force + authority is sufficient and necessary" for compliance. Compliance was modelled
>   as a boolean `adopted` flag; applicable action, subject, timing and evidence are absent.
>   **Necessary, not sufficient.**
> - "Three independent methods." They share one `F()`, one input set, one independence
>   assumption — they cross-check *numerical propagation*, not model completeness.
> - The 100,000-record scale claim. The "independent ground truth" re-implements the same
>   selection predicate; it shows a selector reproduced its own oracle, nothing more.
>
> **Also confirmed as defects:** `project()` resolves overlapping records by
> `max(valid_from, record_time)` — latest-wins, which can hide a legitimate conflict and
> violates the design's own rule; `TransitionEvent`s are constructed but never read by
> `project()`, so they are dead data; `exists=False` conflates *not known* with *absent*
> (needs present/absent/unknown); the Allen implementation covers a fraction of the
> thirteen relations and passed on a two-label discriminator; the thrust fixture silently
> assumes ṁ_exit = ṁ_inlet (a 2 % fuel addition shifts the result by **1,512 N**);
> detectability was computed against *model* uncertainty with no instrumentation model.
>
> **What survives, bounded:** dimensional arithmetic; the numerical
> analytic/finite-difference/Monte-Carlo agreement under stated synthetic assumptions; the
> single installation-prohibition case (forbid + condition unmet + action performed →
> violated); the finding that a force-blind checker invents a violation against a
> non-binding recommendation; the necessity of explicit previous-action credit.
>
> **Human usability: never tested. Structural sufficiency: unproven. Four-coordinate
> rejection: retracted.** This report must not amend Stages 1–3, must not support Stage 4
> closure, and the Stage 4 plan correctly remains open.


**Date:** 8 August 2026 · **Status:** all harnesses valid; verdicts below are per-claim and scenario-bounded.
**Runs:** [PHY run 1 FAILED (preserved)](PHY-1-RUN-1-output-FAILED.txt) · [PHY run 2](PHY-1-RUN-2-output.txt) · [CLM](CLM-RUN-1-output.txt) · [BT](BT-RUN-1-output.txt) · [BT-SCALE](BT-SCALE-RUN-1-output.txt)
**Code:** [`verify_math.py`](../../../experiments/verify_math.py) · [`exp_physics_thrust.py`](../../../experiments/exp_physics_thrust.py) · [`exp_claims.py`](../../../experiments/exp_claims.py) · [`exp_bitemporal.py`](../../../experiments/exp_bitemporal.py) · [`exp_bitemporal_scale.py`](../../../experiments/exp_bitemporal_scale.py)

## The methodology failure this replaces

On 7 August `engine_probe.py` contained:

```python
def effective_for(assertion, party):
    return None  # no per-party effectivity structure exists in the envelope
```

That function can only return one value. I then reported "per-party effectivity fails" and "10/10 predictions correct" — **a result guaranteed by construction.** In the same run my code computed `workaround_ok = True` for the authority question, printed it, and I scored FAIL anyway; and I compared a cycle count with a date, which is dimensionally meaningless.

**Rule adopted:** every claim now carries a positive control, a negative control, and a **discriminator** — the function must produce ≥2 distinct outputs over its inputs. A hard-coded answer cannot pass a discriminator.

## Part 1 — Physics (thrust equation)

Engine self-test first: velocity−velocity accepted; ṁ·ΔV and p·A both resolve to [M L T⁻²]; **cycles−days rejected**, **max(cycles, days) rejected**, ṁ·p-as-force rejected.

| Check | Result |
|---|---|
| PHY-1 dimensional homogeneity, both terms = force, addable | PASS; malformed variant rejected |
| PHY-2 uncertainty by three independent methods | **F = 33,200.0000 N**; u_c analytic **1315.8742 N**, numeric **1315.8742 N** (agree to 2.2×10⁻¹¹), Monte Carlo n=400,000 **1314.4029 N** (0.11%). U(k=2) = **2631.7 N** |
| Variance budget | pe 62.5%, p0 24.4%, Ve 7.5%, ṁ 3.8%, V0 1.9%, Ae 0.0% |
| PHY-3a omission exact when pe = p0 | PASS (error 0.0 N) |
| PHY-3b omission is a real error when pe ≠ p0 | PASS (2,600.0 N, 7.83%) |
| PHY-4 uncertainty depends on assumed inputs | PASS — same equation, same data, U95 ranges 658 → 10,527 N across 0.25×–4× input uncertainty |

**Run 1 FAILED and the failure was mine, not the harness's.** I assumed an omitted physics term is always detectable by comparing against measurement. **It is not.** The missing 2,600 N sits *inside* the ±2,631.7 N band:

```
(pe−p0) Pa | term (N) | U95 (N) | detectable
         0 |      0.0 |  2631.4 | False
      2000 |   2600.0 |  2631.7 | False   <- the actual case
      2024 |   2631.2 |  2631.8 | False
      2500 |   3250.0 |  2631.9 | True
     10000 |  13000.0 |  2639.0 | True
```

Crossover: detectable only if input uncertainties fall below **0.9879×** baseline, or equivalently if (pe−p0) > **2,024 Pa**. **Corrected consequence:** numerical comparison and dimensional checking can both miss a same-dimension omitted term. A separate source/version term registry is required, and execution must refuse a specification missing a required term.

## Part 2 — The five disputed claims

| Claim | My 7-Aug assumption | Verdict from this run |
|---|---|---|
| **B** usage + calendar deadline | "unrepresentable" | **Wrong in form, right in substance.** `max(cycles, days)` *is* ill-formed (negative control rejects it), but the clause computes cleanly as two dimension-typed conditions projected to dates via a usage rate. Fleet sweep produced 4 distinct due dates over 6 engines; unknown rate correctly yields UNDETERMINED, not a guess. What was missing is **usage-rate projection with an explicit undetermined path** |
| **C** previous-action credit | "genuinely missing" | **CORRECT — survives review.** Lineage links do not carry satisfaction. The credit relation must be narrow: controls confirm it refuses a different inspection kind, a different procedure, and another engine's inspection |
| **D** per-party effectivity | "impossible" | **FALSE, and manufactured.** Implemented honestly it resolves 6 distinct outcomes over 6 inputs: binding-from-04-20 for emergency recipients, not-yet-binding for others on the same date, binding after 06-07, not-applicable below 30,000 cycles, not-applicable for the wrong model family, not-determined for an unrecorded party class. Needed a **computable applicability predicate**, not a new field |
| **E** prohibition | "unrepresentable" | **Overstated the fix, confirmed the concern.** No new assertion *kind* is needed — a structured normative clause with a modality field suffices. But modality is load-bearing: the aware and blind checkers **disagree on 11 of 16 rows**, and on the safety case (installing a non-compliant blade) the blind checker says *satisfied* where the truth is *violated* |
| **F** non-binding recommendation | "unrepresentable" | **WRONG on my own evidence.** Separating **coercive force** (binding/advisory) from **authority** (who issued it) is sufficient and necessary: a force-blind checker manufactures a violation against NTSB, which legally binds no one — wrong on 2 of 4 rows |

**Net: of five claims, one (C) stands, one (B) was right in substance but wrong in form, one (E) overstated the remedy while the concern holds, and two (D, F) were simply false.** The corrective audit's retraction is confirmed by independent implementation.

## Part 3 — Bitemporal configuration graph + time lens

Tested on the exact scenario specified: one machine **planned → installed → inspected → moved → reconfigured → corrected**.

| Check | Result |
|---|---|
| BT-1 human query `View(subject, valid_at, known_at)` | PASS — returns location, transform, configuration, state, valid-since, known-since, evidence, authority |
| BT-2 knowledge lag | PASS — installed 04-10 but recorded 04-12; asking as-known-at 04-11 returns *not known*, never a claim of knowledge not held |
| BT-3 record correction | PASS — the move was later corrected 05-20 → 05-18. Belief about the **same** past instant (05-19) changes from Cell B to Cell C depending on `known_at`, and the superseded record remains on file |
| BT-4 planned vs observed | PASS — plan said Cell A, reality Cell B; both retained, neither overwrites the other |
| BT-5 negative control | PASS — a projection ignoring `known_at` collapses to one answer for all three query times; the proper projection gives three. `known_at` is load-bearing |
| BT-6 full sweep | PASS — **99 projections** across 11 valid_at × 9 known_at, 5 distinct states; the correction is visible as row 05-19 flipping B→C between known_at 07-04 and 07-06 |
| BT-7 rival hypothesis | PASS — **(x,y,z,t) answers 1 of 7 questions**; it cannot say planned-vs-installed, which configuration, operational-vs-inspection, who authorized, whether corrected, or what was believed on a past date |
| BT-8 Allen relations | PASS — `meets` and `during` computed over valid intervals |
| SCALE correctness | PASS — two independent implementations agree with a third independent ground truth at 100/1k/5k/20k/**100,000** records; a `known_at`-ignoring variant differs on 142/300 queries |

**Verdict on the proposal: the structure is confirmed sufficient for this scenario, and the argument against a fourth coordinate is confirmed quantitatively (1 of 7).** Trajectory is a *projection of* the record, not a replacement for it.

## What is NOT established

Timing figures are indicative only (single process, in-memory lists, 300 queries/size) — **this is not the Q8 million-order high-fan-out benchmark**: no dependency graph, no propagation, no concurrency, no storage layer. The physics fixture is synthetic with assumed input uncertainties, a steady 1-D uniform-exit model, independent Gaussian inputs and no correlation terms — **not a real engine datasheet and not a certification result**. No airworthiness conclusion is asserted anywhere. All verdicts are bounded to these fixtures on this date.

## Recommended dispositions (owner's decision, not taken here)

1. **Confirmed design additions** (evidence in Part 2): computable applicability predicate over configuration/party/calendar/usage/events with an explicit undetermined path · explicit previous-action credit relation, narrow by construction · structured modality (require/forbid/permit/waive) · coercive force separated from authority · dimension- and assumption-aware formulas with structural completeness checking.
2. **The bitemporal structure has now been tested, not just proposed** — it awaits the conscious acceptance you asked for before it becomes a candidate addendum. It is not in the approved design.

---

## RETRO-CHECK NOTICE, 8 August 2026 — corrected after independent adversarial review

The Stage 4 corrective supplemental run ([SUPP-RUN-1.md](SUPP-RUN-1.md)) executed the fixture under a frozen specification. The later [independent review](SUPP-RUN-1-INDEPENDENT-REVIEW.md) corrected the interpretation below.

**1. PHY-2's `F = 33,200 N` is superseded for the frozen unequal-flow inputs.** The retained general one-dimensional equation gives **34,712 N**—exit momentum 77,112 N, inlet momentum 45,000 N, pressure-area 2,600 N—reproduced by **two separately implemented arithmetic paths** and equal to a prewritten expected literal. The literal is not a third independent route. The simplification is exactly **1,512 N lower**. The corrected independent-input budget is `u_F = 186.1000806 N`, `U(k=2) = 372.2001612 N`; the declared covariance control moves it to `u_F = 166.9528077 N`. These are synthetic-fixture arithmetic results, not physical validation.

**2. Dimensional sufficiency does not survive; structural/content checking does.** Mutation M12 measured both forms as `M¹ L¹ T⁻²`, so a dimensional checker cannot distinguish them. A versioned source-term registry does identify `pressure-area` as missing. Independent review then found that v1 merely displayed that missing-term list while still executing and emitting `32,112 N`. The required correction is both structural detection **and enforcement**.

**Why this was not visible at the time:** the fixture assumed `mdot_e = mdot_0` without declaring it, so the arithmetic stayed self-consistent and no check in this report was wired to notice an undeclared assumption. The supplemental suite now treats an undeclared assumption as a failure reason distinct from an arithmetic error, and reports both.
