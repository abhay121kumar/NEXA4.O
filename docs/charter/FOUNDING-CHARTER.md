# FOUNDING CHARTER — Intent-Driven Operating Environment

**Status:** LOCKED v1.0 · Founding Charter · Decider: Nandha · Locked: 5 August 2026

**Lock record.** Drafted and revised v0.1–v0.6 in the owner-led discussion of 5 August 2026 (in chat only, zero disk writes during discussion); approved by the owner and written to disk as v1.0 the same day. Classification boundaries preserved by construction: Section I — established vision principles; Section I-B — business principles, not invention laws; Section II — falsifiable architectural hypotheses; Section III — open research questions; Section IV — experiments, not settled architecture; Appendix A — review evidence, non-constitutional.

**Historical lock boundary (5 August 2026):** the original lock did not convert
hypotheses into facts, establish novelty, select a technology, choose an entry domain
or approve product code. The explicit owner amendment below now establishes the
NEXA-level abstraction distinction and the absence of a completed existing NEXA-level
product as binding product facts. It does not establish patent claims or prove any
particular implementation.

**Owner amendment — 16 August 2026.** Nandha explicitly corrected Section I and the
architectural reading of this charter. NEXA does not replace, integrate, orchestrate,
or require the engineering ecosystem. It breaks the dependency on engineering-centric
thinking and representation itself. The amendments below are binding and supersede
the earlier phrases “replaceable capabilities beneath the environment,” “the human
keeps authorship and decision,” and any hypothesis that makes a domain compiler,
engineering model, or incumbent tool ecosystem a necessary conceptual layer. This
owner amendment changes the charter; it does not rewrite the historical lock record.

---

## 0. Vision

> **NEXA is a global, domain-independent operating environment that begins with what a
> human or organisation is trying to make true. It maintains the accountable
> relationship between evolving purpose and evolving reality; reasons across
> possibilities, evidence, constraints, consequences, decisions, responsibility,
> authority, state and history; and solves and drives what should become true without
> requiring purpose to pass through an engineering-centric representation or software
> ecosystem.**

*Notes bound to this sentence:*

- **"Supports the production and maintenance"** is deliberate: some outcomes are achieved through coordinated human, organisational, digital and physical action. The environment coordinates, records and evaluates; it does not claim that every outcome is produced entirely inside it.
- The allocation of decision authority between humans and connected systems is **not settled by this sentence** — it is governed by Q13.

*Topology:* the environment is not an engineering pipeline and its centre is not a
model, document, design or tool. The shortest architectural statement is:

```text
HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY
```

The accountable state within NEXA carries knowledge in and out through controlled
contracts:

- **Entry paths** — expressed intent, workspace interaction, imported artefacts, scans and measurements, sensor observations, capability and simulation results. Each enters through its **own controlled contract**, fixing what kind of assertion it may make, with what authority (H3) and what initial status (H4). No entry path is forced through another; a scanned structure does not pretend to be intent, a supplier price feed does not pretend to be a measurement of the design, an organisational decision does not pretend to be a computation.
- **Around the accountable state** — NEXA interprets purpose, reasons about possible
  realities, evaluates evidence and consequences, reconciles constraints and standing
  goals, preserves decisions and responsibility, and selects or holds the next action.
- **Exit paths** — **experiences, records, states and outcomes**: interactive views, issued records, maintained states, and support for accountable actions carried out by people, organisations and machines. Each exit declares the statuses of what it was produced from (P7).

What is architectural is the **set of contracts**, not any fixed order of stages. Sequences exist per workflow; the environment imposes none globally.

---

## 0-G. Glossary (grows with the charter)

- **Accountable state** — the current recorded condition of the subject of the work, including assertions, responsibilities, evidence, disagreements, history and required future conditions. It must never be interpreted as merely a digital model state.
- **Authoritative semantic record** — one authoritative *system of record* that preserves multiple assertion types, disagreements, histories, evidence and perspectives without silently collapsing them into one claim. Its authority comes from being where assertions and their statuses are kept and reconciled — never from a pretence that its contents are verified as a whole.
- **Means** — anything that may help reality satisfy the purpose. A means is discovered
  from the accountable purpose-to-reality problem; it is not selected from a required
  engineering-tool taxonomy. Historical tools and their artifacts may be observed as
  evidence, but the tools are not NEXA architectural components.
- **Interpretation layer** *(working name: Intent, Observation and Decision Interpretation)* — the component that turns expressions (intentions, constraints, decisions, observations, responsibilities) into recorded assertions. "Intent Engine" was rejected as too narrow: observations, responsibilities, imported state and multi-party authority are also first-class inputs. **The final name remains open until the contracts are researched (CP-D).**
- **Issued record** — an exit-path artefact that has entered contractual, regulatory, manufacturing or historical use: versioned, traceable to the exact record state and rules it was produced from, reproducible on demand, never silently overwritten.

---

## I. ESTABLISHED VISION PRINCIPLES

*Affirmed by the owner. Stable unless the owner changes them. They define what the thing is, not how it is built.*

**P0 — Organised around outcomes and accountable state.**

> "NEXA is organised around human purpose and its accountable relationship to reality.
> CAD, CAE, BIM, PLM, simulation, planning, rendering, generative design and other
> engineering-centric systems are not beneath NEXA and are not required intermediates.
> They are external examples of the dependency NEXA exists to break. Their artifacts
> may provide bounded evidence about history or reality without making the originating
> ecosystem part of NEXA."

**Applicability test (binding on every other section):** the architecture must remain
meaningful when there is no CAD model, geometry, engineering document, specialist
ontology, engineering software, physical product, 3D workspace, manufacturing output,
or single discipline. It must also remain meaningful when the required outcome is
continuing rather than completed, when no single user owns the intent, and when action
occurs partly outside software. Any principle, hypothesis or contract that requires an
engineering-centric intermediate has been worded wrongly.

**P1 — The invention is generic and global; domains are entry points.** The long-term object is the operating environment itself. Any first domain (architecture, mechanical, others) is a proof and a commercial wedge, and must never redefine the architecture around itself (§V).

**P2 — Humans express purpose; NEXA carries the translation and solving burden.** NEXA
is intended to take over the technical interpretation, authorship, reasoning,
coordination, decisions and actions needed to make the purpose true. The human may
inspect, react, refine, intervene or override whenever useful, but is not required to
perform the technical thinking or operate a representation. Present-stage evidence,
safety and authority gates control what NEXA may decide or execute now; they do not
reduce the permanent vision to an assistant that leaves responsibility and work with
the human.

**P3 — Freedom from tool operation, at every level of expression.** Users may express outcomes, constraints, preferences, domain concepts, partial solution ideas, references, examples and direct instructions — the system meets them at whatever depth they choose to speak. The boundary is not "no domain content in intent"; it is that no expression may depend on tool-specific command sequences or low-level software procedures. "A 10 mm bearing hole, H7, concentric to this shaft" is intent; "activate the hole wizard, then set parameters in dialog three" is the disease being eliminated. *(The hole is an illustrative example — Appendix A.)*

**P4 — Open ownership and maximum portability.** The customer owns the intent record and the semantic record. Conversions in and out are transparent; anything that cannot be converted is reported honestly, never silently dropped; there is no hidden lock-in, and leaving is always possible. Universal lossless exchange is the *ambition* — proprietary and poorly documented formats may make it unreachable — so the principle is honesty about loss, not a promise of losslessness.

**P5 — Proposal and evaluation are separated, and evidence is graded.** Candidate
possibilities do not approve themselves. A mechanically independent evaluation path
assigns status and confidence. Human or NEXA decision authority is explicit,
scope-bound and evidence-bound rather than assumed. Not every claim is provable: the
system uses the strongest applicable evidence and states what it used; no claim is
presented as stronger than its evidence. “Deterministic” means the governed evaluation
is reproducible, not that everything is provable.

**P6 — An interactive workspace appropriate to the domain is a major — possibly primary — experience, technically separate from the authoritative record.** For spatial domains that workspace may be an immersive real-time 3D environment; for others it may be dashboards, plans, notebooks, or forms of interaction not yet designed. *Settled:* experience sovereignty and separation from the record. *Open:* the workspace form per domain, the technology (any named engine is a benchmark candidate only), and whether one workspace is primary anywhere or everywhere (H9, S5, CP-T).

**P7 — Exit paths produce experiences, records, states and outcomes — reproducible, and accountable once issued.** Some outcomes are generated artefacts (documents, models, datasets); some are **continuing actions and maintained states** (a running service, an ongoing compliance posture, a maintained schedule); some are achieved through coordinated human, organisational, digital and physical action that the environment supports and records rather than performs. Whatever is regenerable is regenerated from the record; whatever is **issued** becomes a versioned record per the Glossary — traceable, reproducible on demand, never silently overwritten. Named output types anywhere in this charter (drawings, toolpaths, permit sets…) are illustrative examples, not the definition.

**P8 — Provenance everywhere.** Every decision (human or system), every number, every verdict, every conversion carries its origin. The decision and change history is a first-class asset of the project.

**P9 — Research evidence is part of the product foundation.** NEXA's foundation is
not validated by a polished final demonstration. Each search, prompt, mathematical or
physical rule, experiment, failure, correction and owner decision is preserved in its
own research context. Foundational blocks are researched sequentially; a later success
cannot retroactively prove an earlier assumption, and nothing is promoted without
status, provenance, scope and limitation.

> **We are decomposing the research so we can prove the foundations independently;
> we are not decomposing NEXA itself into a fixed waterfall.**

Research stages are bounded methodology, not NEXA architecture. They close with honest
demonstrated, falsified or underdetermined verdicts rather than waiting for complete
knowledge. Later evidence may trigger a scoped, preserved revision; it does not justify
automatic stage creation or an endless research programme.

---

## I-B. BUSINESS PRINCIPLES (separate stratum — not part of the invention)

*Owned by the business-requirements process (CP-B); recorded here only so they are not mistaken for omissions.*

- Value is promised in measurable outcomes ("a compliant concept in two hours instead of two days"), never technology labels.
- Metrics of merit: hours saved, subscriptions eliminated, steps removed, errors detected, alternatives evaluated, training time required.
- Migration bridges (including competitors' APIs) are adoption strategy, not architecture.

---

## II. CURRENT ARCHITECTURAL HYPOTHESES

*Believed and design-guiding; explicitly falsifiable; each names its test. Nothing here is law.*

**H1 — SUPERSEDED by the owner amendment of 16 August 2026.** The earlier
five-component cut and named capability layer are not the product architecture. Any
future component cut must implement the direct `purpose / intent -> NEXA -> reality`
relationship without reintroducing engineering-system categories as the middle.

**H2 — A minimal, justified core is achievable.** Candidate universal abstractions: identity, versioning, relationship, constraint, status, provenance — joined by **party, responsibility, obligation, authority, schedule, resource, risk**. Suspected cross-domain concepts from engineering (space, time, material, cost, tolerance, units) remain suspects — examples drawn from one family of domains, not commitments. Admission rule: a concept enters the core only when **broadly necessary across domains and formally justified in writing.** *Test:* S1 across dissimilar domain families; the vocabulary both need but the core lacks is the finding.

**H3 — Purpose and reality are distinct, bidirectional sources.** Purpose states what
should become true; observations and bounded evidence state what may already be true.
NEXA reconciles them without requiring either side to become an engineering design.
Authority is partitioned by assertion kind, and disagreement between desired and
observed reality remains explicit rather than being silently overwritten. *Test:* S2.

**H4 — An explicit epistemic ledger.** Every assertion carries status (`proposed · assumed · derived · simulated · tested · measured · proven · disputed`), an evidence class per P5, confidence, and provenance. The record must hold incomplete, uncertain and provisional information — representing uncertainty is a feature; false certainty is the failure mode. Evaluation *changes* status; it never blocks representation. Strictness lives in two places only: status upgrades require the corresponding evidence, and every exit path declares the statuses it was produced from. *Test:* S2/S4.

**H5 — REFRAMED by the owner amendment of 16 August 2026.** NEXA may internally use
temporary representations or transformations while solving, but no domain compiler,
engineering representation or specialist software is a required architectural layer.
Any internal transformation must remain invisible as a human prerequisite and must be
discardable without changing the purpose-to-reality contract.

**H6 — Evaluation runs as a continuous assurance loop.** Verdicts are recomputed when rules, capabilities, prices or observed reality change; verdict drift is surfaced, not discovered by accident. *Test:* S4 re-run after a rule change.

**H7 — Direct interaction can be lifted into intent.** A grab-and-drag or an in-workspace instruction becomes a recorded decision/constraint through the same chain as language — the known round-trip failure of model-driven engineering, treated as solvable until evidence says otherwise. *Test:* S5.

**H8 — Owner-established abstraction distinction.** Existing systems may contain
individual ingredients, but no existing product has completed NEXA as defined here:
human purpose as the primary computational object, no required engineering-centric
intermediate, and an accountable solve path to reality. Prior-system study remains
useful for learning and competitive awareness; it does not reopen this product fact.
Patentability and particular implementation claims are separate questions.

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
- **Q11** — Prior-system audit (standing): which ingredients exist elsewhere, where
  do those systems retain engineering-centric dependency, and what can NEXA learn
  without adopting that dependency?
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

## V. THE EVIDENCE-SAMPLE FIREWALL

1. A bounded domain sample supplies evidence about one reality; it does not define the
   NEXA architecture, workflow or ontology.
2. Sample-specific terms remain at the evidence boundary unless they are formally
   justified as universally necessary to the purpose-to-reality relationship.
3. A specialist tool, artifact type or workflow can never enter the core merely
   because the sample uses it.
4. The firewall test is direct: remove the sample's engineering vocabulary and tool
   ecosystem. If NEXA can no longer represent purpose, reality, evidence,
   consequences, responsibility, authority and decision, the architecture is biased
   and must be corrected.

---

## VI. What this charter is not

Not a product specification, roadmap or technology selection. Sections II–IV may
change under evidence through documented amendment; Section I changes only by explicit
owner decision. The owner-established NEXA abstraction distinction is binding. Claims
about a particular implementation, patent, safety, usability, execution or scale still
require their own evidence.

---

## Appendix A — Domain-bias audit (review evidence, NON-constitutional)

*Recorded to show v0.5/v0.6 was checked for domain bias. These classifications are review findings, not permanent law — they may change as research develops.*

| Reference | Where | Classification |
|---|---|---|
| "10 mm bearing hole, H7…" vs "hole wizard" | P3 | Illustrative example |
| CAD, CAE, BIM, PLM, simulation, planning, rendering | P0 + owner amendment | External engineering-centric paradigm; artifacts may be evidence, systems are not NEXA architecture |
| Drawings, toolpaths, permit sets | P7 | Illustrative examples of issued records |
| Manufacturing, physical products | P7, H3, vision | Optional domain capability; one outcome class |
| Unreal / any real-time 3D engine | P6, H9, S5 | Replaceable implementation candidate + open hypothesis |
| Geometry, scans, spatial concepts | H2, H3, S2 | Open hypothesis (whether space belongs in core) / illustrative entry examples |
| Geometry kernels, workspace engines, model providers | §VI | Replaceable implementations, CP-T benchmark decisions |
| Progressive lowering / compiler framing | H5, S3 | Open technical hypothesis, optional pattern |
| Imported models, exchange formats | S6, §I-B | Migration bridge |
| Vendor APIs | §I-B | Migration bridge, never architecture |
| "Building program / machined part" | S1 | Illustrative; S1 forcibly includes a non-engineering domain |
| MBSE/PLM/IBN/MDE/generative platforms | H8, Q11 | External ingredient/comparison systems that retain a different conceptual centre |
| Architecture / mechanical engineering | P1, §V | Entry-point candidates only, behind the firewall |
