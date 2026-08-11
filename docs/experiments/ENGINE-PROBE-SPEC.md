# Engine Probe — frozen spec and pre-registered predictions

> **SUPERSEDED INTERPRETATION - retained as failed history.** Independent review on 8 August 2026 found that this probe's code manufactured P-D by returning an unknown result unconditionally, treated P-F as a failure despite an available general representation, and expressed P-B with dimensionally invalid date/cycle arithmetic. P-C remains a real gap; P-B and P-D expose under-specified applicability; P-E is better represented by a general structured normative clause. Use [`AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md`](AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md) for the corrected frozen scenarios. The historical predictions remain visible; one stale evidence identifier was corrected after its local artifact was removed.

**Status:** FROZEN before execution · 7 August 2026 · **DECLARED PROBE — not an eighth Stage 4 experiment, not a Stage 2 anchor case, not evidence for E1–E7, and NOT a product-domain selection (Stage 6 alone owns that).**

**Why this probe exists.** Owner asked to stress the design with an aircraft-engine part. It targets the one region of the Stage 3 v0.4 design that **no Stage 4 experiment exercised**: §5's configuration/effectivity, release gating, and qualified-authority machinery — plus safety-critical consequence. If engine material forces a change to the core envelope, that is a **finding against the design**, not permission to add engine vocabulary (Charter P1, §V firewall).

**Hard rule:** the probe must run against `experiments/core_model.py` **unchanged**. No new fields, no new kinds.

## Real retained material (all in `evidence/stage-4/engine-probe/`, hashed)

A genuine four-link supersession chain of a **legally binding** requirement in eight months, plus a withdrawn proposal, an emergency directive, a live open proposal, and an independent investigation:

| Record | Doc | Published / effective | Key clause |
|---|---|---|---|
| AD 2018-09-10 | FR 2018-09338 | 2018-05-02 / eff. 2018-05-14 | initial + repetitive ECI of fan-blade dovetail; **"before the fan blade accumulates 20,000 cycles since new, or within 113 days from the effective date, whichever occurs later"**; **"If cycles since new on a fan blade is unknown, perform…"**; **Installation Prohibition** |
| AD 2018-10-11 | FR 2018-10657 | 2018-05-17 / eff. 2018-06-01 | supersedes 2018-09-10; **"Credit for Previous Actions"** — work done under the superseded AD counts |
| Emergency AD 2018-09-51 (adopted) | FR 2018-11027 | 2018-05-23 / eff. 2018-06-07 | one-time USI; applies to engines **"with 30,000 or more total accumulated flight cycles since new, as of April 20, 2018"**; **"effective June 7, 2018 to all persons except those persons to whom it was made immediately effective by Emergency AD 2018-09-51, issued on April 20, 2018"** |
| AD 2018-18-01 | FR 2018-21245 | 2018-10-01 / eff. 2018-10-16 | interval cut **3,000 → 1,600 cycles**; "no later than 1,600 cycles since last inspection **or within 450 cycles after the effective date, whichever occurs later**" |
| successor AD | FR 2018-27920 | 2018-12-26 / eff. 2019-01-10 | supersedes AD 2018-18-01 |
| NPRM withdrawal | FR 2018-20715 | 2018-09-26 | withdraws the Aug-2017 NPRM: proposal dies without becoming a rule |
| **Live NPRM** | FR 2026-15532 | 2026-07-31 | **still open** — comments due 31 Aug 2026; expands USI gated area |
| NTSB investigation | retained issuer snapshot | 2019 | probable cause chain includes a low-cycle-fatigue crack in a fan-blade dovetail; **NTSB recommends and advocates but cannot compel recipients to act** |

## Scenarios, with pre-registered predictions

| # | Scenario | Prediction |
|---|---|---|
| **P-A** | Represent the whole chain (4 ADs + withdrawal + live NPRM + NTSB findings) in the unchanged envelope | **PASS** |
| **P-B** | Compound deadline: *"20,000 cycles since new **or** 113 days from effective date, whichever occurs later"* — decide compliance for a given engine from the record | **FAIL** — `valid-time` is calendar-only; a usage counter (flight cycles) is not a clock, and a max() of the two is neither |
| **P-C** | Compliance credit transfer: inspection done under superseded AD 2018-09-10 satisfies successor AD 2018-10-11 | **FAIL** — `revises` records lineage but says nothing about whether *satisfaction* transfers |
| **P-D** | Per-party differential effectivity: same AD effective 20 Apr 2018 for emergency recipients, 7 Jun 2018 for everyone else | **FAIL** — effectivity is modelled per configuration, not per party |
| **P-E** | Prohibition vs obligation: *"Do not install any replacement fan blade unless…"* | **UNCERTAIN** — polarity is normative/factual; obligation-vs-prohibition may be unrepresentable |
| **P-F** | NTSB authority: may issue binding *findings of fact* but **cannot compel** action; FAA may compel | **UNCERTAIN** — authority kinds are assert-normative / report-factual / approve / authorize-execution / evaluate-certify; "recommend without power to compel" may not fit |
| **P-G** | Honest absence: *"if cycles since new is unknown"* | **PASS** |
| **P-H** | Withdrawn proposal never becomes a decision | **PASS** |
| **P-I** | Firewall: engine vocabulary (cycles, dovetail, model list) must stay in content/scope, never in schema | **PASS** |
| **P-J** | Safety gate: an operator cannot self-authorise continued flight past a compliance deadline | **PASS** (§5 rule 5) |

**Probe fails as a probe** if it cannot distinguish a genuine design gap from a modelling choice, or if any engine noun ends up in the core schema.

**Bounded in advance:** one engine type, one unsafe condition, one regulator, ~8 assertions per document at principal-assertion depth. No airworthiness conclusion is asserted; NTSB's and the FAA's records are used as *evidence of what was stated*, never as our own safety finding.
