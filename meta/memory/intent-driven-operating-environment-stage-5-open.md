---
name: intent-driven-operating-environment-stage-5-open
description: Stage 5 architecture and contracts executed 9 Aug 2026; baseline v0.1 frozen and awaiting owner approval; component packaging is UNDETERMINED, not five
metadata:
  type: project
---

# Stage 5 — evidence-based architecture and contracts

**Date:** 9 August 2026
**Status:** EXECUTED, baseline v0.1 FROZEN, Stage 5 **OPEN** pending Nandha's approval. Stage 6 not started.

Opened only on Nandha's explicit instruction, after Stage 4 closed on 9 August 2026.

## The headline architectural result

**The contract catalogue determines which responsibilities must be kept apart. It does not determine how many components there are.**

A first pass produced a clean four-component cut and was **withdrawn before publication**: sweeping 36 weighting schemes x every merge threshold (357 combinations) showed 4 components occurs in only **8.7%**, against 19.1% for 7 and 16.3% for 2. No count dominates. What is invariant across all 357 combinations:

- **56 responsibility pairs never co-locate** (5 declared separation constraints + 51 that propagate from them);
- **0 pairs are always co-located**;
- **49 pairs (46.7%) vary** — packaging the evidence does not determine.

**Charter H1 (five-component cut) is `underdetermined`, not refuted.** Refuting it would need evidence that no five-way packaging satisfies the contracts; that evidence does not exist. The locked charter was **not** amended.

## What was executed

16 contracts / 32 clauses / 16 cross-contract invariants / 15 responsibilities; 26 findings with **31 citations verified verbatim** against retained files; 10 walkthroughs (71 checks, **0 boundary bypasses**); 13 adversarial cases (49 checks); 20 benchmark questions (9 mandatory Q8, every one with a numeric failure threshold); **32/32 clauses traced**; 13/13 integrity conditions pass; **19 injected faults, 19 detected by red check, 0 crashes**. Two runs byte-identical, both exit codes 0, both stderr empty.

## Two defects the work found in itself

1. **The four-component derivation was an artifact of the weighting** and was nearly reported. Caught by sweeping the free parameters instead of trusting one threshold band. See [[test-before-you-assert]] rule 9 — a single configuration is not a result.
2. **The run was nondeterministic while all nine content gates said pass.** `cluster()` iterated a Python `set`, so `blocked_by` varied per process. Only the byte-identity gate caught it. **Second time a process gate has caught what no content check could see.**

## Open decisions that belong to Nandha

1. Charter H4 wording — amend, or keep the contract as operative and leave the charter as history?
2. Aircraft v0.5 and later Stage 3 candidates — kept domain-private and deferred; confirm or overrule.
3. Component packaging — choose a cut now on judgment, or hold until benchmarks answer?
4. The design-blind corpus — the only test addressing the principal open risk; a new decision, not an owed obligation.

## Boundary

Conformance of an executable specification to **authored** scenarios. Every fixture was written by parties who had read the design, so this cannot distinguish *the structure is adequate* from *the scenarios were written to fit it* (`UD-03`, the principal open risk). No technology, database, language, cloud, graph engine or UI engine selected; no product domain, no BRD; no person has used anything, so **H7 and all human properties remain unproven**; no scale or concurrency claim; no exchange testing. Artifacts in `docs/architecture/stage-5/`. Related: [[intent-driven-operating-environment-stage-4-close]], [[intent-driven-operating-environment-roadmap-lock]].
