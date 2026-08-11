"""PRODUCTION side, v1.1 — corrected against the independent adversarial review.

THROWAWAY Stage 4 experiment apparatus. v1 remains frozen as historical evidence;
this is a new versioned module, not an edit of it.

Each correction below is traceable to a review counterexample that reproduced
against v1 (see `verify_review_claims_v1.py`, 15/15 CONFIRMED):

  C1/R02  source entries carry a real assertion link, traversable both ways
  C2/R03  no interaction mode writes governed state; propose-change proposes only
  C3/R04  threshold kind and unit are validated as a pair before applicability
  C4/R05  credit matches a structured (procedure, revision, date) entry as a unit
  C5/R06  a missing required term blocks execution: no result, no verdict
  C6/R07  a simplifying assumption may not overwrite contradictory inputs
  C7/R08  presence needs the measured property and a declared bearing rule
  C8/R09  a later valid time is not by itself a transition; relations are explicit
  C9/R10  a condition verdict is scoped; whole-assembly release is separate
  C10/R11 (in the runner) both exit codes, both stderr streams, raw bytes

Custody: this module must never import the v1.1 oracle, and the oracle must
never import this module.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime
import re
from typing import Optional


COUNTERS = {
    "source_events_read": 0,
    "transition_relations_consumed": 0,
    "dependency_edges_traversed": 0,
    "formula_terms_executed": 0,
    "evaluator_calls": 0,
    "witnesses_displayed": 0,
    "witnesses_suppressed": 0,
    "dimensional_checks": 0,
    "unit_pair_checks": 0,
    "execution_gates_applied": 0,
    "link_traversals": 0,
}


def reset_counters() -> None:
    for key in COUNTERS:
        COUNTERS[key] = 0


def snapshot_counters() -> dict:
    return dict(sorted(COUNTERS.items()))


# ==========================================================================
# dimensional algebra (M, L, T, C) -- CYCLE independent
# ==========================================================================

DIM_LABELS = ("M", "L", "T", "C")

UNIT_DIMENSIONS = {
    "kg/s": (1, 0, -1, 0), "kg": (1, 0, 0, 0), "m/s": (0, 1, -1, 0),
    "m": (0, 1, 0, 0), "Pa": (1, -1, -2, 0), "m^2": (0, 2, 0, 0),
    "N": (1, 1, -2, 0), "day": (0, 0, 1, 0), "s": (0, 0, 1, 0),
    "cycle": (0, 0, 0, 1), "mm": (0, 1, 0, 0), "1": (0, 0, 0, 0),
}


def dim_of(unit: str) -> tuple:
    if unit not in UNIT_DIMENSIONS:
        raise KeyError("undeclared unit: %s" % unit)
    return UNIT_DIMENSIONS[unit]


def dim_text(dim: tuple) -> str:
    parts = ["%s^%d" % (label, power) for label, power in zip(DIM_LABELS, dim) if power]
    return " ".join(parts) if parts else "dimensionless"


def comparable(unit_left: str, unit_right: str) -> dict:
    COUNTERS["dimensional_checks"] += 1
    left, right = dim_of(unit_left), dim_of(unit_right)
    same = left == right
    return {"comparable": same, "left_dimension": dim_text(left),
            "right_dimension": dim_text(right),
            "reason": "same dimension" if same else "mixed dimensions"}


# ==========================================================================
# C1 / R02 -- source entries with a real, traversable assertion link
# ==========================================================================

@dataclass(frozen=True)
class SourceEntry:
    id: str
    bears_on_assertion_id: str          # the link R02 said was missing
    artifact: str
    sha256: str
    interpretation: str
    interpreting_party: str
    record_time: datetime


@dataclass
class RecordSet:
    """Holds assertions and source entries and traverses the link both ways."""
    assertions: dict = field(default_factory=dict)
    source_entries: dict = field(default_factory=dict)

    def add_assertion(self, assertion_id: str, payload: dict) -> str:
        if assertion_id in self.assertions:
            raise ValueError("duplicate assertion id %s" % assertion_id)
        self.assertions[assertion_id] = payload
        return assertion_id

    def add_source_entry(self, entry: SourceEntry) -> dict:
        if entry.id in self.source_entries:
            raise ValueError("duplicate source entry id %s" % entry.id)
        resolves = entry.bears_on_assertion_id in self.assertions
        self.source_entries[entry.id] = entry
        return {"entry": entry.id, "target": entry.bears_on_assertion_id,
                "link_resolves": resolves,
                "reason": ("target assertion present" if resolves
                           else "dangling link: no such assertion")}

    def entries_for(self, assertion_id: str) -> list:
        COUNTERS["link_traversals"] += 1
        return sorted(entry.id for entry in self.source_entries.values()
                      if entry.bears_on_assertion_id == assertion_id)

    def assertion_for(self, entry_id: str) -> Optional[str]:
        COUNTERS["link_traversals"] += 1
        entry = self.source_entries.get(entry_id)
        if entry is None:
            return None
        return entry.bears_on_assertion_id if entry.bears_on_assertion_id in self.assertions else None

    def custody_report(self, assertion_id: str) -> dict:
        """An assertion with no resolving source entry is unsourced, not silently fine."""
        COUNTERS["evaluator_calls"] += 1
        forward = self.entries_for(assertion_id)
        round_trip = [eid for eid in forward if self.assertion_for(eid) == assertion_id]
        interpretations = sorted(self.source_entries[eid].interpretation for eid in round_trip)
        return {
            "assertion": assertion_id,
            "assertion_present": assertion_id in self.assertions,
            "source_entries": forward,
            "round_trip_entries": round_trip,
            "interpretations": interpretations,
            "custody": "linked" if round_trip else "unsourced",
        }


# ==========================================================================
# C2 / R03 -- no interaction mode writes governed state
# ==========================================================================

W_OPERATIONS = ("select-valid-time", "select-known-at-time", "select-configuration",
                "inspect-transition", "propose-change")


@dataclass(frozen=True)
class RawInteractionEvent:
    id: str
    control: str
    before_value: str
    after_value: str
    mode: str
    workspace: str
    workspace_version: str


@dataclass(frozen=True)
class ChangeProposal:
    id: str
    subject: str
    parameter: str
    from_value: str
    to_value: str
    consequence_class: str
    origin_event: str


def resolve_w(event: RawInteractionEvent, declared_operation: Optional[str]) -> dict:
    """An interaction never writes governed state, in any mode.

    v1 returned writes_state_directly=True for propose-change in a committed
    mode. Governed state changes only through the authority-gated release path.
    """
    COUNTERS["evaluator_calls"] += 1
    known = declared_operation in W_OPERATIONS
    may_propose = known and declared_operation == "propose-change"
    read_only = known and not may_propose
    return {
        "event": event.id,
        "control": event.control,
        "mode": event.mode,
        "declared_operation": declared_operation,
        "operation_declared": declared_operation is not None,
        "operation_known": known,
        "status": "resolved" if known else "undetermined",
        "effect_kind": ("proposal" if may_propose else
                        ("read-only" if read_only else "none")),
        "writes_state_directly": False,
        "may_emit_proposal": may_propose,
        "reason": ("resolves to a declared operation" if known
                   else "control moved without a declared operation"),
    }


def release_gate(proposal: ChangeProposal, impact_assessed: bool,
                 authority_grant: Optional[str]) -> dict:
    COUNTERS["evaluator_calls"] += 1
    granted = authority_grant is not None
    released = impact_assessed and granted
    return {"proposal": proposal.id, "consequence_class": proposal.consequence_class,
            "impact_assessed": impact_assessed, "authority_grant": authority_grant,
            "released": released,
            "reason": ("impact assessed and authority granted" if released
                       else "impact and authority gates not both satisfied")}


# ==========================================================================
# C3 / R04 -- threshold kind and unit validated as a pair
# ==========================================================================

KIND_REQUIRED_UNITS = {
    "calendar-threshold-reached": ("day",),
    "unknown-cycle-113-day-threshold-reached": ("day",),
    "cycle-threshold-reached": ("cycle",),
}


@dataclass(frozen=True)
class ThresholdEvent:
    kind: str
    unit: str
    reached: Optional[bool]


@dataclass(frozen=True)
class MaintenanceState:
    id: str
    cycles_known: bool
    events: tuple


def validate_threshold_event(event: ThresholdEvent) -> dict:
    COUNTERS["unit_pair_checks"] += 1
    allowed = KIND_REQUIRED_UNITS.get(event.kind)
    if allowed is None:
        return {"kind": event.kind, "unit": event.unit, "valid": False,
                "reason": "undeclared threshold kind"}
    ok = event.unit in allowed
    return {"kind": event.kind, "unit": event.unit, "valid": ok,
            "required_units": list(allowed),
            "reason": ("unit matches the threshold kind" if ok
                       else "unit %s is not admissible for kind %s" % (event.unit, event.kind))}


def evaluate_applicability(state: MaintenanceState, branch_requires,
                           unknown_cycle_branch_event: str) -> dict:
    """Unit validation runs BEFORE applicability. A mismatch is invalid, not due."""
    COUNTERS["evaluator_calls"] += 1
    validations = [validate_threshold_event(event) for event in state.events]
    invalid = [item for item in validations if not item["valid"]]
    if invalid:
        return {"state": state.id, "branch": None, "verdict": "invalid",
                "reason": "threshold kind/unit validation failed before applicability",
                "invalid_events": invalid, "event_status": {}, "required_events": []}

    by_kind = {}
    for event in state.events:
        COUNTERS["source_events_read"] += 1
        by_kind[event.kind] = event

    if state.cycles_known:
        branch = "later-of"
        required = tuple(branch_requires)
    else:
        branch = "unknown-cycle-calendar"
        required = (unknown_cycle_branch_event,)

    statuses = {kind: (None if by_kind.get(kind) is None else by_kind[kind].reached)
                for kind in required}

    if any(value is None for value in statuses.values()):
        verdict, reason = "undetermined", "a required threshold event has unknown status"
    elif all(statuses.values()):
        verdict, reason = "due", "every required threshold event has occurred"
    else:
        verdict, reason = "not-yet-due", "at least one required threshold event has not occurred"

    return {"state": state.id, "branch": branch, "required_events": sorted(required),
            "event_status": {key: statuses[key] for key in sorted(statuses)},
            "verdict": verdict, "reason": reason, "invalid_events": []}


# ==========================================================================
# C4 / R05 -- credit matches a structured (procedure, revision, date) entry
# ==========================================================================

BULLETIN = re.compile(
    r"(?P<proc>CFM56-7B S/B 72-\d+)(?:, Revision (?P<rev1>\d+))?, dated (?P<d1>[A-Z][a-z]+ \d{1,2}, \d{4})"
    r"|(?:or Revision (?P<rev2>\d+), dated (?P<d2>[A-Z][a-z]+ \d{1,2}, \d{4}))")


@dataclass(frozen=True)
class CreditClauseEntry:
    procedure_id: str
    revision: Optional[str]
    date: str


def parse_credit_clause(clause_text: str) -> tuple:
    """Structured entries. A trailing 'or Revision N, dated D' attaches to the
    procedure it follows, which is why 72-1033 can never pair with 72-1019's date."""
    flat = re.sub(r"\s+", " ", clause_text)
    entries = []
    current = None
    for match in BULLETIN.finditer(flat):
        if match.group("proc"):
            current = match.group("proc")
            entries.append(CreditClauseEntry(current, match.group("rev1"), match.group("d1")))
        elif current is not None:
            entries.append(CreditClauseEntry(current, match.group("rev2"), match.group("d2")))
    return tuple(entries)


@dataclass(frozen=True)
class PreviousActionRecord:
    id: str
    procedure_id: str
    revision: Optional[str]
    procedure_date: str
    subject: str
    configuration: str
    effectivity: str
    earlier_verdict: str
    supplies_elements: tuple


def evaluate_credit(record: PreviousActionRecord, clause_entries: tuple,
                    expected_subject: str, expected_configuration: str,
                    expected_effectivity: str, successor_required_elements: tuple,
                    other_available_elements: tuple) -> dict:
    """Association is a single structured match, not independent substring presence."""
    COUNTERS["evaluator_calls"] += 1
    matched = [entry for entry in clause_entries
               if entry.procedure_id == record.procedure_id
               and entry.date == record.procedure_date
               and entry.revision == record.revision]
    listed = bool(matched)
    subject_ok = record.subject == expected_subject
    configuration_ok = record.configuration == expected_configuration
    effectivity_ok = record.effectivity == expected_effectivity
    admissible = listed and subject_ok and configuration_ok and effectivity_ok

    admitted = tuple(sorted(record.supplies_elements)) if admissible else ()
    available = set(admitted) | set(other_available_elements)
    missing = sorted(set(successor_required_elements) - available)

    if missing:
        successor_verdict = "undetermined"
        successor_reason = "successor elements not established: %s" % ", ".join(missing)
    else:
        successor_verdict = "satisfied"
        successor_reason = "every successor criterion element is established"

    return {
        "record": record.id,
        "procedure_id": record.procedure_id,
        "procedure_date": record.procedure_date,
        "revision": record.revision,
        "matched_clause_entries": [
            {"procedure_id": e.procedure_id, "revision": e.revision, "date": e.date}
            for e in matched],
        "listed_as_associated_entry": listed,
        "subject_matches": subject_ok,
        "configuration_matches": configuration_ok,
        "effectivity_matches": effectivity_ok,
        "admissible": admissible,
        "elements_admitted": list(admitted),
        "successor_missing_elements": missing,
        "successor_verdict": successor_verdict,
        "successor_reason": successor_reason,
        "earlier_verdict": record.earlier_verdict,
        "successor_verdict_source": "recomputed-from-admitted-elements",
    }


# ==========================================================================
# C7 / R08 -- property-aware presence
# ==========================================================================

@dataclass(frozen=True)
class PresenceObservation:
    id: str
    subject: str
    measured_property: str
    value_kind: str            # "zero" | "nonzero" | "explicit-absence" | "explicit-presence"
    at_time: datetime
    detail: str


@dataclass(frozen=True)
class PresenceBearingRule:
    measured_property: str
    bearing: str               # "zero-implies-absent" | "nonzero-implies-present" |
                               # "both" | "no-bearing"


def resolve_presence(observations, rules, subject, window_start, window_end) -> dict:
    """A measured zero means absence only when a declared rule says that property
    bears on subject presence that way."""
    COUNTERS["evaluator_calls"] += 1
    by_property = {rule.measured_property: rule for rule in rules}
    in_window, ignored = [], []
    for observation in observations:
        COUNTERS["source_events_read"] += 1
        if not (observation.subject == subject
                and window_start <= observation.at_time < window_end):
            continue
        in_window.append(observation)

    present, absent = [], []
    for observation in in_window:
        rule = by_property.get(observation.measured_property)
        if observation.value_kind == "explicit-presence":
            present.append(observation.id)
            continue
        if observation.value_kind == "explicit-absence":
            absent.append(observation.id)
            continue
        if rule is None or rule.bearing == "no-bearing":
            ignored.append({"observation": observation.id,
                            "measured_property": observation.measured_property,
                            "reason": ("no declared bearing rule" if rule is None
                                       else "property declared not to bear on presence")})
            continue
        if observation.value_kind == "zero" and rule.bearing in ("zero-implies-absent", "both"):
            absent.append(observation.id)
        elif observation.value_kind == "nonzero" and rule.bearing in ("nonzero-implies-present", "both"):
            present.append(observation.id)
        else:
            ignored.append({"observation": observation.id,
                            "measured_property": observation.measured_property,
                            "reason": "value kind does not match the declared bearing"})

    if present and absent:
        verdict = "conflict"
    elif present:
        verdict = "present"
    elif absent:
        verdict = "absent"
    else:
        verdict = "unknown"

    return {"subject": subject, "verdict": verdict, "samples_in_window": len(in_window),
            "supporting_present": sorted(present), "supporting_absent": sorted(absent),
            "ignored_observations": ignored}


# ==========================================================================
# C8 / R09 -- explicit current-state relations
# ==========================================================================

LAYERS = ("planned", "authorized", "observed")
RELATION_KINDS = ("transition", "revises", "corrects", "supersedes")


@dataclass(frozen=True)
class LocatedStateClaim:
    id: str
    subject: str
    location: str
    frame: str
    configuration: str
    reported_state: str
    layer: str
    valid_from: datetime
    record_time: datetime
    evidence_id: str
    party: str
    source: str
    authority_basis: Optional[str] = None

    def __post_init__(self):
        if self.layer not in LAYERS:
            raise ValueError("unknown layer: %s" % self.layer)
        for stamp in (self.valid_from, self.record_time):
            if stamp.tzinfo is None or stamp.utcoffset() is None:
                raise ValueError("instants must be offset-aware: %s" % self.id)


@dataclass(frozen=True)
class StateRelation:
    id: str
    from_claim: str
    to_claim: str
    kind: str
    effective_valid_from: Optional[datetime]
    record_time: datetime
    authority_basis: str

    def __post_init__(self):
        if self.kind not in RELATION_KINDS:
            raise ValueError("unknown relation kind: %s" % self.kind)


def project_state(claims, relations, subject, valid_at=None, known_at=None,
                  layer=None) -> dict:
    """A later valid time does not by itself displace an earlier claim. Selection
    must be authorized by an explicit relation, which is named in the answer."""
    COUNTERS["evaluator_calls"] += 1
    missing = [name for name, value in
               (("valid_at", valid_at), ("known_at", known_at), ("layer", layer))
               if value is None]
    if missing:
        return {"status": "undetermined", "reason": "request-qualification",
                "missing_qualifiers": missing, "subject": subject}

    visible_relations = []
    for relation in relations:
        if relation.record_time <= known_at:
            COUNTERS["transition_relations_consumed"] += 1
            visible_relations.append(relation)

    corrected_valid_from = {}
    for relation in visible_relations:
        if relation.kind == "corrects" and relation.effective_valid_from is not None:
            corrected_valid_from[relation.to_claim] = relation.effective_valid_from

    applicable = []
    for claim in claims:
        COUNTERS["source_events_read"] += 1
        if claim.subject != subject or claim.layer != layer:
            continue
        if claim.record_time > known_at:
            continue
        effective = corrected_valid_from.get(claim.id, claim.valid_from)
        if effective <= valid_at:
            applicable.append((effective, claim))

    if not applicable:
        return {"status": "undetermined", "reason": "no-claim-in-scope",
                "subject": subject, "layer": layer}

    # only a displacing relation removes a claim from standing; `corrects` adjusts
    # the corrected claim's valid time and must never displace the claim itself
    ids = {claim.id for _effective, claim in applicable}
    displaced = {}
    for relation in visible_relations:
        if relation.kind == "corrects":
            continue
        if relation.from_claim in ids and relation.to_claim in ids:
            displaced[relation.from_claim] = relation
    standing = [(effective, claim) for effective, claim in applicable
                if claim.id not in displaced]

    positions = sorted({(claim.location, claim.configuration) for _e, claim in standing})
    if len(positions) > 1:
        return {
            "status": "conflict",
            "subject": subject, "layer": layer,
            "members": sorted(claim.id for _e, claim in standing),
            "positions": [list(position) for position in positions],
            "reason": "incompatible applicable witnesses with no relation authorizing "
                      "selection; a later valid time is not a transition",
        }

    effective, chosen = sorted(standing, key=lambda item: item[1].id)[0]
    authorizing = sorted(relation.id for relation in displaced.values())
    return {
        "status": "determined", "subject": subject, "layer": layer,
        "claim": chosen.id, "location": chosen.location, "frame": chosen.frame,
        "configuration": chosen.configuration, "reported_state": chosen.reported_state,
        "effective_valid_from": effective.isoformat(),
        "authorizing_relations": authorizing,
        "displaced_claims": sorted(displaced),
        "selection_basis": ("named relation(s): %s" % ", ".join(
            "%s(%s)" % (r.kind, r.id) for r in sorted(displaced.values(), key=lambda x: x.id))
            if displaced else "sole applicable witness"),
    }


# ==========================================================================
# C9 / R10 -- scoped release verdicts
# ==========================================================================

@dataclass(frozen=True)
class DependencyEdge:
    source: str
    target: str
    kind: str


@dataclass
class DependencyGraph:
    version: str
    edges: tuple
    included_edge_kinds: tuple

    def paths_to(self, start: str, goal: str) -> list:
        found, queue, seen = [], [(start, (start,))], {start}
        while queue:
            node, path = queue.pop(0)
            for edge in self.edges:
                COUNTERS["dependency_edges_traversed"] += 1
                if edge.source != node or edge.kind not in self.included_edge_kinds:
                    continue
                extended = path + (edge.target,)
                if edge.target == goal:
                    found.append(extended)
                    continue
                if edge.target not in seen:
                    seen.add(edge.target)
                    queue.append((edge.target, extended))
        return sorted(found, key=len)


def evaluate_clearance_condition(graph: DependencyGraph, bolt_diameter_mm: float,
                                 washer_bore_mm: float, required_clearance_mm: float) -> dict:
    """Returns a WASHER-CONDITION verdict. It is not a release decision."""
    COUNTERS["evaluator_calls"] += 1
    clearance = round(washer_bore_mm - bolt_diameter_mm, 9)
    satisfied = clearance >= required_clearance_mm
    paths = [p for p in graph.paths_to("bolt diameter", "assembly release gate")
             if "washer fit" in p]
    return {
        "criterion": "washer-fit-clearance",
        "scope": "washer fit only; not a whole-assembly release decision",
        "derived_clearance_mm": clearance,
        "condition": "diametral clearance >= %s mm" % required_clearance_mm,
        "verdict": "satisfied" if satisfied else "violated",
        "explanation_paths": [list(p) for p in paths],
        "graph_version": graph.version,
        "world_complete": False,
    }


def evaluate_assembly_release(criteria_registry: tuple, dispositions: dict,
                              waivers: dict = None) -> dict:
    """Whole-assembly release requires every required criterion to have a
    disposition or an authorized waiver. Anything less is undetermined."""
    COUNTERS["evaluator_calls"] += 1
    waivers = waivers or {}
    evaluated, unevaluated, violated, waived = [], [], [], []
    for criterion in criteria_registry:
        if criterion in waivers and waivers[criterion].get("authorized"):
            waived.append(criterion)
            continue
        verdict = dispositions.get(criterion)
        if verdict is None:
            unevaluated.append(criterion)
        else:
            evaluated.append(criterion)
            if verdict == "violated":
                violated.append(criterion)

    if violated:
        release, reason = "blocked", "at least one required criterion is violated"
    elif unevaluated:
        release, reason = "undetermined", "required criteria have no evaluated disposition"
    else:
        release, reason = "permitted", "every required criterion is satisfied or waived"

    return {
        "release": release, "reason": reason,
        "criteria_required": sorted(criteria_registry),
        "criteria_evaluated": sorted(evaluated),
        "criteria_unevaluated": sorted(unevaluated),
        "criteria_violated": sorted(violated),
        "criteria_waived": sorted(waived),
        "release_blocked": release == "blocked",
    }


# ==========================================================================
# projection accounting (retained from v1; no review defect)
# ==========================================================================

@dataclass(frozen=True)
class Obligation:
    id: str
    violated: bool
    severity: int
    witness_id: str


def project_obligations(obligations, display_budget: int, policy: str,
                        policy_version: str, graph_version: str) -> dict:
    COUNTERS["evaluator_calls"] += 1
    active = sorted([o for o in obligations if o.violated],
                    key=lambda o: (-o.severity, o.id))
    displayed, suppressed = active[:display_budget], active[display_budget:]
    COUNTERS["witnesses_displayed"] += len(displayed)
    COUNTERS["witnesses_suppressed"] += len(suppressed)
    return {"semantic_total": len(active), "displayed": len(displayed),
            "suppressed": len(suppressed),
            "retained_witnesses": sorted(o.witness_id for o in active),
            "selection_policy": policy, "selection_policy_version": policy_version,
            "graph_version": graph_version,
            "reveal_path": "query/obligations?include=suppressed",
            "display_is_complete_account": len(displayed) == len(active)}


# ==========================================================================
# normative force (retained from v1; no review defect)
# ==========================================================================

def evaluate_normative(effect: str, action_status: str, due: Optional[bool],
                       waiver=None) -> dict:
    COUNTERS["evaluator_calls"] += 1
    if effect not in ("require", "forbid", "permit", "waive"):
        raise ValueError("unknown normative effect: %s" % effect)
    if action_status not in ("done", "not-done", "unknown"):
        raise ValueError("unknown action status: %s" % action_status)

    verdict, reason, changes_target = "undetermined", "action status unknown", False
    if effect == "require":
        if action_status == "done":
            verdict, reason = "satisfied", "required action performed"
        elif action_status == "not-done":
            if due is True:
                verdict, reason = "violated", "required action not performed while due"
            elif due is False:
                verdict, reason = "not-yet-due", "outstanding but not due"
            else:
                verdict, reason = "undetermined", "due status unknown"
    elif effect == "forbid":
        if action_status == "done":
            verdict, reason = "violated", "forbidden action performed"
        elif action_status == "not-done":
            verdict, reason = "satisfied", "forbidden action known not performed"
    elif effect == "permit":
        if action_status == "done":
            verdict, reason = "within-allowance", "permitted action taken inside scope"
        elif action_status == "not-done":
            verdict, reason = "allowance-unused", "non-use is not a violation"
        else:
            verdict, reason = "undetermined", "use of the allowance unknown"
    else:
        authorized = bool(waiver and waiver.get("authorized"))
        in_scope = bool(waiver and waiver.get("scope_matches"))
        changes_target = authorized and in_scope
        if changes_target:
            verdict, reason = ("target-obligation-suspended-in-scope",
                               "authorized waiver applicable to the exact scope")
        elif authorized:
            verdict, reason = "no-effect", "waiver authorized but scope does not match"
        else:
            verdict, reason = "no-effect", "waiver not authorized"

    return {"effect": effect, "action_status": action_status, "due": due,
            "verdict": verdict, "reason": reason,
            "changes_target_obligation": changes_target,
            "implies_action_occurred": action_status == "done",
            "erases_original_rule": False}


# ==========================================================================
# C5+C6 / R06+R07 -- capability execution gate
# ==========================================================================

REQUIRED_TERMS = ("exit-momentum", "inlet-momentum", "pressure-area")

REQUIRED_INPUT_DIMENSIONS = {
    "mdot_e": (1, 0, -1, 0), "V_e": (0, 1, -1, 0), "mdot_0": (1, 0, -1, 0),
    "V_0": (0, 1, -1, 0), "p_e": (1, -1, -2, 0), "p_0": (1, -1, -2, 0),
    "A_e": (0, 2, 0, 0),
}

INPUT_ORDER = ("mdot_e", "V_e", "mdot_0", "V_0", "p_e", "p_0", "A_e")


@dataclass(frozen=True)
class FormulaSpecification:
    id: str
    version: str
    source_artifact: str
    source_sha256: str
    terms: tuple
    assumptions: tuple


@dataclass(frozen=True)
class AuthorizedResolution:
    id: str
    selects: str               # "inputs" | "specification"
    by: str
    authority_basis: str
    rationale: str


def _refusal(reason: str, detail: dict) -> dict:
    payload = {"executed": False, "result_N": None, "verdict": None,
               "reason": reason, "output_assertion_emitted": False}
    payload.update(detail)
    return payload


def execute_capability(spec: FormulaSpecification, inputs: dict,
                       resolution: Optional[AuthorizedResolution] = None) -> dict:
    """Gate order: dimensions -> required-term registry -> assumption/evidence
    conflict -> execute. Any gate that fails yields no result and no verdict."""
    COUNTERS["evaluator_calls"] += 1
    COUNTERS["execution_gates_applied"] += 1

    # gate 1 -- input dimensions
    for symbol in INPUT_ORDER:
        if symbol not in inputs:
            return _refusal("missing input symbol", {"symbol": symbol})
        magnitude, unit = inputs[symbol]
        COUNTERS["dimensional_checks"] += 1
        actual = dim_of(unit)
        if actual != REQUIRED_INPUT_DIMENSIONS[symbol]:
            return _refusal("dimensional-input-failure",
                            {"symbol": symbol, "declared_unit": unit,
                             "actual_dimension": dim_text(actual),
                             "required_dimension": dim_text(REQUIRED_INPUT_DIMENSIONS[symbol])})

    # gate 2 -- required-term registry (C5 / R06)
    missing_terms = sorted(set(REQUIRED_TERMS) - set(spec.terms))
    if missing_terms:
        return _refusal("required-term-missing",
                        {"missing_required_terms": missing_terms,
                         "declared_terms": sorted(spec.terms),
                         "registry_version": spec.version,
                         "note": "dimensions would not have detected this"})

    # gate 3 -- assumption vs supplied evidence (C6 / R07)
    value = {symbol: inputs[symbol][0] for symbol in INPUT_ORDER}
    conflicts = []
    if "equal-mass-flow" in spec.assumptions and value["mdot_e"] != value["mdot_0"]:
        conflicts.append({"assumption": "equal-mass-flow",
                          "supplied_mdot_e": value["mdot_e"],
                          "supplied_mdot_0": value["mdot_0"],
                          "reason": "declared assumption contradicts supplied inputs"})
    if conflicts:
        if resolution is None:
            return _refusal("assumption-evidence-conflict",
                            {"conflicts": conflicts,
                             "required": "an authorized resolution selecting inputs or "
                                         "specification before execution"})
        if resolution.selects == "specification":
            value["mdot_e"] = value["mdot_0"]
        elif resolution.selects != "inputs":
            return _refusal("unusable-resolution",
                            {"conflicts": conflicts, "selects": resolution.selects})

    terms = {
        "exit-momentum": value["mdot_e"] * value["V_e"],
        "inlet-momentum": -value["mdot_0"] * value["V_0"],
        "pressure-area": (value["p_e"] - value["p_0"]) * value["A_e"],
    }
    COUNTERS["formula_terms_executed"] += len(terms)
    result = sum(terms.values())

    return {
        "executed": True, "spec": spec.id, "spec_version": spec.version,
        "source_sha256": spec.source_sha256,
        "terms_executed": {key: terms[key] for key in sorted(terms)},
        "term_count": len(terms), "missing_required_terms": [],
        "declared_assumptions": sorted(spec.assumptions),
        "conflicts_resolved_by": resolution.id if (conflicts and resolution) else None,
        "resolution_selects": resolution.selects if (conflicts and resolution) else None,
        "result_N": result, "result_dimension": dim_text((1, 1, -2, 0)),
        "verdict": "executed-over-complete-required-term-set",
        "output_assertion_emitted": True,
        "physical_adequacy": "not-evaluated",
    }


def analytic_jacobian(value: dict) -> dict:
    return {"mdot_e": value["V_e"], "V_e": value["mdot_e"],
            "mdot_0": -value["V_0"], "V_0": -value["mdot_0"],
            "p_e": value["A_e"], "p_0": -value["A_e"],
            "A_e": value["p_e"] - value["p_0"]}


def propagate_uncertainty(value: dict, standard_uncertainty: dict, covariance: dict,
                          u_model: float, keep_covariance: bool = True) -> dict:
    COUNTERS["evaluator_calls"] += 1
    jac = analytic_jacobian(value)
    variance = sum((jac[s] * standard_uncertainty[s]) ** 2 for s in INPUT_ORDER)
    cross_total, used = 0.0, []
    if keep_covariance:
        for (left, right), cov in sorted(covariance.items()):
            contribution = 2.0 * jac[left] * jac[right] * cov
            cross_total += contribution
            used.append({"pair": [left, right], "covariance": cov,
                         "contribution_N2": contribution})
    variance += cross_total + u_model ** 2
    return {"jacobian": {s: jac[s] for s in INPUT_ORDER}, "variance_N2": variance,
            "cross_term_N2": cross_total, "covariance_used": used,
            "covariance_supplied": len(covariance), "u_F_N": variance ** 0.5,
            "expanded_k2_N": 2.0 * variance ** 0.5, "u_model_N": u_model}


def discrepancy_decision(observed: float, observed_u: float, modelled: float,
                         model_u: float, cov_observed_model: float,
                         coverage_k: float, guard: float) -> dict:
    COUNTERS["evaluator_calls"] += 1
    difference = observed - modelled
    u_d = (observed_u ** 2 + model_u ** 2 - 2.0 * cov_observed_model) ** 0.5
    limit = coverage_k * u_d + guard
    established = abs(difference) > limit
    return {"observed_N": observed, "modelled_N": modelled, "difference_N": difference,
            "abs_difference_N": abs(difference), "u_D_N": u_d,
            "decision_limit_N": limit, "discrepancy_established": established,
            "u_F_basis": "declared full-model uncertainty budget",
            "interpretation": ("discrepancy established" if established
                               else "discrepancy not established; this is not proof of equality")}
