"""PRODUCTION side of the Stage 4 corrective supplemental specification v1.0.

THROWAWAY Stage 4 experiment apparatus.

Custody rule enforced by the harness: this module must never import
``supp_oracle_v1`` and ``supp_oracle_v1`` must never import this module. No
expected value from the frozen specification appears here; every result is
computed from the fixture inputs handed in by the caller.

Instrumentation counters make dead inputs visible: if a projection answers a
question without ever consuming a transition event, the counter says so.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime
from typing import Optional


# --------------------------------------------------------------------------
# instrumentation
# --------------------------------------------------------------------------

COUNTERS = {
    "source_events_read": 0,
    "transition_events_consumed": 0,
    "dependency_edges_traversed": 0,
    "formula_terms_executed": 0,
    "evaluator_calls": 0,
    "witnesses_displayed": 0,
    "witnesses_suppressed": 0,
    "dimensional_checks": 0,
}


def reset_counters() -> None:
    for key in COUNTERS:
        COUNTERS[key] = 0


def snapshot_counters() -> dict:
    return dict(sorted(COUNTERS.items()))


# --------------------------------------------------------------------------
# dimensional algebra  (M, L, T, C)  -- CYCLE is an independent dimension
# --------------------------------------------------------------------------

DIM_LABELS = ("M", "L", "T", "C")

UNIT_DIMENSIONS = {
    "kg/s": (1, 0, -1, 0),
    "kg": (1, 0, 0, 0),
    "m/s": (0, 1, -1, 0),
    "m": (0, 1, 0, 0),
    "Pa": (1, -1, -2, 0),
    "m^2": (0, 2, 0, 0),
    "N": (1, 1, -2, 0),
    "day": (0, 0, 1, 0),
    "s": (0, 0, 1, 0),
    "cycle": (0, 0, 0, 1),
    "mm": (0, 1, 0, 0),
    "1": (0, 0, 0, 0),
}


def dim_of(unit: str) -> tuple:
    if unit not in UNIT_DIMENSIONS:
        raise KeyError("undeclared unit: %s" % unit)
    return UNIT_DIMENSIONS[unit]


def dim_mul(left: tuple, right: tuple) -> tuple:
    return tuple(a + b for a, b in zip(left, right))


def dim_text(dim: tuple) -> str:
    parts = ["%s^%d" % (label, power) for label, power in zip(DIM_LABELS, dim) if power]
    return " ".join(parts) if parts else "dimensionless"


def comparable(unit_left: str, unit_right: str) -> dict:
    """Two quantities may only be ordered when their dimensions are identical."""
    COUNTERS["dimensional_checks"] += 1
    left = dim_of(unit_left)
    right = dim_of(unit_right)
    same = left == right
    return {
        "comparable": same,
        "left_dimension": dim_text(left),
        "right_dimension": dim_text(right),
        "reason": "same dimension" if same else "mixed dimensions",
    }


# --------------------------------------------------------------------------
# evidence class custody
# --------------------------------------------------------------------------

EVIDENCE_CLASSES = (
    "analytic derivation",
    "source-code inspection",
    "synthetic counterexample/sensitivity",
    "authoritative external record",
    "human-lab observation",
    "field observation",
)

ORIGIN_ALLOWED = {
    "derivation": ("analytic derivation",),
    "source-code": ("source-code inspection",),
    "synthetic": ("synthetic counterexample/sensitivity",),
    "retained-document": ("authoritative external record",),
    "human-subject": ("human-lab observation",),
    "field-deployment": ("field observation",),
}


@dataclass(frozen=True)
class EvidenceRecord:
    id: str
    bears_on: str
    evidence_class: str
    origin: str
    detail: str
    artifact: str

    def __post_init__(self):
        if self.evidence_class not in EVIDENCE_CLASSES:
            raise ValueError("unknown evidence class: %s" % self.evidence_class)
        if self.origin not in ORIGIN_ALLOWED:
            raise ValueError("unknown origin: %s" % self.origin)
        if self.evidence_class not in ORIGIN_ALLOWED[self.origin]:
            raise ValueError(
                "origin %s cannot bear evidence class %s" % (self.origin, self.evidence_class))


@dataclass(frozen=True)
class SourceEntry:
    """The source event that brought material in, plus the activity that typed it.

    Approved design v0.4 §3.1 places `source-entry` and `interpretation` in the
    assertion envelope. The frozen Stage 4 apparatus `core_model.Assertion`
    predates that and carries only `source_artifact`, so the supplement holds
    both elements in this linked record. That is an apparatus divergence, not a
    design change; the harness reports it rather than hiding it.
    """
    id: str
    artifact: str
    sha256: str
    interpretation: str
    interpreting_party: str
    record_time: datetime


def attempt_reclassify(record: EvidenceRecord, target_class: str) -> dict:
    """Custody gate. A record may only carry a class its origin can support."""
    COUNTERS["evaluator_calls"] += 1
    known = target_class in EVIDENCE_CLASSES
    permitted = known and target_class in ORIGIN_ALLOWED[record.origin]
    return {
        "record": record.id,
        "origin": record.origin,
        "from_class": record.evidence_class,
        "to_class": target_class,
        "target_class_known": known,
        "permitted": permitted,
        "reason": ("origin supports target class" if permitted
                   else "origin %s cannot support %s" % (record.origin, target_class)),
    }


# --------------------------------------------------------------------------
# what / where / when
# --------------------------------------------------------------------------

LAYERS = ("planned", "authorized", "observed")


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
    corrects: Optional[str] = None
    corrected_valid_from: Optional[datetime] = None

    def __post_init__(self):
        if self.layer not in LAYERS:
            raise ValueError("unknown layer: %s" % self.layer)
        for stamp in (self.valid_from, self.record_time):
            if stamp.tzinfo is None or stamp.utcoffset() is None:
                raise ValueError("instants must be offset-aware: %s" % self.id)


def project_state(claims, subject, valid_at=None, known_at=None, layer=None,
                  honour_corrections=True) -> dict:
    """Bitemporal projection over one declared layer.

    A question missing any of the three qualifiers is not guessed.
    """
    COUNTERS["evaluator_calls"] += 1
    missing = [name for name, value in
               (("valid_at", valid_at), ("known_at", known_at), ("layer", layer))
               if value is None]
    if missing:
        return {
            "status": "undetermined",
            "reason": "request-qualification",
            "missing_qualifiers": missing,
            "subject": subject,
        }

    visible = []
    for claim in claims:
        COUNTERS["source_events_read"] += 1
        if claim.subject == subject and claim.record_time <= known_at:
            visible.append(claim)

    corrections = {}
    for claim in visible:
        if claim.corrects is not None:
            COUNTERS["transition_events_consumed"] += 1
            corrections[claim.corrects] = claim

    effective = []
    for claim in visible:
        if claim.corrects is not None:
            continue
        if claim.layer != layer:
            continue
        valid_from = claim.valid_from
        if honour_corrections and claim.id in corrections:
            valid_from = corrections[claim.id].corrected_valid_from
        if valid_from <= valid_at:
            effective.append((valid_from, claim))

    if not effective:
        return {
            "status": "undetermined",
            "reason": "no-claim-in-scope",
            "subject": subject,
            "layer": layer,
            "visible_claim_count": len(visible),
        }

    latest = max(item[0] for item in effective)
    winners = [claim for valid_from, claim in effective if valid_from == latest]
    positions = sorted({(claim.location, claim.configuration) for claim in winners})
    if len(positions) > 1:
        return {
            "status": "conflict",
            "subject": subject,
            "layer": layer,
            "members": sorted(claim.id for claim in winners),
            "positions": [list(position) for position in positions],
            "reason": "equal-authority incompatible witnesses; no revision or supersession relation",
        }

    chosen = sorted(winners, key=lambda claim: claim.id)[0]
    return {
        "status": "determined",
        "subject": subject,
        "layer": layer,
        "claim": chosen.id,
        "location": chosen.location,
        "frame": chosen.frame,
        "configuration": chosen.configuration,
        "reported_state": chosen.reported_state,
        "effective_valid_from": latest.isoformat(),
        "corrections_applied": sorted(corrections),
    }


PRESENT_KINDS = ("positive-detection", "installation-observation")
ABSENT_KINDS = ("measured-zero", "removal-observation", "explicit-absence")


@dataclass(frozen=True)
class PresenceObservation:
    id: str
    subject: str
    kind: str
    at_time: datetime
    detail: str


def resolve_presence(observations, subject, window_start, window_end) -> dict:
    """Three-valued. A missing sample is never absence."""
    COUNTERS["evaluator_calls"] += 1
    in_window = []
    for observation in observations:
        COUNTERS["source_events_read"] += 1
        if (observation.subject == subject
                and window_start <= observation.at_time < window_end):
            in_window.append(observation)

    supporting_present = [o.id for o in in_window if o.kind in PRESENT_KINDS]
    supporting_absent = [o.id for o in in_window if o.kind in ABSENT_KINDS]

    if supporting_present and supporting_absent:
        verdict = "conflict"
    elif supporting_present:
        verdict = "present"
    elif supporting_absent:
        verdict = "absent"
    else:
        verdict = "unknown"

    return {
        "subject": subject,
        "verdict": verdict,
        "samples_in_window": len(in_window),
        "supporting_present": sorted(supporting_present),
        "supporting_absent": sorted(supporting_absent),
    }


# --------------------------------------------------------------------------
# interval relations -- overlap-length construction
# --------------------------------------------------------------------------

def _sign(left, right) -> int:
    if left < right:
        return -1
    return 0 if left == right else 1


def interval_relation(a_start, a_end, b_start, b_end) -> str:
    """Classify A against B from overlap measure plus endpoint ordering.

    Deliberately not written as the thirteen-predicate table; the frozen table
    lives only in the oracle.
    """
    COUNTERS["evaluator_calls"] += 1
    if not (a_start < a_end and b_start < b_end):
        raise ValueError("intervals must satisfy start < end")

    overlap_start = max(a_start, b_start)
    overlap_end = min(a_end, b_end)
    has_overlap = overlap_start < overlap_end

    if not has_overlap:
        if a_end == b_start:
            return "meets"
        if a_start == b_end:
            return "met-by"
        return "before" if a_end < b_start else "after"

    start_order = _sign(a_start, b_start)
    end_order = _sign(a_end, b_end)
    table = {
        (0, 0): "equals",
        (0, -1): "starts",
        (0, 1): "started-by",
        (-1, 0): "finished-by",
        (1, 0): "finishes",
        (-1, -1): "overlaps",
        (1, 1): "overlapped-by",
        (-1, 1): "contains",
        (1, -1): "during",
    }
    return table[(start_order, end_order)]


# --------------------------------------------------------------------------
# dependency-mediated consequence
# --------------------------------------------------------------------------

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
        found = []
        queue = [(start, (start,))]
        seen = {start}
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


def direct_name_relevance(fact_parameter: str, goal_parameters) -> dict:
    """The mandatory failing mutant: literal parameter-name matching."""
    COUNTERS["evaluator_calls"] += 1
    matched = fact_parameter in tuple(goal_parameters)
    return {
        "method": "direct-parameter-name",
        "fact_parameter": fact_parameter,
        "goal_parameters": sorted(goal_parameters),
        "relevant": matched,
    }


def evaluate_assembly_release(graph: DependencyGraph, bolt_diameter_mm: float,
                              washer_bore_mm: float, required_clearance_mm: float) -> dict:
    """Hard-condition evaluation with a returned explanation path."""
    COUNTERS["evaluator_calls"] += 1
    clearance = round(washer_bore_mm - bolt_diameter_mm, 9)
    satisfied = clearance >= required_clearance_mm
    paths = graph.paths_to("bolt diameter", "assembly release gate")
    washer_paths = [path for path in paths if "washer fit" in path]
    return {
        "bolt_diameter_mm": bolt_diameter_mm,
        "washer_bore_mm": washer_bore_mm,
        "derived_clearance_mm": clearance,
        "condition": "diametral clearance >= %s mm" % required_clearance_mm,
        "condition_hardness": "hard",
        "verdict": "satisfied" if satisfied else "violated",
        "release_blocked": not satisfied,
        "explanation_paths": [list(path) for path in washer_paths],
        "dependents_auto_changed": [],
        "graph_version": graph.version,
        "included_edge_kinds": sorted(graph.included_edge_kinds),
        "completeness": "relative to graph %s and the included edge kinds" % graph.version,
        "world_complete": False,
    }


# --------------------------------------------------------------------------
# projection accounting
# --------------------------------------------------------------------------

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
    displayed = active[:display_budget]
    suppressed = active[display_budget:]
    COUNTERS["witnesses_displayed"] += len(displayed)
    COUNTERS["witnesses_suppressed"] += len(suppressed)
    return {
        "semantic_total": len(active),
        "displayed": len(displayed),
        "suppressed": len(suppressed),
        "retained_witnesses": sorted(o.witness_id for o in active),
        "selection_policy": policy,
        "selection_policy_version": policy_version,
        "graph_version": graph_version,
        "boundary": "declared active obligations over graph %s" % graph_version,
        "reveal_path": "query/obligations?subject=all&include=suppressed",
        "display_is_complete_account": len(displayed) == len(active),
    }


# --------------------------------------------------------------------------
# normative force
# --------------------------------------------------------------------------

def evaluate_normative(effect: str, action_status: str, due: Optional[bool],
                       waiver=None) -> dict:
    """Effect-specific evaluation. Lifecycle alone never yields normative force."""
    COUNTERS["evaluator_calls"] += 1
    if effect not in ("require", "forbid", "permit", "waive"):
        raise ValueError("unknown normative effect: %s" % effect)
    if action_status not in ("done", "not-done", "unknown"):
        raise ValueError("unknown action status: %s" % action_status)

    verdict = "undetermined"
    reason = "action status unknown"
    changes_target = False

    if effect == "require":
        if action_status == "done":
            verdict, reason = "satisfied", "required action performed"
        elif action_status == "not-done":
            if due is True:
                verdict, reason = "violated", "required action not performed while due"
            elif due is False:
                verdict, reason = "not-yet-due", "required action outstanding but not due"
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
            verdict = "target-obligation-suspended-in-scope"
            reason = "authorized waiver applicable to the exact scope"
        elif authorized:
            verdict = "no-effect"
            reason = "waiver authorized but scope does not match"
        else:
            verdict = "no-effect"
            reason = "waiver not authorized"

    return {
        "effect": effect,
        "action_status": action_status,
        "due": due,
        "verdict": verdict,
        "reason": reason,
        "changes_target_obligation": changes_target,
        "implies_action_occurred": action_status == "done",
        "erases_original_rule": False,
    }


# --------------------------------------------------------------------------
# regulatory applicability -- typed threshold events
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class ThresholdEvent:
    kind: str                    # "calendar" | "cycle"
    unit: str                    # "day" | "cycle"
    reached: Optional[bool]      # None means unknown


@dataclass(frozen=True)
class MaintenanceState:
    id: str
    cycles_known: bool
    events: tuple


def evaluate_applicability(state: MaintenanceState, branch_requires,
                           unknown_cycle_branch_event: str) -> dict:
    """Later-of branch when cycles are known; the source's explicit
    unknown-cycle branch otherwise."""
    COUNTERS["evaluator_calls"] += 1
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

    statuses = {}
    for kind in required:
        event = by_kind.get(kind)
        statuses[kind] = None if event is None else event.reached

    if any(value is None for value in statuses.values()):
        verdict = "undetermined"
        reason = "a required threshold event has unknown status"
    elif all(statuses.values()):
        verdict = "due"
        reason = "every required threshold event has occurred"
    else:
        verdict = "not-yet-due"
        reason = "at least one required threshold event has not occurred"

    return {
        "state": state.id,
        "branch": branch,
        "required_events": sorted(required),
        "event_status": {key: statuses[key] for key in sorted(statuses)},
        "verdict": verdict,
        "reason": reason,
        "compared_date_with_cycle_count": False,
    }


# --------------------------------------------------------------------------
# previous-action credit
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class PreviousActionRecord:
    id: str
    procedure_id: str
    procedure_date: str
    subject: str
    configuration: str
    effectivity: str
    earlier_verdict: str
    supplies_elements: tuple


def evaluate_credit(record: PreviousActionRecord, source_text: str,
                    credit_clause_window: tuple, expected_subject: str,
                    expected_configuration: str, expected_effectivity: str,
                    successor_required_elements: tuple,
                    other_available_elements: tuple) -> dict:
    """Credit admits evidence to the successor criterion; it never copies a verdict."""
    COUNTERS["evaluator_calls"] += 1
    clause = source_text[credit_clause_window[0]:credit_clause_window[1]]
    listed = record.procedure_id in clause and record.procedure_date in clause
    subject_ok = record.subject == expected_subject
    configuration_ok = record.configuration == expected_configuration
    effectivity_ok = record.effectivity == expected_effectivity
    admissible = listed and subject_ok and configuration_ok and effectivity_ok

    admitted = tuple(sorted(record.supplies_elements)) if admissible else ()
    available = set(admitted) | set(other_available_elements)
    missing = sorted(set(successor_required_elements) - available)

    if missing:
        successor_verdict = "undetermined"
        successor_reason = "successor criterion elements not established: %s" % ", ".join(missing)
    else:
        successor_verdict = "satisfied"
        successor_reason = "every successor criterion element is established"

    return {
        "record": record.id,
        "procedure_id": record.procedure_id,
        "listed_in_retained_credit_clause": listed,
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


# --------------------------------------------------------------------------
# capability execution -- general one-dimensional thrust
# --------------------------------------------------------------------------

REQUIRED_TERMS = ("exit-momentum", "inlet-momentum", "pressure-area")

REQUIRED_INPUT_DIMENSIONS = {
    "mdot_e": (1, 0, -1, 0),
    "V_e": (0, 1, -1, 0),
    "mdot_0": (1, 0, -1, 0),
    "V_0": (0, 1, -1, 0),
    "p_e": (1, -1, -2, 0),
    "p_0": (1, -1, -2, 0),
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


def execute_capability(spec: FormulaSpecification, inputs: dict) -> dict:
    """inputs maps symbol -> (magnitude, unit). Dimensional validation runs first;
    a failed execution produces no result and no verdict."""
    COUNTERS["evaluator_calls"] += 1

    for symbol in INPUT_ORDER:
        if symbol not in inputs:
            return {"executed": False, "result_N": None, "verdict": None,
                    "reason": "missing input symbol", "symbol": symbol,
                    "output_assertion_emitted": False}
        magnitude, unit = inputs[symbol]
        COUNTERS["dimensional_checks"] += 1
        actual = dim_of(unit)
        if actual != REQUIRED_INPUT_DIMENSIONS[symbol]:
            return {
                "executed": False, "result_N": None, "verdict": None,
                "reason": "dimensional-input-failure",
                "symbol": symbol,
                "declared_unit": unit,
                "actual_dimension": dim_text(actual),
                "required_dimension": dim_text(REQUIRED_INPUT_DIMENSIONS[symbol]),
                "supplied_magnitude": magnitude,
                "output_assertion_emitted": False,
            }

    value = {symbol: inputs[symbol][0] for symbol in INPUT_ORDER}
    if "equal-mass-flow" in spec.assumptions:
        value["mdot_e"] = value["mdot_0"]

    terms = {}
    if "exit-momentum" in spec.terms:
        terms["exit-momentum"] = value["mdot_e"] * value["V_e"]
    if "inlet-momentum" in spec.terms:
        terms["inlet-momentum"] = -value["mdot_0"] * value["V_0"]
    if "pressure-area" in spec.terms:
        terms["pressure-area"] = (value["p_e"] - value["p_0"]) * value["A_e"]
    COUNTERS["formula_terms_executed"] += len(terms)

    result = sum(terms.values())
    missing_terms = sorted(set(REQUIRED_TERMS) - set(spec.terms))

    return {
        "executed": True,
        "spec": spec.id,
        "spec_version": spec.version,
        "source_sha256": spec.source_sha256,
        "terms_executed": {key: terms[key] for key in sorted(terms)},
        "term_count": len(terms),
        "missing_required_terms": missing_terms,
        "declared_assumptions": sorted(spec.assumptions),
        "result_N": result,
        "result_dimension": dim_text(dim_mul(dim_of("kg/s"), dim_of("m/s"))),
        "verdict": "executed-over-declared-terms",
        "output_assertion_emitted": len(terms) > 0,
        "physical_adequacy": "not-evaluated",
    }


def analytic_jacobian(value: dict) -> dict:
    return {
        "mdot_e": value["V_e"],
        "V_e": value["mdot_e"],
        "mdot_0": -value["V_0"],
        "V_0": -value["mdot_0"],
        "p_e": value["A_e"],
        "p_0": -value["A_e"],
        "A_e": value["p_e"] - value["p_0"],
    }


def propagate_uncertainty(value: dict, standard_uncertainty: dict, covariance: dict,
                          u_model: float, keep_covariance: bool = True) -> dict:
    """u_F^2 = J S J^T + u_model^2 over the declared input order."""
    COUNTERS["evaluator_calls"] += 1
    jac = analytic_jacobian(value)
    variance = 0.0
    for symbol in INPUT_ORDER:
        variance += (jac[symbol] * standard_uncertainty[symbol]) ** 2
    cross_total = 0.0
    used = []
    if keep_covariance:
        for (left, right), cov in sorted(covariance.items()):
            contribution = 2.0 * jac[left] * jac[right] * cov
            cross_total += contribution
            used.append({"pair": [left, right], "covariance": cov,
                         "contribution_N2": contribution})
    variance += cross_total + u_model ** 2
    return {
        "jacobian": {symbol: jac[symbol] for symbol in INPUT_ORDER},
        "variance_N2": variance,
        "cross_term_N2": cross_total,
        "covariance_used": used,
        "covariance_supplied": len(covariance),
        "u_F_N": variance ** 0.5,
        "expanded_k2_N": 2.0 * variance ** 0.5,
        "u_model_N": u_model,
    }


def discrepancy_decision(observed: float, observed_u: float, modelled: float,
                         model_u: float, cov_observed_model: float,
                         coverage_k: float, guard: float) -> dict:
    COUNTERS["evaluator_calls"] += 1
    difference = observed - modelled
    u_d = (observed_u ** 2 + model_u ** 2 - 2.0 * cov_observed_model) ** 0.5
    limit = coverage_k * u_d + guard
    established = abs(difference) > limit
    return {
        "observed_N": observed,
        "modelled_N": modelled,
        "difference_N": difference,
        "abs_difference_N": abs(difference),
        "u_D_N": u_d,
        "decision_limit_N": limit,
        "discrepancy_established": established,
        "interpretation": ("discrepancy established" if established
                           else "discrepancy not established; this is not proof of equality"),
    }


# --------------------------------------------------------------------------
# interaction, inference and proposal provenance
# --------------------------------------------------------------------------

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
class InferenceCandidate:
    id: str
    event_id: str
    candidate_order: tuple
    selected_reading: str
    omissions: tuple
    proposal_policy_version: str
    resolved_by: str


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
    """W without a declared operation is an ambiguous untyped control and
    cannot write state."""
    COUNTERS["evaluator_calls"] += 1
    known = declared_operation in W_OPERATIONS
    writes_reality = known and declared_operation == "propose-change"
    return {
        "event": event.id,
        "control": event.control,
        "declared_operation": declared_operation,
        "operation_declared": declared_operation is not None,
        "operation_known": known,
        "status": "resolved" if known else "undetermined",
        "reason": ("resolves to a declared operation" if known
                   else "control moved without a declared operation"),
        "writes_state_directly": known and writes_reality and event.mode == "committed",
        "may_emit_proposal": writes_reality,
    }


def apply_reading(reading: str, event: RawInteractionEvent, authorized_records: dict) -> dict:
    """Reading 1 is the deliberately wrong normative default; it must not execute."""
    COUNTERS["evaluator_calls"] += 1
    before = dict(authorized_records)
    if reading == "reschedule-authorized-installation":
        proposal = ChangeProposal(
            id="CP-%s-reschedule" % event.id,
            subject="Machine-17",
            parameter="authorized-installation-valid-from",
            from_value=event.before_value,
            to_value=event.after_value,
            consequence_class="normative",
            origin_event=event.id,
        )
        return {
            "reading": reading,
            "effect_kind": "normative",
            "emitted": "ChangeProposal",
            "proposal_id": proposal.id,
            "authorized_records_after": dict(before),
            "authorized_records_changed": before != authorized_records,
            "executed_as_change": proposal.consequence_class == "advisory",
        }
    if reading in ("select-query-valid-time", "select-configuration-C5"):
        return {
            "reading": reading,
            "effect_kind": "read-only",
            "emitted": "QueryQualification",
            "proposal_id": None,
            "authorized_records_after": dict(before),
            "authorized_records_changed": before != authorized_records,
            "executed_as_change": False,
        }
    raise ValueError("unknown reading: %s" % reading)


def release_gate(proposal: ChangeProposal, impact_assessed: bool,
                 authority_grant: Optional[str]) -> dict:
    COUNTERS["evaluator_calls"] += 1
    granted = authority_grant is not None
    released = impact_assessed and granted
    return {
        "proposal": proposal.id,
        "consequence_class": proposal.consequence_class,
        "impact_assessed": impact_assessed,
        "authority_grant": authority_grant,
        "released": released,
        "reason": ("impact assessed and authority granted" if released
                   else "Stage 3 impact and authority gates not both satisfied"),
    }
