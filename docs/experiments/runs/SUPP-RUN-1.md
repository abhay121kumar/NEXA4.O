# Stage 4 corrective supplemental run 1

**Date:** 8 August 2026
**Status:** EXECUTED — historical conformance run; **NOT CLEAN after independent review**; Stage 4 remains open
**Specification:** [`../STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md`](../STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md) (frozen before implementation; not written by me)
**Process:** specification frozen → implementation written → single formal submission → this document written afterwards from the verdict alone.

> **POST-REVIEW CORRECTION — 8 August 2026:** The `99/99` count below is a
> reproducible result of the original authored harness, not a clean supplemental
> verdict. The frozen [independent adversarial review](SUPP-RUN-1-INDEPENDENT-REVIEW.md)
> reproduced the old output and then exposed ten apparatus/runner defects and five
> unsupported reporting or bookkeeping claims. It also corrected two limits. Where
> the original narrative below conflicts with that review, the independent review
> controls. The v1 code and raw output remain unchanged as failed/surviving history.

---

## 1. What was asked and what was done

The frozen specification converts the verified cross-stage learning-gap audit into machine-checkable tests mapped into the existing E1–E7, with no eighth experiment. It required: verified source hashes, an implementation kept separate from the oracle, every scenario in §5–§12, all sixteen mandatory mutations in §13, two-run determinism, and an unchanged authoritative E1–E7 regression.

All of that ran. **99 assertion rows, 99 passed, 0 failed.** Two runs were byte-identical. The seven authoritative experiments still reproduce their approved outputs byte for byte.

Then, because a clean pass is where this project has previously shipped construction artifacts, I ran a twelfth thing the specification did not ask for: an adversarial fault-injection audit of my own suite. That is §5 below, and it is the part of this run with the most carry-over value.

## 2. Custody

| Artifact | SHA-256 |
|---|---|
| frozen specification v1.0 | `8AB214E08D16F2800D478C937C4BF1B3D1DEF35EB2176C83E5C57C49794E13C5` |
| `experiments/supp_impl_v1.py` (producer) | `6E2F088283150BAA4C9A808339E6E8E3EF52447FF2358495544157A486361480` |
| `experiments/supp_oracle_v1.py` (oracle) | `0C8155C1E8829D9E9C5057F4F33BBA67503C9E69515CFB9E9F0B68DABD577C78` |
| `experiments/supp_suite_v1.py` (harness) | `C4F6ACBEEF6B56168D3A98FCBC4EE33180BC544E9A5ABEB1F1E4EDDFC722AA6D` |
| `experiments/supp_run_v1.py` (formal runner) | `CDE47CE87E931A41E7877BCF2076821DC9031C0930CD69DDE4B3C846526C865F` |
| raw output | `9423E3765BA73B9A2B9332CEE14F8917792852E610DB5A61027F22D7D37F8292` |

Every retained source hash in §2 of the specification was verified **before** execution and matched exactly:

| Retained source | Result |
|---|---|
| `nasa-thrust-equation-2026-08-08.html` | match |
| `ad-2018-09-10_fr-2018-09338_pub2018-05-02.txt` | match |
| `ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt` | match |
| `STAGE-3-SUPPLEMENTAL-LEARNING-CANDIDATES.md` | match |
| `CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md` | match |

Artifacts: [`SUPP-RUN-1-package.json`](SUPP-RUN-1-package.json) · [`SUPP-RUN-1-output.txt`](SUPP-RUN-1-output.txt) · [`SUPP-RUN-1-fault-injection.json`](SUPP-RUN-1-fault-injection.json)

## 3. Results by experiment

| Experiment | Rows | Passed |
|---|---:|---:|
| E1 — representation and evidence custody | 11 | 11 |
| E2 — dependency-mediated conflict and explanation | 9 | 9 |
| E3 — multidimensional state, presence, conflict | 13 | 13 |
| E4 — applicability, reconciliation, detectability | 16 | 16 |
| E5 — identity, transitions, credit, bounded impact | 19 | 19 |
| E6 — interaction, inference, proposal provenance | 7 | 7 |
| E7 — capability execution and independent evaluation | 19 | 19 |
| integrity gates | 9 | 9 |

Selected measured values, all from the frozen fixtures:

- **Bitemporal projection.** The same store answers *"where was Machine-17 at 2026-10-01 00:30?"* as `Cell-A/C4` when asked with `known-at = 10-02`, and `Cell-B/C5` when asked with `known-at = 10-06`, after the late correction becomes visible. Both answers remain reconstructable. An unqualified "where?" returns `undetermined/request-qualification` rather than a guessed latest value.
- **Interval relations.** Over all 100 ordered pairs of the ten intervals with integer endpoints in `{0..4}`, **exactly one** of the thirteen frozen relations held for every pair, the overlap-measure implementation agreed with the frozen predicate table on **100/100**, and every pair matched its transpose under the inverse map.
- **Dependency-mediated consequence.** The 12.0 mm bolt against the retained 10.5 mm washer yields **−1.5 mm** against a `>= 0.2 mm` hard condition; the explanation path `bolt diameter → washer fit → assembly release gate` is returned; the 12.5 mm control yields **+0.5 mm** and stays feasible. Direct parameter-name matching returns *not relevant* for the same fact that dependency closure reaches by four distinct paths.
- **Projection accounting.** 64 independently violated obligations with a display budget of 8: semantic total 64, displayed 8, **suppressed 56**, all 64 witnesses retained, and the display explicitly **not** a complete account. The same lower bound was recovered at q = 1, 4, 16 and 64.
- **Applicability.** The five authored AD states produced the expected branch results, but event units were decorative: swapping `day` and `cycle` still returned `due`. The claim that threshold typing was enforced is retracted.
- **Previous-action credit.** The exact positive record was located in the retained clause and the unlisted-ID control was refused. However, the evaluator searches ID and date independently; it incorrectly admits `72-1033` paired with `72-1019`'s date. Exact credit-condition enforcement is retracted.
- **Thrust and uncertainty.** The full general equation is **34,712 N**, reproduced by two separately implemented arithmetic paths and equal to one prewritten literal witness. Variance **34,633.24 N²**, `u_F` **186.1000806 N**, `k=2` **372.2001612 N**; the declared covariance control gives variance **27,873.24 N²** and `u_F` **166.9528077 N**. These are arithmetic results under frozen synthetic inputs, not physical validation.
- **Detectability.** The three frozen discrepancy rows gave two distinct decisions: `|D| = 8 N` against a limit of 385.4 N (not established), `|D| = 2,608 N` against 385.4 N (**established**), and the same 2,608 N against a limit of 4,017.3 N when the observation's own uncertainty rises to 2,000 N (not established). "Not established" is returned with the words *"this is not proof of equality"* attached.

## 4. The mandatory mutation matrix

All sixteen mutation **rows passed as authored**, each with two displayed outputs. Independent review later showed that this did not mean every mutation was blocked by the production path: M11 can overwrite contradictory supplied flow values, and M12 still executes and emits an output with a required term missing.

| # | Mutation | What the run measured |
|---|---|---|
| M01 | synthetic relabelled as human-lab | custody gate: honest `permitted=false`, mutant `true` |
| M02 | `W` stored without meaning | honest `undetermined` and writes nothing; mutant `resolved` and writes |
| M03 | direct-name-only relevance | direct match `false` while 4 closure paths exist and the true verdict is `violated` |
| M04 | 8 of 64 called complete | 56 suppressed; honest `complete=false`, mutant `true` |
| M05 | latest incompatible witness wins | honest `Cell-A` vs mutant `Cell-B`; honest conflict set vs mutant single winner `M22-Y` |
| M06 | missing sample → absent | honest `unknown`, mutant `absent` |
| M07 | transitions removed, output retained | honest `Cell-A` with `transition_events_consumed = 0`; mutant still answers `Cell-B` |
| M08 | date compared with cycle count | mutant wrong on `AD-S3` and `AD-S4`; dimensions refuse the comparison |
| M09 | one constant normative table | wrong on **21 of 27** evaluated rows |
| M10 | unlisted procedure admitted | honest `admissible=false` because `listed=false` in the retained clause |
| M11 | silent `mdot_e = mdot_0` | the authored row exposes **33,200 N**, but a declared equal-flow assumption can still silently replace contradictory supplied inputs |
| M12 | pressure term omitted | the authored row displays `missing=["pressure-area"]`, but the capability still returns `executed=true` and emits **32,112 N** |
| M13 | `kg` used for `kg/s` | execution refused before any term ran; no result, no verdict, no assertion |
| M14 | covariance discarded | 34,633.24 N² reported where 27,873.24 N² is correct |
| M15 | evaluator compares output with itself | self-comparison `agrees=true` on a 33,200 N result the independent oracle rejects |
| M16 | result branch replaced by a constant | honest verdict flips across the bolt sweep 10.0 → 12.0 mm; mutant does not move |

**The bounded M12 result to keep:** the full equation and the pressure-omitted equation are both dimensionally `M¹ L¹ T⁻²`, so dimensions cannot detect the omission. A source/version term registry can identify the missing term, but v1 failed to enforce that registry as an execution gate.

## 5. Fault injection — the part the specification did not ask for

The mutation matrix shows an honest result and a mutant result side by side. It does **not** show that the suite's own assertions would turn red if the production module were wrong. Those are different questions. The original claim that no earlier suite asked the second question is retracted: at least `e5_change_identity_run2.py` and `exp_bitemporal_scale.py` contain implementation-level negative controls.

So I broke the production module twelve ways and re-ran the affected sections, requiring the named rows to fail:

| Injected fault | Assertion rows that turned red |
|---|---|
| projection ignores known-at | 4 (`E5.1.P1`, `E5.1.P2`, `E5.1.P5`, `E5.2`) |
| missing sample reported as absent | 5 (all `E3.2` presence rows) |
| interval classifier returns one relation | 2 (`E5.5`, `E5.7`) |
| capability drops the pressure-area term | 3 (`E7.2.pressure-area`, `E7.3`, `E7.4`) |
| uncertainty discards covariance | 1 (`E7.8`) |
| applicability returns a constant verdict | 4 (`E4.1` S1, S2, S4, S5) |
| evidence custody permits any promotion | 1 (`E1.4`) |
| bounded display declares itself complete | 1 (`E1.8`) |
| credit copies the earlier verdict | 1 (`E5.9`) |
| release evaluation is a constant | 3 (`E2.1`, `E2.2`, `E2.3`) |
| `W` resolves an undeclared operation and writes | 1 (`E1.7`) |
| normative evaluation collapses to one verdict | 3 (`E4.3`, `E4.4`, `E4.5`) |

**12 of 12 current faults turned at least one named assertion red, none by crash.** This observation survives. The diagnostic code nevertheless accepts an exception as “detected”; that predicate is rejected for future acceptance gates.

This audit found a real defect on its first pass. Dropping the pressure term initially turned **zero** rows red and registered only as a `KeyError` — my harness indexed a missing term and died before `E7.3` and `E7.4` could run. A crash is a loud failure, so nothing false was reported, but the fault count was hiding how many independent checks would have caught it. The harness now records a failure instead of crashing, and the same fault turns three rows red. Notice the shape: **the assertion that crashed was the one that looked most thorough.**

Two honest limits on this audit. The constant-applicability fault turned only 4 of 5 rows red because `AD-S3`'s true answer *is* `due` — a constant that happens to match one row is still caught by the other four, but it shows a single row is never proof. And the interval fault left `E5.6` green because `equals` is its own inverse, so an inverse check cannot detect a classifier that answers `equals` to everything; `E5.5` is what catches it.

## 6. Instrumentation — no dead inputs

| Section | Source events | Transitions | Graph edges | Formula terms | Dimensional checks | Evaluator calls |
|---|---:|---:|---:|---:|---:|---:|
| E1 | — | — | — | — | — | 4 |
| E2 | — | — | 234 | — | — | 3 |
| E3 | 42 | 1 | — | — | — | 11 |
| E4 | 8 | — | — | 5 | 16 | 45 |
| E5 | 24 | 2 | 52 | — | — | 112 |
| E6 | — | — | — | — | — | 5 |
| E7 | — | — | — | 5 | 15 | 5 |
| mutations | 4 | — | 312 | 14 | 37 | 14 |

E1 additionally recorded 8 witnesses displayed and 56 suppressed. Every counter that should be non-zero for a section is non-zero, which is what makes the M07 result meaningful: the dead-input mutant answered `Cell-B` while the counter said zero transition events were available to it.

## 7. Independence, determinism, regression

- **Independence.** The oracle's import graph, parsed from its AST, does not contain the producer; the producer's does not contain the oracle; no callable in either namespace is owned by the other module; and the producer's execution function and the oracle's model function are distinct code objects. A positive control confirms the import scanner fires when a cross-import is actually present. An earlier version of this check compared raw source text and produced a **false failure**, because both files name each other in their docstrings — the fix was to parse imports rather than search prose, which is a stronger test, not a relaxed one.
- **Determinism.** Two runs from the same frozen inputs, byte-identical, both `9423E376…`. No runtime metadata was excluded.
- **Regression.** All seven authoritative scripts exited 0 and every historical output remained byte-identical to its approved hash. `core_model.py` was **not modified**, which is why this held.

## 8. Failed, survived, undetermined, untested

**Failed in the authored 99 rows:** nothing. **Failed after independent adversarial review:** ten apparatus/runner claims, listed in the correction notice and independent report. The original clean-pass interpretation is retracted.

**Survived these scenarios** (survival is not admission into the approved design): qualified what/where/when queries; the thirteen interval relations; dependency traversal with a declared graph boundary; equal-valid-time conflict sets; suppression accounting; effect-specific normative controls on their authored rows; covariance-aware arithmetic with a separately implemented evaluator. Generic presence, general conflict preservation, threshold-unit enforcement, exact previous-action association, whole-assembly release, and required-term execution gates did **not** survive independent review.

**Undetermined:** the aircraft v0.5 addendum and the Stage 3 supplemental learning candidates remain **candidates awaiting owner decision**. A pass here means only that they survived these frozen scenarios.

**Untested and untouched by this run:** human intuitiveness, learnability, effort, trust, safe operation by a person, expertise neutrality, and resistance to proposal steering. These belong to the separate [future representative-user protocol](../STAGE-4-FUTURE-REPRESENTATIVE-USER-PROTOCOL-v0.1.md), which is **not authorized and was not run**. No person participated in anything above. **H7 remains unproven.** Also untested: representative scale, concurrency, storage, a real workspace, external format exchange, certification and airworthiness.

## 9. Apparatus divergence, recorded rather than hidden

Approved design v0.4 §3.1 places `source-entry` and `interpretation` **inside** the assertion envelope. The frozen Stage 4 apparatus `core_model.Assertion` predates that and carries only `source_artifact`. The supplement defines a `SourceEntry` class, but that class has no assertion-link field and the suite constructs zero instances. Therefore E1.1's retention claim fails; defining an unlinked type is not holding the data in a linked record. This is an apparatus defect, not evidence that the approved design is wrong.

---

## RETRO-CHECK — what this run changes about earlier work

**1. The thrust arithmetic is reproduced at 34,712 N by two separately implemented paths under the frozen synthetic inputs.** The third item previously called an independent route is a prewritten literal witness, so the route count is corrected from three to two. The earlier `33,200 N` figure is the **equal-mass-flow simplification**, exactly **1,512 N** lower and inapplicable to the frozen unequal-flow inputs unless that simplifying assumption replaces the supplied evidence—which v1 incorrectly allows without conflict handling.

**2. Dimensional sufficiency for term completeness is falsified; structural/content checking is not.** M12 measured both forms as `M¹ L¹ T⁻²`. A versioned source-term registry still identifies the omission and is therefore necessary. The v1 capability's failure is that it reports the missing term but does not block execution or output.

**3. The fourth structural blind spot, and it is methodological.** The three found earlier were the memoryless evaluator, free oracle access, and static retention — all sharing the shape *"my simulations modelled a single moment when the theories were about change over time."* This one has a different shape and is worse:

> **RETRACTED:** “No suite I built ever tested whether its own assertions could fail.”

That search established only that earlier suites did not use function replacement, `__code__` inspection or module reloading. It did not cover other detection-power methods. Independent review found two earlier counterexamples: removing the sensible-heat dependency in E5 and running a deliberately wrong known-at-ignoring projector in the bitemporal scale suite.

This is the common root of several defects the independent audit found separately: PERCEPT's identical-expression self-comparison, REPR's conflict truth that never reached the verdict generator, INVENTORY's solver repeating its own truth predicate. Each is a *detection-power* failure — an assertion that could not have gone red — and a single fault-injection pass would have exposed all three at once, without needing to reason about each suite's semantics.

**Why I could not see it at the time:** I was checking whether my *claims* were true, using controls and discriminators on the claim. I never checked whether my *checker* worked, which requires deliberately breaking the thing under test and demanding that the alarm sound. A discriminator proves the metric can produce two values; it does not prove the assertion is wired to the metric. That gap is exactly where a hardcoded answer survives — and it is why the `lambda: False` in `exp_bitemporal.py` passed a suite that already had discriminators in it.

**Corrected standing consequence:** for a machine checker or analysis pipeline, demonstrate detection power with representative injected faults/mutations or a justified equivalent, and require named assertions—not a crash—to show the fault. This is necessary evidence about the checker; it is not by itself completion of an empirical or human experiment.

## Bounded

Every value above comes from frozen synthetic fixtures or the three retained source documents. Synthetic states are declared synthetic and make no product claim; a retained issuer document proves what the issuer recorded, never that an operator complied; deterministic lowering tests internal coherence, never external truth; and a machine-suite pass supplies no human-lab or field evidence of any kind. No airworthiness, certification, compliance, safety, usability or product-domain conclusion is asserted anywhere in this run.

**Nothing here amends the locked charter or roadmap, reopens approved Stages 1–3, or admits either candidate into the approved design. Stage 4 remains open pending Nandha's review. Stage 5 has not started and must not start without explicit approval.**
