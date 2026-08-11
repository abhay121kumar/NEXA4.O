"""Shared minimal v0.4 record model. THROWAWAY experiment apparatus (Stage 4).

Immutability by construction (frozen dataclasses); standing is a projection
over LifecycleEvents; envelope fields are FIXED — any attempt to add a field
raises TypeError, which is the mechanical entry-domain firewall for E1.
"""

from dataclasses import dataclass, field

KINDS = {"outcome", "requirement", "preference", "assumption",
         "proposal", "decision", "observation", "responsibility", "discrepancy"}
POLARITIES = {"normative", "factual"}
METHODS = {"measurement", "benchmark", "simulation", "calculation",
           "formal-proof", "inspection", "expert-judgment", "documented-statement"}


@dataclass(frozen=True)
class Qty:
    magnitude: float
    unit: str
    uncertainty: float = None
    basis: str = None


@dataclass(frozen=True)
class Assertion:
    id: str
    subject: str
    kind: str
    polarity: str
    content: str
    scope: str
    party: str
    authority_basis: str
    source_artifact: str
    qty: Qty = None
    valid_time: str = "unstated"
    record_time: str = "2026-08-06"
    revises: str = None
    derives_from: tuple = ()
    depends_on: tuple = ()

    def __post_init__(self):
        if self.kind not in KINDS:
            raise ValueError("unknown kind: %s" % self.kind)
        if self.polarity not in POLARITIES:
            raise ValueError("unknown polarity: %s" % self.polarity)


@dataclass(frozen=True)
class Evidence:
    id: str
    bears_on: str
    relation: str            # supports | challenges
    method_class: str
    detail: str
    artifact: str

    def __post_init__(self):
        if self.method_class not in METHODS:
            raise ValueError("unknown method class: %s" % self.method_class)


@dataclass(frozen=True)
class Dispute:
    id: str
    challenges: str
    by: str
    grounds: str
    proposed_alternative: str
    resolution: str


@dataclass(frozen=True)
class LifecycleEvent:
    id: str
    assertion: str
    action: str              # proposed|recorded|accepted|rejected|superseded|withdrawn
    by: str
    authority_basis: str
    effective_time: str
    record_time: str


@dataclass(frozen=True)
class Evaluation:
    id: str
    targets: tuple
    criteria: str            # versioned criteria record id
    verdict: str             # satisfied|violated|infeasible|undetermined
    explanation: str
    evaluator: str
    inputs: str
    replayability: str
    drift_from: str = None


@dataclass
class Store:
    assertions: dict = field(default_factory=dict)
    evidence: list = field(default_factory=list)
    disputes: list = field(default_factory=list)
    events: list = field(default_factory=list)
    evaluations: list = field(default_factory=list)

    def add(self, a):
        if a.id in self.assertions:
            raise ValueError("duplicate id %s — revise, don't overwrite" % a.id)
        self.assertions[a.id] = a
        return a

    def record(self, aid, by="project", basis="custody", eff="", rec="2026-08-06"):
        self.events.append(LifecycleEvent("LE-%s-%d" % (aid, len(self.events)),
                                          aid, "recorded", by, basis, eff, rec))

    def standing(self, aid):
        acts = [e.action for e in self.events if e.assertion == aid]
        return acts[-1] if acts else "absent"

    def evidence_for(self, aid):
        return [e for e in self.evidence if e.bears_on == aid]

    def disputes_for(self, aid):
        return [d for d in self.disputes if d.challenges == aid]
