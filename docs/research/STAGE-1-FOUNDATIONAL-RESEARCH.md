# Stage 1 — Foundational Research

> **Owner vision amendment — 16 August 2026:** this preserved research predates the
> binding product decision that no existing product has completed NEXA as now defined.
> Its source findings and uncertainty notes remain historical research evidence, but
> they do not reopen the direct `HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY`
> architecture or place engineering systems inside NEXA.

**Status:** APPROVED · Started: 5 August 2026 · Research pass completed: 5 August 2026 · Approved by Nandha: 5 August 2026

**Governing documents:** `../charter/FOUNDING-CHARTER.md` and `../charter/EXECUTION-ROADMAP.md`

## Purpose and boundary

This document gathers only the evidence needed to design the provisional Stage 3 model and specify the seven Stage 4 falsification experiments. It does not establish novelty, approve architecture, choose technology, select a product domain, or convert any charter hypothesis into fact.

## Evidence method

- Prefer primary sources: standards, official specifications, original research papers, and official system documentation.
- Record the source's publication or revision date and access date.
- Separate what a source explicitly establishes from our inference.
- Record material contradictions rather than forcing agreement.
- Label unresolved claims and avoid universal-negative novelty claims.
- Keep design implications provisional until tested.

**Finding labels:** **Established by source** · **Supported synthesis** · **Inference** · **Open**

**Audit scope:** This was a bounded design-oriented search, not a systematic literature review or patent search. It covered standards bodies, original research, official open-source documentation, and official documentation for representative commercial systems. Searches emphasized intent-based systems, semantic/provenance models, evidence and uncertainty, automated planning and capability interfaces, bidirectional transformations, temporal/versioned records, authority/policy models, MBSE, digital twins, workflow/case systems, BDI agents, and operational ontologies. All Web sources were accessed on 5 August 2026.

## Executive synthesis

- No single existing vocabulary should be adopted as the core. The evidence instead supports a small assertion-centered model with domain vocabularies admitted through explicit contracts and justification.
- An authoritative semantic record should be authoritative about custody, history, evidence, status, and reconciliation of assertions—not a database that silently selects one “truth.”
- The candidate epistemic enum in H4 is useful as a requirements list but probably wrong as one field: lifecycle state, evidence method, evaluation verdict, uncertainty, and dispute must be representable simultaneously.
- Intent, policy, plan, decision, observation, interaction, responsibility, and capability result are different assertion or record kinds. Input channel does not determine kind or authority.
- Planning, authorization, execution, observation, and evaluation must remain separate. A capability completing successfully is evidence of execution, not automatic proof of the desired outcome.
- Direct manipulation can be synchronized structurally, but its human meaning is underdetermined. Interaction must first be recorded as an event and only then lifted into a typed, provenance-bearing assertion, with confirmation proportional to ambiguity and risk.
- Stable subject identity must be separated from immutable assertion/revision identity. Valid time, record time, and derivation dependencies are needed for correction and minimal re-evaluation.
- Authentication, operational permission, assertion authority, approval responsibility, execution responsibility, and accountability are distinct. Multi-party conflicts must not collapse through last-write-wins.
- Intent-Based Networking comes closest to the published conceptual closed loop; PLM comes closest to industrial-scale configuration/change custody; agentic-AI platforms come closest to the current task–tool–trace/evaluate runtime loop; Palantir Foundry comes close to a commercial semantic/action layer; SysML v2 comes close to formal lifecycle modeling; and MDE/MDA supplies the clearest historical warning about primary models, transformation, synchronization, and adoption. These are different axes, not one defensible ordinal ranking. The complete cross-domain combination remains unestablished by this audit.
- The evidence is sufficient to draft Stage 3 and pre-specify the seven Stage 4 experiments, while leaving technology and final architecture open.

## 1. Representing intent, decisions, observations, constraints, and responsibilities

### Sources

- A. Clemm et al., [RFC 9315: Intent-Based Networking — Concepts and Definitions](https://www.rfc-editor.org/rfc/rfc9315.html), October 2022; accessed 5 August 2026.
- Object Management Group, [System Modeling Language (SysML) v2.0](https://www.omg.org/spec/SysML/2.0), specification version dated September 2025; [final adoption approved](https://www.omg.org/news/releases/pr2025/07-21-25.htm) 21 July 2025; accessed 5 August 2026.
- W3C, [ODRL Information Model 2.2](https://www.w3.org/TR/2018/REC-odrl-model-20180215/), Recommendation, 15 February 2018; accessed 5 August 2026.
- Object Management Group, [Case Management Model and Notation (CMMN) 1.1](https://www.omg.org/cmmn/index.htm), December 2016; accessed 5 August 2026.
- Object Management Group, [Business Process Model and Notation (BPMN) 2.0.2](https://www.omg.org/spec/BPMN/2.0.2/), January 2014; accessed 5 August 2026.

### Findings

- **Established by source:** RFC 9315 defines intent as declarative operational goals and outcomes without prescribing implementation. It explicitly distinguishes intent from policy (rules governing behavior) and service models (descriptions of offered services), and gives intent a lifecycle including ingestion, translation, orchestration, assurance, change, and retraction.
- **Established by source:** SysML v2 formally represents requirements, constraints, structure, behavior, analysis, verification, relationships, and dependencies. This demonstrates that several needed assertion categories can coexist in a precise model, but in a systems-engineering scope.
- **Established by source:** ODRL represents parties, permissions, prohibitions, duties, constraints, assigners, assignees, and conflict strategies. It demonstrates that responsibility-like statements need explicit parties, roles, actions, objects, conditions, and policy context.
- **Established by source:** BPMN models prescribed processes; CMMN was created for less predictable, event-driven case work centered on evolving information with humans retaining control. Together they show that one representation of work does not fit both predetermined procedures and adaptive outcome pursuit.
- **Supported synthesis:** An incoming expression should not be stored under the single label `intent`. At minimum, the system must distinguish desired outcome, constraint, preference, partial solution, direct instruction, decision, observation, responsibility/obligation, and question. These kinds have different authority and evaluation rules.
- **Supported synthesis:** The original expression and its interpreted assertions are different records. The expression is evidence of what was communicated; an interpretation is a revisable claim about its meaning.

### Contradictions

- RFC 9315's strict outcome-level definition excludes implementation instructions, while Charter P3 intentionally permits users to express partial solutions and direct instructions. The conflict is terminological, not necessarily architectural: the environment can accept many expression kinds without calling all of them intent.
- BPMN assumes work can be represented substantially as a process; CMMN exists because important work is not predictably ordered. The environment therefore cannot impose one global workflow or pipeline.
- Existing languages are strong within their scopes but none of these sources defines a single domain-independent model spanning normative goals, factual observations, decisions, evidence, responsibilities, and changing authority.

### Open questions

- What is the smallest assertion-kind vocabulary that represents both Stage 2 cases without domain leakage?
- Are preferences soft constraints, ranking functions, or their own assertion kind?
- When does an interpreted expression become an accepted decision rather than a proposal requiring confirmation?
- How should conditional, time-bounded, scoped, and counterfactual intentions be represented?

### Provisional design and experiment implications

- Preserve the source expression, interpretation activity, and resulting assertions separately.
- Give each assertion an explicit kind and polarity; do not infer authority merely from the input channel.
- Represent procedures/plans separately from desired outcomes so a proposed method cannot silently replace the goal.
- Stage 4 experiment 1 must force the same small assertion vocabulary through two dissimilar cases. Experiment 2 must include hard constraints, soft preferences, and a conflict stated in the user's own terms.

## 2. Authoritative semantic records

### Sources

- W3C, [RDF 1.1 Concepts and Abstract Syntax](https://www.w3.org/TR/2014/REC-rdf11-concepts-20140225/), Recommendation, 25 February 2014; accessed 5 August 2026.
- W3C, [PROV-DM: The PROV Data Model](https://www.w3.org/TR/2013/REC-prov-dm-20130430/), Recommendation, 30 April 2013; accessed 5 August 2026.
- W3C, [Shapes Constraint Language (SHACL)](https://www.w3.org/TR/2017/REC-shacl-20170720/), Recommendation, 20 July 2017; accessed 5 August 2026.
- Paul Groth, Andrew Gibson and Jan Velterop, [The anatomy of a nanopublication](https://doi.org/10.3233/ISU-2010-0613), 1 February 2010; accessed 5 August 2026.
- Wikidata, [Help: Statements](https://www.wikidata.org/wiki/Help:Statements), living official documentation; accessed 5 August 2026.

### Findings

- **Established by source:** RDF supplies a domain-independent graph model of subject–predicate–object statements and supports globally identified resources, but a bare triple does not carry its own source, status, authority, or evidence.
- **Established by source:** PROV-DM supplies domain-independent entities, activities, agents, derivations, attribution, association, delegation, revision, bundles, and relations between versions or aspects of the same thing.
- **Established by source:** SHACL validates an RDF data graph against separately expressed shapes and produces a structured validation report. A conforming result means that the checked graph satisfied those shapes in that run; it is not proof that every assertion in the graph is true.
- **Established by source:** Nanopublications package a small assertion separately from the provenance of that assertion and the publication information of the package. Wikidata statements likewise add qualifiers, references, and ranks to a core claim and permit multiple values.
- **Supported synthesis:** The charter's “authoritative semantic record” should be authoritative about custody—which assertions exist, who made them, their evidence and status, how they relate, and what changed—not authoritative by declaring one stored value universally true.
- **Supported synthesis:** Assertions must be first-class identifiable records. Otherwise per-assertion evidence, disagreement, authority, effective time, and status cannot be represented reliably.

### Contradictions

- RDF's easy graph merge is useful for integration but can erase source boundaries if assertion identity and graph/bundle provenance are not preserved.
- A conventional “single source of truth” tends toward one current value. The charter requires multiple perspectives and disagreements to coexist. “One system of record” and “one accepted value” must therefore remain distinct concepts.
- Semantic consistency, structural validation, and factual truth are different. RDF/ontology inference and SHACL can establish formal consequences or conformance, not real-world truth.

### Open questions

- What is the atomic assertion boundary: one relation, an n-ary relation, or a small assertion bundle?
- Which contradictions can be detected generically, and which require domain semantics?
- When may equivalent assertions from different sources be linked, and when must they remain separate despite matching content?
- What is the minimum useful core without committing to RDF or any other storage technology?

### Provisional design and experiment implications

- Model `Assertion` independently from its subject, value, evidence, assessment, and source expression.
- Preserve separate assertions even when their content matches; equivalence can be asserted without destructive deduplication.
- Treat constraints/validation rules as versioned inputs to an evaluation, and store the resulting verdict as a new provenance-bearing record.
- Stage 4 experiments 3 and 4 must demonstrate coexistence of incompatible assertions without overwriting either one.

## 3. Epistemic status, evidence, confidence, and uncertainty

### Sources

- Michelle Giglio et al., [ECO: the Evidence and Conclusion Ontology, an update for 2022](https://pmc.ncbi.nlm.nih.gov/articles/PMC8728134/), 2022; accessed 5 August 2026.
- Barry N. Taylor and Chris E. Kuyatt, [NIST Technical Note 1297: Guidelines for Evaluating and Expressing the Uncertainty of NIST Measurement Results](https://www.nist.gov/pml/nist-technical-note-1297), 1994 edition; accessed 5 August 2026.
- W3C Uncertainty Reasoning Incubator Group, [Uncertainty Reasoning for the World Wide Web](https://www.w3.org/2005/Incubator/urw3/XGR-urw3-20080331/), final report, 31 March 2008; accessed 5 August 2026.
- W3C, [PROV-DM](https://www.w3.org/TR/2013/REC-prov-dm-20130430/), Recommendation, 30 April 2013; accessed 5 August 2026.
- SMT-LIB Initiative, [SMT-LIB Standard 2.7](https://smt-lib.org/papers/smt-lib-reference-v2.7-r2025-07-07.pdf), 7 July 2025; accessed 5 August 2026.

### Findings

- **Established by source:** ECO separates the type of supporting evidence from the method used to make the assertion (human/manual or automatic). It includes experimental, computational, similarity, and documented-statement evidence, demonstrating that “how supported” and “who/what asserted” are separate dimensions.
- **Established by source:** NIST measurement guidance requires a quantitative measurement result to be accompanied by its uncertainty and the method/components used to determine it. A confidence interpretation must state its basis.
- **Established by source:** The W3C uncertainty report finds multiple kinds of uncertainty and multiple calculi; it does not establish one universal uncertainty representation for every Web claim.
- **Established by source:** SMT-LIB distinguishes `sat`, `unsat`, and `unknown`; an unsatisfiable core is sufficient for inconsistency but is not required to be minimal. This matters because a machine-produced conflict set is not automatically the smallest or most human-useful explanation.
- **Supported synthesis:** The charter's candidate list (`proposed`, `assumed`, `derived`, `simulated`, `tested`, `measured`, `proven`, `disputed`) mixes at least four dimensions: lifecycle/acceptance state, derivation method, evidence class, and challenge/dispute state.
- **Supported synthesis:** Those labels cannot safely be one mutually exclusive field. A claim may simultaneously be measured, derived from calibrated inputs, accepted for one purpose, disputed by a party, and carry numerical uncertainty.
- **Supported synthesis:** Confidence is not a universal evidence-strength number. Measurement uncertainty, statistical probability, model confidence, expert judgment, and logical proof have different meanings and should not be ranked on one unlabeled scale.

### Contradictions

- A logical proof can be decisive relative to formal premises while those premises are only assumed or measured. Calling the resulting real-world claim simply `proven` would overstate it.
- A measured value is not inherently stronger than a simulation for every question; applicability, calibration, sampling, model validity, and scope determine what each supports.
- The desire for simple visible statuses conflicts with the need to preserve multidimensional evidence. The interface may summarize, but the record must retain the underlying dimensions.

### Open questions

- Which status transitions require human approval, and which can an evaluator perform automatically?
- How should uncertainty propagate through mixed symbolic, numerical, simulated, and human-judgment derivations?
- How are evidence quality and evidence class represented without pretending that one scalar orders all evidence?
- Does dispute attach to an assertion, its interpretation, its evidence, its authority, or any combination?

### Provisional design and experiment implications

- Stage 3 should test separate fields/relations for assertion lifecycle, evidence class, derivation method, evaluation verdict, uncertainty/confidence, and dispute.
- An evaluation must cite exact premises, rules, capability/version, parameters, and resulting evidence; a status upgrade is a provenance-bearing event, never an in-place relabel without explanation.
- `proven` should mean proven relative to explicitly identified formal premises and rules. Exits must expose the statuses and assumptions of those premises.
- Stage 4 experiment 3 must include at least one assertion with multiple simultaneous dimensions (for example, measured and disputed) so a flat enumeration fails visibly if retained.

## 4. Capability planning, execution, and evaluation

### Sources

- Drew McDermott et al., [PDDL — The Planning Domain Definition Language](https://www.cs.cmu.edu/~aips98/planning-competition.html), AIPS-98 planning competition specification, 1998; accessed 5 August 2026.
- Kutluhan Erol, James Hendler and Dana Nau, [HTN Planning: Complexity and Expressivity](https://www.cs.umd.edu/~nau/papers/erol1994htn.pdf), AAAI-94, 1994; accessed 5 August 2026.
- W3C, [Web of Things Thing Description 1.1](https://www.w3.org/TR/2023/REC-wot-thing-description11-20231205/), Recommendation, 5 December 2023; accessed 5 August 2026.
- ROS 2, [Actions](https://docs.ros.org/en/rolling/Concepts/Basic/About-Actions.html), official rolling documentation; accessed 5 August 2026.
- A. Clemm et al., [RFC 9315](https://www.rfc-editor.org/rfc/rfc9315.html), October 2022; accessed 5 August 2026.

### Findings

- **Established by source:** PDDL separates a domain model (predicates/actions) from a problem (initial state/goals), enabling planners to propose action sequences. HTN planning adds domain-supplied task decomposition and is more expressive than simple STRIPS-style operators.
- **Established by source:** WoT Thing Description gives heterogeneous physical or virtual things a common interaction model of properties, actions, and events, plus data schemas, protocol forms, and security metadata. It describes how a capability can be invoked; it does not choose goals or plans.
- **Established by source:** ROS 2 actions provide a runtime contract for long-running goals with feedback and cancellation/preemption, showing that invocation is not adequately modeled as a synchronous function return.
- **Established by source:** RFC 9315 separates intent fulfillment from intent assurance and treats assurance as continuous because achieved state can drift from intended state.
- **Supported synthesis:** Planning, invocation, execution, observation, and evaluation are separate activities. A planner proposes a capability plan; an executor runs approved steps; observations report effects; an evaluator judges claims against versioned criteria.
- **Supported synthesis:** A capability description needs more than an API signature: identity/version, provider, inputs/outputs, preconditions, declared effects, side effects, authority needs, expected evidence, cancellation/compensation behavior, cost/resource properties, and applicable scope.
- **Supported synthesis:** Plans and capability outputs are assertions until evaluated. Successful execution does not by itself prove the desired outcome occurred in reality.

### Contradictions

- Classical planning generally depends on explicit state and action semantics, while real environments are partially observed, changing, and include humans and organizations whose behavior is not a deterministic operator.
- HTN methods encode procedural know-how but can also smuggle existing workflows into the conceptual core. They belong, when useful, under replaceable domain capabilities.
- A generic action interface can standardize invocation yet say little about semantic fitness, evidence quality, or who may authorize the action.

### Open questions

- What minimum capability metadata is necessary for Stage 4 experiment 7 without designing a universal planner?
- How should plans mix software calls, machine operations, requests to humans, and organizational approvals?
- What makes a capability result reproducible when the service, model, external data, or physical environment changes?
- How should partial failure, cancellation, compensation, and irreversible side effects be recorded and evaluated?

### Provisional design and experiment implications

- Keep capability descriptions, proposed plans, authorization decisions, execution attempts, outputs, observations, and evaluations as distinct identified records.
- Require pre-written evaluation criteria and expected evidence before execution where practicable.
- Record capability and rule versions plus exact inputs so an evaluation is replayable or honestly labeled non-replayable.
- Stage 4 experiment 7 needs only one narrow capability with explicit input/output and evaluation contracts; it should not attempt to prove a universal planner.

## 5. Bidirectional interaction and assertion lifting

### Sources

- J. Nathan Foster et al., [Combinators for Bi-Directional Tree Transformations: A Linguistic Approach to the View Update Problem](https://www.cis.upenn.edu/~bcpierce/papers/newlenses-full.pdf), technical report, 7 August 2004; accessed 5 August 2026.
- Ravi Chugh et al., [Programmatic and Direct Manipulation, Together at Last](https://arxiv.org/abs/1507.02988), 10 July 2015; accessed 5 August 2026.
- Perdita Stevens, [A Landscape of Bidirectional Model Transformations](https://www.research.ed.ac.uk/en/publications/a-landscape-of-bidirectional-model-transformations/), 2008; accessed 5 August 2026.
- Ben Shneiderman, [Applying direct manipulation concepts](https://www.cs.umd.edu/~ben/publications.html), 1986 publication listing and abstract; accessed 5 August 2026.
- W3C, [PROV-DM](https://www.w3.org/TR/2013/REC-prov-dm-20130430/), Recommendation, 30 April 2013; accessed 5 August 2026.

### Findings

- **Established by source:** Direct manipulation is characterized by continuous representation, rapid incremental and reversible actions, and immediately visible effects. These properties describe interaction quality, not the semantic meaning or authority of each gesture.
- **Established by source:** Bidirectional “lenses” formalize forward views and backward updates with round-trip laws. When a forward transformation discards information, a backward update requires the prior concrete state, defaults, restrictions, or another policy to reconstruct a result.
- **Established by source:** Sketch-n-Sketch infers program changes from direct output manipulation using execution traces and heuristics specifically because multiple source updates can match one visible change.
- **Supported synthesis:** A workspace action is first an observed interaction event. Turning it into a constraint, decision, preference, correction, exploratory change, or command is an interpretation that may be ambiguous and must carry provenance.
- **Supported synthesis:** “Lifted into intent” is too strong as a default. The correct target is a typed recorded assertion, possibly only `proposed`, with confirmation when semantics or authority are uncertain.
- **Supported synthesis:** Round-trip consistency of data does not establish round-trip preservation of human meaning. Structural synchronization and semantic interpretation require separate tests.

### Contradictions

- Direct manipulation aims to feel immediate, while explicit semantic confirmation can interrupt flow. The system needs a risk- and ambiguity-sensitive confirmation policy rather than always-confirm or never-confirm.
- Multiple semantic interpretations can yield the same visible state. No generic synchronization law identifies which interpretation the human intended.
- Reversing a digital edit may be easy; reversing an external action triggered by that edit may be impossible.

### Open questions

- Which interactions are safe to record automatically as low-risk observations, and which require confirmation as normative decisions?
- How should the system show its inferred meaning without forcing users to operate a formal modeling tool?
- Can interpretation confidence be calibrated well enough to drive confirmation behavior?
- What is the correction mechanism when the user rejects a lifted assertion after downstream work has begun?

### Provisional design and experiment implications

- Record the raw interaction event, affected object identity, before/after state, actor, workspace/version, timestamp, and interpretation separately.
- Require the interpretation to name its assertion kind and authority basis; retain rejected interpretations as history without treating them as active requirements.
- Stage 4 experiment 6 must include an ambiguous manipulation where “intent” would be the wrong automatic label and must test correction/reversal.
- Workspace synchronization should use explicit deltas and correlation identifiers; external side effects need separate authorization and compensation handling.

## 6. Provenance, identity, and change history

### Sources

- W3C, [PROV-DM](https://www.w3.org/TR/2013/REC-prov-dm-20130430/), Recommendation, 30 April 2013; accessed 5 August 2026.
- Christian S. Jensen, Michael D. Soo and Richard T. Snodgrass, [Unification of Temporal Data Models](https://doi.org/10.1109/ICDE.1993.344056), ICDE, April 1993; accessed 5 August 2026.
- Martin Fowler, [Event Sourcing](https://martinfowler.com/eaaDev/EventSourcing.html), 12 December 2005; accessed 5 August 2026.
- Marc Shapiro et al., [A Comprehensive Study of Convergent and Commutative Replicated Data Types](https://webarchive.di.uminho.pt/haslab.uminho.pt/cbm/publications/comprehensive-study-convergent-and-commutative-replicated-data-types.html), INRIA RR-7506, January 2011; accessed 5 August 2026.
- FORCE11, [Joint Declaration of Data Citation Principles](https://force11.org/group/joint-declaration-of-data-citation-principles-final/), 2014; accessed 5 August 2026.

### Findings

- **Established by source:** PROV-DM relates entities, activities, and agents through generation, use, derivation, attribution, delegation, revision, specialization, and alternate representations. It explicitly distinguishes a changing thing in general from particular time- or context-specific entities.
- **Established by source:** Bitemporal models distinguish valid time (when something applies in the modeled world) from transaction/record time (when the database recorded it). Corrections therefore need not rewrite what the system previously knew.
- **Established by source:** Event sourcing retains state-changing events and can rebuild or query prior application states. Fowler also identifies difficulty replaying interactions with external systems and preventing duplicate external effects.
- **Established by source:** CRDTs can make replicated data converge under defined mathematical conditions without foreground synchronization. Convergence does not determine which human goal, authority, or disputed assertion should prevail.
- **Established by source:** Data citation principles require persistent, globally unique identification and enough version/provenance specificity to verify the exact data supporting a claim.
- **Supported synthesis:** Stable subject identity, assertion identity, assertion revision, and record event are different. Editing a requirement should create a new assertion state/revision while preserving the identity of the subject and the lineage from the earlier assertion.
- **Supported synthesis:** Change impact requires explicit dependency/derivation links; a timestamped audit log alone cannot determine which downstream claims are affected.

### Contradictions

- Content-addressed or immutable version identity changes whenever content changes, while users need the real-world subject to retain identity across changes. Both identities are needed.
- Event replay can reproduce internal state only if rules, capability versions, inputs, and external responses are also preserved or explicitly declared unavailable.
- Automatic merge/convergence resolves data-structure conflicts, not semantic disagreements or authority conflicts.

### Open questions

- What events change the subject itself versus only an assertion about it?
- How are identity split, merge, substitution, and mistaken identity represented?
- Which derived assertions can be incrementally invalidated and recomputed, and which require human review?
- How long must evidence, external responses, and executable capability versions remain available for honest reproducibility?

### Provisional design and experiment implications

- Use immutable assertion/event identifiers and a separate stable subject identifier; link revisions explicitly rather than overwriting history.
- Store both effective/valid time and record time when the distinction matters.
- Make derivation dependencies queryable so a changed input can mark affected outputs stale before recomputation.
- Stage 4 experiment 5 must verify stable subject identity, a new requirement revision, preservation of the old record, and a minimal explainable affected set.

## 7. Multi-party authority, responsibility, and accountability

### Sources

- W3C, [ODRL Information Model 2.2](https://www.w3.org/TR/2018/REC-odrl-model-20180215/), Recommendation, 15 February 2018; accessed 5 August 2026.
- NIST, [SP 800-162: Guide to Attribute Based Access Control](https://csrc.nist.gov/pubs/sp/800/162/upd2/final), January 2014, updated 2 August 2019; accessed 5 August 2026.
- W3C, [PROV-DM](https://www.w3.org/TR/2013/REC-prov-dm-20130430/), Recommendation, 30 April 2013; accessed 5 August 2026.
- NIST, [Artificial Intelligence Risk Management Framework 1.0](https://doi.org/10.6028/NIST.AI.100-1), 26 January 2023; accessed 5 August 2026.
- W3C, [Decentralized Identifiers v1.0](https://www.w3.org/TR/2022/REC-did-core-20220719/), Recommendation, 19 July 2022; accessed 5 August 2026.
- W3C, [Verifiable Credentials Data Model v2.0](https://www.w3.org/TR/vc-data-model-2.0/), Recommendation, 15 May 2025; accessed 5 August 2026.

### Findings

- **Established by source:** ODRL explicitly models parties in assigner/assignee functions, permissions, prohibitions, duties, constraints, remedies/consequences, inheritance, and conflict strategies. Its normative scope is usage policy for assets, not general organizational or legal authority.
- **Established by source:** NIST ABAC determines authorization from attributes of the subject, object, requested operation, and sometimes environment, evaluated against policy. It addresses whether an operation is allowed, not whether an asserted claim is true or a person's decision is substantively legitimate.
- **Established by source:** PROV-DM can state that an agent was responsible for an entity/activity and that one agent acted on behalf of another. It records provenance of delegation but does not itself define legal liability or approval policy.
- **Established by source:** NIST AI RMF says effective risk management requires defined accountability mechanisms, roles, responsibilities, communication, and organizational commitment; a technical framework alone does not create those conditions.
- **Established by source:** DIDs allow a controller to prove control of an identifier; Verifiable Credentials allow issuer claims to be cryptographically verifiable. Cryptographic authenticity proves who issued/control-signed something, not that the issuer possessed the relevant real-world authority or that the claim is true.
- **Supported synthesis:** Authentication, permission to perform an operation, authority to make a normative assertion, responsibility to execute, responsibility to approve, and later accountability/liability are separate relations.
- **Supported synthesis:** Multi-party conflict cannot be solved safely by last-write-wins. Conflicting assertions should coexist with their party, role, authority source, scope, effective period, and dispute state until a duly authorized resolution is recorded.

### Contradictions

- Centralized role assignment is operationally simple but can conceal cross-organization boundaries where no single party has unilateral authority.
- Cryptographically verifiable identity can strengthen attribution while increasing privacy and correlation risks; identity proof must be proportionate to the decision.
- A system can technically enforce access rules yet still encode the wrong organizational or legal authority policy.

### Open questions

- How is authority established, delegated, limited, revoked, and transferred across organizations and jurisdictions?
- How are joint decisions, veto rights, quorum, qualified-professional reservations, and emergency overrides represented?
- Which actions may proceed under unresolved disagreement, and who accepts the risk?
- How should privacy-minimizing identity coexist with durable accountability records?

### Provisional design and experiment implications

- Model party, role, authority grant/source, scope, validity period, delegation chain, obligation, approval, and execution responsibility explicitly.
- Every normative assertion and action authorization must cite its authority basis; provenance alone is insufficient.
- Preserve disagreement as state and record the authority and reasoning of any resolution.
- Both Stage 2 cases should contain at least two parties with non-identical authority so Stage 3 cannot accidentally assume one user owns all intent.

## 8. Nearest prior systems and unresolved problems

### Sources

- IRTF, [RFC 9315: Intent-Based Networking](https://www.rfc-editor.org/rfc/rfc9315.html), October 2022; accessed 5 August 2026.
- Object Management Group, [SysML v2](https://www.omg.org/sysml/SysML-2.htm), specification version dated September 2025; [final adoption approved](https://www.omg.org/news/releases/pr2025/07-21-25.htm) 21 July 2025; accessed 5 August 2026.
- Palantir, [Foundry Ontology overview](https://www.palantir.com/docs/foundry/ontology/overview), current official product documentation; accessed 5 August 2026.
- Microsoft, [Azure Digital Twins models](https://learn.microsoft.com/en-us/azure/digital-twins/concepts-models) and [query language](https://learn.microsoft.com/en-us/azure/digital-twins/concepts-query-language), current official product documentation; accessed 5 August 2026.
- Object Management Group, [BPMN 2.0.2](https://www.omg.org/spec/BPMN/2.0.2/) and [CMMN 1.1](https://www.omg.org/cmmn/index.htm), 2014 and 2016; accessed 5 August 2026.
- Anand S. Rao and Michael P. Georgeff, [BDI Agents: From Theory to Practice](https://aaai.org/papers/icmas95-042-bdi-agents-from-theory-to-practice/), ICMAS, 1995; accessed 5 August 2026.
- W3C standards used above: [RDF 1.1](https://www.w3.org/TR/2014/REC-rdf11-concepts-20140225/), [PROV-DM](https://www.w3.org/TR/2013/REC-prov-dm-20130430/), [SHACL](https://www.w3.org/TR/2017/REC-shacl-20170720/), [ODRL 2.2](https://www.w3.org/TR/2018/REC-odrl-model-20180215/), and [WoT Thing Description 1.1](https://www.w3.org/TR/2023/REC-wot-thing-description11-20231205/); accessed 5 August 2026.

### Comparison by loop component

| System family | Portions of the charter loop demonstrably implemented or specified | Where the public evidence stops |
|---|---|---|
| Intent-Based Networking (IBN) | Declarative goals/outcomes; ingestion and refinement; translation; planning/orchestration; actuation; observations; assurance; correction; lifecycle and drift | Network-management domain; mainly operator intent; no demonstrated global multi-domain assertion/evidence/authority record or domain-appropriate workspaces |
| SysML v2 / MBSE | Formal requirements, constraints, structure, behavior, analysis, verification, relationships, traceability, textual/graphical views, and standardized model API | Systems-engineering model rather than a general operational environment; no standard full plan–execute–observe–assure loop; no general mixed-evidence epistemic ledger |
| Palantir Foundry Ontology | Semantic objects/properties/links plus actions, functions, applications, security, lineage, and operational edits over organizational data | Public product documentation does not establish the charter's full intent representation, per-assertion evidence grading, independent reproducible evaluation, cross-domain portability, or complete multi-party authority semantics; proprietary evidence limits inspection |
| Digital twins (Azure/AWS class) | Custom entity models, relationships/graphs, observed state, queries, time-series/history integrations, visualizations | Centered on modeled entities and observations; goal interpretation, general capability planning, normative authority, assertion disagreement, and evidence grading are not the core model |
| BPMN / CMMN / DMN family | Executable/prescribed processes, adaptive case work, human roles, events, decisions, and case information | Organizes work methods rather than a universal semantic/evidence record; weak fit for generating plans from outcomes or reconciling intended and observed reality across arbitrary domains |
| BDI agent architectures | Explicit beliefs, desires/goals, intentions/commitments, plan selection, and action in dynamic environments | Agent-centric internal reasoning; not an authoritative shared human/organizational record with graded external evidence, durable provenance, legal authority, and sovereign workspaces |
| Semantic Web / provenance / policy stack | Domain-independent statements, identifiers, provenance, validation, evidence packaging, policies, and device capability descriptions | A composable substrate, not one integrated operating loop; planning, human interaction, execution, assurance, and accountability must be supplied by applications |
| AI planning + workflow + WoT/ROS | Goal/problem models, proposed plans, executable tasks, device/service invocation, long-running feedback and cancellation | Components are separate and domain models are manually supplied; no shared authoritative assertion ledger or generic interpretation/authority/evaluation contract |

### Findings

- **Best-supported conclusion:** IBN is the closest published conceptual match to the complete closed loop because RFC 9315 explicitly joins declarative intent, interactive refinement, translation, orchestration, observed feedback, continuing assurance, corrective action, and intent lifecycle. It stops at network management and does not supply the charter's general multi-party semantic/evidence record.
- **Best-supported conclusion:** Palantir Foundry is among the closest publicly documented commercial operational platforms because its Ontology joins semantic objects/links with actions, functions, applications, security, lineage, and edits. Public documentation is insufficient to establish the complete charter loop, and proprietary implementation limits independent comparison.
- **Best-supported conclusion:** SysML v2 is the closest formal engineering-language family for requirements-to-analysis/verification traceability and interoperable model access. It remains a systems-engineering language/ecosystem, not the domain-independent continuing operating environment described by the charter.
- **Best-supported conclusion:** Digital twins are closest on understanding-from-reality and maintained observed state. BPM/CMMN systems are closest on coordinated accountable work. BDI/planning systems are closest on goal-to-plan/action reasoning. The W3C semantic stack is closest on reusable semantic, provenance, validation, policy, and capability-description building blocks.
- **Supported synthesis:** The landscape is fragmented by concern and domain. Multiple systems implement substantial portions; the unresolved integration problem is to combine them without collapsing assertion kinds, evidence, authority, domain boundaries, or human control.
- **Open, not established:** This bounded audit found no public source documenting one system that satisfies the complete charter loop across dissimilar domains. That is not proof that no such system exists.

### Contradictions

- Vendor documentation demonstrates described features, not independent proof of behavior, completeness, or failure modes.
- Standards specify capabilities but do not prove interoperable, usable, or scalable implementations.
- The word `intent` is used inconsistently; some products may be policy automation or abstract APIs under an intent label.
- Search visibility is uneven: confidential internal platforms, classified systems, unpublished prototypes, non-English work, and discontinued products may alter the novelty assessment.
- Comparing component families with an integrated product vision involves inference. The table therefore records only publicly evidenced portions and explicit stopping points.

### Open questions

- Has any deployed system made heterogeneous assertions with evidence/status/authority first-class while also planning, acting, observing, and continuously re-evaluating across genuinely dissimilar domains?
- Has any system solved loss-aware lifting from arbitrary direct interaction into correctly typed assertions with accountable confirmation?
- Has any system combined stable cross-version subject identity, minimal incremental re-derivation, disagreement preservation, and multi-organization authority at operational scale?
- Which prior attempts failed for semantic reasons versus business timing, interoperability, usability, computation cost, organizational resistance, or unavailable infrastructure?
- Can a minimal generic core survive the two Stage 2 cases without becoming either vacuous or a disguised engineering ontology?

### Provisional design and experiment implications

- Reuse proven concepts and standards selectively; do not claim novelty for RDF-like graphs, provenance, policy models, planning, digital twins, intent assurance, or bidirectional transformations individually.
- Stage 3 must define the integration contracts and semantic separations that prior families leave between them, not invent replacements for every component.
- Stage 4 should target the unresolved joins: shared representation across domains, contradiction/evidence coexistence, intent–observation reconciliation, identity-preserving change, interaction lifting, and evaluated capability execution.
- Continue the prior-system audit throughout later stages; a new close system is evidence that may revise H8 and the architecture.

### Corrective addendum — Charter H8 family coverage (5 August 2026)

This addendum closes a bounded-audit omission identified after Stage 1 approval. The original comparison did not explicitly cover PLM, generative platforms, current agentic-AI platforms, or named research prototypes even though Charter H8 requires those families to remain under audit. Stage 1 remains approved; its novelty conclusion and Stage 3 inputs are refined below before Stage 3 begins.

#### Sources

- PTC, [Managing Product Change in Windchill](https://support.ptc.com/help/windchill/plus/r13.1.2.0/en/Windchill_Help_Center/ccm_oview/CCMOviewChangeMgmtIntro.html) and [Part Version History](https://support.ptc.com/help/windchill/r13.1.2.0/en/Windchill_Help_Center/ccm_oview/CCMOviewPartHistoryVersions.html), current official product documentation; accessed 5 August 2026.
- Siemens, [Teamcenter product configuration](https://www.siemens.com/en-us/products/teamcenter/solutions/product-configuration-management/) and [PLM process management](https://www.siemens.com/en-gb/products/teamcenter/solutions/plm-process-management/), current official product documentation; accessed 5 August 2026.
- Autodesk, [Fusion Generative Design overview](https://help.autodesk.com/cloudhelp/ENU/Fusion-GenerativeDesign/files/GD-OVERVIEW.htm) and [design criteria](https://help.autodesk.com/cloudhelp/ENU/Fusion-GenerativeDesign/files/GD-DESIGN-CRITERIA.htm), current official product documentation; accessed 5 August 2026.
- OpenAI, [Agents SDK](https://openai.github.io/openai-agents-python/), and Microsoft, [Agent Framework workflows](https://learn.microsoft.com/en-us/agent-framework/workflows/workflows) and [evaluation](https://learn.microsoft.com/en-us/agent-framework/agents/evaluation), current official documentation; accessed 5 August 2026.
- Qingyun Wu et al., [AutoGen](https://arxiv.org/abs/2308.08155), 16 August 2023; Victor Dibia et al., [AutoGen Studio](https://arxiv.org/abs/2408.15247), 9 August 2024; and Guanzhi Wang et al., [Voyager](https://voyager.minedojo.org/), 2023; accessed 5 August 2026.

#### Comparison by loop component

| System family | Portions of the charter loop demonstrably implemented or specified | Where the public evidence stops |
|---|---|---|
| Industrial PLM / digital thread (Teamcenter and Windchill representatives) | Stable product/configuration identities, revisions and iterations, requirements/configuration links, formal change objects, approval workflows, assigned implementation tasks, release, inspection/variance handling, and durable histories | Product-lifecycle scope; intent is mainly structured requirements/change data; plans are mainly prescribed workflows; no demonstrated general assertion-level epistemic ledger, cross-domain interpretation, or outcome-generated capability planning |
| Engineering generative-design platforms (Fusion representative) | User objectives and limits plus geometric, performance, and manufacturing constraints generate multiple candidate outcomes that can be compared and promoted into designs | Bounded optimization/design exploration, not a continuing authoritative multi-party record; source authority, conflicting assertions, operational observation, and arbitrary capability orchestration remain outside the evidenced loop |
| Agentic-AI orchestration platforms (OpenAI Agents SDK and Microsoft Agent Framework representatives) | Natural-language tasks/instructions, iterative agent loops, tool invocation, delegation/handoffs, approval or guardrail points, run traces, and configured evaluation of agents/workflows | Run/session state is not by itself an authoritative domain record; plans and interpretations can be transient or model-internal; stable domain identity, evidence semantics, decision authority, change impact, and independent outcome truth remain application responsibilities |
| Agentic research prototypes (AutoGen/AutoGen Studio and Voyager representatives) | Declarative or conversational multi-agent workflows, tools and human participation, streamed actions and debugging metrics; iterative executable action with environment feedback, execution errors, critique, and self-verification | Research systems demonstrate important joins but not the charter's durable cross-domain assertion/evidence/authority record; evaluation is task-specific, and Voyager is confined to a simulated world |

#### Findings

- **Correction to the original ranking:** no single ordered ranking across these unlike strengths is supportable. IBN remains the closest published conceptual description of a continuing intent–act–observe–assure loop. PLM is the closest examined family on industrial-scale authoritative configuration, identity, change history, workflow, and responsibility. Agentic-AI platforms are the closest examined family on a current expression–tool execution–trace/evaluation runtime loop. Generative design is closest on constraints-to-alternatives exploration. These findings supplement rather than displace the earlier per-axis conclusions.
- **Supported synthesis:** PLM makes the Stage 3 separation between stable subject identity and immutable revisions less novel, and makes formal change objects, approvals, assignments, and effectivity mandatory prior-art inputs rather than inventions.
- **Supported synthesis:** agentic platforms make iterative capability invocation, delegation, traces, guardrails, and evaluation mandatory prior-art inputs. Their gap is not absence of an execution loop; it is the lack of a demonstrated domain-independent authoritative record that preserves typed human assertions, evidence, authority, and continuing reconciliation across that loop.
- **Open, not established:** this corrected bounded audit still does not establish that no system combines all charter properties. It also does not independently validate vendor behavior or cover patents, confidential deployments, or every 2024–2026 agent platform.

#### Contradictions

- PLM products may integrate MBSE, simulation, IoT, and AI more deeply than individual public documentation pages reveal; proprietary breadth prevents a complete feature-boundary claim.
- Agentic platforms expose traces and evaluation hooks, but those records do not automatically possess domain authority or prove that an outcome is true. Self-verification is evidence from a component, not independent assurance.
- “Generative platform” covers both engineering optimization and generative/agentic software; treating them as one family would hide materially different semantics.

#### Open questions

- Can PLM change/configuration discipline be reused without importing product-centric vocabulary into the universal core?
- Which agent run artifacts deserve promotion into authoritative assertions, by whose authority, and under what independent evaluation?
- Do any production agentic platforms preserve cross-run subject identity, disagreement, evidence quality, and accountable decisions as first-class domain semantics rather than application-specific state?

#### Provisional design and experiment implications

- Stage 3 must treat PLM-grade identity/version/change/approval behavior and agentic tool-loop/trace/evaluation behavior as prior art to integrate through explicit contracts, not as novel capabilities to rename.
- A run trace, model critique, or tool success must enter as provenance-bearing evidence and cannot silently become an accepted domain fact or decision.
- Stage 4 must falsify the unresolved integration boundaries; it must not spend an experiment merely re-demonstrating that PLM can version objects or that an agent can call a tool.

### Second corrective addendum — MDE history, Q11 causes, and deliberate deferrals (5 August 2026)

The first corrective addendum still omitted Model-Driven Engineering/Model-Driven Architecture (MDE/MDA) as a family. One bidirectional-transformation paper in Section 5 covered mechanics but did not audit MDE's broader primary-model claim, adoption history, or failure modes. This addendum closes that omission before Stage 3. It does **not** accept the stronger claim that MDE attempted the charter's exact system: MDE made precise software models and transformations primary engineering artifacts, but did not generally provide the charter's cross-domain assertion/evidence/authority and continuing operational loop.

#### Sources

- Object Management Group, [Model Driven Architecture](https://www.omg.org/mda/) and [Developing in OMG's MDA](https://www.omg.org/mda/mda_files/developing_in_omg.htm), MDA established 2001 and Guide revision 2.0 adopted 2014; accessed 5 August 2026.
- Robert France and Bernhard Rumpe, [Model-Driven Development of Complex Software: A Research Roadmap](https://doi.org/10.1109/FOSE.2007.14), FOSE 2007; accessed 5 August 2026.
- Jon Whittle, John Hutchinson, and Mark Rouncefield, [The State of Practice in Model-Driven Engineering](https://research.lancaster-university.uk/en/publications/the-state-of-practice-in-model-driven-engineering/), IEEE Software 31(3), 2014; survey of 450 practitioners plus 22 interviews.
- Jon Whittle et al., [Industrial Adoption of Model-Driven Engineering: Are the Tools Really the Problem?](https://research.monash.edu/en/publications/industrial-adoption-of-model-driven-engineering-are-the-tools-rea/), MODELS 2013; 39 practitioner interviews across the combined data.
- Yijun Yu et al., [Maintaining Invariant Traceability through Bidirectional Transformations](https://oro.open.ac.uk/32501/), ICSE 2012; and Perdita Stevens, [A Landscape of Bidirectional Model Transformations](https://doi.org/10.1007/978-3-540-88643-3_10), 2008.

#### MDE/MDA family finding

| Portions demonstrably implemented or specified | Documented boundary and causes |
|---|---|
| Platform-independent and platform-specific models; metamodels; model-to-model and model-to-code transformations; generation and traceability; models treated as primary lifecycle artifacts | OMG's own early account allowed ambiguous mappings and substantial manual adjustment. France and Rumpe identified fundamental research challenges rather than a near-term full realization. Yu et al. showed that independent evolution of models, customized generated code, and generator templates can break invariant traceability. Industry evidence found MDE more widespread than assumed but rarely used to generate whole systems; success and failure depended strongly on social and organizational fit as well as tool characteristics. |

**Finding:** MDE did not simply “fail” or cease. It persisted where constrained domain-specific languages, generators, and organizational practices justified their cost, while the broad whole-system, platform-insulating vision met an adoption ceiling. The evidenced causes combine lossy/ambiguous transformation, synchronization and evolution difficulty, tool/workflow complexity, skills and training, organizational change, and context-dependent return on modeling investment. “Tool lock-in” is plausible but is not isolated by these sources as the single cause.

**H7 implication:** direct interaction cannot be treated as ordinary reverse code generation. Stage 3 must preserve the raw event and before/after delta, then create a loss-aware interpretation proposal with authority and confirmation. Stage 4 experiment 6 must expose ambiguity, correction, and reversal; structural synchronization alone is not success.

#### Q11 — causal status of the four strongest Stage 3 boundary families

“Why did they stop?” is interpreted as “why does the evidenced loop stop at this boundary?”, not as an assumption that an active family was discontinued.

| Family | Causal status supported by public evidence |
|---|---|
| IBN | **Active research and deployment family; deliberate domain boundary.** RFC 9315 is an informational research-group consensus for network operators and says translation, interfaces, and security remain research challenges. It did not stop; the cross-domain extension is outside its stated problem. |
| Industrial PLM | **Active mature family; deliberate product-lifecycle boundary, with causal generalization evidence missing.** Public documentation establishes configuration/change/workflow depth but cannot show why vendors did not build the charter's general epistemic and intent-execution loop. Proprietary integration breadth prevents a stronger causal claim. |
| Agentic-AI platforms | **Active fast-moving family; unresolved reliability and custody boundary.** Current platforms implement task/tool/run/evaluation loops, but authoritative domain identity, evidence, decision rights, and independent outcome truth remain application responsibilities. No stable historical “stopping” cause can yet be claimed. |
| MDE/MDA | **Continuing in bounded contexts; broader adoption ceiling empirically documented.** Whole-system generation is uncommon; transformation/evolution problems and social, organizational, training, workflow, and tool factors explain why narrower domain-specific use is more common than the original general vision. |

For generative design, SysML/MBSE, Foundry, and other active families, the existing table records evidenced scope boundaries; public material is not sufficient to assign a historical stopping cause. Q11 therefore remains a standing audit rather than a completed universal post-mortem.

#### Deliberate deferrals and Stage 3 constraints

| Charter question | Deliberate treatment | Required handoff |
|---|---|---|
| Q7 — ranking several valid plans | A universal ranking rule is deferred because cost, robustness, precedent, risk, and taste are domain- and decision-specific. | Stage 3 must represent multiple criteria, evaluator identity, method, uncertainty, rationale, and human decision without collapsing them to one universal score. Stage 6's domain/BRD work selects operational criteria with users. |
| Q8 — cross-domain propagation scale | Quantitative tractability is unresolved and deliberately deferred; two anchor cases and toy falsification code cannot establish scale. | Stage 3 must expose dependencies, bounded affected sets, incremental evaluation, and timing/size observability. Stage 4 experiment 5 tests correctness on a small case only. Stage 5 must define performance hypotheses and a benchmark protocol; Stage 6/7 supply representative domain workloads and acceptance numbers. |
| Q12 — workspace protocol | Section 5 established the semantic minimum; transport, latency, concurrency, presence, and technology remain deferred. | Stage 3 defines event/delta, actor, workspace/version, correlation, interpretation, verdict, and correction semantics. Stage 4 experiment 6 tests the round trip; Stage 5 turns evidence into a protocol contract. |

These deferrals are not positive claims: Stage 1 has not shown that propagation scales, that plans can be ranked universally, or that one workspace protocol fits all domains.

## Cross-cutting implications for Stage 3

The following is the minimum design surface that Stage 3 should make testable. It is not an architecture or technology commitment.

### Candidate assertion envelope

- Stable assertion identifier and stable subject identifier.
- Assertion kind, polarity, content/value, scope, and relevant effective time.
- Source expression or interaction event and the interpretation activity that produced the assertion.
- Asserting party/agent plus authority source, role, scope, and validity period.
- Lifecycle/acceptance state distinct from evidence class and derivation method.
- Zero or more evidence records, each with provenance, method, capability/version, inputs, uncertainty, and applicability.
- Evaluation records with exact rules/criteria, verdict, explanation, and evaluator identity/version.
- Dispute records that identify what is challenged and by whom, without deleting the challenged assertion.
- Revision, derivation, dependency, supersession, specialization, and equivalence links.
- Record time separate from valid/effective time where corrections or delayed observations matter.

### Candidate interaction boundary

`expression or interaction event → interpretation proposal → typed assertion → authority/confirmation decision`

This is a provenance chain, not a mandatory user-interface sequence. Low-risk unambiguous cases may be confirmed implicitly under policy; risky or ambiguous normative changes require explicit confirmation.

### Candidate capability boundary

`capability description → proposed plan → authorization → execution attempt → output/observation → independent evaluation`

Each element needs its own identity and provenance. Capabilities remain replaceable, and plans may include software, machines, humans, and organizational steps.

### Candidate reconciliation rule

Normative assertions state what should be true; factual assertions state what is reported or observed to be true. A mismatch creates an explicit discrepancy assertion. It does not overwrite either side. Resolution is a separately authorized decision or action, followed by new observations and evaluation.

### Vocabulary boundary rule to test

A concept belongs in the core only if both dissimilar Stage 2 cases require it with materially the same formal meaning. Otherwise it remains in a domain vocabulary/plugin or is linked through a more general core relation.

## Evidence needed to specify the seven Stage 4 experiments

| Roadmap experiment | Evidence/design question that must be sufficiently answered | Readiness |
|---|---|---|
| 1. Represent both cases with one core model | Assertion kinds, first-class claims, provenance, parties, and the cross-domain admission rule | Stage 1 input ready; final specification requires approved Stage 2 cases and the sourced ~20-real-brief S1 set |
| 2. Conflicting constraints and infeasibility | Explicit constraints plus SMT/CSP unsatisfiable cores; test minimality and human-language explanation separately | Stage 1 input ready; final breadth and conditions follow Stage 2 approval and Stage 3 |
| 3. Mixed epistemic statuses | Separate lifecycle, evidence, derivation, verdict, uncertainty, and dispute dimensions | Stage 1 input ready; final specification follows Stage 3 |
| 4. Intended versus observed reality | Normative/factual authority partition and explicit discrepancy records | Stage 1 input ready; final specification follows Stage 3 |
| 5. Requirement change with stable identity | Stable subject ID, immutable revisions, valid/record time, derivation dependencies, and observable affected set | Stage 1 input ready; experiment tests correctness, not Q8-scale tractability |
| 6. Direct interaction to correct assertion | Raw event, before/after delta, interpretation proposal, typed assertion, authority, and correction | Stimuli identified in the proposed Stage 2 cases; final specification requires their approval and the Stage 3 interaction contract |
| 7. Capability invocation and evaluated output | Versioned capability description, proposed plan, authorization, execution record, output evidence, and independent evaluation | Stage 1 input ready; final specification follows Stage 3 |

## Stage 1 completion assessment

- [x] Each of the eight questions has dated sources, findings, contradictions, open questions, and implications.
- [x] Evidence is sufficient to draft the provisional Stage 3 design.
- [x] Stage 1 identifies the evidence/design input and remaining prerequisites for every Stage 4 experiment.
- [ ] Final Stage 4 experiment specifications do not yet exist; they require approved Stage 2 cases, the Stage 3 design, the ~20-real-brief S1 set for experiments 1–2, and pre-written success/failure conditions. This is a later-stage dependency, not a failed Stage 1 gate.
- [x] The prior-systems section identifies the closest systems, implemented loop portions, evidenced scope/adoption boundaries, supported causes where available, and unresolved novelty questions without asserting a universal negative.
- [x] Nandha has reviewed and approved the deliverable.

---

## Corrective addendum 3 - safety-critical engineering and operational authority

**Added:** 8 August 2026  
**Status:** supplemental research; Stage 1 remains approved  
**Reason:** an aircraft-engine sample was added as a deliberately dissimilar stress case. This addendum fills gaps; it does not replace either Stage 2 anchor, alter the charter, or select a product domain.

### Sources and bounded facts

- [14 CFR 33.70](https://www.ecfr.gov/current/title-14/chapter-I/subchapter-C/part-33/section-33.70) requires approved lives for engine life-limited parts and ties them to engineering, manufacturing and service-management plans. The retained eCFR snapshot is hashed in the [aircraft source manifest](../../evidence/stage-4/aircraft-engine-stress/SOURCE-MANIFEST.md).
- [14 CFR 33.75](https://www.ecfr.gov/current/title-14/chapter-I/subchapter-C/part-33/section-33.75) requires safety analysis of reasonably expected failures, secondary and latent failures, stated assumptions, failure effects and probability. It explicitly notes that absolute proof is not possible at extremely low probabilities.
- [14 CFR 33.94](https://www.ecfr.gov/current/title-14/chapter-I/subchapter-C/part-33/section-33.94) specifies a blade-containment and rotor-unbalance test with defined conditions. This is evidence for configuration, test-condition and pedigree requirements; it is not an airworthiness finding about the sample engine.
- [FAA AD 2018-10-11](https://www.federalregister.gov/documents/2018/05/17/2018-10657/airworthiness-directives-cfm-international-sa-turbofan-engines) applies to a defined CFM56-7B population, supersedes AD 2018-09-10, combines calendar and flight-cycle triggers, requires replacement of a cracked blade before further flight, prohibits specified installations, permits credit for qualifying previous actions, and provides an alternate-method process. The FAA estimated 3,716 affected engines on the United States registry. This real population must not be described as millions.
- The [NTSB investigation of Southwest flight 1380](https://www.ntsb.gov/investigations/Pages/DCA18MA142.aspx) records a causal chain from a low-cycle-fatigue crack through blade separation and damage to the fan case/cowl and fuselage window, followed by depressurization and a fatality. This supports dependency and consequence testing; it does not prove every causal edge in an arbitrary engine or assembly.
- The [NTSB recommendation process](https://www.ntsb.gov/investigations/Pages/RecipientTipRecommendations.aspx) says the NTSB recommends and advocates while recipients take action. A recommendation therefore has provenance and expert weight but does not itself supply coercive operating authority.
- NASA's [general thrust equation](https://www.grc.nasa.gov/www/k-12/VirtualAero/BottleRocket/airplane/thrsteq.html) includes momentum-flow and pressure-area terms. It is used below only to test dimension and calculation custody with declared synthetic values.
- NASA's systems-engineering guidance distinguishes verification from validation and requires controlled assessment of requirements, interfaces, configuration and change. Official SAE pages for [ARP4754B](https://saemobilus.sae.org/standards/arp4754b-guidelines-development-civil-aircraft-systems) and [ARP4761A](https://saemobilus.sae.org/standards/arp4761a-guidelines-conducting-safety-assessment-process-civil-aircraft-systems-equipment) confirm the current standards' development-assurance and safety-assessment scopes; only their public scope/metadata pages were retained, not the controlled standards.

### Findings

1. **Applicability is a predicate, not a date field.** A rule may depend on model, serialized item or configuration, installation, jurisdiction or party, calendar time, accumulated use and prior events. Compound wording such as "whichever occurs later" must be represented as event logic across comparable threshold predicates, not as arithmetic `max()` over a date and a cycle count. Unknown usage is a first-class state and may select an alternate source rule.
2. **Normative force and lifecycle are separate.** A proposed rule, issued directive, non-binding recommendation, engineering assumption and observed fact can share one assertion envelope without sharing authority or legal effect. `issued` does not mean `binding`; a party's authority source and scope decide who may compel whom.
3. **Prohibition need not become a domain-specific assertion kind.** It can be a structured normative clause with effect `require`, `forbid`, `permit` or `waive`, plus actor, action, object, condition and exception. This preserves the cross-domain core while making "do not install unless" machine-interpretable.
4. **Previous-action credit is not ordinary revision.** A successor rule may declare that evidence created under an earlier rule satisfies a named successor criterion. The credit requires its own authorizing source, applicability, evaluator and scope. It transfers admissibility or satisfaction only as authorized; it never copies a verdict automatically.
5. **Safety and assurance claims are bounded.** A bare statement that a design is "safe" is inadmissible. An evaluable claim names the failure condition, subject/configuration, operating conditions, assumptions, method, evidence pedigree, acceptance criterion, uncertainty and limitations. Passing one analysis or test is not universal proof.
6. **Configuration identity has several levels.** Type design, part definition, serialized article, installed configuration and affected population are related but not interchangeable subjects. A change to one diameter or inspection interval may affect many connected records; propagation completeness can only be claimed over named recorded edges at graph version X, never over the physical world.
7. **Equations require semantic custody.** A calculation specification needs symbol meanings, dimensions, units, reference conditions, assumptions, applicability, input pedigree and uncertainty propagation. A numerically executable expression with a missing pressure term or a mass value substituted for mass flow is not an acceptable calculation merely because it returns a number.

### Corrected disposition of the earlier engine probe

| Earlier claim | Independent finding |
|---|---|
| usage-based validity was missing | **Real under-specification.** Generalize it as a versioned applicability predicate with temporal, usage and event triggers. |
| previous-action credit was missing | **Real gap.** Add an explicit compliance-credit record; do not transfer verdicts implicitly. |
| per-party effectivity was impossible | **Not demonstrated by the old code.** The design mentioned effectivity but did not specify a computable predicate. The under-specification is real; the hard-coded failure was not evidence. |
| prohibition required a new modality kind | **Overstated.** A generic structured normative clause is sufficient and is more reusable than an engine-specific kind. |
| NTSB required a special recommendation authority | **False gap.** A `proposal` or recommendation assertion from a party without coercive authority is representable. What was missing was an explicit separation of lifecycle, normative force and authority scope. |

### Handoff

Stage 2 may add this material only as a supplemental stress sample. Stage 3 may add general records for applicability, normative clauses, compliance credit, formula custody and bounded assurance; engine nouns remain private. Stage 4 must map aircraft scenarios into E1-E7 rather than creating an eighth experiment. A million-record synthetic dependency benchmark may test exact traversal and observability, but it cannot be reported as a million-part engine, a fleet-size fact, or proof of production scalability.

---

## Corrective addendum 4 — evidence limits of synthetic human models

**Added:** 8 August 2026  
**Status:** supplemental research; Stage 1 remains approved  
**Evidence:** [`../experiments/runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md`](../experiments/runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md)

Eleven synthetic suites attempted to measure recognition, attention, preference formation, intuition, expertise, steering and revision behavior. Independent reconstruction showed that their strongest percentages were consequences of assigned equations, copied truth predicates, unmatched budgets or unused variables. They are not human observations.

### Stage 1 findings

1. **Evidence class is load-bearing.** Analytic derivation, source inspection, synthetic sensitivity, human-lab observation, field observation and authoritative external records answer different questions. They cannot silently substitute for one another.
2. **A synthetic agent cannot measure a person.** It can expose a code defect, demonstrate a mathematical implication, compare algorithms under declared assumptions or falsify a universal claim by counterexample.
3. **No universal discrimination scalar was established.** A Weber fraction belongs to a named property, reference stimulus, channel, task, population and procedure. The suites' portable `0.02` constant is withdrawn as a human threshold.
4. **Pairwise feedback is not structurally limited to two dimensions.** On the old suite's separable quadratic fixture, an exact two-candidate coordinate search converged below `1e-4` RMS through twelve dimensions in 420 comparisons. The old stall came from unconditional geometric step decay. Real participant effort and noisy coupled problems remain untested.
5. **Preference construction is a research question, not a blank-state equation.** Existing evidence that elicitation can affect preference makes proposal-path influence important to test and record; it does not validate the suites' rule that the first candidate writes every blank preference.
6. **Internal coherence is not world validity.** A single source and deterministic derivation can remain mutually consistent while both are wrong against an external reference.

### Handoff

Stage 2 needs separate future human-interaction evidence for human-facing claims. Stage 3 may consider the bounded candidate rules in [`../design/STAGE-3-SUPPLEMENTAL-LEARNING-CANDIDATES.md`](../design/STAGE-3-SUPPLEMENTAL-LEARNING-CANDIDATES.md). Stage 4 must keep the old suites as failed/provisional history and use matched information, budgets and independent oracles. H7 remains unproven.
