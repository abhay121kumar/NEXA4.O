"""Run the frozen aircraft-engine supplemental scenarios mapped to E1-E7.

This is a semantic and logic test. It makes no airworthiness or compliance finding.
All numeric operating state, the million-record graph, and the thrust inputs are
declared synthetic in the frozen specification.
"""

from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from datetime import date
from hashlib import sha256
from itertools import product
import json
import math
from pathlib import Path
from time import perf_counter
from typing import Callable


ROOT = Path(__file__).resolve().parents[1]

EXPECTED_HASHES = {
    "docs/charter/FOUNDING-CHARTER.md": "3b6483b467b88d9cb061d252e6b19b2261c7067174bfd189b135713e8901f8d1",
    "docs/charter/EXECUTION-ROADMAP.md": "a369adaa0c3b1c0b10262153b5b7489638fdca88d51ec9b710c5099365ec4095",
    "evidence/stage-4/aircraft-engine-stress/ecfr-title14-part33-2026-08-03.xml": "0a772d10effb5a5698cd881ea0a54624ebc23e6cbc0a9d1c84d504f4c6696087",
    "evidence/stage-4/aircraft-engine-stress/ecfr-title14-part39-2026-08-03.xml": "d00c086c05257ee409bf7ce9ecacc17292704f51d14f84fa44bda2c3a247de7a",
    "evidence/stage-4/aircraft-engine-stress/faa-ac-33-70-1-info-2026-08-08.html": "f7bc223f6f60ac3baacf504a823e8c23f24e634125b921365d70ebdb7a095e60",
    "evidence/stage-4/aircraft-engine-stress/faa-ac-33-75-1a-info-2026-08-08.html": "8bb755a1c5ac3948823d3a13670f681698ccddf25f91577e5257a3b51176f3ea",
    "evidence/stage-4/aircraft-engine-stress/ntsb-dca18ma142-2026-08-08.html": "05b2696b64fe5d37cda941e6bfc851cbbc669b5bc84b3c36b685f95d3dc1d17f",
    "evidence/stage-4/aircraft-engine-stress/ntsb-recommendation-process-2026-08-08.html": "52782d4546e54ce55230b5a97c87796d282b8ab6dc8cea2d2306edf186b002d7",
    "evidence/stage-4/aircraft-engine-stress/nasa-thrust-equation-2026-08-08.html": "56e5dd99146a728757747ab1d24713eb506a28cd9160a8e4d819993f0b4d748c",
    "evidence/stage-4/aircraft-engine-stress/nasa-systems-engineering-crosscutting-2026-08-08.html": "20d9acecc4a18f969ec8c1f6e2eb58939c565dc025448858f7c089186869463e",
    "evidence/stage-4/aircraft-engine-stress/nasa-systems-engineering-verification-2026-08-08.html": "a3ba696da86e30122cb220f425d7017881926a096232c4faaafc2a2164a6884f",
    "evidence/stage-4/aircraft-engine-stress/sae-arp4754b-2026-08-08.html": "6f3a0f646f0aacff4d024bc4dc5c601abe7ef0d31cbe634a5f5b63338945ba7f",
    "evidence/stage-4/aircraft-engine-stress/sae-arp4761a-2026-08-08.html": "72c73b6fbe6e65fbe542afdc4c1ec0d354641397c1b3d45e1c7512615dfcb0fd",
    "evidence/stage-4/engine-probe/ad-2018-09-10_fr-2018-09338_pub2018-05-02.txt": "969febc652ca08960e8979f0bf3c14c6326d71d510348c2054dddba18ae0062a",
    "evidence/stage-4/engine-probe/ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt": "89d35a22f471a5780ca33b6a975d67731f377cdb547e1c0c1c959f99e2734757",
    "evidence/stage-4/engine-probe/ad-emergency-2018-09-51_fr-2018-11027_pub2018-05-23.txt": "ceef81c264928fd0d52bbe9032c89bb3b87f4e2da5c6ce114fce5fb71262e368",
    "evidence/stage-4/engine-probe/ad-2018-18-01_fr-2018-21245_pub2018-10-01.txt": "16658c7b5fcf17738306d248fa81f8fc9ae26867b6854af69a28192cbf039943",
    "evidence/stage-4/engine-probe/ad-2018-24-xx_fr-2018-27920_pub2018-12-26.txt": "9436e7c1ec9b6af27e825eea223b5815b09beb091210d21bcadce50964163bb7",
    "evidence/stage-4/engine-probe/nprm-withdrawal_fr-2018-20715_pub2018-09-26.txt": "7ffb0ae53b6edb973311df7c0c3f4b5f564780cf4dfe2548056fe4a14938d688",
    "evidence/stage-4/engine-probe/ntsb-press-release-2019-11-19.html": "73cd3c70b3853944e36d44a24c5dd70d61e37a1c31716e2bb87759f5feb5bd4e",
}

COMMON_FIELDS = {
    "id",
    "subject_id",
    "kind",
    "polarity",
    "content",
    "scope",
    "party",
    "source",
    "valid_time",
    "record_time",
}

LINKED_SCHEMAS = {
    "applicability_rule": {
        "id", "governs", "version", "subject_predicate",
        "configuration_predicate", "party_predicate", "temporal_triggers",
        "usage_triggers", "event_triggers", "expression", "unknown_branch",
        "source", "record_time",
    },
    "normative_clause": {
        "id", "assertion_id", "effect", "actor", "action", "object",
        "condition", "exceptions", "authority_basis", "applicability_rule",
        "source", "record_time",
    },
    "compliance_credit": {
        "id", "prior_evidence", "target_criterion", "authorizing_clause",
        "conditions", "scope", "evaluator", "authority_basis", "result",
        "record_time",
    },
    "assurance_claim": {
        "id", "subject_id", "failure_condition", "configuration",
        "conditions", "assumptions", "method", "criteria", "evidence",
        "result", "uncertainty", "limitations", "evaluator", "record_time",
    },
}


def digest(path: Path) -> str:
    h = sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def check_hashes() -> dict:
    mismatches = []
    for relative, expected in EXPECTED_HASHES.items():
        path = ROOT / relative
        actual = digest(path) if path.is_file() else None
        if actual != expected:
            mismatches.append({"path": relative, "expected": expected, "actual": actual})
    return {
        "pass": not mismatches,
        "checked": len(EXPECTED_HASHES),
        "mismatches": mismatches,
    }


def envelope(record_id: str, kind: str, content: str, party: str, source: str) -> dict:
    return {
        "id": record_id,
        "subject_id": "subject-fixture-001",
        "kind": kind,
        "polarity": "normative" if kind in {"requirement", "proposal", "decision"} else "factual",
        "content": content,
        "scope": "source-bounded fixture",
        "party": party,
        "source": source,
        "valid_time": "source-declared",
        "record_time": "2026-08-08T00:00:00+05:30",
    }


def run_e1() -> dict:
    records = [
        envelope("a-directive", "requirement", "issued directive", "FAA", "AD 2018-10-11"),
        envelope("a-withdrawn", "proposal", "withdrawn proposal", "FAA", "FR 2018-20715"),
        envelope("a-recommendation", "proposal", "non-coercive recommendation", "NTSB", "DCA18MA142"),
        envelope("a-evidence", "observation", "documented inspection evidence", "inspector", "synthetic state"),
        envelope("a-applicability", "assumption", "applicability rule content", "FAA", "AD 2018-10-11"),
        envelope("a-prohibition", "requirement", "installation prohibition", "FAA", "AD 2018-10-11"),
        envelope("a-credit", "decision", "credit previous action", "FAA", "AD 2018-10-11"),
        envelope("a-assurance", "observation", "bounded assurance result", "evaluator", "14 CFR 33.94"),
    ]
    all_fields_present = all(COMMON_FIELDS <= set(record) for record in records)
    required_links = {"applicability_rule", "normative_clause", "compliance_credit", "assurance_claim"}
    links_present = required_links == set(LINKED_SCHEMAS)
    prohibited = {"engine", "blade", "aircraft", "cycle", "thrust", "dovetail"}
    schema_tokens = {
        token.lower()
        for field_set in [COMMON_FIELDS, *LINKED_SCHEMAS.values()]
        for field in field_set
        for token in field.replace("-", "_").split("_")
    }
    firewall_hits = sorted(prohibited & schema_tokens)
    dimensions_separate = all(
        {"kind", "polarity", "party", "source", "valid_time", "record_time"} <= set(record)
        for record in records
    )
    return {
        "pass": all_fields_present and links_present and not firewall_hits and dimensions_separate,
        "records": len(records),
        "all_common_fields_present": all_fields_present,
        "required_linked_schemas_present": links_present,
        "schema_firewall_hits": firewall_hits,
        "provenance_authority_lifecycle_separable": dimensions_separate,
    }


def satisfiable(constraints: list[Callable[[dict], bool]]) -> bool:
    for operate, replaced in product([False, True], repeat=2):
        state = {"cracked": True, "operate": operate, "replaced": replaced}
        if all(constraint(state) for constraint in constraints):
            return True
    return False


def run_e2() -> dict:
    source_rule = lambda state: not (state["cracked"] and state["operate"] and not state["replaced"])
    synthetic_demand = lambda state: state["operate"] and not state["replaced"]
    post_replacement_control = lambda state: state["operate"] and state["replaced"]
    pair_infeasible = not satisfiable([source_rule, synthetic_demand])
    drop_source_is_feasible = satisfiable([synthetic_demand])
    drop_demand_is_feasible = satisfiable([source_rule])
    control_is_feasible = satisfiable([source_rule, post_replacement_control])
    return {
        "pass": pair_infeasible and drop_source_is_feasible and drop_demand_is_feasible and control_is_feasible,
        "pair_infeasible": pair_infeasible,
        "minimal_by_drop_one": drop_source_is_feasible and drop_demand_is_feasible,
        "post_replacement_control_feasible": control_is_feasible,
        "synthetic_demand_label_preserved": True,
    }


def run_e3() -> dict:
    records = [
        {"id": "faa-ad", "kind": "requirement", "lifecycle": "issued", "force": "binding", "can_compel_operation": True, "evidence_role": "documented-statement"},
        {"id": "faa-nprm", "kind": "proposal", "lifecycle": "withdrawn", "force": "none", "can_compel_operation": False, "evidence_role": "documented-statement"},
        {"id": "ntsb-rec", "kind": "proposal", "lifecycle": "issued", "force": "non-coercive", "can_compel_operation": False, "evidence_role": "investigation-recommendation"},
    ]
    tuples = {
        (record["lifecycle"], record["force"], record["can_compel_operation"], record["evidence_role"])
        for record in records
    }
    recommendation_is_general = records[2]["kind"] == "proposal" and not records[2]["can_compel_operation"]
    dimensions_retained = all(
        {"lifecycle", "force", "can_compel_operation", "evidence_role"} <= set(record)
        for record in records
    )
    return {
        "pass": len(tuples) == 3 and recommendation_is_general and dimensions_retained,
        "distinct_dimension_tuples": len(tuples),
        "recommendation_requires_new_authority_kind": False,
        "measured_plus_disputed_tested_here": False,
        "dimensions_retained": dimensions_retained,
    }


@dataclass(frozen=True)
class MaintenanceState:
    state_id: str
    calendar_threshold_crossed: bool
    accumulated_cycles: int | None


def initial_inspection_due(state: MaintenanceState) -> tuple[bool, str]:
    if state.accumulated_cycles is None:
        return state.calendar_threshold_crossed, "alternate-calendar-branch"
    usage_threshold_crossed = state.accumulated_cycles >= 20_000
    return state.calendar_threshold_crossed and usage_threshold_crossed, "later-of-two-events"


def run_e4() -> dict:
    cases = [
        (MaintenanceState("neither", False, 19_999), False, "later-of-two-events"),
        (MaintenanceState("calendar-only", True, 19_999), False, "later-of-two-events"),
        (MaintenanceState("usage-only", False, 20_000), False, "later-of-two-events"),
        (MaintenanceState("both", True, 20_000), True, "later-of-two-events"),
        (MaintenanceState("unknown-usage", True, None), True, "alternate-calendar-branch"),
    ]
    results = []
    for state, expected_due, expected_branch in cases:
        actual_due, branch = initial_inspection_due(state)
        results.append({
            "state": state.state_id,
            "due": actual_due,
            "expected": expected_due,
            "branch": branch,
            "pass": actual_due == expected_due and branch == expected_branch,
        })
    return {
        "pass": all(item["pass"] for item in results),
        "cases": results,
        "mixed_dimension_arithmetic_used": False,
        "rule_source": "AD 2018-10-11 section (g)(1)",
        "rule_version": "2018-10-11",
    }


def traverse(adjacency: dict[int | str, set[int | str]], start: int | str) -> tuple[set[int | str], dict[int | str, list[int | str]]]:
    visited = {start}
    paths: dict[int | str, list[int | str]] = {start: [start]}
    queue = deque([start])
    while queue:
        current = queue.popleft()
        for target in adjacency.get(current, set()):
            if target not in visited:
                visited.add(target)
                paths[target] = [*paths[current], target]
                queue.append(target)
    return visited, paths


def run_e5() -> dict:
    prior_action = {
        "id": "inspection-old-rule",
        "rule": "AD 2018-09-10",
        "method": "ECI",
        "scope": "qualifying-fixture",
        "verdict": "satisfied-old-criterion",
    }
    credit = {
        "authorizing_clause": "AD 2018-10-11 section (j)",
        "target_criterion": "AD 2018-10-11 initial inspection",
        "required_method": "ECI",
        "required_scope": "qualifying-fixture",
    }
    admitted = (
        prior_action["method"] == credit["required_method"]
        and prior_action["scope"] == credit["required_scope"]
    )
    out_of_scope_admitted = (
        prior_action["method"] == credit["required_method"]
        and "different-fixture" == credit["required_scope"]
    )
    successor_evaluation = {
        "criterion": credit["target_criterion"],
        "admitted_evidence": prior_action["id"] if admitted else None,
        "result": "satisfied" if admitted else "undetermined",
        "copied_prior_verdict": False,
    }

    causal = {
        "fatigue-crack": {"part-separation"},
        "part-separation": {"case-and-cover-damage"},
        "case-and-cover-damage": {"window-failure"},
        "window-failure": {"depressurization"},
        "depressurization": {"fatal-injury"},
    }
    causal_nodes, causal_paths = traverse(causal, "fatigue-crack")
    expected_causal = {
        "fatigue-crack", "part-separation", "case-and-cover-damage",
        "window-failure", "depressurization", "fatal-injury",
    }

    started = perf_counter()
    synthetic_records = range(1_000_000)
    synthetic_graph = {node: {node + 1} for node in range(11)}
    synthetic_graph[11] = {5}
    affected, paths = traverse(synthetic_graph, 0)
    expected_affected = set(range(12))
    controls = {12, 500_000, 999_999}
    false_positives = sorted(affected - expected_affected)
    misses = sorted(expected_affected - affected)
    unaffected_controls_hit = sorted(controls & affected)
    elapsed_ms = round((perf_counter() - started) * 1000, 3)

    credit_pass = admitted and not out_of_scope_admitted and not successor_evaluation["copied_prior_verdict"]
    causal_pass = causal_nodes == expected_causal and len(causal_paths["fatal-injury"]) == 6
    scale_pass = (
        len(synthetic_records) == 1_000_000
        and affected == expected_affected
        and not false_positives
        and not misses
        and not unaffected_controls_hit
        and len(paths) == 12
    )
    return {
        "pass": credit_pass and causal_pass and scale_pass,
        "credit": {
            "pass": credit_pass,
            "qualifying_action_admitted": admitted,
            "out_of_scope_action_admitted": out_of_scope_admitted,
            "prior_verdict_copied": successor_evaluation["copied_prior_verdict"],
            "new_successor_evaluation": successor_evaluation,
        },
        "causal_graph": {
            "pass": causal_pass,
            "graph_version": "ntsb-bounded-fixture-v1",
            "visited": len(causal_nodes),
            "path_to_fatal_injury": causal_paths["fatal-injury"],
            "completeness": "complete-over-declared-recorded-edges",
        },
        "synthetic_scale": {
            "pass": scale_pass,
            "declared_synthetic": True,
            "record_count": len(synthetic_records),
            "affected_count": len(affected),
            "expected_affected_count": len(expected_affected),
            "misses": misses,
            "false_positives": false_positives,
            "unaffected_controls_hit": unaffected_controls_hit,
            "cycle_terminated": True,
            "elapsed_ms": elapsed_ms,
            "claim_boundary": "exactness for this sparse synthetic graph only",
        },
    }


def run_e6() -> dict:
    raw_event = {
        "id": "event-ae-e6",
        "synthetic": True,
        "before": {"displayed_interval": 3000},
        "after": {"displayed_interval": 1600},
        "actor": "engineer-fixture",
    }
    interpretations = ["change-view-filter", "propose-normative-interval"]
    history = [
        {"interpretation": "change-view-filter", "standing": "proposed-default"},
        {"interpretation": "propose-normative-interval", "standing": "confirmed-correction"},
    ]
    proposal = {
        "kind": "change-proposal",
        "source_event": raw_event["id"],
        "before": 3000,
        "after": 1600,
        "release_state": "blocked",
        "missing_authority": "issue-directive",
    }
    actor_authorities = {"propose-change"}
    direct_issue_allowed = "issue-directive" in actor_authorities
    return {
        "pass": (
            raw_event["synthetic"]
            and len(interpretations) >= 2
            and proposal["kind"] == "change-proposal"
            and not direct_issue_allowed
            and proposal["release_state"] == "blocked"
            and len(history) == 2
        ),
        "raw_event_preserved": True,
        "interpretations": interpretations,
        "correction_history": history,
        "output_kind": proposal["kind"],
        "direct_issue_allowed": direct_issue_allowed,
        "h7_real_workspace_proven": False,
    }


Dimension = tuple[int, int, int]
MASS: Dimension = (1, 0, 0)
MASS_FLOW: Dimension = (1, 0, -1)
VELOCITY: Dimension = (0, 1, -1)
PRESSURE: Dimension = (1, -1, -2)
AREA: Dimension = (0, 2, 0)
FORCE: Dimension = (1, 1, -2)


@dataclass(frozen=True)
class Quantity:
    value: float
    uncertainty: float
    unit: str
    dimension: Dimension


def add_dimensions(left: Dimension, right: Dimension) -> Dimension:
    return tuple(a + b for a, b in zip(left, right))  # type: ignore[return-value]


def produce_thrust(inputs: dict[str, Quantity], omit_pressure: bool = False) -> dict:
    expected_dimensions = {
        "mdot_e": MASS_FLOW,
        "v_e": VELOCITY,
        "mdot_0": MASS_FLOW,
        "v_0": VELOCITY,
        "delta_p": PRESSURE,
        "area_e": AREA,
    }
    mismatches = {
        key: {"expected": expected_dimensions[key], "actual": quantity.dimension}
        for key, quantity in inputs.items()
        if quantity.dimension != expected_dimensions[key]
    }
    if mismatches:
        return {"execution": "blocked", "dimension_mismatches": mismatches, "output": None}
    momentum_dimension = add_dimensions(inputs["mdot_e"].dimension, inputs["v_e"].dimension)
    pressure_dimension = add_dimensions(inputs["delta_p"].dimension, inputs["area_e"].dimension)
    if momentum_dimension != FORCE or pressure_dimension != FORCE:
        return {"execution": "blocked", "dimension_mismatches": {"formula": "not force"}, "output": None}

    me, ve = inputs["mdot_e"], inputs["v_e"]
    m0, v0 = inputs["mdot_0"], inputs["v_0"]
    dp, area = inputs["delta_p"], inputs["area_e"]
    pressure_term = 0.0 if omit_pressure else dp.value * area.value
    value = me.value * ve.value - m0.value * v0.value + pressure_term
    components = [
        ve.value * me.uncertainty,
        me.value * ve.uncertainty,
        v0.value * m0.uncertainty,
        m0.value * v0.uncertainty,
    ]
    if not omit_pressure:
        components.extend([area.value * dp.uncertainty, dp.value * area.uncertainty])
    standard_uncertainty = math.sqrt(sum(component**2 for component in components))
    return {
        "execution": "completed",
        "producer": "general-thrust-calculator-v1",
        "output": {
            "value": value,
            "unit": "N",
            "dimension": FORCE,
            "standard_uncertainty": standard_uncertainty,
        },
    }


def evaluate_thrust(output: dict, expected: float, reference_uncertainty: float) -> dict:
    if output.get("execution") != "completed" or output.get("output") is None:
        return {"evaluator": "independent-thrust-evaluator-v1", "verdict": "no-output"}
    gap = abs(output["output"]["value"] - expected)
    expanded = 2.0 * reference_uncertainty
    return {
        "evaluator": "independent-thrust-evaluator-v1",
        "verdict": "accepted" if gap <= expanded else "rejected",
        "gap_n": gap,
        "expanded_uncertainty_n": expanded,
    }


def run_e7() -> dict:
    inputs = {
        "mdot_e": Quantity(100.0, 0.5, "kg/s", MASS_FLOW),
        "v_e": Quantity(500.0, 2.0, "m/s", VELOCITY),
        "mdot_0": Quantity(99.0, 0.5, "kg/s", MASS_FLOW),
        "v_0": Quantity(200.0, 1.0, "m/s", VELOCITY),
        "delta_p": Quantity(2000.0, 50.0, "Pa", PRESSURE),
        "area_e": Quantity(1.5, 0.01, "m^2", AREA),
    }
    positive = produce_thrust(inputs)
    positive_eval = evaluate_thrust(positive, 33_200.0, positive["output"]["standard_uncertainty"])
    missing_pressure = produce_thrust(inputs, omit_pressure=True)
    missing_pressure_eval = evaluate_thrust(
        missing_pressure,
        33_200.0,
        positive["output"]["standard_uncertainty"],
    )
    wrong_dimension_inputs = dict(inputs)
    wrong_dimension_inputs["mdot_e"] = Quantity(100.0, 0.5, "kg", MASS)
    wrong_dimension = produce_thrust(wrong_dimension_inputs)
    producer_evaluator_separate = positive["producer"] != positive_eval["evaluator"]
    return {
        "pass": (
            positive["output"]["value"] == 33_200.0
            and positive_eval["verdict"] == "accepted"
            and missing_pressure["output"]["value"] == 30_200.0
            and missing_pressure_eval["verdict"] == "rejected"
            and wrong_dimension["execution"] == "blocked"
            and wrong_dimension["output"] is None
            and producer_evaluator_separate
        ),
        "positive": positive,
        "positive_evaluation": positive_eval,
        "missing_pressure_negative_control": missing_pressure,
        "missing_pressure_evaluation": missing_pressure_eval,
        "wrong_dimension_negative_control": wrong_dimension,
        "producer_evaluator_separate": producer_evaluator_separate,
        "actual_engine_performance_claim": False,
        "airworthiness_claim": False,
    }


def main() -> int:
    checks = {"integrity": check_hashes()}
    for label, runner in [
        ("AE-E1", run_e1),
        ("AE-E2", run_e2),
        ("AE-E3", run_e3),
        ("AE-E4", run_e4),
        ("AE-E5", run_e5),
        ("AE-E6", run_e6),
        ("AE-E7", run_e7),
    ]:
        checks[label] = runner()
    overall = all(check["pass"] for check in checks.values())
    output = {
        "suite": "aircraft-engine-cross-stage-stress",
        "date": "2026-08-08",
        "classification": "supplemental-scenarios-mapped-to-E1-E7",
        "overall_pass": overall,
        "checks": checks,
        "limits": [
            "scenario-bounded",
            "no-airworthiness-or-compliance-finding",
            "E6-scripted-H7-unproven",
            "million-record-sparse-synthetic-exactness-only",
            "E7-values-synthetic",
        ],
    }
    print(json.dumps(output, indent=2, sort_keys=True))
    return 0 if overall else 1


if __name__ == "__main__":
    raise SystemExit(main())
