"""Stage 4 supplemental implementation v1.2.

This imports unchanged v1.1 behaviors and replaces only the rules falsified by
the frozen second independent audit.  v1 and v1.1 remain unmodified history.
"""

from __future__ import annotations

from dataclasses import dataclass
from datetime import datetime
from typing import Optional

from supp_impl_v1_1 import *


def _nonempty(value) -> bool:
    return isinstance(value, str) and bool(value.strip())


@dataclass(frozen=True)
class AuthorityGrant:
    id: str
    by: str
    qualified_authority_basis: str
    scope_matches: bool
    valid: bool
    effectivity: str
    reason: str


def _authority_grant_valid(grant) -> bool:
    return (
        isinstance(grant, AuthorityGrant)
        and _nonempty(grant.id)
        and _nonempty(grant.by)
        and _nonempty(grant.qualified_authority_basis)
        and grant.scope_matches is True
        and grant.valid is True
        and _nonempty(grant.effectivity)
        and _nonempty(grant.reason)
    )


def release_gate(proposal: ChangeProposal, impact_assessed: bool,
                 authority_grant: Optional[AuthorityGrant]) -> dict:
    """A field's presence is not authority; a complete qualified grant is required."""
    COUNTERS["evaluator_calls"] += 1
    authority_valid = _authority_grant_valid(authority_grant)
    released = impact_assessed is True and authority_valid
    return {
        "proposal": proposal.id,
        "consequence_class": proposal.consequence_class,
        "impact_assessed": impact_assessed is True,
        "authority_grant": authority_grant.id if isinstance(authority_grant, AuthorityGrant) else None,
        "authority_valid": authority_valid,
        "released": released,
        "reason": (
            "impact assessed and qualified scoped authority granted" if released
            else "impact assessment and qualified scoped authority are not both established"
        ),
    }


def evaluate_applicability(state: MaintenanceState, branch_requires,
                           unknown_cycle_branch_event: str) -> dict:
    """Validate kind/unit pairs and reject duplicate event kinds before projection."""
    COUNTERS["evaluator_calls"] += 1
    validations = [validate_threshold_event(event) for event in state.events]
    invalid = [item for item in validations if not item["valid"]]

    counts = {}
    for event in state.events:
        counts[event.kind] = counts.get(event.kind, 0) + 1
    duplicates = sorted(kind for kind, count in counts.items() if count > 1)
    if duplicates:
        invalid.extend({
            "kind": kind,
            "valid": False,
            "reason": "duplicate threshold kind; input order cannot select truth",
            "count": counts[kind],
        } for kind in duplicates)

    if invalid:
        return {
            "state": state.id,
            "branch": None,
            "verdict": "invalid",
            "reason": "threshold validation failed before applicability",
            "invalid_events": invalid,
            "duplicate_kinds": duplicates,
            "event_status": {},
            "required_events": [],
        }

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
    return {
        "state": state.id,
        "branch": branch,
        "required_events": sorted(required),
        "event_status": {key: statuses[key] for key in sorted(statuses)},
        "verdict": verdict,
        "reason": reason,
        "invalid_events": [],
        "duplicate_kinds": [],
    }


def resolve_presence(observations, rules, subject, window_start, window_end) -> dict:
    """Reject duplicate bearing rules; declaration order never selects semantics."""
    COUNTERS["evaluator_calls"] += 1
    grouped = {}
    for rule in rules:
        grouped.setdefault(rule.measured_property, []).append(rule)
    duplicates = sorted(prop for prop, values in grouped.items() if len(values) > 1)
    if duplicates:
        return {
            "subject": subject,
            "verdict": "invalid",
            "reason": "duplicate presence-bearing rules",
            "duplicate_properties": duplicates,
            "samples_in_window": 0,
            "supporting_present": [],
            "supporting_absent": [],
            "ignored_observations": [],
        }

    by_property = {prop: values[0] for prop, values in grouped.items()}
    in_window = []
    for observation in observations:
        COUNTERS["source_events_read"] += 1
        if observation.subject == subject and window_start <= observation.at_time < window_end:
            in_window.append(observation)

    present, absent, ignored = [], [], []
    for observation in in_window:
        rule = by_property.get(observation.measured_property)
        if observation.value_kind == "explicit-presence":
            present.append(observation.id)
        elif observation.value_kind == "explicit-absence":
            absent.append(observation.id)
        elif rule is None or rule.bearing == "no-bearing":
            ignored.append({
                "observation": observation.id,
                "measured_property": observation.measured_property,
                "reason": "no declared bearing" if rule is None else "property has no presence bearing",
            })
        elif observation.value_kind == "zero" and rule.bearing in ("zero-implies-absent", "both"):
            absent.append(observation.id)
        elif observation.value_kind == "nonzero" and rule.bearing in ("nonzero-implies-present", "both"):
            present.append(observation.id)
        else:
            ignored.append({
                "observation": observation.id,
                "measured_property": observation.measured_property,
                "reason": "value kind does not match declared bearing",
            })

    if present and absent:
        verdict = "conflict"
    elif present:
        verdict = "present"
    elif absent:
        verdict = "absent"
    else:
        verdict = "unknown"
    return {
        "subject": subject,
        "verdict": verdict,
        "samples_in_window": len(in_window),
        "supporting_present": sorted(present),
        "supporting_absent": sorted(absent),
        "ignored_observations": ignored,
        "duplicate_properties": [],
    }


def _aware(stamp) -> bool:
    return isinstance(stamp, datetime) and stamp.tzinfo is not None and stamp.utcoffset() is not None


def _find_cycle(edges):
    graph = {}
    for left, right in edges:
        graph.setdefault(left, []).append(right)
    visiting, visited, stack = set(), set(), []

    def visit(node):
        if node in visiting:
            start = stack.index(node)
            return stack[start:] + [node]
        if node in visited:
            return None
        visiting.add(node)
        stack.append(node)
        for target in graph.get(node, []):
            cycle = visit(target)
            if cycle:
                return cycle
        stack.pop()
        visiting.remove(node)
        visited.add(node)
        return None

    for node in sorted(graph):
        cycle = visit(node)
        if cycle:
            return cycle
    return []


def project_state(claims, relations, subject, valid_at=None, known_at=None,
                  layer=None) -> dict:
    """Project only through valid, authorized, acyclic relations."""
    COUNTERS["evaluator_calls"] += 1
    missing = [name for name, value in
               (("valid_at", valid_at), ("known_at", known_at), ("layer", layer))
               if value is None]
    if missing:
        return {"status": "undetermined", "reason": "request-qualification",
                "missing_qualifiers": missing, "subject": subject}

    claim_by_id = {}
    duplicate_claim_ids = []
    for claim in claims:
        if claim.id in claim_by_id:
            duplicate_claim_ids.append(claim.id)
        claim_by_id[claim.id] = claim
    if duplicate_claim_ids:
        return {"status": "invalid", "reason": "duplicate claim ids",
                "duplicate_claim_ids": sorted(set(duplicate_claim_ids)), "subject": subject}

    visible_relations, invalid_relations = [], []
    for relation in relations:
        try:
            visible = relation.record_time <= known_at
        except TypeError:
            visible = False
            invalid_relations.append({"relation": relation.id, "reason": "record time not comparable"})
        if not visible:
            continue
        COUNTERS["transition_relations_consumed"] += 1
        left = claim_by_id.get(relation.from_claim)
        right = claim_by_id.get(relation.to_claim)
        reasons = []
        if not _nonempty(relation.authority_basis):
            reasons.append("missing qualified authority basis")
        if left is None or right is None:
            reasons.append("unknown relation endpoint")
        elif left.subject != right.subject or left.layer != right.layer:
            reasons.append("cross-subject or cross-layer relation")
        if not _aware(relation.record_time):
            reasons.append("record time is not offset-aware")
        if relation.effective_valid_from is not None and not _aware(relation.effective_valid_from):
            reasons.append("effective time is not offset-aware")
        if reasons:
            invalid_relations.append({"relation": relation.id, "reasons": reasons})
        else:
            visible_relations.append(relation)
    if invalid_relations:
        return {"status": "invalid", "reason": "invalid state relation",
                "invalid_relations": invalid_relations, "subject": subject, "layer": layer}

    corrected_valid_from = {}
    for relation in visible_relations:
        if relation.kind == "corrects" and relation.effective_valid_from is not None:
            corrected_valid_from[relation.to_claim] = relation.effective_valid_from

    applicable = []
    for claim in claims:
        COUNTERS["source_events_read"] += 1
        if claim.subject != subject or claim.layer != layer or claim.record_time > known_at:
            continue
        effective = corrected_valid_from.get(claim.id, claim.valid_from)
        if effective <= valid_at:
            applicable.append((effective, claim))
    if not applicable:
        return {"status": "undetermined", "reason": "no-claim-in-scope",
                "subject": subject, "layer": layer}

    ids = {claim.id for _effective, claim in applicable}
    displacing = [relation for relation in visible_relations
                  if relation.kind != "corrects"
                  and relation.from_claim in ids and relation.to_claim in ids]
    cycle = _find_cycle((relation.from_claim, relation.to_claim) for relation in displacing)
    if cycle:
        return {"status": "invalid", "reason": "cyclic state displacement",
                "cycle_members": cycle, "relations": sorted(r.id for r in displacing),
                "subject": subject, "layer": layer}

    displaced = {relation.from_claim: relation for relation in displacing}
    standing = [(effective, claim) for effective, claim in applicable
                if claim.id not in displaced]
    if not standing:
        return {"status": "invalid", "reason": "all applicable claims displaced",
                "subject": subject, "layer": layer}

    positions = sorted({(claim.location, claim.configuration, claim.reported_state)
                        for _effective, claim in standing})
    if len(positions) > 1:
        return {
            "status": "conflict", "subject": subject, "layer": layer,
            "members": sorted(claim.id for _effective, claim in standing),
            "positions": [list(position) for position in positions],
            "reason": "incompatible applicable witnesses without an authorized acyclic selection",
        }

    effective, chosen = sorted(standing, key=lambda item: item[1].id)[0]
    return {
        "status": "determined", "subject": subject, "layer": layer,
        "claim": chosen.id, "location": chosen.location, "frame": chosen.frame,
        "configuration": chosen.configuration, "reported_state": chosen.reported_state,
        "effective_valid_from": effective.isoformat(),
        "authorizing_relations": sorted(relation.id for relation in displacing),
        "displaced_claims": sorted(displaced),
        "selection_basis": ("named qualified relation(s)" if displacing else "sole applicable witness"),
    }


@dataclass(frozen=True)
class AuthorizedResolution:
    id: str
    selects: str
    by: str
    authority_basis: str
    rationale: str
    scope_matches: bool = True
    valid: bool = True


def _resolution_valid(resolution) -> bool:
    return (
        isinstance(resolution, AuthorizedResolution)
        and _nonempty(resolution.id)
        and resolution.selects in ("inputs", "specification")
        and _nonempty(resolution.by)
        and _nonempty(resolution.authority_basis)
        and _nonempty(resolution.rationale)
        and resolution.scope_matches is True
        and resolution.valid is True
    )


def _refusal_v12(reason: str, detail: dict) -> dict:
    result = {"executed": False, "result_N": None, "verdict": None,
              "reason": reason, "output_assertion_emitted": False}
    result.update(detail)
    return result


def execute_capability(spec: FormulaSpecification, inputs: dict,
                       resolution: Optional[AuthorizedResolution] = None) -> dict:
    """Validate units, exact term registry and resolution authority before execution."""
    COUNTERS["evaluator_calls"] += 1
    COUNTERS["execution_gates_applied"] += 1

    for symbol in INPUT_ORDER:
        if symbol not in inputs:
            return _refusal_v12("missing-input-symbol", {"symbol": symbol})
        _magnitude, unit = inputs[symbol]
        COUNTERS["dimensional_checks"] += 1
        try:
            actual = dim_of(unit)
        except KeyError:
            return _refusal_v12("undeclared-unit", {"symbol": symbol, "declared_unit": unit})
        if actual != REQUIRED_INPUT_DIMENSIONS[symbol]:
            return _refusal_v12("dimensional-input-failure", {
                "symbol": symbol, "declared_unit": unit,
                "actual_dimension": dim_text(actual),
                "required_dimension": dim_text(REQUIRED_INPUT_DIMENSIONS[symbol]),
            })

    declared_terms = list(spec.terms)
    missing_terms = sorted(set(REQUIRED_TERMS) - set(declared_terms))
    extra_terms = sorted(set(declared_terms) - set(REQUIRED_TERMS))
    duplicate_terms = sorted({term for term in declared_terms if declared_terms.count(term) > 1})
    if missing_terms:
        return _refusal_v12("required-term-missing", {
            "missing_required_terms": missing_terms,
            "undeclared_extra_terms": extra_terms,
            "duplicate_terms": duplicate_terms,
            "declared_terms": sorted(declared_terms),
        })
    if extra_terms:
        return _refusal_v12("undeclared-term", {
            "missing_required_terms": [],
            "undeclared_extra_terms": extra_terms,
            "duplicate_terms": duplicate_terms,
            "declared_terms": sorted(declared_terms),
        })
    if duplicate_terms:
        return _refusal_v12("duplicate-term", {
            "missing_required_terms": [],
            "undeclared_extra_terms": [],
            "duplicate_terms": duplicate_terms,
            "declared_terms": sorted(declared_terms),
        })

    value = {symbol: inputs[symbol][0] for symbol in INPUT_ORDER}
    conflicts = []
    if "equal-mass-flow" in spec.assumptions and value["mdot_e"] != value["mdot_0"]:
        conflicts.append({
            "assumption": "equal-mass-flow",
            "supplied_mdot_e": value["mdot_e"],
            "supplied_mdot_0": value["mdot_0"],
            "reason": "declared assumption contradicts supplied inputs",
        })
    if conflicts:
        if not _resolution_valid(resolution):
            return _refusal_v12("assumption-evidence-conflict", {
                "conflicts": conflicts,
                "resolution_supplied": resolution is not None,
                "resolution_valid": False,
            })
        if resolution.selects == "specification":
            value["mdot_e"] = value["mdot_0"]

    terms = {
        "exit-momentum": value["mdot_e"] * value["V_e"],
        "inlet-momentum": -value["mdot_0"] * value["V_0"],
        "pressure-area": (value["p_e"] - value["p_0"]) * value["A_e"],
    }
    COUNTERS["formula_terms_executed"] += len(terms)
    result = sum(terms.values())
    return {
        "executed": True,
        "spec": spec.id,
        "spec_version": spec.version,
        "source_sha256": spec.source_sha256,
        "terms_executed": {key: terms[key] for key in sorted(terms)},
        "term_count": len(terms),
        "missing_required_terms": [],
        "undeclared_extra_terms": [],
        "duplicate_terms": [],
        "declared_assumptions": sorted(spec.assumptions),
        "conflicts_resolved_by": resolution.id if conflicts else None,
        "resolution_selects": resolution.selects if conflicts else None,
        "result_N": result,
        "result_dimension": dim_text((1, 1, -2, 0)),
        "verdict": "executed-over-exact-required-term-set",
        "output_assertion_emitted": True,
        "physical_adequacy": "not-evaluated",
    }


@dataclass(frozen=True)
class WaiverRecord:
    id: str
    by: str
    qualified_authority_basis: str
    scope_matches: bool
    valid: bool
    effectivity: str
    reason: str


def _waiver_valid(waiver) -> bool:
    return (
        isinstance(waiver, WaiverRecord)
        and _nonempty(waiver.id)
        and _nonempty(waiver.by)
        and _nonempty(waiver.qualified_authority_basis)
        and waiver.scope_matches is True
        and waiver.valid is True
        and _nonempty(waiver.effectivity)
        and _nonempty(waiver.reason)
    )


def evaluate_assembly_release(criteria_registry: tuple, dispositions: dict,
                              waivers: dict = None) -> dict:
    """Permit only explicit satisfaction or complete qualified waivers."""
    COUNTERS["evaluator_calls"] += 1
    waivers = waivers or {}
    duplicates = sorted({criterion for criterion in criteria_registry
                         if criteria_registry.count(criterion) > 1})
    if duplicates:
        return {
            "release": "undetermined", "reason": "duplicate required criteria",
            "duplicate_criteria": duplicates, "release_blocked": True,
            "criteria_required": sorted(set(criteria_registry)),
            "criteria_evaluated": [], "criteria_unevaluated": [],
            "criteria_undetermined": [], "criteria_violated": [],
            "criteria_invalid": [], "criteria_waived": [], "invalid_waivers": [],
        }

    evaluated, unevaluated, undetermined = [], [], []
    violated, invalid, waived, invalid_waivers = [], [], [], []
    allowed = {"satisfied", "violated", "undetermined"}
    for criterion in criteria_registry:
        waiver = waivers.get(criterion)
        if waiver is not None:
            if _waiver_valid(waiver):
                waived.append(criterion)
                continue
            invalid_waivers.append(criterion)

        disposition = dispositions.get(criterion)
        if disposition is None:
            unevaluated.append(criterion)
        elif disposition not in allowed:
            invalid.append(criterion)
        elif disposition == "undetermined":
            undetermined.append(criterion)
        else:
            evaluated.append(criterion)
            if disposition == "violated":
                violated.append(criterion)

    if violated:
        release, reason = "blocked", "at least one required criterion is violated"
    elif unevaluated or undetermined or invalid or invalid_waivers:
        release, reason = "undetermined", "one or more required release conditions are not established"
    else:
        release, reason = "permitted", "every required criterion is satisfied or validly waived"
    return {
        "release": release,
        "reason": reason,
        "criteria_required": sorted(criteria_registry),
        "criteria_evaluated": sorted(evaluated),
        "criteria_unevaluated": sorted(unevaluated),
        "criteria_undetermined": sorted(undetermined),
        "criteria_violated": sorted(violated),
        "criteria_invalid": sorted(invalid),
        "criteria_waived": sorted(waived),
        "invalid_waivers": sorted(invalid_waivers),
        "release_blocked": release != "permitted",
    }
