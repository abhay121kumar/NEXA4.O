# Stage 5 architecture baseline v0.2

> **Owner architectural correction — 16 August 2026:** this frozen Stage 5 baseline
> remains evidence about tested responsibility separations, not the current product
> topology. Any reading that places engineering tools or a capability taxonomy beneath
> NEXA is superseded by the founding-charter amendment and current vision guardrail.

**Status:** CORRECTIVE BASELINE — Stage 5 remains open pending Nandha's review and
explicit approval. This supersedes v0.1 as the current review basis; it does not
erase the historical v0.1 artifacts.

**Evidence:** [corrective specification](../STAGE-5-CORRECTIVE-SPEC-v0.2.md) ·
[machine result](STAGE-5-MACHINE-RESULT.json) ·
[run package](STAGE-5-RUN-PACKAGE.json) ·
[contract catalogue](CONTRACT-CATALOG-v0.2.md)

## What the baseline actually determines

The catalogue defines **five mandatory responsibility separations**:

| Pair | Reason |
|---|---|
| R11 execution / R12 independent evaluation | a producer must not grade its own output |
| R13 workspace / R03 record storage | a workspace must not write governed records |
| R13 workspace / R09 controlled change and release | a workspace must not release a configuration |
| R02 interpretation / R09 controlled change and release | interpretation may propose, not accept or release |
| R08 authority / R09 controlled change and release | the grantor may not also be the releaser |

It determines **no component count** and no mandatory co-location. Charter H1 remains
`underdetermined`, not refuted.

The 357-run coupling/threshold sweep is retained as a sensitivity observation only.
Within that particular greedy heuristic, 56 pairs never co-located and 49 varied;
the other 51 pairs are **not** inferred architecture boundaries. A concrete two-package
map satisfies all five declared constraints while co-locating pairs that v0.1 had
wrongly called forced apart.

## Corrected contract paths

The executable apparatus now verifies these selected paths:

- A responsibility mismatch is refused before its handler runs; an attempted workspace
  release creates no baseline.
- A grant must be a retained, scoped, time-bounded record; a fabricated dictionary,
  blank grant, or boolean waiver cannot permit release.
- Assessments and release decisions are retained records, so a caller cannot replace a
  ready/blocked result with a modified dictionary.
- Assertions resolve through a retained source event and source entry. Interpretations
  require a retained event and a selected reading from the retained candidate set.
- A failed capability authorization or unauthorised conflict resolution emits no
  execution result. Formula input units are checked for the declared fixture.
- Duplicate delivery retains one source event and a separate audit entry.

These are contract-apparatus checks. They are not claims of runtime isolation against
arbitrary code that can directly call internal Python methods.

## Responsibilities, information, and permitted records

The architecture packages named responsibilities later; it does not erase their
separate obligations. Each responsibility owns the stated work, may read only the
listed information, and may append or propose only the listed records.

| ID | Responsibility | May read | May append or propose |
|---|---|---|---|
| R01 | source and event custody | external artifact, custody metadata | SourceEvent |
| R02 | interpretation and proposal formation | SourceEvent, InteractionEvent | InterpretationRecord, ChangeProposal, InferenceCandidate |
| R03 | authoritative record storage | InterpretationRecord, Assertion | Assertion, StateRelation, LifecycleEvent |
| R04 | identity, revision, and time projection | Assertion, StateRelation, LifecycleEvent | ProjectionResult |
| R05 | evidence and dispute management | Assertion, EvidenceRecord | EvidenceRecord, Dispute |
| R06 | reconciliation | Dispute, Discrepancy, ProjectionResult | Reconciliation |
| R07 | dependency and impact analysis | DependencyEdge, ChangeProposal, Assertion | DependencyEdge, ImpactResult, StaleMark |
| R08 | authority and responsibility | AuthorityGrant | AuthorityGrant, ResponsibilityAssignment |
| R09 | controlled change and release | ChangeProposal, ImpactResult, EvaluationVerdict, AuthorityGrant | ChangeSet, ReleaseAssessment, ReleaseDecision, Baseline |
| R10 | capability description, planning, and authorization | CapabilityDescription, AuthorityGrant | CapabilityDescription, ExecutionPlan, ExecutionAuthorization |
| R11 | execution | ExecutionAuthorization, FormulaSpecification, Assertion | ExecutionResult |
| R12 | independent evaluation | ExecutionResult, CriteriaRecord | EvaluationVerdict, VerdictDrift |
| R13 | workspace projection and interaction lifting | ProjectionResult, ImpactResult | WorkspaceProjection, InteractionEvent |
| R14 | issued records and exit paths | Baseline, ProjectionResult, EvaluationVerdict | IssuedRecord |
| R15 | observability, replay, and recovery | all retained records, read-only | AuditEntry, ReplayResult |

## Operations that must never occur

R01 must never interpret content. R02 must never write governed state or release.
R03 must never edit a stored record. R04 must never answer without valid time,
record time, and layer, or silently select a conflicting witness. R05 must never
change lifecycle standing. R06 must never delete either side of a discrepancy. R07
must never auto-change a dependent or claim world completeness. R08 must never
release or issue an open-ended grant. R09 must never release on a partial checklist,
or on a blank, fabricated, or merely-present authority field. R10 must never execute.
R11 must never evaluate its own output. R12 must never evaluate a result it produced.
R13 must never write governed state or hide a release-blocking condition. R14 must
never issue without exact input/rule/baseline traceability. R15 must never create a
governed record or absorb a replay divergence.

## Trust and authority boundaries

R01/R02 form the untrusted-input boundary. R13 is the untrusted-presentation
boundary. R08 owns the authority boundary. R09 performs the highest-consequence
governed write, R11 is the replaceable-capability boundary, and R14 is the exit
boundary. An action crosses authority only through retained, scoped, time-bounded
grant and decision records; caller-supplied dictionaries cannot substitute for them.

## Synchronous and asynchronous work

Projection and assessment reads may be synchronous when an interactive answer is
needed. Impact traversal, verdict-drift re-evaluation, and issued-record generation
may be asynchronous. This permits asynchronous work but does not make a performance
claim: `Q-TRAVERSAL-LATENCY` and `Q-INVALIDATION` still require benchmarks.

## Failure containment, replay, and recovery boundaries

Every contract returns an explicit refusal or `undetermined` outcome. A capability
failure produces no execution result and no verdict, so a downstream release remains
blocked or undetermined. R15 may replay a retained sequence and must report a
divergence rather than absorb it. Replay creates no governed record. Recovery is a
new traceable change; it cannot rewrite history or select latest-wins.

## Replaceable capabilities and domain-private concepts

Capabilities behind R10/R11 are replaceable. Their descriptions, plans,
authorizations, formula specifications, inputs, assumptions, and evaluator verdicts
are versioned and retained. Bolts, washers, bulletins, blades, buildings, energy
channels, and runtime-governance vocabulary remain domain-private; the core holds
assertions, evidence, authority, time, identity, change, execution, and evaluation.

## Required situations

| Situation | Exercised material | Bounded result |
|---|---|---|
| the building case | NZERTF requirement, measurement, and revision | requirement, observation, discrepancy, and staleness remain distinct |
| the CPython governance case | CPython dispute, authority grant, and phase transition | a claim can be measured and disputed while grants remain scoped |
| the aircraft supplemental case | unequal mass flow and previous-action credit | assumptions, applicability, and credit stay explicit |
| subjects with no physical representation | a runtime property and governance phase | no location or geometry is required by the core |
| continuing outcomes rather than deliverables | a standing requirement over a test year | valid time does not require a completion event |
| several parties with different authority | custody, proposal, grant, release, and evaluation roles | grants are action-scoped and disagreements retain a conflict set |
| work performed partly outside the software | retained external source record and action credit | external work enters with evidence class and source chain |

The situations are authored-fixture conformance demonstrations, not proof of general
design adequacy or human usability.

## What v0.2 does not settle

No database, language, service, graph engine, UI engine, product domain, BRD, or
exchange format is selected. No person has used a workspace; H7, usability,
learnability, and trust remain unproven. Scale, concurrency, storage, certification,
and exchange remain questions rather than results. The authored-fixture limitation
also remains: this suite cannot establish general design adequacy on material selected
without reference to the design.
