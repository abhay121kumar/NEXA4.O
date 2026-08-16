# Stage 5 architecture baseline v0.1

> **Owner architectural correction — 16 August 2026:** this superseded historical
> baseline is not the current NEXA topology. Engineering systems are not architectural
> capabilities beneath NEXA; see the amended founding charter and vision guardrail.

> **Historical v0.1 record — superseded for approval.** Use the complete
> [v0.2 architecture baseline](v0.2/ARCHITECTURE-BASELINE-v0.2.md). The v0.1
> claim of 56 mandatory boundaries is corrected: only five declared separations
> are mandatory. This file is retained unchanged below for provenance.

**Status:** FROZEN BASELINE v0.1 — Stage 5 open pending owner review
**Generated against:** [`STAGE-5-MACHINE-RESULT.json`](STAGE-5-MACHINE-RESULT.json) · [`STAGE-5-RUN-PACKAGE.json`](STAGE-5-RUN-PACKAGE.json)
**Governing:** [`../../charter/FOUNDING-CHARTER.md`](../../charter/FOUNDING-CHARTER.md) and [`../../charter/EXECUTION-ROADMAP.md`](../../charter/EXECUTION-ROADMAP.md), both locked and **unmodified by Stage 5**

---

## 1. The central architectural result, stated first

**The contract catalogue determines which responsibilities must be kept apart. It does not determine how many components there are.**

I tried to derive the component cut from the catalogue and swept every free parameter: three coupling-weight families across 36 weighting schemes × every merge threshold = **357 combinations**. The result:

| Component count | Share of 357 combinations |
|---:|---:|
| 2 | 16.3 % |
| 4 | 8.7 % |
| **5 (charter H1)** | **11.5 %** |
| 7 | 19.1 % |
| 10 | 14.6 % |
| 14 | 14.9 % |

No count dominates. My first pass produced "4 components" at one threshold band and I nearly reported it; the sweep showed 4 occurs in under 9 % of combinations, so it was an artifact of the weighting I happened to choose, not a result.

What *is* invariant across all 357 combinations:

- **56 responsibility pairs are never co-located** — 5 declared separation constraints plus **51 that propagate from them** through the coupling structure;
- **0 pairs are always co-located**; and
- **49 pairs (46.7 %) vary** — packaging the evidence does not determine.

So this baseline specifies **contracts and mandatory separations**, and records component packaging as an open decision. That is the honest reading of the roadmap's instruction that the five-component cut "has no tenure": the cut has no tenure *and* no replacement is yet earned.

**Charter H1 is therefore `underdetermined`, not refuted.** Refuting it would need evidence that no five-way packaging satisfies the contracts, and no such evidence exists.

## 2. Responsibilities

Named before any component, per the Stage 5 sequence.

| ID | Responsibility | Reads | Appends / proposes |
|---|---|---|---|
| R01 | source and event custody | ExternalArtifact | SourceEvent |
| R02 | interpretation and proposal formation | SourceEvent, InteractionEvent | InterpretationRecord, ChangeProposal, InferenceCandidate |
| R03 | authoritative record storage | InterpretationRecord, Assertion | Assertion, StateRelation, LifecycleEvent |
| R04 | identity, revision and time projection | Assertion, StateRelation, LifecycleEvent | ProjectionResult |
| R05 | evidence and dispute management | Assertion, EvidenceRecord | EvidenceRecord, Dispute |
| R06 | reconciliation | Dispute, Discrepancy, ProjectionResult | Reconciliation |
| R07 | dependency and impact analysis | DependencyEdge, ChangeProposal, Assertion | DependencyEdge, ImpactResult, StaleMark |
| R08 | authority and responsibility | AuthorityGrant | AuthorityGrant, ResponsibilityAssignment |
| R09 | controlled change and release | ChangeProposal, ImpactResult, EvaluationVerdict, AuthorityGrant | ChangeSet, ReleaseAssessment, ReleaseDecision, Baseline |
| R10 | capability description, planning and authorization | CapabilityDescription, AuthorityGrant | CapabilityDescription, ExecutionPlan, ExecutionAuthorization |
| R11 | execution | ExecutionAuthorization, FormulaSpecification, Assertion | ExecutionResult |
| R12 | independent evaluation | ExecutionResult, CriteriaRecord | EvaluationVerdict, VerdictDrift |
| R13 | workspace projections and interaction lifting | ProjectionResult, ImpactResult | WorkspaceProjection, InteractionEvent |
| R14 | issued records and exit paths | Baseline, ProjectionResult, EvaluationVerdict | IssuedRecord |
| R15 | observability, replay and recovery | Assertion, ExecutionResult, ReleaseDecision, SourceEvent | AuditEntry, ReplayResult |

## 3. Mandatory boundaries

### 3.1 Declared separations

Five pairs may never share a component. Each cites the invariant that forbids the merge, and each traces to a reproduced Stage 4 failure.

| A | B | Invariant | Why |
|---|---|---|---|
| R11 execution | R12 independent evaluation | `INV-12` | a capability may not evaluate its own output |
| R13 workspace | R03 record storage | `INV-09` | a workspace may not write governed record state |
| R13 workspace | R09 change and release | `INV-10` | a workspace may not release a configuration |
| R02 interpretation | R09 change and release | `INV-09` | interpretation may propose but never accept or release |
| R08 authority | R09 change and release | `INV-04` | the grantor of authority may not also be the releaser |

### 3.2 Propagated separations

A further **51 pairs** never co-locate under any weighting, as a consequence of the five above propagating through the coupling structure. The full list is in the machine result under `invariant_boundaries.forced_apart_emergent`. Notable consequences:

- **R08 (authority) never merges with R09, R12, R14 or the record store.** Authority isolation is the strongest emergent property of the catalogue.
- **R01/R02 (ingestion and interpretation) never merge with R03–R07 (the governed record and its analysis).** The untrusted-input boundary is structural, not a convention.
- **R13 (workspace) never merges with R03, R04, R05, R06, R07, R09, R12 or R14.** The presentation boundary is the most thoroughly separated in the whole catalogue.

### 3.3 What is *not* determined

Nothing is required to be together. Any packaging that respects the 56 boundaries is admissible on this evidence. Choosing one is a later decision that needs benchmark results, not more reasoning.

## 4. Component obligations

Whatever packaging is chosen, each responsibility carries these obligations, enforced by the contract clauses named in the [catalogue](CONTRACT-CATALOG-v0.1.md).

| Responsibility | May read | May append/propose | Must never |
|---|---|---|---|
| R01 | artifacts and custody metadata | SourceEvent | interpret content, or admit an artifact whose digest does not match |
| R02 | events | candidate readings, proposals | write governed state, or exercise release authority |
| R03 | interpretations | assertions, relations, lifecycle events | edit a stored record, or admit a non-finite/unit-less quantity |
| R04 | records and relations | projections | answer without valid time, known-at time and layer; select between conflicting witnesses without a named relation |
| R05 | assertions | evidence, disputes | change an assertion's lifecycle standing, or relabel synthetic evidence as human or field |
| R06 | disputes and discrepancies | reconciliations | delete either compared side, or report "not established" as equality |
| R07 | graph and proposals | edges, impact results, stale marks | auto-change a dependent, or claim world completeness |
| R08 | grants | grants, assignments | release anything, or issue an open-ended grant |
| R09 | proposals, impact, verdicts, grants | change sets, assessments, decisions, baselines | release on a partial checklist, or accept a blank/merely-present authority field |
| R10 | descriptions and grants | descriptions, plans, authorizations | execute, or plan a step without a capability version |
| R11 | authorizations and specifications | execution results | evaluate its own output, run with a missing required term, or overwrite an input to satisfy an assumption |
| R12 | results and criteria | verdicts, drift records | evaluate a result it produced, or overwrite an earlier verdict |
| R13 | projections and impact | workspace views, interaction events | write governed state in any mode, or hide a release-blocking condition behind a simplified view |
| R14 | baselines, projections, verdicts | issued records | issue without tracing to exact inputs, rules and baseline; drop unconvertible content silently |
| R15 | everything, read-only | audit entries, replay results | create a governed record, or absorb a replay divergence |

**Trust boundaries.** R01/R02 sit on the untrusted-input boundary; R13 on the untrusted-presentation boundary; R08 owns the authority boundary; R09 performs the highest-consequence write in the system; R11 is the replaceable-capability boundary; R14 is the exit boundary.

**Synchronous vs asynchronous.** Only projection and assessment reads are required to be synchronous for an interactive answer. Impact traversal, re-evaluation after drift, and issued-record generation may be asynchronous — but the latency that decides this is `Q-TRAVERSAL-LATENCY` and `Q-INVALIDATION`, which have not been run. The baseline therefore *permits* asynchrony rather than requiring it.

**Failure containment.** Every clause returns an explicit refusal or undetermined outcome (`INV-16`). A capability failure produces no result and no verdict, so a downstream release stays undetermined rather than proceeding on a gap.

**Replay and recovery.** R15 can replay any recorded sequence and must report divergence rather than absorb it. Replay creates no governed record.

**Replaceable capabilities.** Everything behind R10/R11 is replaceable: capability descriptions are versioned and carry their own source digest and assumptions.

**Domain-private concepts.** Bolts, washers, bulletins, blades, buildings, energy channels and runtime governance vocabulary stay outside the generic core. The integrity audit scans all 32 clauses against 16 domain nouns and 21 technology names; both scans return zero.

## 5. The baseline must work for all seven required situations

Each was exercised by a walkthrough or adversarial case rather than argued.

| Situation | Where it was exercised | Outcome |
|---|---|---|
| the building case | WT-02, WT-03 (NZERTF requirement vs measurement; rule revision) | requirement, measurement, discrepancy and staleness all representable |
| the CPython governance case | WT-04, WT-05 (dispute; authority and phase transition) | measured **and** disputed held simultaneously; scoped grants enforced |
| the aircraft supplemental case | WT-06, WT-07 (unequal mass flow; previous-action credit) | conflict surfaced, credit paired structurally, no verdict copied |
| subjects with no physical representation | WT-04, WT-05 (a runtime performance property and a governance phase) | no location or geometry is required by any clause |
| continuing outcomes rather than deliverables | WT-02 (a standing requirement over a test year) | requirements carry a valid-time extent, not a completion event |
| several parties with different authority | WT-01, WT-05, AD-01 | grants are scoped per action; equal-authority disagreement yields a conflict set |
| work performed partly outside the software | WT-07, WT-02 | external action enters as a retained source record with its own evidence class |

## 6. What this baseline does not do

It selects no database, language, cloud, graph engine or UI engine. It selects no product domain and contains no BRD. It makes no usability, learnability or trust claim — **no person has used any of this**. It makes no scale or concurrency claim; those are benchmark questions with failure thresholds and no results. It performs no exchange testing. It does not amend the charter: the H4 conflict is escalated as an owner governance decision and the locked file is untouched.

**Conformance here is conformance of an executable specification to authored scenarios.** Every fixture was written by parties who had read the design, so this cannot distinguish *the structure is adequate* from *the scenarios were written to fit it*. That is `UD-03`, the principal open risk.
