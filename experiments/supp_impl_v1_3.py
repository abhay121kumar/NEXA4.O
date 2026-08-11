"""Stage 4 supplemental implementation v1.3.

Imports immutable v1.2 behavior and adds only C18-C23 guards frozen before
implementation.  This is throwaway experimental apparatus, not production code.
"""

from __future__ import annotations

from datetime import datetime
import math
from numbers import Real
import re

import supp_impl_v1_2 as base
from supp_impl_v1_2 import *


CONSEQUENCE_CLASSES = {"low", "medium", "high", "safety-critical"}
PRESENCE_BEARINGS = {"zero-implies-absent", "nonzero-implies-present", "both", "no-bearing"}
PRESENCE_VALUE_KINDS = {"zero", "nonzero", "explicit-absence", "explicit-presence"}
SHA256_PATTERN = re.compile(r"^[0-9A-Fa-f]{64}$")


def _nonempty_v13(value) -> bool:
    return isinstance(value, str) and bool(value.strip())


def _aware_v13(value) -> bool:
    return (isinstance(value, datetime) and value.tzinfo is not None
            and value.utcoffset() is not None)


def _proposal_valid(proposal) -> bool:
    return (
        isinstance(proposal, ChangeProposal)
        and all(_nonempty_v13(getattr(proposal, name)) for name in
                ("id", "subject", "parameter", "from_value", "to_value", "origin_event"))
        and proposal.consequence_class in CONSEQUENCE_CLASSES
    )


def release_gate(proposal, impact_assessed: bool, authority_grant):
    proposal_valid = _proposal_valid(proposal)
    if not proposal_valid:
        return {
            "proposal": getattr(proposal, "id", None),
            "proposal_valid": False,
            "impact_assessed": impact_assessed is True,
            "authority_grant": getattr(authority_grant, "id", None),
            "authority_valid": base._authority_grant_valid(authority_grant),
            "released": False,
            "reason": "change proposal did not pass minimum admission",
        }
    result = base.release_gate(proposal, impact_assessed, authority_grant)
    result["proposal_valid"] = True
    return result


def _release_invalid(reason, criteria=(), **detail):
    result = {
        "release": "undetermined", "reason": reason, "release_blocked": True,
        "criteria_required": sorted(set(c for c in criteria if isinstance(c, str) and c)),
        "criteria_evaluated": [], "criteria_unevaluated": [],
        "criteria_undetermined": [], "criteria_violated": [],
        "criteria_invalid": [], "criteria_waived": [], "invalid_waivers": [],
    }
    result.update(detail)
    return result


def evaluate_assembly_release(criteria_registry: tuple, dispositions: dict,
                              waivers: dict = None) -> dict:
    if not isinstance(criteria_registry, tuple) or not criteria_registry:
        return _release_invalid("required criteria registry is empty or invalid")
    blank = [item for item in criteria_registry if not _nonempty_v13(item)]
    duplicates = sorted({item for item in criteria_registry
                         if isinstance(item, str) and criteria_registry.count(item) > 1})
    if blank or duplicates:
        return _release_invalid(
            "required criteria identifiers are blank or duplicated", criteria_registry,
            blank_criteria_count=len(blank), duplicate_criteria=duplicates)
    if not isinstance(dispositions, dict) or (waivers is not None and not isinstance(waivers, dict)):
        return _release_invalid("dispositions or waivers are not mappings", criteria_registry)
    waiver_map = waivers or {}
    registered = set(criteria_registry)
    extra_dispositions = sorted(set(dispositions) - registered)
    extra_waivers = sorted(set(waiver_map) - registered)
    if extra_dispositions or extra_waivers:
        return _release_invalid(
            "unregistered disposition or waiver key", criteria_registry,
            extraneous_dispositions=extra_dispositions, extraneous_waivers=extra_waivers)
    result = base.evaluate_assembly_release(criteria_registry, dispositions, waiver_map)
    result["extraneous_dispositions"] = []
    result["extraneous_waivers"] = []
    return result


def evaluate_applicability(state: MaintenanceState, branch_requires,
                           unknown_cycle_branch_event: str) -> dict:
    invalid_truth = [
        {"kind": event.kind, "unit": event.unit, "reached": event.reached,
         "reason": "reached must be exactly true, false or null"}
        for event in state.events
        if event.reached is not None and type(event.reached) is not bool
    ]
    if invalid_truth:
        return {
            "state": state.id, "branch": None, "verdict": "invalid",
            "reason": "threshold truth validation failed before applicability",
            "invalid_events": invalid_truth, "duplicate_kinds": [],
            "event_status": {}, "required_events": [],
        }
    return base.evaluate_applicability(state, branch_requires, unknown_cycle_branch_event)


def resolve_presence(observations, rules, subject, window_start, window_end) -> dict:
    invalid = []
    if not _aware_v13(window_start) or not _aware_v13(window_end):
        invalid.append({"reason": "evaluation window is not offset-aware"})
    elif window_end <= window_start:
        invalid.append({"reason": "evaluation window is empty or reversed"})
    for rule in rules:
        if rule.bearing not in PRESENCE_BEARINGS:
            invalid.append({"measured_property": rule.measured_property,
                            "bearing": rule.bearing, "reason": "undeclared presence bearing"})
    for observation in observations:
        if observation.value_kind not in PRESENCE_VALUE_KINDS:
            invalid.append({"observation": observation.id, "value_kind": observation.value_kind,
                            "reason": "undeclared presence value kind"})
        if not _aware_v13(observation.at_time):
            invalid.append({"observation": observation.id,
                            "reason": "observation time is not offset-aware"})
    if invalid:
        return {
            "subject": subject, "verdict": "invalid", "reason": "presence input validation failed",
            "invalid_inputs": invalid, "duplicate_properties": [], "samples_in_window": 0,
            "supporting_present": [], "supporting_absent": [], "ignored_observations": [],
        }
    return base.resolve_presence(observations, rules, subject, window_start, window_end)


def _formula_refusal(reason, detail):
    result = {"executed": False, "result_N": None, "verdict": None,
              "reason": reason, "output_assertion_emitted": False}
    result.update(detail)
    return result


def execute_capability(spec: FormulaSpecification, inputs: dict,
                       resolution=None) -> dict:
    if not isinstance(spec, FormulaSpecification):
        return _formula_refusal("invalid-formula-specification", {"invalid_fields": ["record-type"]})
    invalid_fields = []
    for name in ("id", "version", "source_artifact"):
        if not _nonempty_v13(getattr(spec, name)):
            invalid_fields.append(name)
    if not isinstance(spec.source_sha256, str) or not SHA256_PATTERN.fullmatch(spec.source_sha256):
        invalid_fields.append("source_sha256")
    if invalid_fields:
        return _formula_refusal("invalid-formula-specification",
                                {"invalid_fields": sorted(invalid_fields)})
    if not isinstance(inputs, dict):
        return _formula_refusal("invalid-input-container", {})
    for symbol in INPUT_ORDER:
        item = inputs.get(symbol)
        if not isinstance(item, tuple) or len(item) != 2:
            return _formula_refusal("invalid-input-shape", {"symbol": symbol})
        magnitude = item[0]
        if isinstance(magnitude, bool) or not isinstance(magnitude, Real):
            return _formula_refusal("non-numeric-input", {"symbol": symbol})
        if not math.isfinite(float(magnitude)):
            return _formula_refusal("non-finite-input", {"symbol": symbol})
    return base.execute_capability(spec, inputs, resolution)


def project_state(claims, relations, subject, valid_at=None, known_at=None,
                  layer=None) -> dict:
    invalid_qualifiers = []
    if not _aware_v13(valid_at):
        invalid_qualifiers.append("valid_at")
    if not _aware_v13(known_at):
        invalid_qualifiers.append("known_at")
    if layer not in LAYERS:
        invalid_qualifiers.append("layer")
    if invalid_qualifiers:
        return {"status": "invalid", "reason": "invalid projection qualifiers",
                "invalid_qualifiers": invalid_qualifiers, "subject": subject, "layer": layer}

    ids = [getattr(relation, "id", None) for relation in relations]
    blank = [value for value in ids if not _nonempty_v13(value)]
    duplicates = sorted({value for value in ids if _nonempty_v13(value) and ids.count(value) > 1})
    if blank or duplicates:
        return {"status": "invalid", "reason": "invalid relation identity",
                "blank_relation_id_count": len(blank), "duplicate_relation_ids": duplicates,
                "subject": subject, "layer": layer}
    return base.project_state(claims, relations, subject, valid_at, known_at, layer)
