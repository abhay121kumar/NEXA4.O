# FOUNDING CHARTER — Intent-Driven Operating Environment

**Status:** LOCKED v1.0 · Founding Charter · Decider: Nandha · Locked: 5 August 2026

**Lock record.** Drafted and revised v0.1–v0.6 in the owner-led discussion of 5 August 2026 (in chat only, zero disk writes during discussion); approved by the owner and written to disk as v1.0 the same day. Classification boundaries preserved by construction: Section I — established vision principles; Section I-B — business principles, not invention laws; Section II — falsifiable architectural hypotheses; Section III — open research questions; Section IV — experiments, not settled architecture; Appendix A — review evidence, non-constitutional.

**What this lock does NOT do (owner's words):** locking the charter does not convert hypotheses into facts, establish novelty, select a technology, choose an entry domain or approve product code. Future evidence may revise Sections II–IV through a documented amendment process. Section I may change only through the owner's explicit decision.

---

## 0. Vision

> **A global, domain-independent operating environment in which humans, organisations and connected systems express desired outcomes, constraints, decisions, observations and responsibilities; the environment maintains an authoritative semantic record, evaluates claims according to their evidence, plans and coordinates the required capabilities and accountable actions, and supports the production and maintenance of experiences, records, states and outcomes.**

*Notes bound to this sentence:*

- **"Supports the production and maintenance"** is deliberate: some outcomes are achieved through coordinated human, organisational, digital and physical action. The environment coordinates, records and evaluates; it does not claim that every outcome is produced entirely inside it.
- The allocation of decision authority between humans and connected systems is **not settled by this sentence** — it is governed by Q13.

*Topology:* the environment is not a pipeline. Its centre is the authoritative semantic record; around it, contracted paths carry knowledge in and out from different directions:

- **Entry paths** — expressed intent, workspace interaction, imported artefacts, scans and measurements, sensor observations, capability and simulation results. Each enters through its **own controlled contract**, fixing what kind of assertion it may make, with what authority (H3) and what initial status (H4). No entry path is forced through another; a scanned structure does not pretend to be intent, a supplier price feed does not pretend to be a measurement of the design, an organisational decision does not pretend to be a computation.
- **Around the record** — **Capability Planning, Execution and Evaluation**: planning proposes which capabilities to invoke and how; execution runs them; evaluation grades every resulting claim by its evidence; the assurance loop re-evaluates when rules, capabilities or observed reality change.
- **Exit paths** — **experiences, records, states and outcomes**: interactive views, issued records, maintained states, and support for accountable actions carried out by people, organisations and machines. Each exit declares the statuses of what it was produced from (P7).

What is architectural is the **set of contracts**, not any fixed order of stages. Sequences exist per workflow; the environment imposes none globally.

---

## 0-G. Glossary (grows with the charter)

- **Accountable state** — the current recorded condition of the subject of the work, including assertions, responsibilities, evidence, disagreements, history and required future conditions. It must never be interpreted as merely a digital model state.
- **Authoritative semantic record** — one authoritative *system of record* that preserves multiple assertion types, disagreements, histories, evidence and perspectives without silently collapsing them into one claim. Its authority comes from being where assertions and their statuses are kept and reconciled — never from a pretence that its contents are verified as a whole.
- **Capability** — any invocable means of reasoning, modelling, calculation, simulation, planning, documentation, execution or physical-process coordination. Capabilities are replaceable, and may be software, services, machines or organised human work.
- **Interpretation layer** *(working name: Intent, Observation and Decision Interpretation)* — the component that turns expressions (intentions, constraints, decisions, observations, responsibilities) into recorded assertions. "Intent Engine" was rejected as too narrow: observations, responsibilities, imported state and multi-party authority are also first-class inputs. **The final name remains open until the contracts are researched (CP-D).**
- **Issued record** — an exit-path artefact that has entered contractual, regulatory, manufacturing or historical use: versioned, traceable to the exact record state and rules it was produced from, reproducible on demand, never silently overwritten.

---

## I. ESTABLISHED VISION PRINCIPLES

*Affirmed by the owner. Stable unless the owner changes them. They define what the thing is, not how it is built.*

**P0 — Organised around outcomes and accountable state.**

> "The operating environment is organised around outcomes and accountable state, not around existing software categories, domain workflows, file formats or representations. CAD, BIM, PLM, simulation, planning and rendering are replaceable capabilities beneath the environment, never its conceptual centre."

**Applicability test (binding on every other section):** the architecture must remain meaningful when there is no CAD model, no geometry, no physical product, no 3D workspace, no manufacturing output, and no single engineering discipline. **It must also remain meaningful when the required outcome is continuing rather than completed, when no single user owns the intent, and when execution occurs partly outside the software.** Any principle, hypothesis or contract that fails this test is either misclassified (it belongs in a domain plugin) or wrongly worded.

**P1 — The invention is generic and global; domains are entry points.** The long-term object is the operating environment itself. Any first domain (architecture, mechanical, others) is a proof and a commercial wedge, and must never redefine the architecture around itself (§V).

**P2 — Humans express intentions and decisions; the system performs the operational work — by default, not by decree.** The human keeps judgment, authorship and responsibility; the system keeps execution, bookkeeping and coordination. The human may always choose to descend: inspecting, performing or overriding low-level operations remains optional and available whenever useful — for trust, for craft, for edge cases — but is never compulsory as the primary way of working. (Symmetry with P3: P3 guarantees freedom of expression at any depth; P2 guarantees freedom of operation at any depth. What is eliminated is compulsion, not access.) Mastering a tool chain must never again be mistaken for the work itself.

**P3 — Freedom from tool operation, at every level of expression.** Users may express outcomes, constraints, preferences, domain concepts, partial solution ideas, references, examples and direct instructions — the system meets them at whatever depth they choose to speak. The boundary is not "no domain content in intent"; it is that no expression may depend on tool-specific command sequences or low-level software procedures. "A 10 mm bearing hole, H7, concentric to this shaft" is intent; "activate the hole wizard, then set parameters in dialog three" is the disease being eliminated. *(The hole is an illustrative example — Appendix A.)*

**P4 — Open ownership and maximum portability.** The customer owns the intent record and the semantic record. Conversions in and out are transparent; anything that cannot be converted is reported honestly, never silently dropped; there is no hidden lock-in, and leaving is always possible. Universal lossless exchange is the *ambition* — proprietary and poorly documented formats may make it unreachable — so the principle is honesty about loss, not a promise of losslessness.

**P5 — Proposal and evaluation are separated, and evidence is graded.** Capabilities and ML components propose; an independent evaluation layer assigns status and confidence; the human decides. Not every claim is provable: some admit mathematical proof, others only simulation, physical test, measurement, estimation or expert judgment. The system must always use the strongest applicable method **and say which one it used** — no claim is ever presented as stronger than its evidence. "Deterministic" means the evaluation itself is reproducible (same inputs, same verdict, replayable), not that everything is provable.

**P6 — An interactive workspace appropriate to the domain is a major — possibly primary — experience, technically separate from the authoritative record.** For spatial domains that workspace may be an immersive real-time 3D environment; for others it may be dashboards, plans, notebooks, or forms of interaction not yet designed. *Settled:* experience sovereignty and separation from the record. *Open:* the workspace form per domain, the technology (any named engine is a benchmark candidate only), and whether one workspace is primary anywhere or everywhere (H9, S5, CP-T).

**P7 — Exit paths produce experiences, records, states and outcomes — reproducible, and accountable once issued.** Some outcomes are generated artefacts (documents, models, datasets); some are **continuing actions and maintained states** (a running service, an ongoing compliance posture, a maintained schedule); some are achieved through coordinated human, organisational, digital and physical action that the environment supports and records rather than performs. Whatever is regenerable is regenerated from the record; whatever is **issued** becomes a versioned record per the Glossary — traceable, reproducible on demand, never silently overwritten. Named output types anywhere in this charter (drawings, toolpaths, permit sets…) are illustrative examples, not the definition.

**P8 — Provenance everywhere.** Every decision (human or system), every number, every verdict, every conversion carries its origin. The decision and change history is a first-class asset of the project.

---

## I-B. BUSINESS PRINCIPLES (separate stratum — not part of the invention)

*Owned by the business-requirements process (CP-B); recorded here only so they are not mistaken for omissions.*

- Value is promised in measurable outcomes ("a compliant concept in two hours instead of two days"), never technology labels.
- Metrics of merit: hours saved, subscriptions eliminated, steps removed, errors detected, alternatives evaluated, training time required.
- Migration bridges (including competitors' APIs) are adoption strategy, not architecture.

---

## II. CURRENT ARCHITECTURAL HYPOTHESES

*Believed and design-guiding; explicitly falsifiable; each names its test. Nothing here is law.*

**H1 — The five-component cut is right.** Intent, Observation and Decision Interpretation *(working name — final naming open, CP-D)* · semantic record kernel · Capability Planning, Execution and Evaluation · workspace(s) · exit paths — **connected by contracts, not arranged in a fixed sequence.** *Test:* the contracts survive CP-D and two dissimilar domain designs without boundary redraws.

**H2 — A minimal, justified core is achievable.** Candidate universal abstractions: identity, versioning, relationship, constraint, status, provenance — joined by **party, responsibility, obligation, authority, schedule, resource, risk**. Suspected cross-domain concepts from engineering (space, time, material, cost, tolerance, units) remain suspects — examples drawn from one family of domains, not commitments. Admission rule: a concept enters the core only when **broadly necessary across domains and formally justified in writing.** *Test:* S1 across dissimilar domain families; the vocabulary both need but the core lacks is the finding.

**H3 — Bidirectional knowledge flow; two first-class entry directions.** The record is fed by intent interpretation, direct interaction, imported artefacts, scans and measurements, capability results and real-world feedback. **Design-from-intent** (start from goals, derive a design) and **understanding-from-reality** (start from an existing or observed subject, then let intent reinterpret and modify it) are both native workflows — neither is the special case. Authority is partitioned by assertion kind: intent is authoritative for the normative (what should be true); observation is authoritative for the factual (what is measured to be true); the designed portion is reconciled between them, and normative-vs-factual disagreement surfaces as explicit discrepancy, never a silent overwrite in either direction. *Test:* S2.

**H4 — An explicit epistemic ledger.** Every assertion carries status (`proposed · assumed · derived · simulated · tested · measured · proven · disputed`), an evidence class per P5, confidence, and provenance. The record must hold incomplete, uncertain and provisional information — representing uncertainty is a feature; false certainty is the failure mode. Evaluation *changes* status; it never blocks representation. Strictness lives in two places only: status upgrades require the corresponding evidence, and every exit path declares the statuses it was produced from. *Test:* S2/S4.

**H5 — Progressive lowering is a candidate structure for domain compilers, where domains benefit from compilation.** Within the capability layer, some domains (engineering among them) may be well served by compiler-style progressive lowering of intent into operations; **specialised domain compilers exist beneath the capability layer when needed — an optional implementation pattern, not the layer itself.** The compiler framing is explicitly an open technical hypothesis imported from compiler engineering. *Test:* S3.

**H6 — Evaluation runs as a continuous assurance loop.** Verdicts are recomputed when rules, capabilities, prices or observed reality change; verdict drift is surfaced, not discovered by accident. *Test:* S4 re-run after a rule change.

**H7 — Direct interaction can be lifted into intent.** A grab-and-drag or an in-workspace instruction becomes a recorded decision/constraint through the same chain as language — the known round-trip failure of model-driven engineering, treated as solvable until evidence says otherwise. *Test:* S5.

**H8 — Novelty is unproven.** The assumption that no one has built this complete loop is a claim under continuous audit (MBSE/PLM, intent-based networking, MDE history, generative platforms, research prototypes). If a prior system built it, we study why it stopped where it stopped. **No novelty claim in this charter may be treated as established.**

**H9 — One workspace can be primary across domains.** Possibly false: some domains may remain drawings-first, dashboard-first or instrument-first. Workspace technology and per-domain primacy are CP-T decisions made on S5 evidence and benchmarks, not founding commitments.

**H10 — Cross-domain generality.** The same core architecture may coordinate infrastructure, operations, logistics, scientific workflows, software systems, organisational planning and other complex outcome-driven work. **These are hypotheses to investigate, not claims** — but the charter's abstractions must not foreclose them. *Test:* S1 includes at least one domain with no geometry and no physical product; a CP-D design exercise sketches a second, non-engineering domain plugin against the same core contracts without changing them.

---

## III. OPEN RESEARCH QUESTIONS

- **Q1** — What is the representation of intent — expressive enough for outcomes, constraints, preferences, partial solutions, references, examples and direct instructions; formal enough to evaluate against; stable across elicitation modes (language, sketch, direct manipulation, tables)?
- **Q2** — Where is the vocabulary boundary: universal core / justified cross-domain concepts / domain-private?
- **Q3** — What is the reconciliation protocol when intent, the designed portion and observed reality disagree — who yields, when, and how is disagreement shown?
- **Q4** — How does uncertainty propagate through derivation (statuses and confidences of quantities computed from mixed-evidence inputs)?
- **Q5** — Can infeasibility be explained at human scale (minimal conflicting set, in the user's own terms), at acceptable cost?
- **Q6** — Incremental re-derivation: minimal deltas, with object identity stable across recompiles?
- **Q7** — Choice among valid solutions: many capability plans satisfy one intent — what ranks them (cost, robustness, precedent, taste)?
- **Q8** — Cross-domain constraint propagation in one graph — tractable at what scale?
- **Q9** — How lossless can direct-interaction lifting be in practice?
- **Q10** — What does reproducible evaluation mean over numeric engines and engine upgrades, and how is it labeled?
- **Q11** — Novelty audit (standing): who came closest, and why did they stop?
- **Q12** — The workspace protocol: delta streaming out, intent lifting in, verdict overlays, multi-user presence — the minimal contract?
- **Q13** — Control and responsibility: when may the system act automatically, when must it request approval, and how are safety-critical or legally accountable decisions reserved to qualified humans — enforced technically, not just by policy?
- **Q14** — Many humans, many organisations: conflicting goals, permissions, contractual authority, changing ownership. Whose intent wins, how are conflicts represented and resolved, how do authority and liability transfer over a project's life?

---

## IV. DECISIONS TO BE PROVEN THROUGH SPIKES

*One question each; throwaway; numbered findings; no spike result becomes architecture until written up and reviewed.*

| Spike | Question it settles | Feeds |
|---|---|---|
| **S1 — Representation** | Can one candidate representation encode ~20 real briefs from **two dissimilar domain families — at least one with no geometry and no physical product** — including conflicting constraints, partial solutions, references, direct instructions and responsibilities, with usable infeasibility explanations? | H2, H10, Q1, Q2, Q5 |
| **S2 — Epistemic ledger** | Can a toy record hold mixed-status assertions, ingest a measured fact contradicting a derived one, partition authority correctly, and surface the discrepancy? Includes one understanding-from-reality case. | H3, H4, Q3, Q4 |
| **S3 — Lowering** | One toy domain end-to-end: intent → progressive lowering → capability invocation → record delta; one intent edit → minimal delta with identity preserved. | H5, Q6, Q7 |
| **S4 — Evaluation** | Constraints → graded verdicts (proof vs simulation vs estimate) with provenance and minimal-conflict explanations; re-run after a rule change to show verdict drift. | H6, Q5, Q10 |
| **S5 — Workspace** | A real-time client (any named engine is a benchmark candidate only) streaming live record deltas; one direct manipulation lifted back into a recorded intent change. Produces the CP-T evidence for H9. | P6, H7, H9, Q9, Q12 |
| **S6 — Exchange** | For the chosen entry domain: import a real external project, report honestly what survived, export back. | P4, entry-domain BRD |

---

## V. THE ENTRY-DOMAIN FIREWALL

1. Core contracts are designed at the core level; domain needs are met in the domain plugin layer.
2. If the entry domain appears to require a core change, the change must be justified in writing as **broadly necessary across domains** — "the building needs it" is never sufficient.
3. Entry-domain business strategy (wedge, pricing, migration bridges) lives in the BRD, never in this charter.
4. The firewall test: every concept in the core must have a written justification of broad necessity and a formal definition. Shared cross-domain concepts are permitted on those terms — the test is justified necessity, not the absence of domain nouns.

---

## VI. What this charter is not

Not a product specification, not a roadmap, and not a technology selection (workspace engines, geometry kernels, model providers are CP-T decisions made on benchmarks and spike evidence). Sections II–IV are expected to change under evidence, through the documented amendment process named in the lock record. Section I changes only by the owner's explicit decision. No novelty claim herein is established (H8). Component names marked "working name" are open until CP-D.

---

## Appendix A — Domain-bias audit (review evidence, NON-constitutional)

*Recorded to show v0.5/v0.6 was checked for domain bias. These classifications are review findings, not permanent law — they may change as research develops.*

| Reference | Where | Classification |
|---|---|---|
| "10 mm bearing hole, H7…" vs "hole wizard" | P3 | Illustrative example |
| CAD, BIM, PLM, simulation, planning, rendering | P0 | Named only to be classified: replaceable capabilities |
| Drawings, toolpaths, permit sets | P7 | Illustrative examples of issued records |
| Manufacturing, physical products | P7, H3, vision | Optional domain capability; one outcome class |
| Unreal / any real-time 3D engine | P6, H9, S5 | Replaceable implementation candidate + open hypothesis |
| Geometry, scans, spatial concepts | H2, H3, S2 | Open hypothesis (whether space belongs in core) / illustrative entry examples |
| Geometry kernels, workspace engines, model providers | §VI | Replaceable implementations, CP-T benchmark decisions |
| Progressive lowering / compiler framing | H5, S3 | Open technical hypothesis, optional pattern |
| Imported models, exchange formats | S6, §I-B | Migration bridge |
| Vendor APIs | §I-B | Migration bridge, never architecture |
| "Building program / machined part" | S1 | Illustrative; S1 forcibly includes a non-engineering domain |
| MBSE/PLM/IBN/MDE/generative platforms | H8, Q11 | Prior-art audit targets (novelty unproven) |
| Architecture / mechanical engineering | P1, §V | Entry-point candidates only, behind the firewall |
