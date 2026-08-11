# E3 Run 1 — Mixed epistemic statuses

> **Corrective notice:** the four-facts-lost headline and global H4 conclusion are
> retracted. See [`E3-RUN-3.md`](E3-RUN-3.md) for the supported narrower finding.

**Date:** 6 August 2026 · **Verdict: ALL SIX PRE-WRITTEN CHECKS PASS** · exit code 0
**Spec:** [`../STAGE-4-EXPERIMENT-PLAN.md`](../STAGE-4-EXPERIMENT-PLAN.md) §E3 (conditions frozen before the code was written)
**Code (throwaway):** [`../../../experiments/e3_epistemic_dimensions.py`](../../../experiments/e3_epistemic_dimensions.py) · **Raw output:** [`E3-RUN-1-output.txt`](E3-RUN-1-output.txt)

## What ran

The v0.4 record model implemented minimally (immutable Assertion / Evidence / Dispute / LifecycleEvent; standing projected over events), loaded with the five pinned fixtures — the household net-zero requirement (intended), the virtual family of four (assumed), the original model's 0 kWh defrost prediction (simulated, from the hashed Stage 4 supplemental article), the first Elec_EnergyHRV hourly value (measured, from the hash-verified Year 1 CSV), and the CPython overhead dispute A-CP-014 / A-CP-020 / D-CP-001 (disputed).

## Results against the frozen conditions

| Check | Condition | Result |
|---|---|---|
| C1 | A-CP-014 simultaneously benchmark-supported, disputed, standing `recorded`, no borrowed verdict | **PASS** — all four facts retrievable at once |
| C2 | Single H4-enum projection loses ≥1 fact somewhere | **PASS — 4 facts lost across the store** (detail below) |
| C3 | Five categories distinct and correctly queryable by kind / evidence method / dispute presence | **PASS** |
| C4 | In-place edit impossible; supersession via event changes standing while record + history survive (`recorded → accepted → superseded`) | **PASS** |
| C5 | Contradicting reports coexist on one subject, no dedup | **PASS** |
| C6 | Dispute resolution `not-established-in-bounded-corpus`; no 2023-vs-2025 comparison exists | **PASS** |

## The C2 detail — stronger than predicted

The plan predicted two losses. The run found **four**, across three fixtures:

```
A-NZ-001      facts: accepted-requirement + documented   → NO LEGAL VALUE   lost 2
A-NZ-ASM-01   facts: assumed + documented                → "assumed"        lost 1
A-CP-014      facts: measured + disputed                 → one label only   lost 1
```

The single status field fails in **three different ways**, not one: it cannot say two things about one record (A-CP-014), it cannot say a claim is both assumed *and* documentarily supported (A-NZ-ASM-01), and for an accepted requirement it has **no legal value at all** — the enum describes epistemic states of factual claims and has no word for a normative record's standing (A-NZ-001). Charter H4's single-field wording is now falsified by construction on real material, not just argued against.

## Honest limits

- A toy in-memory store, single actor, six records; this proves representability, not scale, storage, or concurrency (Q8 untouched).
- The C2 loss count depends on the stated facts-extraction rule (evidence classes + dispute presence + kind-specific facts, phrased in H4's own vocabulary where possible); the rule is in the code for inspection.
- A pass converts no hypothesis into fact (roadmap standing rule). E3 exercised representation only — no evaluation, no reconciliation, no interaction (those are E4/E6/E7).

## Consequence

The multi-dimension status model survives its first contact with real material. Charter H4's single-list wording is contradicted by an executed demonstration; the contested-marker decision on H4 (owner's call, pending since Stage 1) now has run evidence behind it.
