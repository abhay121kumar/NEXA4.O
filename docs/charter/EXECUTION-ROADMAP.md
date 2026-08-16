# EXECUTION ROADMAP — Intent-Driven Operating Environment

> **Owner architectural amendment — 16 August 2026:** preserve this locked roadmap as
> stage history, but interpret all present and future work through the amended founding
> charter: `HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY`. References below to
> capability invocation, domain workflows, engineering artifacts or external formats
> do not place the engineering ecosystem inside NEXA. Such artifacts may be bounded
> evidence; the originating tools are not required architecture or intermediates.

**Status:** LOCKED v1.0 · Decider: Nandha · Locked: 5 August 2026

**Historical lock record.** Drafted in chat 2026-08-05 and approved by the owner.
Its earlier caution about universal novelty is preserved as history, but the explicit
owner amendment of 16 August 2026 now establishes that no existing product has
completed NEXA as currently defined. This does not establish patentability or validate
a particular implementation. Governed by the amended FOUNDING CHARTER
(`FOUNDING-CHARTER.md`).

**Standing rule (the only one):** a stage ends when its completion condition is met and Nandha approves the deliverable; approval of a deliverable never converts a hypothesis into a fact.

---

## Stage 1 — Foundational research

**Purpose:** gather just enough reliable evidence to design the first experiments — nothing more.

**Actions:** research only the questions that directly affect the design: representation of intent, decisions, observations, constraints and responsibilities · authoritative semantic records · epistemic status, evidence and uncertainty · capability planning and execution · bidirectional interaction · provenance, identity and change history · multi-party authority and accountability · nearest prior systems and their unresolved problems.

**Deliverable:** **one** concise research document with separate sections per question, each containing: sources (with dates), findings, contradictions, open questions, and design implications. No exhaustive dossiers.

**Complete when:** there is enough evidence to design Stage 3 and the Stage 4
experiments, and the nearest-prior-systems section identifies which ingredients other
systems implemented, where they retain engineering-centric dependency, and what NEXA
can learn without importing that dependency.

## Stage 2 — Two cross-domain test cases

**Purpose:** fix the concrete material the design and experiments will be tested against, spanning two genuinely different worlds.

**Actions:** choose one **spatial/physical** case and one **non-spatial** case; obtain real source material for both (a real brief, real project records or data — not only invented examples).

**Deliverable:** a short case note per test case: what it is, the real material available, what makes it a good stress test. Both explicitly labeled **research cases — not product or market decisions.**

**Complete when:** both cases are chosen, sourced, and approved.

## Stage 3 — Provisional semantic and interaction design

**Purpose:** a first design good enough to be tested — and expected to be partly wrong.

**Actions:** draft the provisional core model (assertion kinds, epistemic statuses, identity, provenance, relationships); the interaction-lifting sketch (which interactions become which assertion kinds); the capability invocation and evaluation sketch — covering exactly what the seven experiments need, no more.

**Deliverable:** one provisional design note, clearly marked provisional.

**Complete when:** every Stage 4 experiment can be specified against this design.

## Stage 4 — Small falsification experiments

**Purpose:** try to break the provisional design before any architecture is committed. Success and failure conditions are written down **before** each run.

**Actions — the seven experiments:**
1. Represent **both** test cases with the same core model.
2. Represent conflicting constraints and explain infeasibility.
3. Store intended, assumed, simulated, measured and disputed assertions.
4. Reconcile intended state with observed reality.
5. Change one requirement and preserve identity while updating the affected state.
6. Convert one direct interaction into the **correct** recorded assertion (not assumed to be intent).
7. Invoke one specialised capability and generate one evaluated output.

### Charter-to-roadmap experiment mapping

The seven roadmap experiments are a finer practical decomposition of the research intent in Charter §IV; they do not amend the charter principles or remove any spike obligation.

- **S1 — Representation** → Stage 4 experiments 1 and 2.
- **S2 — Epistemic ledger** → Stage 4 experiments 3 and 4.
- **S3 — Lowering** → Stage 4 experiments 5 and 7.
- **S4 — Evaluation** → Stage 4 experiments 2, 3 and 7.
- **S5 — Workspace** → Stage 4 experiment 6.
- **S6 — Exchange** → Stage 7, after the first product domain and relevant external formats are selected. Exchange fidelity is domain- and format-specific; testing it before domain selection would produce an artificial result or prematurely centre the system around a particular file ecosystem.

**S1 breadth clarification — 5 August 2026:** Stage 2's two cases are deep anchor corpora, not a reduction of S1's quantitative scope. Before Stage 4 experiments 1 and 2 run, their specification must enumerate and source approximately 20 **real** briefs across the same two dissimilar domain families, with both families materially represented. Synthetic prompts or multiple restatements of one brief do not count toward that sample. Experiments 1 and 2 cannot be marked complete without reporting results across that breadth. The obligation is deferred to Stage 4 experiment preparation, not removed or replaced by the two anchor cases.

**Deliverable:** per experiment: what was run, the result, verdict against the pre-written conditions. Experiment code is throwaway.

**Complete when:** all seven have run with honest verdicts — including failures — and the results are reviewed.

## Stage 5 — Evidence-based architecture and contracts

**Purpose:** design the real architecture from what Stage 4 proved and disproved — not from the original guesses.

**Actions:** consolidate findings; list **failed assumptions** explicitly; revise the architecture (components may be merged, removed or renamed — the five-component cut has no tenure); write the component contracts; list the technology questions that require benchmarks.

**Deliverable:** findings summary · failed-assumptions list · revised architecture · component contracts (versioned baseline) · benchmark question list.

**Complete when:** contracts are reviewed and approved, and every contract clause traces to evidence, a charter principle, or is marked as an open risk.

## Stage 6 — First product-domain and workflow selection

**Purpose:** only now, with a working foundation, choose where to enter commercially.

**Actions:** select the first product domain and the single wedge workflow on evidence (severity of pain, measurable promise, honest evaluability, low risk of distorting the generic core); write a concise BRD: user #1, the workflow, the measurable promise, and the acceptance numbers Stage 7 must meet — including how many real users count as proof.

**Deliverable:** selection memo + concise BRD.

**Complete when:** BRD approved, with acceptance numbers that could realistically fail.

## Stage 7 — Smallest end-to-end product proof

**Purpose:** demonstrate the complete loop on the chosen workflow with real users, against the BRD numbers.

**Actions:** run the benchmarks the build actually requires (from the Stage 5 list); build the smallest slice in which every surviving component genuinely participates; run it with the BRD-defined number of real users on real work; record everything; measure against the acceptance numbers.

**Deliverable:** the working slice · recorded sessions · measured results vs the BRD numbers · honest gap list.

**Complete when:** the numbers are met across the defined user sample — or missed, with the reasons documented and a decision (iterate / rethink / stop) taken by Nandha.
