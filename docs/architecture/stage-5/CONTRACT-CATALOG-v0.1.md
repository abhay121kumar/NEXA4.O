# Stage 5 contract catalogue v0.1

> **Historical v0.1 record — superseded for approval.** Use the
> [v0.2 contract catalogue](v0.2/CONTRACT-CATALOG-v0.2.md). This file is
> retained below for provenance, not current approval.

**Status:** FROZEN BASELINE v0.1 - Stage 5 open pending owner review
**Generated from:** [`STAGE-5-MACHINE-RESULT.json`](STAGE-5-MACHINE-RESULT.json) (SHA-256 `6CD6E3A855E6D83F6EBF09E65C575E64`)
**Run package:** [`STAGE-5-RUN-PACKAGE.json`](STAGE-5-RUN-PACKAGE.json)

> Every figure in this document is read out of the machine result. It is not transcribed by hand.


Contracts are expressed without reference to any programming language, database, graph engine, UI engine or product domain.

## 1. Cross-contract invariants

Stable clause IDs so other contracts can reference them.

| ID | Invariant | Traces to |
|---|---|---|
| `INV-01` | Records are append-only; no operation edits a stored record in place. | CF-08 |
| `INV-02` | Lifecycle, evidence, evaluation verdict, dispute and reconciliation are separate dimensions; no component may collapse them into one status. | CF-01, FA-01 |
| `INV-03` | Provenance proves origin only. It never establishes truth and never establishes permission. | P8, FA-07 |
| `INV-04` | Authority is structured, scoped and time-bounded; it is validated, never inferred from a field being non-empty. | CF-05, FA-07 |
| `INV-05` | Normative and factual assertions remain distinct and are never interconverted. | CF-01 |
| `INV-06` | Disagreement produces a dispute or a discrepancy record; it is never resolved by discarding a witness. | CF-02, FA-02 |
| `INV-07` | Missing is not zero, and a measured zero of an arbitrary property is not absence of a subject. | FA-03 |
| `INV-08` | Stale is not false. Invalidating an evaluation marks it stale and preserves it. | CF-08 |
| `INV-09` | A proposal is not an accepted change. | CF-05 |
| `INV-10` | An accepted change is not a released configuration. | FA-06 |
| `INV-11` | Release requires every required criterion to hold a disposition or an authorized waiver. | FA-06 |
| `INV-12` | No capability evaluates its own output; execution and evaluation identities are disjoint. | CF-07, FA-08 |
| `INV-13` | Current state always declares valid time, known-at time and layer, and names the relation authorizing any selection between incompatible witnesses. | CF-03, FA-02 |
| `INV-14` | Completeness is relative to a recorded graph version and declared boundary; a later observation may create a discrepancy and a new dependency. | CF-04, FA-12 |
| `INV-15` | Issued records trace to their exact inputs, rules and baseline; no truthiness or coercion decides a governed outcome. | P8, FA-07 |
| `INV-16` | A failed or refused operation emits no result and no verdict; it returns an explicit refusal or undetermined outcome and never crashes or continues silently. | CF-06, CF-09, FA-04 |

## 2. Mandatory separation constraints

Responsibilities that may never share a component, each with the invariant that forbids the merge.

| A | B | Invariant | Why |
|---|---|---|---|
| R11 | R12 | `INV-12` | a capability may not evaluate its own output |
| R13 | R03 | `INV-09` | a workspace may not write governed record state |
| R13 | R09 | `INV-10` | a workspace may not release a configuration |
| R02 | R09 | `INV-09` | interpretation may propose but never accept or release |
| R08 | R09 | `INV-04` | the grantor of authority may not also be the releaser |

## 3. Contract families

16 contracts, 32 clauses. Every clause carries all 21 template fields; the constructor rejects a clause missing any of them, so template compliance is mechanical rather than claimed.

### C01 - Source-event admission

**Responsibilities:** R01

#### `C01.1` v0.1 - admit an external artifact as an immutable source event

| Field | Value |
|---|---|
| producer -> consumer | R01 -> R02 |
| accepted inputs | ExternalArtifact, custody metadata |
| output records | SourceEvent |
| preconditions | artifact digest supplied; custody party identified |
| postconditions | SourceEvent appended with digest, party, receipt time; no interpretation performed |
| invariants | `INV-01`, `INV-03`, `INV-16` |
| authority | none required to receive; receipt is not acceptance |
| provenance | digest, receiving party and channel recorded; origin only, never truth |
| valid/record time | records receipt (record) time; the artifact's own valid time is unknown here |
| identity and revision | source event identity is the artifact digest plus receipt |
| uncertainty / missing data | no uncertainty is asserted about content at admission |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | concurrent admissions are independent; ordering is by record time only |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | untrusted input boundary; content is not parsed for governance here |
| evidence trace | P8, INV-03 |
| open risks | none |
| benchmark dependencies | none |

#### `C01.2` v0.1 - refuse an artifact whose digest does not match its declared value

| Field | Value |
|---|---|
| producer -> consumer | R01 -> R02 |
| accepted inputs | ExternalArtifact, declared digest |
| output records | RefusalRecord |
| preconditions | declared digest present |
| postconditions | no SourceEvent created; refusal recorded with computed and declared digest |
| invariants | `INV-16` |
| authority | none |
| provenance | refusal records both digests |
| valid/record time | records refusal time |
| identity and revision | no subject identity is created |
| uncertainty / missing data | not applicable |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | untrusted input boundary |
| evidence trace | CF-09 |
| open risks | none |
| benchmark dependencies | none |

### C02 - Interpretation and proposal creation

**Responsibilities:** R02

#### `C02.1` v0.1 - type a source or interaction event into candidate readings without committing

| Field | Value |
|---|---|
| producer -> consumer | R02 -> R03 |
| accepted inputs | SourceEvent, InteractionEvent |
| output records | InterpretationRecord, InferenceCandidate, ChangeProposal |
| preconditions | event exists and is retained; proposal policy version declared |
| postconditions | candidate set and its order retained; omissions recorded; no governed record altered |
| invariants | `INV-09`, `INV-03`, `INV-16` |
| authority | may never exercise release authority; may attach a claimed authority only as a claim |
| provenance | raw event, workspace version, before/after values, candidate order and policy version |
| valid/record time | carries the event's record time; asserts no valid time it was not given |
| identity and revision | each candidate reading is a distinct record even when the selection matches |
| uncertainty / missing data | ambiguity is represented as multiple candidates, never as a confidence scalar alone |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | two interpretations of the same event may coexist |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | interpretation is advisory; it crosses no authority boundary |
| evidence trace | FA-11, CF-05 |
| open risks | adequacy of candidate enumeration is unproven |
| benchmark dependencies | none |

#### `C02.2` v0.1 - refuse to emit a typed output for an event with no declared operation

| Field | Value |
|---|---|
| producer -> consumer | R02 -> R13 |
| accepted inputs | InteractionEvent |
| output records | RefusalRecord |
| preconditions | event lacks a declared operation |
| postconditions | undetermined returned; no proposal created |
| invariants | `INV-16`, `INV-09` |
| authority | none |
| provenance | event and missing-qualifier list recorded |
| valid/record time | no time semantics are guessed |
| identity and revision | no identity created |
| uncertainty / missing data | undetermined is a first-class outcome |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | advisory boundary |
| evidence trace | FA-11 |
| open risks | none |
| benchmark dependencies | none |

### C03 - Assertion and evidence admission

**Responsibilities:** R03, R05

#### `C03.1` v0.1 - append an assertion with its full envelope and linked source entry

| Field | Value |
|---|---|
| producer -> consumer | R03 -> R04 |
| accepted inputs | InterpretationRecord, SourceEntry |
| output records | Assertion, LifecycleEvent |
| preconditions | subject, kind, polarity, content, scope, party present; source entry resolves to this assertion |
| postconditions | assertion appended immutably; lifecycle event recorded separately |
| invariants | `INV-01`, `INV-02`, `INV-05`, `INV-03` |
| authority | normative assertions require an authority basis; factual ones record custody only |
| provenance | source entry link is traversable in both directions |
| valid/record time | valid time and record time are separate fields; valid time may be explicitly unknown |
| identity and revision | identity is stable across revision; revision creates a new record plus a relation |
| uncertainty / missing data | quantities carry unit and uncertainty; a non-finite quantity is refused |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | appends are independent; no read-modify-write of an existing record |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary; only R03 may append here |
| evidence trace | CF-01, CF-08, FA-01 |
| open risks | none |
| benchmark dependencies | none |

#### `C03.2` v0.1 - attach evidence to an assertion without changing its lifecycle standing

| Field | Value |
|---|---|
| producer -> consumer | R05 -> R04 |
| accepted inputs | EvidenceRecord |
| output records | EvidenceRecord |
| preconditions | evidence class declared; target assertion exists |
| postconditions | evidence appended; lifecycle standing unchanged; synthetic evidence cannot be relabelled as human or field observation |
| invariants | `INV-02`, `INV-03`, `INV-01` |
| authority | none; evidence is not permission |
| provenance | evidence class and origin are bound |
| valid/record time | evidence carries its own record time |
| identity and revision | evidence never mutates the assertion |
| uncertainty / missing data | method class and uncertainty retained |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | many evidence records may attach concurrently |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary |
| evidence trace | CF-01, CF-08 |
| open risks | none |
| benchmark dependencies | none |

#### `C03.3` v0.1 - refuse a quantity that is not finite or lacks a unit

| Field | Value |
|---|---|
| producer -> consumer | R03 -> R04 |
| accepted inputs | Quantity |
| output records | RefusalRecord |
| preconditions | quantity supplied |
| postconditions | NaN, infinity or unit-less quantity refused; no assertion appended |
| invariants | `INV-16`, `INV-15` |
| authority | none |
| provenance | refusal records the offending symbol |
| valid/record time | no time recorded for a refused record |
| identity and revision | no identity created |
| uncertainty / missing data | an unrepresentable quantity is refused, not coerced |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary |
| evidence trace | CF-06, FA-07 |
| open risks | none |
| benchmark dependencies | none |

### C04 - Identity, revision and bitemporal projection

**Responsibilities:** R04

#### `C04.1` v0.1 - answer a current-state question qualified by valid time, known-at time and layer

| Field | Value |
|---|---|
| producer -> consumer | R04 -> R13 |
| accepted inputs | ProjectionQuery |
| output records | ProjectionResult |
| preconditions | valid time, known-at time and layer all supplied |
| postconditions | answer names the relation authorizing any selection; earlier answers remain reconstructable |
| invariants | `INV-13`, `INV-06`, `INV-01` |
| authority | read-only; projection exercises no authority |
| provenance | the answer cites the claims and relations it used |
| valid/record time | both time axes are mandatory inputs, never defaulted |
| identity and revision | identity persists across revision; superseded records stay queryable |
| uncertainty / missing data | an unqualified question returns undetermined with the missing qualifiers named |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | projection is a pure function of the retained records at a known-at time |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | read boundary |
| evidence trace | CF-03, FA-02 |
| open risks | none |
| benchmark dependencies | Q-BITEMPORAL-LATENCY, Q-HISTORY-COST |

#### `C04.2` v0.1 - return a conflict set when incompatible witnesses have no authorizing relation

| Field | Value |
|---|---|
| producer -> consumer | R04 -> R06 |
| accepted inputs | ProjectionQuery |
| output records | ProjectionResult |
| preconditions | two or more applicable witnesses disagree |
| postconditions | all members returned; neither record time nor candidate order selects a winner |
| invariants | `INV-06`, `INV-13` |
| authority | read-only |
| provenance | every member is cited |
| valid/record time | both axes qualified as in C04.1 |
| identity and revision | no member is displaced without a relation |
| uncertainty / missing data | conflict is a determinate outcome, not an error |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | order-independent by construction |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | read boundary |
| evidence trace | CF-02, FA-02 |
| open risks | none |
| benchmark dependencies | none |

### C05 - Dispute and reconciliation

**Responsibilities:** R05, R06

#### `C05.1` v0.1 - record a dispute against an assertion without altering it

| Field | Value |
|---|---|
| producer -> consumer | R05 -> R06 |
| accepted inputs | Dispute |
| output records | Dispute |
| preconditions | target assertion exists; grounds stated |
| postconditions | assertion unchanged; dispute retrievable alongside evidence and lifecycle |
| invariants | `INV-02`, `INV-06`, `INV-01` |
| authority | disputing party recorded; disputing requires no release authority |
| provenance | grounds and proposed alternative retained |
| valid/record time | dispute carries its own record time |
| identity and revision | the disputed assertion keeps its identity |
| uncertainty / missing data | resolution may be undetermined |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | multiple disputes may coexist |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary |
| evidence trace | CF-01, CF-02 |
| open risks | none |
| benchmark dependencies | none |

#### `C05.2` v0.1 - record a reconciliation that explains a difference without deleting either side

| Field | Value |
|---|---|
| producer -> consumer | R06 -> R04 |
| accepted inputs | Dispute, Discrepancy |
| output records | Reconciliation |
| preconditions | both compared sides retained |
| postconditions | both sides intact after reconciliation; 'not established' is never recorded as equality |
| invariants | `INV-01`, `INV-06`, `INV-08` |
| authority | reconciliation authority is scoped and recorded |
| provenance | the reconciliation cites both sides and the rule applied |
| valid/record time | records reconciliation time separately from the facts reconciled |
| identity and revision | no identity is merged |
| uncertainty / missing data | uncertainty of both sides is carried into the decision |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary |
| evidence trace | CF-02, CF-09 |
| open risks | none |
| benchmark dependencies | none |

### C06 - Dependency registration and impact traversal

**Responsibilities:** R07

#### `C06.1` v0.1 - register a typed dependency edge at a named graph version

| Field | Value |
|---|---|
| producer -> consumer | R07 -> R09 |
| accepted inputs | DependencyEdge |
| output records | DependencyEdge |
| preconditions | source, target and edge kind declared |
| postconditions | edge appended; graph version incremented and recorded |
| invariants | `INV-01`, `INV-14` |
| authority | registering a dependency is not authority to change either end |
| provenance | the party and basis for the edge are recorded |
| valid/record time | edges carry validity; a retired edge is marked, never deleted |
| identity and revision | edge identity is stable across graph versions |
| uncertainty / missing data | an unknown dependency is absent, not false |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | concurrent registration produces a new version; no lost update |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary |
| evidence trace | CF-04, FA-12 |
| open risks | none |
| benchmark dependencies | none |

#### `C06.2` v0.1 - traverse impact for a proposal and mark affected evaluations stale

| Field | Value |
|---|---|
| producer -> consumer | R07 -> R09 |
| accepted inputs | ChangeProposal, graph version |
| output records | ImpactResult, StaleMark |
| preconditions | graph version named; included edge kinds declared |
| postconditions | every affected item carries its path; affected evaluations become stale, never false or deleted; result declares graph version, boundary and suppressed count |
| invariants | `INV-14`, `INV-08`, `INV-01` |
| authority | traversal exercises no change authority; it proposes nothing |
| provenance | each impact item cites the traversal path |
| valid/record time | traversal is evaluated at a known-at time |
| identity and revision | no dependent record is auto-modified |
| uncertainty / missing data | completeness is graph-relative and says so |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | traversal is read-only over an immutable graph version |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | read boundary over governed records |
| evidence trace | CF-04, FA-12, FA-06 |
| open risks | unknown dependencies remain unknown until observed |
| benchmark dependencies | Q-FANOUT, Q-MISSED-IMPACT, Q-TRAVERSAL-LATENCY, Q-INVALIDATION |

### C07 - Change-set and baseline management

**Responsibilities:** R09

#### `C07.1` v0.1 - group proposals into a change set without accepting them

| Field | Value |
|---|---|
| producer -> consumer | R09 -> R09 |
| accepted inputs | ChangeProposal |
| output records | ChangeSet |
| preconditions | every member proposal exists |
| postconditions | change set is not an acceptance; membership recorded immutably |
| invariants | `INV-09`, `INV-10`, `INV-01` |
| authority | assembling a change set requires no release authority |
| provenance | member proposals and assembling party recorded |
| valid/record time | change set carries record time only |
| identity and revision | members keep their own identity |
| uncertainty / missing data | not applicable |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | concurrent change sets may reference the same proposal |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary |
| evidence trace | CF-05 |
| open risks | none |
| benchmark dependencies | none |

#### `C07.2` v0.1 - create a new configuration baseline from a qualified decision

| Field | Value |
|---|---|
| producer -> consumer | R09 -> R14 |
| accepted inputs | ReleaseDecision |
| output records | Baseline |
| preconditions | release decision is 'permitted'; authority grant valid at decision time |
| postconditions | previous baseline remains queryable; new baseline version recorded |
| invariants | `INV-01`, `INV-10`, `INV-04` |
| authority | requires a valid, in-scope, unexpired authority grant |
| provenance | baseline cites the decision, change set and impact result |
| valid/record time | baseline records both its valid-from and its record time |
| identity and revision | baseline identity is versioned; the old version is never overwritten |
| uncertainty / missing data | not applicable |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | two concurrent baselines on one subject is a conflict, not a merge |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary; highest-consequence write |
| evidence trace | CF-05, CF-08, FA-06 |
| open risks | none |
| benchmark dependencies | none |

### C08 - Release-gate assessment and decision

**Responsibilities:** R09

#### `C08.1` v0.1 - assess a release gate over an enumerated criteria registry

| Field | Value |
|---|---|
| producer -> consumer | R09 -> R09 |
| accepted inputs | ChangeSet, criteria registry, EvaluationVerdict |
| output records | ReleaseAssessment |
| preconditions | criteria registry is non-empty and named |
| postconditions | every required criterion is listed with its disposition; unevaluated criteria are enumerated; an empty or partially populated registry yields undetermined, never permitted |
| invariants | `INV-11`, `INV-10`, `INV-16` |
| authority | assessment exercises no authority; it reports readiness |
| provenance | assessment cites each verdict it relied on |
| valid/record time | assessment is evaluated at a known-at time |
| identity and revision | assessment does not alter any criterion |
| uncertainty / missing data | unevaluated is distinct from violated |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | assessment is read-only |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | read boundary |
| evidence trace | FA-06, FA-07, CF-05 |
| open risks | none |
| benchmark dependencies | none |

#### `C08.2` v0.1 - refuse release when any required evaluation, approval or authority is missing

| Field | Value |
|---|---|
| producer -> consumer | R09 -> R14 |
| accepted inputs | ReleaseAssessment, AuthorityGrant |
| output records | ReleaseDecision |
| preconditions | assessment exists |
| postconditions | decision is 'blocked' or 'undetermined' when anything required is absent; no baseline created on refusal |
| invariants | `INV-11`, `INV-04`, `INV-16` |
| authority | requires a valid scoped grant; a blank or merely-present field is refused |
| provenance | decision cites the assessment and the grant |
| valid/record time | grant validity is checked at decision time, not at grant time |
| identity and revision | refusal creates a decision record, not silence |
| uncertainty / missing data | undetermined is a real outcome |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | concurrent decisions on one change set conflict |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | authority boundary |
| evidence trace | FA-06, FA-07, CF-05 |
| open risks | none |
| benchmark dependencies | none |

### C09 - Authority, role and responsibility

**Responsibilities:** R08

#### `C09.1` v0.1 - issue a scoped, time-bounded authority grant

| Field | Value |
|---|---|
| producer -> consumer | R08 -> R09 |
| accepted inputs | AuthorityGrant |
| output records | AuthorityGrant |
| preconditions | grantor, scope, effective interval and consequence class declared |
| postconditions | grant appended immutably; no grant is open-ended by default |
| invariants | `INV-04`, `INV-01`, `INV-03` |
| authority | the grantor's own authority to grant is itself recorded and checked |
| provenance | grant cites its basis; provenance alone never implies permission |
| valid/record time | grant carries an explicit effective interval |
| identity and revision | grants are versioned; revocation appends, never deletes |
| uncertainty / missing data | an ambiguous scope is refused |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | grants are independent records |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | authority boundary; R08 may not itself release |
| evidence trace | CF-05, FA-07 |
| open risks | none |
| benchmark dependencies | none |

#### `C09.2` v0.1 - evaluate whether a grant covers an action at a stated time

| Field | Value |
|---|---|
| producer -> consumer | R08 -> R09 |
| accepted inputs | AuthorityGrant, action descriptor, instant |
| output records | AuthorityDecision |
| preconditions | action scope and instant supplied |
| postconditions | expired or out-of-scope grants return refused; a grant expiring mid-plan does not retroactively validate work |
| invariants | `INV-04`, `INV-16`, `INV-03` |
| authority | read-only evaluation |
| provenance | decision cites grant id and scope test |
| valid/record time | validity is judged at the stated instant |
| identity and revision | no grant is mutated |
| uncertainty / missing data | an unparseable scope is refused, never assumed to cover |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | read-only |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | authority boundary |
| evidence trace | CF-05, FA-07 |
| open risks | none |
| benchmark dependencies | none |

### C10 - Capability description and planning

**Responsibilities:** R10

#### `C10.1` v0.1 - describe a capability with its declared inputs, terms, assumptions and limits

| Field | Value |
|---|---|
| producer -> consumer | R10 -> R11 |
| accepted inputs | CapabilityDescription |
| output records | CapabilityDescription |
| preconditions | source specification and version declared |
| postconditions | declared assumptions are explicit and enumerable |
| invariants | `INV-01`, `INV-15` |
| authority | description is not authorization to execute |
| provenance | description cites its source artifact and digest |
| valid/record time | description is versioned; a new version never edits the old |
| identity and revision | capability identity is stable across versions |
| uncertainty / missing data | declared uncertainty model is part of the description |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | replaceable-capability boundary |
| evidence trace | CF-06, FA-05 |
| open risks | none |
| benchmark dependencies | none |

#### `C10.2` v0.1 - form an execution plan naming every capability and its required authority

| Field | Value |
|---|---|
| producer -> consumer | R10 -> R11 |
| accepted inputs | CapabilityDescription, goal |
| output records | ExecutionPlan |
| preconditions | every planned step names a capability version |
| postconditions | plan is inert until authorized; plan names required grants per step |
| invariants | `INV-09`, `INV-04` |
| authority | planning requires no execution authority |
| provenance | plan cites the descriptions it composed |
| valid/record time | plan records the instant it was formed |
| identity and revision | plan identity is stable; replanning creates a new version |
| uncertainty / missing data | unresolvable steps are marked undetermined, not omitted |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | plans are independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | planning boundary |
| evidence trace | CF-05 |
| open risks | none |
| benchmark dependencies | Q-CAPABILITY-ISOLATION |

### C11 - Capability authorization and execution

**Responsibilities:** R10, R11

#### `C11.1` v0.1 - gate execution on dimensions, required terms and assumption/evidence conflict

| Field | Value |
|---|---|
| producer -> consumer | R11 -> R12 |
| accepted inputs | ExecutionAuthorization, FormulaSpecification, inputs |
| output records | ExecutionResult |
| preconditions | authorization valid at execution time; input dimensions declared |
| postconditions | a missing required term refuses before calculating; an assumption contradicting supplied inputs refuses pending resolution; a non-finite or unit-mismatched input refuses |
| invariants | `INV-16`, `INV-15`, `INV-12`, `INV-04` |
| authority | execution requires a valid authorization naming this capability version |
| provenance | result cites specification version, source digest, inputs and assumptions |
| valid/record time | result records execution time and the valid time of its inputs |
| identity and revision | each execution is a new immutable result record |
| uncertainty / missing data | result carries uncertainty and the covariance actually used |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | concurrent executions are independent; none mutates shared state |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | execution boundary; may not write governed assertions directly |
| evidence trace | CF-06, CF-09, FA-04, FA-05 |
| open risks | none |
| benchmark dependencies | Q-CAPABILITY-ISOLATION, Q-DETERMINISTIC-REPLAY |

#### `C11.2` v0.1 - emit no result and no verdict when execution fails

| Field | Value |
|---|---|
| producer -> consumer | R11 -> R12 |
| accepted inputs | ExecutionAuthorization, inputs |
| output records | RefusalRecord |
| preconditions | any gate fails |
| postconditions | no result value emitted; no verdict emitted; reason code recorded |
| invariants | `INV-16` |
| authority | refusal needs no authority |
| provenance | refusal cites the failing gate |
| valid/record time | refusal records its time |
| identity and revision | no result identity is created |
| uncertainty / missing data | refusal is explicit, never a default value |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | execution boundary |
| evidence trace | CF-09 |
| open risks | none |
| benchmark dependencies | none |

### C12 - Independent evaluation and verdict drift

**Responsibilities:** R12

#### `C12.1` v0.1 - evaluate a result against versioned criteria using a disjoint identity

| Field | Value |
|---|---|
| producer -> consumer | R12 -> R09 |
| accepted inputs | ExecutionResult, CriteriaRecord |
| output records | EvaluationVerdict |
| preconditions | evaluator identity differs from producer identity; criteria version named |
| postconditions | verdict cites criteria version, evidence and uncertainty; self-evaluation is refused |
| invariants | `INV-12`, `INV-16`, `INV-02` |
| authority | evaluation authority is separate from execution authority |
| provenance | verdict cites the exact result record and criteria version |
| valid/record time | verdict records its own time; criteria validity is time-bounded |
| identity and revision | a new verdict never overwrites an earlier one |
| uncertainty / missing data | 'not established' is never reported as equality |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | evaluation boundary; disjoint from execution |
| evidence trace | CF-07, CF-09, FA-08 |
| open risks | none |
| benchmark dependencies | Q-EVALUATOR-INDEPENDENCE |

#### `C12.2` v0.1 - record verdict drift when criteria change after an earlier verdict

| Field | Value |
|---|---|
| producer -> consumer | R12 -> R06 |
| accepted inputs | CriteriaRecord, EvaluationVerdict |
| output records | VerdictDrift |
| preconditions | an earlier verdict exists under a prior criteria version |
| postconditions | earlier verdict marked stale, not false; drift record cites both criteria versions |
| invariants | `INV-08`, `INV-01`, `INV-02` |
| authority | criteria change requires its own scoped authority |
| provenance | drift cites both versions and the affected verdicts |
| valid/record time | drift is recorded at the criteria-change time |
| identity and revision | affected verdicts keep identity and history |
| uncertainty / missing data | re-evaluation may be undetermined |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | evaluation boundary |
| evidence trace | CF-08, FA-06 |
| open risks | none |
| benchmark dependencies | Q-REEVALUATION-COST |

### C13 - Workspace projection and interaction lifting

**Responsibilities:** R13

#### `C13.1` v0.1 - project governed records into a workspace view without write access

| Field | Value |
|---|---|
| producer -> consumer | R13 -> R02 |
| accepted inputs | ProjectionResult, ImpactResult |
| output records | WorkspaceProjection |
| preconditions | projection qualified by valid time, known-at time and layer |
| postconditions | view is read-only; no governed record is modified; a simplified view must disclose any release-blocking condition it hides |
| invariants | `INV-09`, `INV-13`, `INV-16` |
| authority | a workspace holds no release or record-append authority |
| provenance | the view cites the projection it rendered |
| valid/record time | the view displays both time qualifiers it was given |
| identity and revision | the view creates no identity |
| uncertainty / missing data | suppressed items are counted and revealable |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | many workspaces may read concurrently; none writes |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | untrusted presentation boundary |
| evidence trace | FA-11, UD-01, UD-02 |
| open risks | no human evidence exists for any view; H7 unproven |
| benchmark dependencies | Q-WORKSPACE-DELTA |

#### `C13.2` v0.1 - lift a raw interaction into a typed candidate set, never into governed state

| Field | Value |
|---|---|
| producer -> consumer | R13 -> R02 |
| accepted inputs | InteractionEvent |
| output records | InterpretationRecord |
| preconditions | raw event retained with workspace version |
| postconditions | no direct write to governed state in any interaction mode; candidate order retained and never claimed to be a preference |
| invariants | `INV-09`, `INV-03`, `INV-16` |
| authority | no mode grants write authority |
| provenance | raw event, before/after and workspace version retained |
| valid/record time | records interaction time only |
| identity and revision | no subject identity is created |
| uncertainty / missing data | ambiguity yields multiple candidates |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | untrusted presentation boundary |
| evidence trace | FA-11, UD-02 |
| open risks | none |
| benchmark dependencies | none |

### C14 - Issued-record generation and provenance

**Responsibilities:** R14

#### `C14.1` v0.1 - generate an issued record traceable to exact inputs, rules and baseline

| Field | Value |
|---|---|
| producer -> consumer | R14 -> R15 |
| accepted inputs | Baseline, ProjectionResult, EvaluationVerdict |
| output records | IssuedRecord |
| preconditions | baseline version named; every input digest recorded |
| postconditions | record reproducible from cited inputs; anything not convertible is reported, never silently dropped |
| invariants | `INV-15`, `INV-01`, `INV-14` |
| authority | issuing requires scoped authority for the consequence class |
| provenance | record cites baseline, inputs, rule versions and generation parameters |
| valid/record time | records both the valid time of content and the issue time |
| identity and revision | reissuing creates a new version citing the prior one |
| uncertainty / missing data | loss on conversion is reported explicitly |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | exit boundary; leaves the governed environment |
| evidence trace | P4, P8, INV-15 |
| open risks | exchange formats are a Stage 7 decision |
| benchmark dependencies | Q-ISSUED-REPRODUCIBILITY, Q-AUDIT-EXPORT |

### C15 - Observation, discrepancy and feedback

**Responsibilities:** R05, R07

#### `C15.1` v0.1 - admit an observation and derive a discrepancy against an expectation

| Field | Value |
|---|---|
| producer -> consumer | R05 -> R06 |
| accepted inputs | Observation, expectation |
| output records | Discrepancy |
| preconditions | measured property declared; both sides carry uncertainty |
| postconditions | discrepancy established only beyond the declared decision limit; failure to establish is not equality; a measured zero establishes absence only under a declared bearing rule |
| invariants | `INV-07`, `INV-06`, `INV-16` |
| authority | observing requires no change authority |
| provenance | observation cites instrument, property and method |
| valid/record time | observation carries valid time and record time separately |
| identity and revision | observation never overwrites the expectation |
| uncertainty / missing data | uncertainty of both sides reaches the decision |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary |
| evidence trace | FA-03, CF-09 |
| open risks | none |
| benchmark dependencies | none |

#### `C15.2` v0.1 - raise a new dependency when an observation reveals an unrecorded effect

| Field | Value |
|---|---|
| producer -> consumer | R07 -> R09 |
| accepted inputs | Discrepancy |
| output records | DependencyEdge, ImpactResult |
| preconditions | discrepancy established |
| postconditions | a new edge is proposed at a new graph version; the earlier assessment remains historical and is not rewritten |
| invariants | `INV-14`, `INV-01`, `INV-08` |
| authority | raising a dependency is not authority to change a baseline |
| provenance | the new edge cites the discrepancy that motivated it |
| valid/record time | the new graph version records when the effect became known |
| identity and revision | earlier impact results keep their identity and graph version |
| uncertainty / missing data | the earlier analysis is marked graph-version-relative, not wrong |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | independent |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | governed record boundary |
| evidence trace | FA-12, CF-04 |
| open risks | none |
| benchmark dependencies | none |

### C16 - Audit, replay and recovery

**Responsibilities:** R15

#### `C16.1` v0.1 - replay a recorded sequence and detect any divergence

| Field | Value |
|---|---|
| producer -> consumer | R15 -> R15 |
| accepted inputs | AuditEntry, input digests |
| output records | ReplayResult |
| preconditions | every input digest retained |
| postconditions | identical inputs reproduce identical outcomes; divergence is reported, never absorbed |
| invariants | `INV-01`, `INV-15`, `INV-16` |
| authority | replay exercises no authority and creates no governed record |
| provenance | replay cites the entries it reproduced |
| valid/record time | replay reconstructs the known-at time of the original |
| identity and revision | replay creates no new subject identity |
| uncertainty / missing data | a non-deterministic step must be declared, not averaged away |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | replay is read-only |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | read boundary over all records |
| evidence trace | CF-08, P8 |
| open risks | none |
| benchmark dependencies | Q-DETERMINISTIC-REPLAY, Q-RECOVERY-TIME, Q-DUPLICATE-DELIVERY |

#### `C16.2` v0.1 - detect duplicate delivery of the same event without creating a second record

| Field | Value |
|---|---|
| producer -> consumer | R15 -> R01 |
| accepted inputs | SourceEvent |
| output records | AuditEntry |
| preconditions | event digest retained |
| postconditions | second delivery creates no duplicate governed record; the duplicate is logged |
| invariants | `INV-01`, `INV-16` |
| authority | none |
| provenance | both deliveries are cited |
| valid/record time | each delivery records its own receipt time |
| identity and revision | identity is the digest; the second delivery adds no identity |
| uncertainty / missing data | not applicable |
| failure and refusal | an invalid operation returns an explicit refusal or undetermined outcome with a reason code; it never crashes, never emits a partial record and never continues silently |
| idempotency and replay | replaying the same input digest yields the same outcome and creates no duplicate record |
| concurrency | concurrent duplicate delivery must converge to one record |
| observability | every call emits an audit entry with actor, inputs digest, outcome and refusal reason |
| trust boundary | ingestion boundary |
| evidence trace | CF-08 |
| open risks | none |
| benchmark dependencies | Q-DUPLICATE-DELIVERY, Q-CONCURRENT-APPEND |

## 4. Universal failure rule

An invalid operation returns an explicit refusal or undetermined result. It never crashes, never emits a partial truth, and never continues silently. This is `INV-16` and it is exercised by every refusal path in the walkthroughs and adversarial cases.
