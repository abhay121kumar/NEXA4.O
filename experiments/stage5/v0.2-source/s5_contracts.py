"""Stage 5 steps 6, 8, 9, 10 — responsibilities, invariants, contract catalogue.

The 21-field clause template from step 9 is enforced by the constructor: a clause
missing any field raises. That makes template compliance a mechanical fact rather
than something claimed in prose.

Contracts are expressed without reference to any programming language, database,
graph engine or product domain, per the Stage 5 prohibitions.
"""

from __future__ import annotations

from dataclasses import dataclass, fields as dataclass_fields
from typing import Tuple


# ==========================================================================
# step 10 -- cross-contract invariants with stable clause IDs
# ==========================================================================

@dataclass(frozen=True)
class Invariant:
    id: str
    statement: str
    evidence: Tuple[str, ...]


INVARIANTS = (
    Invariant("INV-01", "Records are append-only; no operation edits a stored record "
                        "in place.", ("CF-08",)),
    Invariant("INV-02", "Lifecycle, evidence, evaluation verdict, dispute and "
                        "reconciliation are separate dimensions; no component may "
                        "collapse them into one status.", ("CF-01", "FA-01")),
    Invariant("INV-03", "Provenance proves origin only. It never establishes truth and "
                        "never establishes permission.", ("P8", "FA-07")),
    Invariant("INV-04", "Authority is structured, scoped and time-bounded; it is validated, "
                        "never inferred from a field being non-empty.", ("CF-05", "FA-07")),
    Invariant("INV-05", "Normative and factual assertions remain distinct and are never "
                        "interconverted.", ("CF-01",)),
    Invariant("INV-06", "Disagreement produces a dispute or a discrepancy record; it is "
                        "never resolved by discarding a witness.", ("CF-02", "FA-02")),
    Invariant("INV-07", "Missing is not zero, and a measured zero of an arbitrary property "
                        "is not absence of a subject.", ("FA-03",)),
    Invariant("INV-08", "Stale is not false. Invalidating an evaluation marks it stale and "
                        "preserves it.", ("CF-08",)),
    Invariant("INV-09", "A proposal is not an accepted change.", ("CF-05",)),
    Invariant("INV-10", "An accepted change is not a released configuration.", ("FA-06",)),
    Invariant("INV-11", "Release requires every required criterion to hold a disposition or "
                        "an authorized waiver.", ("FA-06",)),
    Invariant("INV-12", "No capability evaluates its own output; execution and evaluation "
                        "identities are disjoint.", ("CF-07", "FA-08")),
    Invariant("INV-13", "Current state always declares valid time, known-at time and layer, "
                        "and names the relation authorizing any selection between "
                        "incompatible witnesses.", ("CF-03", "FA-02")),
    Invariant("INV-14", "Completeness is relative to a recorded graph version and declared "
                        "boundary; a later observation may create a discrepancy and a new "
                        "dependency.", ("CF-04", "FA-12")),
    Invariant("INV-15", "Issued records trace to their exact inputs, rules and baseline; "
                        "no truthiness or coercion decides a governed outcome.",
              ("P8", "FA-07")),
    Invariant("INV-16", "A failed or refused operation emits no result and no verdict; it "
                        "returns an explicit refusal or undetermined outcome and never "
                        "crashes or continues silently.", ("CF-06", "CF-09", "FA-04")),
)

INVARIANT_IDS = tuple(item.id for item in INVARIANTS)


# ==========================================================================
# step 6 -- responsibilities, named before any component
# ==========================================================================

@dataclass(frozen=True)
class Responsibility:
    id: str
    name: str
    reads: Tuple[str, ...]
    writes: Tuple[str, ...]


RESPONSIBILITIES = (
    Responsibility("R01", "source and event custody",
                   ("ExternalArtifact",), ("SourceEvent",)),
    Responsibility("R02", "interpretation and proposal formation",
                   ("SourceEvent", "InteractionEvent"),
                   ("InterpretationRecord", "ChangeProposal", "InferenceCandidate")),
    Responsibility("R03", "authoritative record storage",
                   ("InterpretationRecord", "Assertion"),
                   ("Assertion", "StateRelation", "LifecycleEvent")),
    Responsibility("R04", "identity, revision and time projection",
                   ("Assertion", "StateRelation", "LifecycleEvent"),
                   ("ProjectionResult",)),
    Responsibility("R05", "evidence and dispute management",
                   ("Assertion", "EvidenceRecord"),
                   ("EvidenceRecord", "Dispute")),
    Responsibility("R06", "reconciliation",
                   ("Dispute", "Discrepancy", "ProjectionResult"),
                   ("Reconciliation",)),
    Responsibility("R07", "dependency and impact analysis",
                   ("DependencyEdge", "ChangeProposal", "Assertion"),
                   ("DependencyEdge", "ImpactResult", "StaleMark")),
    Responsibility("R08", "authority and responsibility",
                   ("AuthorityGrant",), ("AuthorityGrant", "ResponsibilityAssignment")),
    Responsibility("R09", "controlled change and release",
                   ("ChangeProposal", "ImpactResult", "EvaluationVerdict", "AuthorityGrant"),
                   ("ChangeSet", "ReleaseAssessment", "ReleaseDecision", "Baseline")),
    Responsibility("R10", "capability description, planning and authorization",
                   ("CapabilityDescription", "AuthorityGrant"),
                   ("CapabilityDescription", "ExecutionPlan", "ExecutionAuthorization")),
    Responsibility("R11", "execution",
                   ("ExecutionAuthorization", "FormulaSpecification", "Assertion"),
                   ("ExecutionResult",)),
    Responsibility("R12", "independent evaluation",
                   ("ExecutionResult", "CriteriaRecord"),
                   ("EvaluationVerdict", "VerdictDrift")),
    Responsibility("R13", "workspace projections and interaction lifting",
                   ("ProjectionResult", "ImpactResult"),
                   ("WorkspaceProjection", "InteractionEvent")),
    Responsibility("R14", "issued records and exit paths",
                   ("Baseline", "ProjectionResult", "EvaluationVerdict"),
                   ("IssuedRecord",)),
    Responsibility("R15", "observability, replay and recovery",
                   ("Assertion", "ExecutionResult", "ReleaseDecision", "SourceEvent"),
                   ("AuditEntry", "ReplayResult")),
)

RESPONSIBILITY_IDS = tuple(item.id for item in RESPONSIBILITIES)

# hard separation constraints: these responsibilities may never share a component.
# each cites the invariant that forbids the merge.
SEPARATION_CONSTRAINTS = (
    ("R11", "R12", "INV-12", "a capability may not evaluate its own output"),
    ("R13", "R03", "INV-09", "a workspace may not write governed record state"),
    ("R13", "R09", "INV-10", "a workspace may not release a configuration"),
    ("R02", "R09", "INV-09", "interpretation may propose but never accept or release"),
    ("R08", "R09", "INV-04", "the grantor of authority may not also be the releaser"),
)


# ==========================================================================
# step 9 -- the mandatory clause template, enforced at construction
# ==========================================================================

@dataclass(frozen=True)
class Clause:
    id: str
    version: str
    contract: str
    purpose: str
    producer: str
    consumer: str
    accepted_inputs: Tuple[str, ...]
    output_records: Tuple[str, ...]
    preconditions: Tuple[str, ...]
    postconditions: Tuple[str, ...]
    invariants: Tuple[str, ...]
    authority_requirements: str
    provenance_requirements: str
    time_behavior: str
    identity_behavior: str
    uncertainty_behavior: str
    failure_behavior: str
    idempotency: str
    concurrency: str
    observability: str
    trust_boundary: str
    evidence_trace: Tuple[str, ...]
    open_risks: Tuple[str, ...]
    benchmark_dependencies: Tuple[str, ...]

    def __post_init__(self):
        for field in dataclass_fields(self):
            value = getattr(self, field.name)
            if field.name in ("open_risks", "benchmark_dependencies"):
                continue          # legitimately empty for a fully-evidenced clause
            if value is None or (isinstance(value, str) and not value.strip()):
                raise ValueError("clause %s: template field '%s' is empty"
                                 % (self.id, field.name))
            if isinstance(value, tuple) and not value:
                raise ValueError("clause %s: template field '%s' is empty"
                                 % (self.id, field.name))
        unknown = [i for i in self.invariants if i not in INVARIANT_IDS]
        if unknown:
            raise ValueError("clause %s cites unknown invariants %s" % (self.id, unknown))
        if self.producer not in RESPONSIBILITY_IDS or self.consumer not in RESPONSIBILITY_IDS:
            raise ValueError("clause %s names an unknown responsibility" % self.id)


@dataclass(frozen=True)
class Contract:
    id: str
    family: str
    responsibilities: Tuple[str, ...]
    clauses: Tuple[Clause, ...]

    def __post_init__(self):
        unknown = [r for r in self.responsibilities if r not in RESPONSIBILITY_IDS]
        if unknown:
            raise ValueError("contract %s names unknown responsibilities %s"
                             % (self.id, unknown))
        mismatched = [c.id for c in self.clauses if c.contract != self.id]
        if mismatched:
            raise ValueError("contract %s owns mismatched clauses %s"
                             % (self.id, mismatched))


def C(cid, version, contract, purpose, producer, consumer, inputs, outputs,
      pre, post, inv, authority, provenance, time, identity, uncertainty, failure,
      idempotency, concurrency, observability, trust, trace, risks=(), benches=()):
    return Clause(cid, version, contract, purpose, producer, consumer, inputs, outputs,
                  pre, post, inv, authority, provenance, time, identity, uncertainty,
                  failure, idempotency, concurrency, observability, trust, trace,
                  risks, benches)


_STD_OBS = "every call emits an audit entry with actor, inputs digest, outcome and refusal reason"
_STD_FAIL = ("an invalid operation returns an explicit refusal or undetermined outcome "
             "with a reason code; it never crashes, never emits a partial record and "
             "never continues silently")
_STD_REPLAY = "replaying the same input digest yields the same outcome and creates no duplicate record"


CONTRACTS = (
    Contract("C01", "Source-event admission", ("R01",), (
        C("C01.1", "0.1", "C01",
          "admit an external artifact as an immutable source event",
          "R01", "R02",
          ("ExternalArtifact", "custody metadata"), ("SourceEvent",),
          ("artifact digest supplied", "custody party identified"),
          ("SourceEvent appended with digest, party, receipt time",
           "no interpretation performed"),
          ("INV-01", "INV-03", "INV-16"),
          "none required to receive; receipt is not acceptance",
          "digest, receiving party and channel recorded; origin only, never truth",
          "records receipt (record) time; the artifact's own valid time is unknown here",
          "source event identity is the artifact digest plus receipt",
          "no uncertainty is asserted about content at admission",
          _STD_FAIL, _STD_REPLAY,
          "concurrent admissions are independent; ordering is by record time only",
          _STD_OBS, "untrusted input boundary; content is not parsed for governance here",
          ("P8", "INV-03")),
        C("C01.2", "0.1", "C01",
          "refuse an artifact whose digest does not match its declared value",
          "R01", "R02",
          ("ExternalArtifact", "declared digest"), ("RefusalRecord",),
          ("declared digest present",),
          ("no SourceEvent created", "refusal recorded with computed and declared digest"),
          ("INV-16",),
          "none", "refusal records both digests",
          "records refusal time", "no subject identity is created",
          "not applicable", _STD_FAIL, _STD_REPLAY,
          "independent", _STD_OBS, "untrusted input boundary",
          ("CF-09",)),
    )),

    Contract("C02", "Interpretation and proposal creation", ("R02",), (
        C("C02.1", "0.1", "C02",
          "type a source or interaction event into candidate readings without committing",
          "R02", "R03",
          ("SourceEvent", "InteractionEvent"),
          ("InterpretationRecord", "InferenceCandidate", "ChangeProposal"),
          ("event exists and is retained", "proposal policy version declared"),
          ("candidate set and its order retained", "omissions recorded",
           "no governed record altered"),
          ("INV-09", "INV-03", "INV-16"),
          "may never exercise release authority; may attach a claimed authority only as a claim",
          "raw event, workspace version, before/after values, candidate order and policy version",
          "carries the event's record time; asserts no valid time it was not given",
          "each candidate reading is a distinct record even when the selection matches",
          "ambiguity is represented as multiple candidates, never as a confidence scalar alone",
          _STD_FAIL, _STD_REPLAY,
          "two interpretations of the same event may coexist",
          _STD_OBS, "interpretation is advisory; it crosses no authority boundary",
          ("FA-11", "CF-05"), ("adequacy of candidate enumeration is unproven",)),
        C("C02.2", "0.1", "C02",
          "refuse to emit a typed output for an event with no declared operation",
          "R02", "R13",
          ("InteractionEvent",), ("RefusalRecord",),
          ("event lacks a declared operation",),
          ("undetermined returned", "no proposal created"),
          ("INV-16", "INV-09"),
          "none", "event and missing-qualifier list recorded",
          "no time semantics are guessed", "no identity created",
          "undetermined is a first-class outcome", _STD_FAIL, _STD_REPLAY,
          "independent", _STD_OBS, "advisory boundary",
          ("FA-11",)),
    )),

    Contract("C03", "Assertion and evidence admission", ("R03", "R05"), (
        C("C03.1", "0.1", "C03",
          "append an assertion with its full envelope and linked source entry",
          "R03", "R04",
          ("InterpretationRecord", "SourceEntry"), ("Assertion", "LifecycleEvent"),
          ("subject, kind, polarity, content, scope, party present",
           "source entry resolves to this assertion"),
          ("assertion appended immutably", "lifecycle event recorded separately"),
          ("INV-01", "INV-02", "INV-05", "INV-03"),
          "normative assertions require an authority basis; factual ones record custody only",
          "source entry link is traversable in both directions",
          "valid time and record time are separate fields; valid time may be explicitly unknown",
          "identity is stable across revision; revision creates a new record plus a relation",
          "quantities carry unit and uncertainty; a non-finite quantity is refused",
          _STD_FAIL, _STD_REPLAY,
          "appends are independent; no read-modify-write of an existing record",
          _STD_OBS, "governed record boundary; only R03 may append here",
          ("CF-01", "CF-08", "FA-01")),
        C("C03.2", "0.1", "C03",
          "attach evidence to an assertion without changing its lifecycle standing",
          "R05", "R04",
          ("EvidenceRecord",), ("EvidenceRecord",),
          ("evidence class declared", "target assertion exists"),
          ("evidence appended", "lifecycle standing unchanged",
           "synthetic evidence cannot be relabelled as human or field observation"),
          ("INV-02", "INV-03", "INV-01"),
          "none; evidence is not permission", "evidence class and origin are bound",
          "evidence carries its own record time",
          "evidence never mutates the assertion", "method class and uncertainty retained",
          _STD_FAIL, _STD_REPLAY, "many evidence records may attach concurrently",
          _STD_OBS, "governed record boundary",
          ("CF-01", "CF-08")),
        C("C03.3", "0.1", "C03",
          "refuse a quantity that is not finite or lacks a unit",
          "R03", "R04",
          ("Quantity",), ("RefusalRecord",),
          ("quantity supplied",),
          ("NaN, infinity or unit-less quantity refused", "no assertion appended"),
          ("INV-16", "INV-15"),
          "none", "refusal records the offending symbol",
          "no time recorded for a refused record", "no identity created",
          "an unrepresentable quantity is refused, not coerced",
          _STD_FAIL, _STD_REPLAY, "independent", _STD_OBS, "governed record boundary",
          ("CF-06", "FA-07")),
    )),

    Contract("C04", "Identity, revision and bitemporal projection", ("R04",), (
        C("C04.1", "0.1", "C04",
          "answer a current-state question qualified by valid time, known-at time and layer",
          "R04", "R13",
          ("ProjectionQuery",), ("ProjectionResult",),
          ("valid time, known-at time and layer all supplied",),
          ("answer names the relation authorizing any selection",
           "earlier answers remain reconstructable"),
          ("INV-13", "INV-06", "INV-01"),
          "read-only; projection exercises no authority",
          "the answer cites the claims and relations it used",
          "both time axes are mandatory inputs, never defaulted",
          "identity persists across revision; superseded records stay queryable",
          "an unqualified question returns undetermined with the missing qualifiers named",
          _STD_FAIL, _STD_REPLAY,
          "projection is a pure function of the retained records at a known-at time",
          _STD_OBS, "read boundary",
          ("CF-03", "FA-02"), (), ("Q-BITEMPORAL-LATENCY", "Q-HISTORY-COST")),
        C("C04.2", "0.1", "C04",
          "return a conflict set when incompatible witnesses have no authorizing relation",
          "R04", "R06",
          ("ProjectionQuery",), ("ProjectionResult",),
          ("two or more applicable witnesses disagree",),
          ("all members returned", "neither record time nor candidate order selects a winner"),
          ("INV-06", "INV-13"),
          "read-only", "every member is cited",
          "both axes qualified as in C04.1", "no member is displaced without a relation",
          "conflict is a determinate outcome, not an error", _STD_FAIL, _STD_REPLAY,
          "order-independent by construction", _STD_OBS, "read boundary",
          ("CF-02", "FA-02")),
    )),

    Contract("C05", "Dispute and reconciliation", ("R05", "R06"), (
        C("C05.1", "0.1", "C05",
          "record a dispute against an assertion without altering it",
          "R05", "R06",
          ("Dispute",), ("Dispute",),
          ("target assertion exists", "grounds stated"),
          ("assertion unchanged", "dispute retrievable alongside evidence and lifecycle"),
          ("INV-02", "INV-06", "INV-01"),
          "disputing party recorded; disputing requires no release authority",
          "grounds and proposed alternative retained",
          "dispute carries its own record time",
          "the disputed assertion keeps its identity", "resolution may be undetermined",
          _STD_FAIL, _STD_REPLAY, "multiple disputes may coexist", _STD_OBS,
          "governed record boundary", ("CF-01", "CF-02")),
        C("C05.2", "0.1", "C05",
          "record a reconciliation that explains a difference without deleting either side",
          "R06", "R04",
          ("Dispute", "Discrepancy"), ("Reconciliation",),
          ("both compared sides retained",),
          ("both sides intact after reconciliation",
           "'not established' is never recorded as equality"),
          ("INV-01", "INV-06", "INV-08"),
          "reconciliation authority is scoped and recorded",
          "the reconciliation cites both sides and the rule applied",
          "records reconciliation time separately from the facts reconciled",
          "no identity is merged", "uncertainty of both sides is carried into the decision",
          _STD_FAIL, _STD_REPLAY, "independent", _STD_OBS, "governed record boundary",
          ("CF-02", "CF-09")),
    )),

    Contract("C06", "Dependency registration and impact traversal", ("R07",), (
        C("C06.1", "0.1", "C06",
          "register a typed dependency edge at a named graph version",
          "R07", "R09",
          ("DependencyEdge",), ("DependencyEdge",),
          ("source, target and edge kind declared",),
          ("edge appended", "graph version incremented and recorded"),
          ("INV-01", "INV-14"),
          "registering a dependency is not authority to change either end",
          "the party and basis for the edge are recorded",
          "edges carry validity; a retired edge is marked, never deleted",
          "edge identity is stable across graph versions",
          "an unknown dependency is absent, not false", _STD_FAIL, _STD_REPLAY,
          "concurrent registration produces a new version; no lost update",
          _STD_OBS, "governed record boundary", ("CF-04", "FA-12")),
        C("C06.2", "0.1", "C06",
          "traverse impact for a proposal and mark affected evaluations stale",
          "R07", "R09",
          ("ChangeProposal", "graph version"), ("ImpactResult", "StaleMark"),
          ("graph version named", "included edge kinds declared"),
          ("every affected item carries its path",
           "affected evaluations become stale, never false or deleted",
           "result declares graph version, boundary and suppressed count"),
          ("INV-14", "INV-08", "INV-01"),
          "traversal exercises no change authority; it proposes nothing",
          "each impact item cites the traversal path",
          "traversal is evaluated at a known-at time",
          "no dependent record is auto-modified",
          "completeness is graph-relative and says so", _STD_FAIL, _STD_REPLAY,
          "traversal is read-only over an immutable graph version",
          _STD_OBS, "read boundary over governed records",
          ("CF-04", "FA-12", "FA-06"), ("unknown dependencies remain unknown until observed",),
          ("Q-FANOUT", "Q-MISSED-IMPACT", "Q-TRAVERSAL-LATENCY", "Q-INVALIDATION")),
    )),

    Contract("C07", "Change-set and baseline management", ("R09",), (
        C("C07.1", "0.1", "C07",
          "group proposals into a change set without accepting them",
          "R09", "R09",
          ("ChangeProposal",), ("ChangeSet",),
          ("every member proposal exists",),
          ("change set is not an acceptance", "membership recorded immutably"),
          ("INV-09", "INV-10", "INV-01"),
          "assembling a change set requires no release authority",
          "member proposals and assembling party recorded",
          "change set carries record time only", "members keep their own identity",
          "not applicable", _STD_FAIL, _STD_REPLAY,
          "concurrent change sets may reference the same proposal", _STD_OBS,
          "governed record boundary", ("CF-05",)),
        C("C07.2", "0.1", "C07",
          "create a new configuration baseline from a qualified decision",
          "R09", "R14",
          ("ReleaseDecision",), ("Baseline",),
          ("release decision is 'permitted'", "authority grant valid at decision time"),
          ("previous baseline remains queryable", "new baseline version recorded"),
          ("INV-01", "INV-10", "INV-04"),
          "requires a valid, in-scope, unexpired authority grant",
          "baseline cites the decision, change set and impact result",
          "baseline records both its valid-from and its record time",
          "baseline identity is versioned; the old version is never overwritten",
          "not applicable", _STD_FAIL, _STD_REPLAY,
          "two concurrent baselines on one subject is a conflict, not a merge",
          _STD_OBS, "governed record boundary; highest-consequence write",
          ("CF-05", "CF-08", "FA-06")),
    )),

    Contract("C08", "Release-gate assessment and decision", ("R09",), (
        C("C08.1", "0.1", "C08",
          "assess a release gate over an enumerated criteria registry",
          "R09", "R09",
          ("ChangeSet", "criteria registry", "EvaluationVerdict"), ("ReleaseAssessment",),
          ("criteria registry is non-empty and named",),
          ("every required criterion is listed with its disposition",
           "unevaluated criteria are enumerated",
           "an empty or partially populated registry yields undetermined, never permitted"),
          ("INV-11", "INV-10", "INV-16"),
          "assessment exercises no authority; it reports readiness",
          "assessment cites each verdict it relied on",
          "assessment is evaluated at a known-at time",
          "assessment does not alter any criterion", "unevaluated is distinct from violated",
          _STD_FAIL, _STD_REPLAY, "assessment is read-only", _STD_OBS,
          "read boundary", ("FA-06", "FA-07", "CF-05")),
        C("C08.2", "0.1", "C08",
          "refuse release when any required evaluation, approval or authority is missing",
          "R09", "R14",
          ("ReleaseAssessment", "AuthorityGrant"), ("ReleaseDecision",),
          ("assessment exists",),
          ("decision is 'blocked' or 'undetermined' when anything required is absent",
           "no baseline created on refusal"),
          ("INV-11", "INV-04", "INV-16"),
          "requires a valid scoped grant; a blank or merely-present field is refused",
          "decision cites the assessment and the grant",
          "grant validity is checked at decision time, not at grant time",
          "refusal creates a decision record, not silence", "undetermined is a real outcome",
          _STD_FAIL, _STD_REPLAY, "concurrent decisions on one change set conflict",
          _STD_OBS, "authority boundary", ("FA-06", "FA-07", "CF-05")),
    )),

    Contract("C09", "Authority, role and responsibility", ("R08",), (
        C("C09.1", "0.1", "C09",
          "issue a scoped, time-bounded authority grant",
          "R08", "R09",
          ("AuthorityGrant",), ("AuthorityGrant",),
          ("grantor, scope, effective interval and consequence class declared",),
          ("grant appended immutably", "no grant is open-ended by default"),
          ("INV-04", "INV-01", "INV-03"),
          "the grantor's own authority to grant is itself recorded and checked",
          "grant cites its basis; provenance alone never implies permission",
          "grant carries an explicit effective interval",
          "grants are versioned; revocation appends, never deletes",
          "an ambiguous scope is refused", _STD_FAIL, _STD_REPLAY,
          "grants are independent records", _STD_OBS,
          "authority boundary; R08 may not itself release", ("CF-05", "FA-07")),
        C("C09.2", "0.1", "C09",
          "evaluate whether a grant covers an action at a stated time",
          "R08", "R09",
          ("AuthorityGrant", "action descriptor", "instant"), ("AuthorityDecision",),
          ("action scope and instant supplied",),
          ("expired or out-of-scope grants return refused",
           "a grant expiring mid-plan does not retroactively validate work"),
          ("INV-04", "INV-16", "INV-03"),
          "read-only evaluation", "decision cites grant id and scope test",
          "validity is judged at the stated instant", "no grant is mutated",
          "an unparseable scope is refused, never assumed to cover",
          _STD_FAIL, _STD_REPLAY, "read-only", _STD_OBS, "authority boundary",
          ("CF-05", "FA-07")),
    )),

    Contract("C10", "Capability description and planning", ("R10",), (
        C("C10.1", "0.1", "C10",
          "describe a capability with its declared inputs, terms, assumptions and limits",
          "R10", "R11",
          ("CapabilityDescription",), ("CapabilityDescription",),
          ("source specification and version declared",),
          ("declared assumptions are explicit and enumerable",),
          ("INV-01", "INV-15"),
          "description is not authorization to execute",
          "description cites its source artifact and digest",
          "description is versioned; a new version never edits the old",
          "capability identity is stable across versions",
          "declared uncertainty model is part of the description",
          _STD_FAIL, _STD_REPLAY, "independent", _STD_OBS,
          "replaceable-capability boundary", ("CF-06", "FA-05")),
        C("C10.2", "0.1", "C10",
          "form an execution plan naming every capability and its required authority",
          "R10", "R11",
          ("CapabilityDescription", "goal"), ("ExecutionPlan",),
          ("every planned step names a capability version",),
          ("plan is inert until authorized", "plan names required grants per step"),
          ("INV-09", "INV-04"),
          "planning requires no execution authority",
          "plan cites the descriptions it composed",
          "plan records the instant it was formed",
          "plan identity is stable; replanning creates a new version",
          "unresolvable steps are marked undetermined, not omitted",
          _STD_FAIL, _STD_REPLAY, "plans are independent", _STD_OBS,
          "planning boundary", ("CF-05",), (),
          ("Q-CAPABILITY-ISOLATION",)),
    )),

    Contract("C11", "Capability authorization and execution", ("R10", "R11"), (
        C("C11.1", "0.1", "C11",
          "gate execution on dimensions, required terms and assumption/evidence conflict",
          "R11", "R12",
          ("ExecutionAuthorization", "FormulaSpecification", "inputs"),
          ("ExecutionResult",),
          ("authorization valid at execution time", "input dimensions declared"),
          ("a missing required term refuses before calculating",
           "an assumption contradicting supplied inputs refuses pending resolution",
           "a non-finite or unit-mismatched input refuses"),
          ("INV-16", "INV-15", "INV-12", "INV-04"),
          "execution requires a valid authorization naming this capability version",
          "result cites specification version, source digest, inputs and assumptions",
          "result records execution time and the valid time of its inputs",
          "each execution is a new immutable result record",
          "result carries uncertainty and the covariance actually used",
          _STD_FAIL, _STD_REPLAY,
          "concurrent executions are independent; none mutates shared state",
          _STD_OBS, "execution boundary; may not write governed assertions directly",
          ("CF-06", "CF-09", "FA-04", "FA-05"), (),
          ("Q-CAPABILITY-ISOLATION", "Q-DETERMINISTIC-REPLAY")),
        C("C11.2", "0.1", "C11",
          "emit no result and no verdict when execution fails",
          "R11", "R12",
          ("ExecutionAuthorization", "inputs"), ("RefusalRecord",),
          ("any gate fails",),
          ("no result value emitted", "no verdict emitted", "reason code recorded"),
          ("INV-16",),
          "refusal needs no authority", "refusal cites the failing gate",
          "refusal records its time", "no result identity is created",
          "refusal is explicit, never a default value", _STD_FAIL, _STD_REPLAY,
          "independent", _STD_OBS, "execution boundary", ("CF-09",)),
    )),

    Contract("C12", "Independent evaluation and verdict drift", ("R12",), (
        C("C12.1", "0.1", "C12",
          "evaluate a result against versioned criteria using a disjoint identity",
          "R12", "R09",
          ("ExecutionResult", "CriteriaRecord"), ("EvaluationVerdict",),
          ("evaluator identity differs from producer identity",
           "criteria version named"),
          ("verdict cites criteria version, evidence and uncertainty",
           "self-evaluation is refused"),
          ("INV-12", "INV-16", "INV-02"),
          "evaluation authority is separate from execution authority",
          "verdict cites the exact result record and criteria version",
          "verdict records its own time; criteria validity is time-bounded",
          "a new verdict never overwrites an earlier one",
          "'not established' is never reported as equality",
          _STD_FAIL, _STD_REPLAY, "independent", _STD_OBS,
          "evaluation boundary; disjoint from execution",
          ("CF-07", "CF-09", "FA-08"), (), ("Q-EVALUATOR-INDEPENDENCE",)),
        C("C12.2", "0.1", "C12",
          "record verdict drift when criteria change after an earlier verdict",
          "R12", "R06",
          ("CriteriaRecord", "EvaluationVerdict"), ("VerdictDrift",),
          ("an earlier verdict exists under a prior criteria version",),
          ("earlier verdict marked stale, not false",
           "drift record cites both criteria versions"),
          ("INV-08", "INV-01", "INV-02"),
          "criteria change requires its own scoped authority",
          "drift cites both versions and the affected verdicts",
          "drift is recorded at the criteria-change time",
          "affected verdicts keep identity and history",
          "re-evaluation may be undetermined", _STD_FAIL, _STD_REPLAY,
          "independent", _STD_OBS, "evaluation boundary",
          ("CF-08", "FA-06"), (), ("Q-REEVALUATION-COST",)),
    )),

    Contract("C13", "Workspace projection and interaction lifting", ("R13",), (
        C("C13.1", "0.1", "C13",
          "project governed records into a workspace view without write access",
          "R13", "R02",
          ("ProjectionResult", "ImpactResult"), ("WorkspaceProjection",),
          ("projection qualified by valid time, known-at time and layer",),
          ("view is read-only", "no governed record is modified",
           "a simplified view must disclose any release-blocking condition it hides"),
          ("INV-09", "INV-13", "INV-16"),
          "a workspace holds no release or record-append authority",
          "the view cites the projection it rendered",
          "the view displays both time qualifiers it was given",
          "the view creates no identity", "suppressed items are counted and revealable",
          _STD_FAIL, _STD_REPLAY,
          "many workspaces may read concurrently; none writes",
          _STD_OBS, "untrusted presentation boundary",
          ("FA-11", "UD-01", "UD-02"),
          ("no human evidence exists for any view; H7 unproven",),
          ("Q-WORKSPACE-DELTA",)),
        C("C13.2", "0.1", "C13",
          "lift a raw interaction into a typed candidate set, never into governed state",
          "R13", "R02",
          ("InteractionEvent",), ("InterpretationRecord",),
          ("raw event retained with workspace version",),
          ("no direct write to governed state in any interaction mode",
           "candidate order retained and never claimed to be a preference"),
          ("INV-09", "INV-03", "INV-16"),
          "no mode grants write authority",
          "raw event, before/after and workspace version retained",
          "records interaction time only", "no subject identity is created",
          "ambiguity yields multiple candidates", _STD_FAIL, _STD_REPLAY,
          "independent", _STD_OBS, "untrusted presentation boundary",
          ("FA-11", "UD-02")),
    )),

    Contract("C14", "Issued-record generation and provenance", ("R14",), (
        C("C14.1", "0.1", "C14",
          "generate an issued record traceable to exact inputs, rules and baseline",
          "R14", "R15",
          ("Baseline", "ProjectionResult", "EvaluationVerdict"), ("IssuedRecord",),
          ("baseline version named", "every input digest recorded"),
          ("record reproducible from cited inputs",
           "anything not convertible is reported, never silently dropped"),
          ("INV-15", "INV-01", "INV-14"),
          "issuing requires scoped authority for the consequence class",
          "record cites baseline, inputs, rule versions and generation parameters",
          "records both the valid time of content and the issue time",
          "reissuing creates a new version citing the prior one",
          "loss on conversion is reported explicitly",
          _STD_FAIL, _STD_REPLAY, "independent", _STD_OBS,
          "exit boundary; leaves the governed environment",
          ("P4", "P8", "INV-15"), ("exchange formats are a Stage 7 decision",),
          ("Q-ISSUED-REPRODUCIBILITY", "Q-AUDIT-EXPORT")),
    )),

    Contract("C15", "Observation, discrepancy and feedback", ("R05", "R07"), (
        C("C15.1", "0.1", "C15",
          "admit an observation and derive a discrepancy against an expectation",
          "R05", "R06",
          ("Observation", "expectation"), ("Discrepancy",),
          ("measured property declared", "both sides carry uncertainty"),
          ("discrepancy established only beyond the declared decision limit",
           "failure to establish is not equality",
           "a measured zero establishes absence only under a declared bearing rule"),
          ("INV-07", "INV-06", "INV-16"),
          "observing requires no change authority",
          "observation cites instrument, property and method",
          "observation carries valid time and record time separately",
          "observation never overwrites the expectation",
          "uncertainty of both sides reaches the decision",
          _STD_FAIL, _STD_REPLAY, "independent", _STD_OBS,
          "governed record boundary", ("FA-03", "CF-09")),
        C("C15.2", "0.1", "C15",
          "raise a new dependency when an observation reveals an unrecorded effect",
          "R07", "R09",
          ("Discrepancy",), ("DependencyEdge", "ImpactResult"),
          ("discrepancy established",),
          ("a new edge is proposed at a new graph version",
           "the earlier assessment remains historical and is not rewritten"),
          ("INV-14", "INV-01", "INV-08"),
          "raising a dependency is not authority to change a baseline",
          "the new edge cites the discrepancy that motivated it",
          "the new graph version records when the effect became known",
          "earlier impact results keep their identity and graph version",
          "the earlier analysis is marked graph-version-relative, not wrong",
          _STD_FAIL, _STD_REPLAY, "independent", _STD_OBS,
          "governed record boundary", ("FA-12", "CF-04")),
    )),

    Contract("C16", "Audit, replay and recovery", ("R15",), (
        C("C16.1", "0.1", "C16",
          "replay a recorded sequence and detect any divergence",
          "R15", "R15",
          ("AuditEntry", "input digests"), ("ReplayResult",),
          ("every input digest retained",),
          ("identical inputs reproduce identical outcomes",
           "divergence is reported, never absorbed"),
          ("INV-01", "INV-15", "INV-16"),
          "replay exercises no authority and creates no governed record",
          "replay cites the entries it reproduced",
          "replay reconstructs the known-at time of the original",
          "replay creates no new subject identity",
          "a non-deterministic step must be declared, not averaged away",
          _STD_FAIL, _STD_REPLAY, "replay is read-only", _STD_OBS,
          "read boundary over all records",
          ("CF-08", "P8"), (),
          ("Q-DETERMINISTIC-REPLAY", "Q-RECOVERY-TIME", "Q-DUPLICATE-DELIVERY")),
        C("C16.2", "0.1", "C16",
          "detect duplicate delivery of the same event without creating a second record",
          "R15", "R01",
          ("SourceEvent",), ("AuditEntry",),
          ("event digest retained",),
          ("second delivery creates no duplicate governed record",
           "the duplicate is logged"),
          ("INV-01", "INV-16"),
          "none", "both deliveries are cited",
          "each delivery records its own receipt time",
          "identity is the digest; the second delivery adds no identity",
          "not applicable", _STD_FAIL, _STD_REPLAY,
          "concurrent duplicate delivery must converge to one record",
          _STD_OBS, "ingestion boundary",
          ("CF-08",), (), ("Q-DUPLICATE-DELIVERY", "Q-CONCURRENT-APPEND")),
    )),
)


ALL_CLAUSES = tuple(clause for contract in CONTRACTS for clause in contract.clauses)


def catalogue_summary() -> dict:
    return {
        "contracts": len(CONTRACTS),
        "clauses": len(ALL_CLAUSES),
        "invariants": len(INVARIANTS),
        "responsibilities": len(RESPONSIBILITIES),
        "separation_constraints": len(SEPARATION_CONSTRAINTS),
        "clauses_per_contract": {c.id: len(c.clauses) for c in CONTRACTS},
        "responsibility_coverage": sorted(
            {r for contract in CONTRACTS for r in contract.responsibilities}),
    }


if __name__ == "__main__":
    import json
    print(json.dumps(catalogue_summary(), indent=2, sort_keys=True))
