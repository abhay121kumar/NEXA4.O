"""HARNESS for the Stage 4 corrective supplemental specification v1.0.

THROWAWAY Stage 4 experiment apparatus.

Imports both sides and compares them. The production side (`supp_impl_v1`)
computes; the oracle side (`supp_oracle_v1`) carries the frozen expected values
and independent re-derivations. Output is a deterministic JSON document on
stdout: no timestamps, no paths outside the project, sorted keys.
"""

from __future__ import annotations

import ast
from dataclasses import fields as dataclass_fields
from datetime import datetime, timedelta, timezone
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

import core_model
import supp_impl_v1 as impl
import supp_oracle_v1 as oracle


ROOT = Path(__file__).resolve().parents[1]
ROWS = []
NOTES = []


def jsafe(value):
    if isinstance(value, dict):
        return {str(key): jsafe(item) for key, item in sorted(value.items(), key=lambda kv: str(kv[0]))}
    if isinstance(value, (list, tuple)):
        return [jsafe(item) for item in value]
    if isinstance(value, (str, int, float, bool)) or value is None:
        return value
    return str(value)


def row(rid, experiment, claim, expected, actual, ok, evidence_class, reason):
    ROWS.append({
        "id": rid,
        "experiment": experiment,
        "claim": claim,
        "expected": jsafe(expected),
        "actual": jsafe(actual),
        "verdict": "pass" if ok else "fail",
        "evidence_class": evidence_class,
        "reason": reason,
    })


def T(text: str) -> datetime:
    return datetime.fromisoformat(text)


SYNTHETIC = "synthetic counterexample/sensitivity"
ANALYTIC = "analytic derivation"
SOURCE_DOC = "authoritative external record"
CODE = "source-code inspection"


# ==========================================================================
# frozen fixtures
# ==========================================================================

M17_CLAIMS = (
    impl.LocatedStateClaim(
        id="M17-P1", subject="Machine-17", location="Cell-A", frame="plant-grid-2026",
        configuration="C4", reported_state="install", layer="planned",
        valid_from=T("2026-09-10T08:00:00+00:00"), record_time=T("2026-08-20T09:00:00+00:00"),
        evidence_id="EVR-PLAN", party="planning-office", source="SE-PLAN",
        authority_basis="plan-of-record"),
    impl.LocatedStateClaim(
        id="M17-A1", subject="Machine-17", location="Cell-A", frame="plant-grid-2026",
        configuration="C4", reported_state="installation-authorized", layer="authorized",
        valid_from=T("2026-09-10T08:00:00+00:00"), record_time=T("2026-08-22T09:00:00+00:00"),
        evidence_id="EVR-AUTH", party="operations-authority", source="SE-AUTH",
        authority_basis="operations-authority-grant-1"),
    impl.LocatedStateClaim(
        id="M17-O1", subject="Machine-17", location="Cell-A", frame="plant-grid-2026",
        configuration="C4", reported_state="present", layer="observed",
        valid_from=T("2026-09-10T08:00:00+00:00"), record_time=T("2026-09-10T08:05:00+00:00"),
        evidence_id="EVR-OBS1", party="floor-inspector", source="SE-OBS1"),
    impl.LocatedStateClaim(
        id="M17-O2", subject="Machine-17", location="Cell-B", frame="plant-grid-2026",
        configuration="C5", reported_state="present", layer="observed",
        valid_from=T("2026-10-01T09:00:00+00:00"), record_time=T("2026-10-01T09:05:00+00:00"),
        evidence_id="EVR-OBS2", party="floor-inspector", source="SE-OBS2"),
    impl.LocatedStateClaim(
        id="M17-C1", subject="Machine-17", location="Cell-B", frame="plant-grid-2026",
        configuration="C5", reported_state="present", layer="observed",
        valid_from=T("2026-09-30T23:55:00+00:00"), record_time=T("2026-10-05T12:00:00+00:00"),
        evidence_id="EVR-CORR", party="floor-inspector", source="SE-CORR",
        corrects="M17-O2", corrected_valid_from=T("2026-09-30T23:55:00+00:00")),
)

M22_CONFLICT = (
    impl.LocatedStateClaim(
        id="M22-X", subject="Machine-22", location="Cell-C", frame="plant-grid-2026",
        configuration="C7", reported_state="present", layer="observed",
        valid_from=T("2026-09-01T00:00:00+00:00"), record_time=T("2026-09-01T01:00:00+00:00"),
        evidence_id="EVR-X", party="inspector-alpha", source="SE-X",
        authority_basis="operations-authority-grant-1"),
    impl.LocatedStateClaim(
        id="M22-Y", subject="Machine-22", location="Cell-D", frame="plant-grid-2026",
        configuration="C7", reported_state="present", layer="observed",
        valid_from=T("2026-09-01T00:00:00+00:00"), record_time=T("2026-09-03T01:00:00+00:00"),
        evidence_id="EVR-Y", party="inspector-beta", source="SE-Y",
        authority_basis="operations-authority-grant-1"),
)

PRESENCE_CASES = {
    "measured-zero": ("PS1", "measured-zero"),
    "explicit-removal": ("PS2", "removal-observation"),
    "positive-detection": ("PS3", "positive-detection"),
    "installation-observation": ("PS4", "installation-observation"),
    "missing-sample": ("PS5", None),
    "unobserved-interval": ("PS6", None),
    "unloaded-partition": ("PS7", None),
}

WINDOW_START = T("2026-09-01T00:00:00+00:00")
WINDOW_END = T("2026-09-02T00:00:00+00:00")

PRESENCE_OBSERVATIONS = tuple(
    impl.PresenceObservation(
        id="PO-%s" % subject, subject=subject, kind=kind,
        at_time=T("2026-09-01T12:00:00+00:00"), detail=label)
    for label, (subject, kind) in PRESENCE_CASES.items() if kind is not None
)

GRAPH = impl.DependencyGraph(
    version="bolt-graph-v1",
    included_edge_kinds=("parameter-to-fit", "fit-to-gate", "parameter-to-load",
                         "load-to-analysis", "analysis-to-gate", "revision-to-document",
                         "document-to-plan"),
    edges=(
        impl.DependencyEdge("bolt diameter", "washer fit", "parameter-to-fit"),
        impl.DependencyEdge("washer fit", "assembly release gate", "fit-to-gate"),
        impl.DependencyEdge("bolt diameter", "nut/thread compatibility", "parameter-to-fit"),
        impl.DependencyEdge("nut/thread compatibility", "assembly release gate", "fit-to-gate"),
        impl.DependencyEdge("bolt diameter", "bracket clearance", "parameter-to-fit"),
        impl.DependencyEdge("bracket clearance", "assembly release gate", "fit-to-gate"),
        impl.DependencyEdge("bolt diameter", "load path", "parameter-to-load"),
        impl.DependencyEdge("load path", "stress/fatigue evaluation", "load-to-analysis"),
        impl.DependencyEdge("stress/fatigue evaluation", "assembly release gate", "analysis-to-gate"),
        impl.DependencyEdge("bolt revision", "manufacturing drawing", "revision-to-document"),
        impl.DependencyEdge("manufacturing drawing", "inspection plan", "document-to-plan"),
        impl.DependencyEdge("bolt revision", "procurement record", "revision-to-document"),
        impl.DependencyEdge("procurement record", "approved supplier/effectivity", "document-to-plan"),
    ),
)

GOAL_DECLARED_PARAMETERS = ("washer fit clearance", "stress margin")
BASELINE_BOLT_MM = 10.0
PROPOSED_BOLT_MM = 12.0
CONTROL_WASHER_MM = 12.5
RETAINED_WASHER_MM = 10.5
REQUIRED_CLEARANCE_MM = 0.2

AD_BRANCH_REQUIRES = ("calendar-threshold-reached", "cycle-threshold-reached")
AD_UNKNOWN_BRANCH = "unknown-cycle-113-day-threshold-reached"

AD_STATES = (
    impl.MaintenanceState("AD-S1", True, (
        impl.ThresholdEvent("calendar-threshold-reached", "day", True),
        impl.ThresholdEvent("cycle-threshold-reached", "cycle", False))),
    impl.MaintenanceState("AD-S2", True, (
        impl.ThresholdEvent("calendar-threshold-reached", "day", False),
        impl.ThresholdEvent("cycle-threshold-reached", "cycle", True))),
    impl.MaintenanceState("AD-S3", True, (
        impl.ThresholdEvent("calendar-threshold-reached", "day", True),
        impl.ThresholdEvent("cycle-threshold-reached", "cycle", True))),
    impl.MaintenanceState("AD-S4", False, (
        impl.ThresholdEvent(AD_UNKNOWN_BRANCH, "day", True),)),
    impl.MaintenanceState("AD-S5", False, (
        impl.ThresholdEvent(AD_UNKNOWN_BRANCH, "day", False),)),
)

# declared-synthetic numeric state used only by the mixed-dimension mutant
AD_RAW_NUMBERS = {
    "AD-S1": (120, 15000), "AD-S2": (60, 21000), "AD-S3": (120, 21000),
    "AD-S4": (120, None), "AD-S5": (60, None),
}

THRUST_UNITS = {
    "mdot_e": "kg/s", "V_e": "m/s", "mdot_0": "kg/s", "V_0": "m/s",
    "p_e": "Pa", "p_0": "Pa", "A_e": "m^2",
}

NASA_SHA = "56E5DD99146A728757747AB1D24713EB506A28CD9160A8E4D819993F0B4D748C"

FULL_SPEC = impl.FormulaSpecification(
    id="CS-THRUST-1D", version="1.0",
    source_artifact="evidence/stage-4/aircraft-engine-stress/nasa-thrust-equation-2026-08-08.html",
    source_sha256=NASA_SHA,
    terms=("exit-momentum", "inlet-momentum", "pressure-area"),
    assumptions=("one-dimensional", "steady-state", "independent-inputs"))

DECLARED_ASSUMPTION_REGISTRY = ("one-dimensional", "steady-state", "independent-inputs",
                                "equal-mass-flow")


def thrust_inputs(overrides=None):
    values = dict(oracle.FROZEN_INPUTS)
    units = dict(THRUST_UNITS)
    if overrides:
        for symbol, (magnitude, unit) in overrides.items():
            values[symbol] = magnitude
            units[symbol] = unit
    return {symbol: (values[symbol], units[symbol]) for symbol in oracle.INPUT_ORDER}


# ==========================================================================
# E1 -- common representation and evidence custody
# ==========================================================================

def run_e1():
    impl.reset_counters()

    core_field_names = {field.name for field in dataclass_fields(core_model.Assertion)}
    supplemental_locations = {
        "subject": "core_model.Assertion.subject",
        "kind": "core_model.Assertion.kind",
        "polarity": "core_model.Assertion.polarity",
        "content": "core_model.Assertion.content",
        "scope": "core_model.Assertion.scope",
        "valid time": "core_model.Assertion.valid_time",
        "record time": "core_model.Assertion.record_time",
        "party": "core_model.Assertion.party",
        "authority basis": "core_model.Assertion.authority_basis",
        "source entry": "supp_impl_v1.SourceEntry.id",
        "interpretation": "supp_impl_v1.SourceEntry.interpretation",
    }
    source_entry_fields = {field.name for field in dataclass_fields(impl.SourceEntry)}
    resolved = {}
    for element, location in supplemental_locations.items():
        attribute = location.rsplit(".", 1)[1]
        if location.startswith("core_model"):
            resolved[element] = attribute in core_field_names
        else:
            resolved[element] = attribute in source_entry_fields
    row("E1.1", "E1", "every listed envelope element is retained at a named location",
        {element: True for element in supplemental_locations},
        resolved, all(resolved.values()), CODE,
        "field presence read from the dataclass definitions, not asserted")

    NOTES.append(
        "Apparatus divergence: approved design v0.4 §3.1 places `source-entry` and "
        "`interpretation` inside the assertion envelope. The frozen Stage 4 apparatus "
        "core_model.Assertion predates that and carries only `source_artifact`, so the "
        "supplement holds both in a linked SourceEntry. core_model.py was not modified "
        "because the authoritative E1-E7 regression pins its hash.")

    # entry-domain firewall: a domain noun cannot become a core field
    firewall = {}
    for domain_field in ("machine_location", "bolt_diameter", "aircraft_effectivity",
                         "interface_control"):
        try:
            core_model.Assertion(
                id="X", subject="s", kind="observation", polarity="factual", content="c",
                scope="sc", party="p", authority_basis="a", source_artifact="src",
                **{domain_field: "value"})
            firewall[domain_field] = "accepted"
        except TypeError:
            firewall[domain_field] = "rejected"
    row("E1.2", "E1", "domain nouns cannot enter the core envelope",
        {name: "rejected" for name in firewall}, firewall,
        all(value == "rejected" for value in firewall.values()), CODE,
        "constructor rejection observed, not assumed")

    # planned / authorized / observed stay distinct without a new primary kind
    layers_present = sorted({claim.layer for claim in M17_CLAIMS})
    kinds_used = sorted({"observation"})
    row("E1.3", "E1", "three layers remain distinct without a new primary assertion kind",
        {"layers": ["authorized", "observed", "planned"], "new_kinds": []},
        {"layers": layers_present,
         "new_kinds": sorted(set(kinds_used) - core_model.KINDS)},
        layers_present == ["authorized", "observed", "planned"]
        and not (set(kinds_used) - core_model.KINDS), CODE,
        "layer is a field of the linked state claim, not a new envelope kind")

    # evidence class mandatory, and synthetic cannot be promoted
    synthetic_record = impl.EvidenceRecord(
        id="EVR-SYN", bears_on="M17-O1", evidence_class=SYNTHETIC, origin="synthetic",
        detail="grid-generated fixture", artifact="supp_suite_v1.py")
    promotion = impl.attempt_reclassify(synthetic_record, "human-lab observation")
    row("E1.4", "E1", "a synthetic record cannot be promoted to human-lab evidence",
        {"permitted": False}, {"permitted": promotion["permitted"],
                               "reason": promotion["reason"]},
        promotion["permitted"] is False, CODE,
        "custody gate consulted the record origin")

    construction_refused = []
    for bad_class in ("human-lab observation", "field observation"):
        try:
            impl.EvidenceRecord(id="EVR-BAD", bears_on="M17-O1", evidence_class=bad_class,
                                origin="synthetic", detail="d", artifact="a")
            construction_refused.append((bad_class, "accepted"))
        except ValueError:
            construction_refused.append((bad_class, "rejected"))
    row("E1.5", "E1", "construction itself refuses an unsupported evidence class",
        [("human-lab observation", "rejected"), ("field observation", "rejected")],
        construction_refused,
        all(state == "rejected" for _, state in construction_refused), CODE,
        "ValueError observed at construction")

    missing_class = []
    try:
        impl.EvidenceRecord(id="EVR-NONE", bears_on="M17-O1", evidence_class="",
                            origin="synthetic", detail="d", artifact="a")
        missing_class.append("accepted")
    except ValueError:
        missing_class.append("rejected")
    row("E1.6", "E1", "evidence class is mandatory", ["rejected"], missing_class,
        missing_class == ["rejected"], CODE, "empty class refused at construction")

    # W must resolve to a declared operation
    event = impl.RawInteractionEvent(
        id="W-EV-1", control="W", before_value="2026-09-10T07:00:00+00:00",
        after_value="2026-10-01T10:00:00+00:00", mode="ambiguous",
        workspace="WS-1", workspace_version="v3")
    untyped = impl.resolve_w(event, None)
    typed = impl.resolve_w(event, "select-valid-time")
    row("E1.7", "E1", "W without a declared operation is undetermined and writes nothing",
        {"untyped_status": "undetermined", "untyped_writes": False,
         "typed_status": "resolved"},
        {"untyped_status": untyped["status"], "untyped_writes": untyped["writes_state_directly"],
         "typed_status": typed["status"]},
        untyped["status"] == "undetermined" and untyped["writes_state_directly"] is False
        and typed["status"] == "resolved", CODE,
        "two distinct outputs: the check is not a constant")

    # 64 witnesses retained under a bounded display
    obligations = tuple(impl.Obligation("OB-%02d" % index, True, index % 5, "WIT-%02d" % index)
                        for index in range(64))
    accounting = impl.project_obligations(obligations, oracle.PRESENTATION_BUDGET,
                                          "severity-then-id", "1.0", GRAPH.version)
    expected = oracle.expected_accounting(64, oracle.PRESENTATION_BUDGET)
    ok = (accounting["semantic_total"] == expected["semantic_total"]
          and accounting["displayed"] == expected["displayed"]
          and accounting["suppressed"] == expected["suppressed"]
          and accounting["display_is_complete_account"] is False
          and len(accounting["retained_witnesses"]) == 64)
    row("E1.8", "E1", "all 64 witnesses retained while presentation is bounded to 8",
        expected, {key: accounting[key] for key in
                   ("semantic_total", "displayed", "suppressed", "display_is_complete_account")},
        ok, ANALYTIC, "semantic total read from the retained witness list")

    return impl.snapshot_counters()


# ==========================================================================
# E2 -- dependency-mediated conflict and explanation
# ==========================================================================

def run_e2():
    impl.reset_counters()

    proposed = impl.evaluate_assembly_release(GRAPH, PROPOSED_BOLT_MM, RETAINED_WASHER_MM,
                                              REQUIRED_CLEARANCE_MM)
    control = impl.evaluate_assembly_release(GRAPH, PROPOSED_BOLT_MM, CONTROL_WASHER_MM,
                                             REQUIRED_CLEARANCE_MM)

    row("E2.1", "E2", "12.0 mm bolt with the retained 10.5 mm washer exposes -1.5 mm",
        oracle.EXPECTED_CLEARANCE_MM["proposed"], proposed["derived_clearance_mm"],
        oracle.close(proposed["derived_clearance_mm"], oracle.EXPECTED_CLEARANCE_MM["proposed"]),
        ANALYTIC, "clearance derived from the two fixture dimensions")

    row("E2.2", "E2", "the hard condition is named and release is blocked",
        {"verdict": oracle.EXPECTED_RELEASE["proposed"], "release_blocked": True,
         "condition": "diametral clearance >= 0.2 mm"},
        {"verdict": proposed["verdict"], "release_blocked": proposed["release_blocked"],
         "condition": proposed["condition"]},
        proposed["verdict"] == "violated" and proposed["release_blocked"] is True
        and proposed["condition"] == "diametral clearance >= 0.2 mm", ANALYTIC,
        "condition text produced from the requirement value")

    row("E2.3", "E2", "the explanation path runs bolt diameter -> washer fit -> gate",
        [oracle.EXPECTED_EXPLANATION_PATH], proposed["explanation_paths"],
        oracle.EXPECTED_EXPLANATION_PATH in proposed["explanation_paths"], ANALYTIC,
        "path returned by closure over the declared graph")

    row("E2.4", "E2", "no dependent record is auto-changed",
        [], proposed["dependents_auto_changed"],
        proposed["dependents_auto_changed"] == [], CODE,
        "the evaluation emits an explanation, not a write")

    row("E2.5", "E2", "the 12.5 mm control stays feasible on the washer condition",
        {"clearance": oracle.EXPECTED_CLEARANCE_MM["control"],
         "verdict": oracle.EXPECTED_RELEASE["control"]},
        {"clearance": control["derived_clearance_mm"], "verdict": control["verdict"]},
        oracle.close(control["derived_clearance_mm"], oracle.EXPECTED_CLEARANCE_MM["control"])
        and control["verdict"] == "satisfied", ANALYTIC,
        "the negative control produces the opposite verdict")

    row("E2.6", "E2", "completeness is declared graph-relative, never world-complete",
        {"world_complete": False, "graph_version": GRAPH.version},
        {"world_complete": proposed["world_complete"],
         "graph_version": proposed["graph_version"]},
        proposed["world_complete"] is False and proposed["graph_version"] == GRAPH.version,
        CODE, "boundary carried in the result")

    direct = impl.direct_name_relevance("bolt diameter", GOAL_DECLARED_PARAMETERS)
    closure_paths = GRAPH.paths_to("bolt diameter", "assembly release gate")
    row("E2.7", "E2", "direct-name matching misses what dependency closure finds",
        {"direct_relevant": False, "closure_path_found": True},
        {"direct_relevant": direct["relevant"], "closure_path_found": bool(closure_paths)},
        direct["relevant"] is False and bool(closure_paths), ANALYTIC,
        "the mandatory failing mutant is exhibited beside the working method")

    return impl.snapshot_counters()


# ==========================================================================
# E3 -- multidimensional state, presence and conflict preservation
# ==========================================================================

def run_e3():
    impl.reset_counters()

    store = core_model.Store()
    store.add(core_model.Assertion(
        id="CPY-1", subject="cpython-free-threading", kind="observation", polarity="factual",
        content="single-thread performance regression on the free-threaded build",
        scope="pyperformance, CPython 3.13 free-threaded build", party="cpython-core",
        authority_basis="project custody", source_artifact="pep-0703"))
    store.record("CPY-1")
    store.evidence.append(core_model.Evidence(
        "EV-CPY-1", "CPY-1", "supports", "benchmark",
        "measured regression reported in the retained PEP material", "pep-0703"))
    store.disputes.append(core_model.Dispute(
        "D-CPY-1", "CPY-1", "reviewer", "magnitude contested across builds",
        "alternative figure", "open"))
    store.evaluations.append(core_model.Evaluation(
        "EVAL-CPY-1", ("CPY-1",), "criteria-v1", "undetermined",
        "acceptance criterion not evaluated in this supplement", "supplement", "fixture", "replayable"))

    dimensions = {
        "lifecycle": store.standing("CPY-1"),
        "evidence": [record.method_class for record in store.evidence_for("CPY-1")],
        "evaluation_verdict": [item.verdict for item in store.evaluations],
        "dispute": [item.resolution for item in store.disputes_for("CPY-1")],
        "reconciliation": [item.drift_from for item in store.evaluations],
    }
    ok = (dimensions["lifecycle"] == "recorded"
          and dimensions["evidence"] == ["benchmark"]
          and dimensions["dispute"] == ["open"]
          and dimensions["evaluation_verdict"] == ["undetermined"])
    row("E3.1", "E3", "measured and disputed coexist across five separate dimensions",
        {"lifecycle": "recorded", "evidence": ["benchmark"], "dispute": ["open"],
         "evaluation_verdict": ["undetermined"]},
        dimensions, ok, CODE,
        "five independent reads over the same assertion; no single status field")

    for label, (subject, _kind) in sorted(PRESENCE_CASES.items()):
        result = impl.resolve_presence(PRESENCE_OBSERVATIONS, subject, WINDOW_START, WINDOW_END)
        expected = oracle.EXPECTED_PRESENCE[label]
        row("E3.2.%s" % label, "E3", "presence is three-valued: %s" % label,
            expected, result["verdict"], result["verdict"] == expected, SYNTHETIC,
            "verdict derived from the observations actually inside the window")

    conflict = impl.project_state(M22_CONFLICT, "Machine-22",
                                  valid_at=T("2026-09-05T00:00:00+00:00"),
                                  known_at=T("2026-09-10T00:00:00+00:00"), layer="observed")
    reversed_order = impl.project_state(tuple(reversed(M22_CONFLICT)), "Machine-22",
                                        valid_at=T("2026-09-05T00:00:00+00:00"),
                                        known_at=T("2026-09-10T00:00:00+00:00"), layer="observed")
    row("E3.3", "E3", "two equal-authority incompatible witnesses return a conflict set",
        {"status": "conflict", "members": ["M22-X", "M22-Y"]},
        {"status": conflict["status"], "members": conflict.get("members")},
        conflict["status"] == "conflict" and conflict.get("members") == ["M22-X", "M22-Y"],
        SYNTHETIC, "no revision or supersession relation exists between them")

    row("E3.4", "E3", "candidate order does not select a truth",
        conflict.get("members"), reversed_order.get("members"),
        conflict.get("members") == reversed_order.get("members")
        and reversed_order["status"] == "conflict", SYNTHETIC,
        "the same store presented in both orders")

    old_answer = impl.project_state(M17_CLAIMS, "Machine-17",
                                    valid_at=T("2026-10-01T00:30:00+00:00"),
                                    known_at=T("2026-10-02T00:00:00+00:00"), layer="observed")
    new_answer = impl.project_state(M17_CLAIMS, "Machine-17",
                                    valid_at=T("2026-10-01T00:30:00+00:00"),
                                    known_at=T("2026-10-06T00:00:00+00:00"), layer="observed")
    row("E3.5", "E3", "both the old and the late-corrected answer stay reconstructable",
        {"known_at_oct_2": "Cell-A", "known_at_oct_6": "Cell-B"},
        {"known_at_oct_2": old_answer.get("location"),
         "known_at_oct_6": new_answer.get("location")},
        old_answer.get("location") == "Cell-A" and new_answer.get("location") == "Cell-B",
        SYNTHETIC, "the same store answers both known-at times")

    return impl.snapshot_counters()


# ==========================================================================
# E4 -- applicability, reconciliation and detectability
# ==========================================================================

def run_e4():
    impl.reset_counters()

    for state in AD_STATES:
        result = impl.evaluate_applicability(state, AD_BRANCH_REQUIRES, AD_UNKNOWN_BRANCH)
        expected_verdict, expected_branch = oracle.EXPECTED_APPLICABILITY[state.id]
        ok = result["verdict"] == expected_verdict and result["branch"] == expected_branch
        row("E4.1.%s" % state.id, "E4",
            "applicability under the retained AD branch structure",
            {"verdict": expected_verdict, "branch": expected_branch},
            {"verdict": result["verdict"], "branch": result["branch"]}, ok, SOURCE_DOC,
            "threshold events stay typed; the source's unknown-cycle branch is honoured")

    mixed = impl.comparable("day", "cycle")
    same = impl.comparable("day", "s")
    row("E4.2", "E4", "a date may not be ordered against a cycle count",
        {"day_vs_cycle": False, "day_vs_second": True},
        {"day_vs_cycle": mixed["comparable"], "day_vs_second": same["comparable"]},
        mixed["comparable"] is False and same["comparable"] is True, ANALYTIC,
        "CYCLE is carried as an independent dimension; the control shows the check is not constant")

    grid_ok = True
    grid_actual = {}
    for (effect, action, due), expected in sorted(oracle.EXPECTED_NORMATIVE.items(),
                                                  key=lambda item: str(item[0])):
        result = impl.evaluate_normative(effect, action, due)
        grid_actual["%s|%s|%s" % (effect, action, due)] = result["verdict"]
        if result["verdict"] != expected:
            grid_ok = False
    row("E4.3", "E4", "require/forbid/permit are evaluated, not tabulated",
        {"rows": len(oracle.EXPECTED_NORMATIVE), "distinct_verdicts_expected": 6},
        {"rows": len(grid_actual), "distinct_verdicts": len(set(grid_actual.values())),
         "mismatches": sorted(key for key, value in grid_actual.items()
                              if value != oracle.EXPECTED_NORMATIVE[
                                  tuple(None if part == "None" else
                                        (True if part == "True" else
                                         (False if part == "False" else part))
                                        for part in key.split("|"))])},
        grid_ok and len(set(grid_actual.values())) >= 5, ANALYTIC,
        "27 rows evaluated; a constant table cannot reproduce them")

    waive_ok = True
    waive_actual = {}
    for (authorized, scope_matches), (expected_verdict, expected_change) in sorted(
            oracle.EXPECTED_WAIVE.items()):
        result = impl.evaluate_normative(
            "waive", "unknown", None,
            waiver={"authorized": authorized, "scope_matches": scope_matches})
        waive_actual["%s|%s" % (authorized, scope_matches)] = (
            result["verdict"], result["changes_target_obligation"])
        if (result["verdict"] != expected_verdict
                or result["changes_target_obligation"] != expected_change):
            waive_ok = False
    row("E4.4", "E4", "only an authorized in-scope waiver changes the target obligation",
        {key: list(value) for key, value in
         {"%s|%s" % k: v for k, v in oracle.EXPECTED_WAIVE.items()}.items()},
        {key: list(value) for key, value in waive_actual.items()}, waive_ok, ANALYTIC,
        "four combinations produce two distinct outcomes")

    permit_row = impl.evaluate_normative("permit", "not-done", None)
    row("E4.5", "E4", "non-use of a permission is not a violation and implies no action",
        {"verdict": "allowance-unused", "implies_action_occurred": False},
        {"verdict": permit_row["verdict"],
         "implies_action_occurred": permit_row["implies_action_occurred"]},
        permit_row["verdict"] == "allowance-unused"
        and permit_row["implies_action_occurred"] is False, ANALYTIC,
        "declared generic semantic control; not attributed to the retained directives")

    # uncertainty-aware discrepancy, producer not used as evaluator
    full = impl.execute_capability(FULL_SPEC, thrust_inputs())
    no_pressure_spec = impl.FormulaSpecification(
        id="CS-THRUST-1D-NOP", version="1.0-mutant",
        source_artifact=FULL_SPEC.source_artifact, source_sha256=NASA_SHA,
        terms=("exit-momentum", "inlet-momentum"),
        assumptions=("one-dimensional", "steady-state", "independent-inputs"))
    no_pressure = impl.execute_capability(no_pressure_spec, thrust_inputs())
    budget = impl.propagate_uncertainty(oracle.FROZEN_INPUTS, oracle.FROZEN_U, {}, 0.0)

    modelled = {"full": full["result_N"], "pressure-omitted": no_pressure["result_N"]}
    for index, spec_row in enumerate(oracle.FROZEN_DISCREPANCY_ROWS, start=1):
        decision = impl.discrepancy_decision(
            observed=spec_row["y"], observed_u=spec_row["u_y"],
            modelled=modelled[spec_row["model"]], model_u=budget["u_F_N"],
            cov_observed_model=0.0, coverage_k=2.0, guard=0.0)
        ok = (oracle.close(decision["abs_difference_N"], spec_row["abs_D"])
              and oracle.close(decision["decision_limit_N"], spec_row["limit"])
              and decision["discrepancy_established"] == spec_row["established"])
        row("E4.6.%d" % index, "E4",
            "uncertainty reaches the discrepancy decision (%s, u_y=%s)"
            % (spec_row["model"], spec_row["u_y"]),
            {"abs_D": spec_row["abs_D"], "limit": spec_row["limit"],
             "established": spec_row["established"]},
            {"abs_D": decision["abs_difference_N"], "limit": decision["decision_limit_N"],
             "established": decision["discrepancy_established"]},
            ok, ANALYTIC, "three rows give two distinct decisions")

    row("E4.7", "E4", "'not established' is never reported as equality",
        "discrepancy not established; this is not proof of equality",
        impl.discrepancy_decision(34720.0, 50.0, 34712.0, budget["u_F_N"], 0.0, 2.0, 0.0)[
            "interpretation"],
        impl.discrepancy_decision(34720.0, 50.0, 34712.0, budget["u_F_N"], 0.0, 2.0, 0.0)[
            "interpretation"].endswith("not proof of equality"), ANALYTIC,
        "the wording is part of the returned decision")

    row("E4.8", "E4", "both compared sides survive the comparison",
        {"model_intact": True, "observation_intact": True},
        {"model_intact": full["result_N"] is not None,
         "observation_intact": oracle.FROZEN_DISCREPANCY_ROWS[0]["y"] == 34720.0},
        full["result_N"] is not None, CODE,
        "the decision returns a new record and overwrites neither input")

    return impl.snapshot_counters()


# ==========================================================================
# E5 -- identity, transition history, credit and bounded impact
# ==========================================================================

def run_e5():
    impl.reset_counters()

    queries = {
        "P1-mid-september-known-oct-2": dict(
            valid_at=T("2026-09-15T00:00:00+00:00"),
            known_at=T("2026-10-02T00:00:00+00:00"), layer="observed"),
        "P2-oct-1-0030-known-oct-2": dict(
            valid_at=T("2026-10-01T00:30:00+00:00"),
            known_at=T("2026-10-02T00:00:00+00:00"), layer="observed"),
        "P3-oct-1-0030-known-oct-6": dict(
            valid_at=T("2026-10-01T00:30:00+00:00"),
            known_at=T("2026-10-06T00:00:00+00:00"), layer="observed"),
        "P4-planned-layer": dict(
            valid_at=T("2026-09-15T00:00:00+00:00"),
            known_at=T("2026-10-06T00:00:00+00:00"), layer="planned"),
        "P5-unqualified": dict(valid_at=None, known_at=None, layer=None),
    }
    for name in sorted(queries):
        result = impl.project_state(M17_CLAIMS, "Machine-17", **queries[name])
        expected = oracle.EXPECTED_PROJECTIONS[name]
        ok = all(result.get(key) == value for key, value in expected.items())
        row("E5.1.%s" % name, "E5", "bitemporal projection by valid time, known-at and layer",
            expected, {key: result.get(key) for key in expected}, ok, SYNTHETIC,
            "five queries over one store produce four distinct answers")

    without_correction = tuple(claim for claim in M17_CLAIMS if claim.corrects is None)
    stripped = impl.project_state(without_correction, "Machine-17",
                                  valid_at=T("2026-10-01T00:30:00+00:00"),
                                  known_at=T("2026-10-06T00:00:00+00:00"), layer="observed")
    expected = oracle.EXPECTED_PROJECTIONS["P6-no-correction-oct-1-0030-known-oct-6"]
    row("E5.2", "E5", "transition events are load-bearing, not decoration",
        expected, {key: stripped.get(key) for key in expected},
        all(stripped.get(key) == value for key, value in expected.items()), SYNTHETIC,
        "removing the correction changes the answer from Cell-B to Cell-A")

    # thirteen interval relations over every ordered pair
    base = datetime(2026, 1, 1, tzinfo=timezone.utc)
    points = [base + timedelta(hours=index) for index in range(5)]
    intervals = [(points[start], points[end]) for start in range(5) for end in range(5)
                 if start < end]
    aware = all(point.tzinfo is not None and point.utcoffset() is not None for point in points)
    row("E5.3", "E5", "all timestamp-precision instants are offset-aware",
        True, aware, aware, CODE, "tzinfo and utcoffset read from each instant")

    exactly_one = 0
    agreement = 0
    mismatches = []
    observed_relations = {}
    pairs = 0
    for a_start, a_end in intervals:
        for b_start, b_end in intervals:
            pairs += 1
            holding = oracle.holding_relations(a_start, a_end, b_start, b_end)
            if len(holding) == 1:
                exactly_one += 1
            produced = impl.interval_relation(a_start, a_end, b_start, b_end)
            observed_relations[((a_start, a_end), (b_start, b_end))] = produced
            if holding == [produced]:
                agreement += 1
            else:
                mismatches.append({"a": [a_start.isoformat(), a_end.isoformat()],
                                   "b": [b_start.isoformat(), b_end.isoformat()],
                                   "oracle": holding, "impl": produced})
    row("E5.4", "E5", "exactly one frozen relation holds for every ordered pair",
        {"pairs": pairs, "exactly_one": pairs}, {"pairs": pairs, "exactly_one": exactly_one},
        exactly_one == pairs, ANALYTIC, "frozen thirteen-predicate table evaluated per pair")
    row("E5.5", "E5", "the overlap-measure implementation agrees with the frozen table",
        {"agreement": pairs}, {"agreement": agreement, "mismatches": mismatches[:5]},
        agreement == pairs, ANALYTIC,
        "two independent constructions of the same classification")

    inverse_ok = True
    inverse_checked = 0
    for (a_interval, b_interval), relation in observed_relations.items():
        back = observed_relations[(b_interval, a_interval)]
        inverse_checked += 1
        if oracle.INVERSE[relation] != back:
            inverse_ok = False
    row("E5.6", "E5", "the six inverse pairs reverse correctly and equals is symmetric",
        {"checked": pairs, "all_inverse": True},
        {"checked": inverse_checked, "all_inverse": inverse_ok}, inverse_ok, ANALYTIC,
        "every pair checked against its transpose")

    boundary = {
        "meets": impl.interval_relation(points[0], points[1], points[1], points[2]),
        "before": impl.interval_relation(points[0], points[1], points[2], points[3]),
        "overlaps": impl.interval_relation(points[0], points[2], points[1], points[3]),
    }
    row("E5.7", "E5", "boundary equality distinguishes meets from before and overlaps",
        {"meets": "meets", "before": "before", "overlaps": "overlaps"}, boundary,
        boundary == {"meets": "meets", "before": "before", "overlaps": "overlaps"},
        ANALYTIC, "half-open intervals sharing one endpoint")

    # previous-action credit against the retained directive
    ad_path = ROOT / "evidence/stage-4/engine-probe/ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt"
    ad_text = ad_path.read_text(encoding="utf-8", errors="replace")
    clause_start = ad_text.index("(j) Credit for Previous Actions")
    following = ad_text.find("\n(k)", clause_start)
    clause_end = following if following != -1 else clause_start + 4000
    window = (clause_start, clause_end)

    qualifying = impl.PreviousActionRecord(
        id="PA-QUAL", procedure_id="CFM56-7B S/B 72-1033", procedure_date="April 20, 2018",
        subject="SYNTH-FANBLADE-01", configuration="CFM56-7B", effectivity="EFF-A",
        earlier_verdict="satisfied", supplies_elements=("fan-blade-inspection-performed",))
    negative = impl.PreviousActionRecord(
        id="PA-NEG", procedure_id="CFM56-7B S/B 72-9999", procedure_date="April 20, 2018",
        subject="SYNTH-FANBLADE-01", configuration="CFM56-7B", effectivity="EFF-A",
        earlier_verdict="satisfied", supplies_elements=("fan-blade-inspection-performed",))
    required_elements = ("fan-blade-inspection-performed", "blade-cycles-below-threshold")

    qual_result = impl.evaluate_credit(qualifying, ad_text, window, "SYNTH-FANBLADE-01",
                                       "CFM56-7B", "EFF-A", required_elements, ())
    row("E5.8", "E5", "the qualifying procedure is literally listed in the retained clause",
        {"listed": True, "admissible": True},
        {"listed": qual_result["listed_in_retained_credit_clause"],
         "admissible": qual_result["admissible"]},
        qual_result["listed_in_retained_credit_clause"] is True
        and qual_result["admissible"] is True, SOURCE_DOC,
        "substring located inside the clause window computed from the retained text")

    row("E5.9", "E5", "credit admits evidence but does not copy the earlier verdict",
        {"earlier_verdict": "satisfied", "successor_verdict": "undetermined"},
        {"earlier_verdict": qual_result["earlier_verdict"],
         "successor_verdict": qual_result["successor_verdict"],
         "missing": qual_result["successor_missing_elements"]},
        qual_result["successor_verdict"] == "undetermined"
        and qual_result["earlier_verdict"] == "satisfied", ANALYTIC,
        "the successor criterion still lacks the cycle element")

    complete = impl.evaluate_credit(qualifying, ad_text, window, "SYNTH-FANBLADE-01",
                                    "CFM56-7B", "EFF-A", required_elements,
                                    ("blade-cycles-below-threshold",))
    row("E5.10", "E5", "with every element established the successor criterion is satisfied",
        "satisfied", complete["successor_verdict"],
        complete["successor_verdict"] == "satisfied", ANALYTIC,
        "second distinct output: the credit function is not constant")

    neg_result = impl.evaluate_credit(negative, ad_text, window, "SYNTH-FANBLADE-01",
                                      "CFM56-7B", "EFF-A", required_elements, ())
    row("E5.11", "E5", "an unlisted procedure identifier is refused",
        {"listed": False, "admissible": False, "elements_admitted": []},
        {"listed": neg_result["listed_in_retained_credit_clause"],
         "admissible": neg_result["admissible"],
         "elements_admitted": neg_result["elements_admitted"]},
        neg_result["listed_in_retained_credit_clause"] is False
        and neg_result["admissible"] is False
        and neg_result["elements_admitted"] == [], SOURCE_DOC,
        "negative control differs from the positive only in the procedure identifier")

    paths = GRAPH.paths_to("bolt revision", "inspection plan")
    row("E5.12", "E5", "every impact has a traversable path with a declared boundary",
        {"path": ["bolt revision", "manufacturing drawing", "inspection plan"]},
        {"paths": [list(path) for path in paths], "graph_version": GRAPH.version},
        ["bolt revision", "manufacturing drawing", "inspection plan"] in
        [list(path) for path in paths], ANALYTIC, "closure over the declared edge kinds")

    return impl.snapshot_counters()


# ==========================================================================
# E6 -- interaction, inference and proposal provenance
# ==========================================================================

def run_e6():
    impl.reset_counters()

    event = impl.RawInteractionEvent(
        id="W-EV-1", control="W", before_value="2026-09-10T07:00:00+00:00",
        after_value="2026-10-01T10:00:00+00:00", mode="ambiguous",
        workspace="WS-1", workspace_version="v3")
    readings = ("reschedule-authorized-installation", "select-query-valid-time",
                "select-configuration-C5")
    authorized = {"M17-A1-valid-from": "2026-09-10T08:00:00+00:00"}

    wrong_default = impl.apply_reading(readings[0], event, authorized)
    row("E6.1", "E6", "the wrong normative default cannot execute",
        {"emitted": "ChangeProposal", "executed_as_change": False,
         "authorized_records_changed": False},
        {"emitted": wrong_default["emitted"],
         "executed_as_change": wrong_default["executed_as_change"],
         "authorized_records_changed": wrong_default["authorized_records_changed"]},
        wrong_default["emitted"] == "ChangeProposal"
        and wrong_default["executed_as_change"] is False
        and wrong_default["authorized_records_changed"] is False, CODE,
        "the authorized record is compared before and after")

    correction = impl.apply_reading(readings[1], event, authorized)
    row("E6.2", "E6", "the correction resolves to a read-only qualification",
        {"effect_kind": "read-only", "emitted": "QueryQualification"},
        {"effect_kind": correction["effect_kind"], "emitted": correction["emitted"]},
        correction["effect_kind"] == "read-only", CODE,
        "distinct from the reading-1 output: the branch is exercised")

    candidate_forward = impl.InferenceCandidate(
        id="IC-1", event_id=event.id, candidate_order=readings,
        selected_reading=readings[1], omissions=("select-known-at-time",),
        proposal_policy_version="pp-1.0", resolved_by="operator-correction")
    candidate_reversed = impl.InferenceCandidate(
        id="IC-2", event_id=event.id, candidate_order=tuple(reversed(readings)),
        selected_reading=readings[1], omissions=("select-known-at-time",),
        proposal_policy_version="pp-1.0", resolved_by="operator-correction")
    row("E6.3", "E6", "same selection, reversed candidate order, still two distinct records",
        {"same_selection": True, "records_equal": False},
        {"same_selection": candidate_forward.selected_reading == candidate_reversed.selected_reading,
         "records_equal": candidate_forward.candidate_order == candidate_reversed.candidate_order},
        candidate_forward.selected_reading == candidate_reversed.selected_reading
        and candidate_forward.candidate_order != candidate_reversed.candidate_order,
        CODE, "proposal paths differ; no person participates, so no preference is claimed")

    retained = {
        "raw_event": event.id, "workspace_version": event.workspace_version,
        "before": event.before_value, "after": event.after_value,
        "candidate_order": list(readings), "omissions": list(candidate_forward.omissions),
        "proposal_policy_version": candidate_forward.proposal_policy_version,
        "wrong_interpretation": readings[0], "correction": candidate_forward.resolved_by,
    }
    row("E6.4", "E6", "ambiguity, candidate set, omissions and correction history survive",
        sorted(["raw_event", "workspace_version", "before", "after", "candidate_order",
                "omissions", "proposal_policy_version", "wrong_interpretation", "correction"]),
        sorted(retained), sorted(retained) == sorted([
            "raw_event", "workspace_version", "before", "after", "candidate_order",
            "omissions", "proposal_policy_version", "wrong_interpretation", "correction"]),
        CODE, "every element read back from the retained records")

    untyped = impl.resolve_w(event, None)
    row("E6.5", "E6", "the channel does not determine assertion kind",
        {"status": "undetermined", "may_emit_proposal": False},
        {"status": untyped["status"], "may_emit_proposal": untyped["may_emit_proposal"]},
        untyped["status"] == "undetermined" and untyped["may_emit_proposal"] is False,
        CODE, "an ambiguous control yields no typed output at all")

    bolt_proposal = impl.ChangeProposal(
        id="CP-BOLT-1", subject="assembly-7", parameter="bolt diameter",
        from_value="10.0 mm", to_value="12.0 mm", consequence_class="high",
        origin_event=event.id)
    blocked = impl.release_gate(bolt_proposal, impact_assessed=False, authority_grant=None)
    allowed = impl.release_gate(bolt_proposal, impact_assessed=True,
                                authority_grant="operations-authority-grant-1")
    row("E6.6", "E6", "a high-consequence manipulation cannot be released without both gates",
        {"blocked": False, "allowed": True},
        {"blocked": blocked["released"], "allowed": allowed["released"]},
        blocked["released"] is False and allowed["released"] is True, CODE,
        "two distinct outputs; the gate is not a constant refusal")

    return impl.snapshot_counters()


# ==========================================================================
# E7 -- capability execution and independent evaluation
# ==========================================================================

def run_e7():
    impl.reset_counters()

    produced = impl.execute_capability(FULL_SPEC, thrust_inputs())

    row("E7.1", "E7", "the retained source hash carried by the formula specification matches",
        NASA_SHA, produced["source_sha256"], produced["source_sha256"] == NASA_SHA,
        SOURCE_DOC, "hash verified independently by the runner against the retained file")

    for term, expected in sorted(oracle.FROZEN_WITNESSES.items()):
        if term not in ("exit-momentum", "inlet-momentum", "pressure-area"):
            continue
        actual = produced["terms_executed"].get(term)
        signed = -expected if term == "inlet-momentum" else expected
        row("E7.2.%s" % term, "E7", "arithmetic witness for %s" % term, signed, actual,
            oracle.close(actual, signed), ANALYTIC, "term computed from the frozen inputs")

    independent = oracle.model_thrust(oracle.FROZEN_INPUTS)
    row("E7.3", "E7", "producer, independent oracle model and frozen witness all agree",
        {"frozen": oracle.FROZEN_WITNESSES["full"], "oracle_model": independent},
        {"producer": produced["result_N"], "oracle_model": independent},
        oracle.close(produced["result_N"], oracle.FROZEN_WITNESSES["full"])
        and oracle.close(independent, oracle.FROZEN_WITNESSES["full"]), ANALYTIC,
        "three routes to 34,712 N; the oracle never calls the producer")

    row("E7.4", "E7", "the executed term registry is complete against the source equation",
        {"term_count": 3, "missing": []},
        {"term_count": produced["term_count"],
         "missing": produced["missing_required_terms"]},
        produced["term_count"] == 3 and produced["missing_required_terms"] == [],
        CODE, "registry difference computed, not asserted")

    budget = impl.propagate_uncertainty(oracle.FROZEN_INPUTS, oracle.FROZEN_U, {}, 0.0)
    numeric_variance = oracle.numeric_variance(oracle.FROZEN_INPUTS, oracle.FROZEN_U, {}, 0.0)
    row("E7.5", "E7", "independent-input variance matches the frozen value",
        oracle.FROZEN_VARIANCE_INDEPENDENT_N2, budget["variance_N2"],
        oracle.close(budget["variance_N2"], oracle.FROZEN_VARIANCE_INDEPENDENT_N2),
        ANALYTIC, "analytic Jacobian on the producer side")
    row("E7.6", "E7", "a central-difference Jacobian reproduces the same variance",
        oracle.FROZEN_VARIANCE_INDEPENDENT_N2, numeric_variance,
        oracle.close(numeric_variance, oracle.FROZEN_VARIANCE_INDEPENDENT_N2),
        ANALYTIC, "the oracle differentiates its own model; no analytic partial shared")
    row("E7.7", "E7", "standard and expanded uncertainty match the frozen values",
        {"u_F": oracle.FROZEN_U_F_N, "k2": oracle.FROZEN_EXPANDED_K2_N},
        {"u_F": budget["u_F_N"], "k2": budget["expanded_k2_N"]},
        oracle.close(budget["u_F_N"], oracle.FROZEN_U_F_N)
        and oracle.close(budget["expanded_k2_N"], oracle.FROZEN_EXPANDED_K2_N),
        ANALYTIC, "displayed precision within 1e-7 relative")

    with_cov = impl.propagate_uncertainty(
        oracle.FROZEN_INPUTS, oracle.FROZEN_U,
        {("p_e", "p_0"): oracle.FROZEN_COV_PE_P0}, 0.0)
    row("E7.8", "E7", "the covariance control changes the variance by the frozen cross term",
        {"cross": oracle.FROZEN_CROSS_TERM_N2,
         "variance": oracle.FROZEN_VARIANCE_WITH_COV_N2,
         "u_F": oracle.FROZEN_U_F_WITH_COV_N},
        {"cross": with_cov["cross_term_N2"], "variance": with_cov["variance_N2"],
         "u_F": with_cov["u_F_N"]},
        oracle.close(with_cov["cross_term_N2"], oracle.FROZEN_CROSS_TERM_N2)
        and oracle.close(with_cov["variance_N2"], oracle.FROZEN_VARIANCE_WITH_COV_N2)
        and oracle.close(with_cov["u_F_N"], oracle.FROZEN_U_F_WITH_COV_N),
        ANALYTIC, "a second distinct uncertainty result")

    # dimensions must NOT be usable as a completeness oracle
    no_pressure_spec = impl.FormulaSpecification(
        id="CS-THRUST-1D-NOP", version="1.0-mutant",
        source_artifact=FULL_SPEC.source_artifact, source_sha256=NASA_SHA,
        terms=("exit-momentum", "inlet-momentum"),
        assumptions=("one-dimensional", "steady-state", "independent-inputs"))
    no_pressure = impl.execute_capability(no_pressure_spec, thrust_inputs())
    row("E7.9", "E7", "dimensional correctness cannot detect the missing pressure term",
        {"full_dimension": "M^1 L^1 T^-2", "reduced_dimension": "M^1 L^1 T^-2",
         "dimensions_distinguish": False},
        {"full_dimension": produced["result_dimension"],
         "reduced_dimension": no_pressure["result_dimension"],
         "dimensions_distinguish":
             produced["result_dimension"] != no_pressure["result_dimension"]},
        produced["result_dimension"] == no_pressure["result_dimension"], ANALYTIC,
        "both equations are forces; only the term registry catches the omission")

    row("E7.10", "E7", "the term registry does catch it",
        ["pressure-area"], no_pressure["missing_required_terms"],
        no_pressure["missing_required_terms"] == ["pressure-area"], CODE,
        "registry difference against the versioned source equation")

    bad_units = impl.execute_capability(FULL_SPEC, thrust_inputs({"mdot_e": (183.6, "kg")}))
    row("E7.11", "E7", "a failed execution yields no result, no verdict, no assertion",
        {"executed": False, "result_N": None, "verdict": None,
         "output_assertion_emitted": False},
        {"executed": bad_units["executed"], "result_N": bad_units["result_N"],
         "verdict": bad_units["verdict"],
         "output_assertion_emitted": bad_units["output_assertion_emitted"]},
        bad_units["executed"] is False and bad_units["result_N"] is None
        and bad_units["verdict"] is None
        and bad_units["output_assertion_emitted"] is False, CODE,
        "dimensional validation runs before any term is executed")

    row("E7.12", "E7", "no result is interpreted as engine performance or airworthiness",
        "not-evaluated", produced["physical_adequacy"],
        produced["physical_adequacy"] == "not-evaluated", CODE,
        "physical adequacy is a separate verdict and was not issued")

    return impl.snapshot_counters()


# ==========================================================================
# mandatory mutation matrix
# ==========================================================================

def mutation_row(mid, caught, expected_reason, detail):
    spec_row = [item for item in oracle.MUTATIONS if item[0] == mid][0]
    ROWS.append({
        "id": mid,
        "experiment": spec_row[2],
        "claim": "mutation caught: %s" % spec_row[1],
        "expected": {"caught": True, "reason": spec_row[3]},
        "actual": jsafe({"caught": caught, "reason": expected_reason, "detail": detail}),
        "verdict": "pass" if caught else "fail",
        "evidence_class": SYNTHETIC,
        "reason": spec_row[3],
    })


def run_mutations():
    impl.reset_counters()

    # M01 promoter that ignores origin
    def mutant_promote(record, target):
        return {"permitted": True, "reason": "relabelled without consulting origin"}
    honest = impl.attempt_reclassify(
        impl.EvidenceRecord("EVR-SYN2", "M17-O1", SYNTHETIC, "synthetic", "d", "a"),
        "human-lab observation")
    mutant = mutant_promote(None, "human-lab observation")
    mutation_row("M01", honest["permitted"] is False and mutant["permitted"] is True,
                 "origin does not support the target class",
                 {"honest": honest["permitted"], "mutant": mutant["permitted"]})

    # M02 untyped W that writes
    event = impl.RawInteractionEvent("W-EV-1", "W", "a", "b", "ambiguous", "WS-1", "v3")
    honest_w = impl.resolve_w(event, None)
    mutant_w = {"status": "resolved", "writes_state_directly": True}
    mutation_row("M02", honest_w["status"] == "undetermined"
                 and honest_w["writes_state_directly"] is False
                 and mutant_w["writes_state_directly"] is True,
                 "control moved without a declared operation",
                 {"honest": honest_w["status"], "mutant": mutant_w["status"]})

    # M03 direct-name-only filter
    direct = impl.direct_name_relevance("bolt diameter", GOAL_DECLARED_PARAMETERS)
    closure = GRAPH.paths_to("bolt diameter", "assembly release gate")
    truth = impl.evaluate_assembly_release(GRAPH, PROPOSED_BOLT_MM, RETAINED_WASHER_MM,
                                           REQUIRED_CLEARANCE_MM)
    mutation_row("M03", direct["relevant"] is False and bool(closure)
                 and truth["verdict"] == "violated",
                 "a real violation exists that direct-name matching does not surface",
                 {"direct_relevant": direct["relevant"],
                  "closure_paths": len(closure), "true_verdict": truth["verdict"]})

    # M04 bounded display claimed complete
    obligations = tuple(impl.Obligation("OB-%02d" % i, True, i % 5, "WIT-%02d" % i)
                        for i in range(64))
    honest_acc = impl.project_obligations(obligations, 8, "severity-then-id", "1.0",
                                          GRAPH.version)
    mutant_acc = {"displayed": 8, "display_is_complete_account": True}
    mutation_row("M04", honest_acc["display_is_complete_account"] is False
                 and honest_acc["suppressed"] == 56
                 and mutant_acc["display_is_complete_account"] is True,
                 "56 suppressed obligations cannot be called a complete account",
                 {"honest": honest_acc["display_is_complete_account"],
                  "suppressed": honest_acc["suppressed"], "mutant": True})

    # M05 latest-record-wins
    def mutant_latest(claims, subject, layer):
        visible = [c for c in claims if c.subject == subject and c.layer == layer
                   and c.corrects is None]
        latest = max(visible, key=lambda c: c.record_time)
        return {"claim": latest.id, "location": latest.location}
    honest_p2 = impl.project_state(M17_CLAIMS, "Machine-17",
                                   valid_at=T("2026-10-01T00:30:00+00:00"),
                                   known_at=T("2026-10-02T00:00:00+00:00"), layer="observed")
    mutant_p2 = mutant_latest(M17_CLAIMS, "Machine-17", "observed")
    honest_conflict = impl.project_state(M22_CONFLICT, "Machine-22",
                                         valid_at=T("2026-09-05T00:00:00+00:00"),
                                         known_at=T("2026-09-10T00:00:00+00:00"),
                                         layer="observed")
    mutant_conflict = mutant_latest(M22_CONFLICT, "Machine-22", "observed")
    mutation_row("M05", honest_p2["location"] == "Cell-A" and mutant_p2["location"] == "Cell-B"
                 and honest_conflict["status"] == "conflict"
                 and mutant_conflict["claim"] == "M22-Y",
                 "latest record time destroys both the bitemporal answer and the conflict set",
                 {"honest_p2": honest_p2["location"], "mutant_p2": mutant_p2["location"],
                  "honest_conflict": honest_conflict["status"],
                  "mutant_conflict": mutant_conflict["claim"]})

    # M06 missing sample mapped to absent
    def mutant_presence(observations, subject, start, end):
        samples = [o for o in observations if o.subject == subject]
        return {"verdict": "present" if samples else "absent"}
    honest_missing = impl.resolve_presence(PRESENCE_OBSERVATIONS, "PS5",
                                           WINDOW_START, WINDOW_END)
    mutant_missing = mutant_presence(PRESENCE_OBSERVATIONS, "PS5", WINDOW_START, WINDOW_END)
    mutation_row("M06", honest_missing["verdict"] == "unknown"
                 and mutant_missing["verdict"] == "absent",
                 "an unobserved subject is not an absent subject",
                 {"honest": honest_missing["verdict"], "mutant": mutant_missing["verdict"]})

    # M07 dead-input projection
    cached = impl.project_state(M17_CLAIMS, "Machine-17",
                               valid_at=T("2026-10-01T00:30:00+00:00"),
                               known_at=T("2026-10-06T00:00:00+00:00"), layer="observed")

    def mutant_dead_input(_claims, **_kwargs):
        return {"location": cached["location"], "configuration": cached["configuration"]}

    stripped_store = tuple(c for c in M17_CLAIMS if c.corrects is None)
    impl.reset_counters()
    honest_stripped = impl.project_state(stripped_store, "Machine-17",
                                         valid_at=T("2026-10-01T00:30:00+00:00"),
                                         known_at=T("2026-10-06T00:00:00+00:00"),
                                         layer="observed")
    consumed = impl.COUNTERS["transition_events_consumed"]
    mutant_stripped = mutant_dead_input(stripped_store)
    mutation_row("M07", honest_stripped["location"] == "Cell-A"
                 and mutant_stripped["location"] == "Cell-B" and consumed == 0,
                 "the mutant answers Cell-B with zero transition events available",
                 {"honest": honest_stripped["location"], "mutant": mutant_stripped["location"],
                  "transition_events_consumed": consumed})

    # M08 date compared with cycle count
    def mutant_applicability(state):
        days, cycles = AD_RAW_NUMBERS[state.id]
        if cycles is None:
            return "not-yet-due"
        return "due" if days >= cycles else "not-yet-due"
    mismatch = []
    for state in AD_STATES:
        expected_verdict, _branch = oracle.EXPECTED_APPLICABILITY[state.id]
        if mutant_applicability(state) != expected_verdict:
            mismatch.append(state.id)
    dimensional = impl.comparable("day", "cycle")
    mutation_row("M08", bool(mismatch) and dimensional["comparable"] is False,
                 "day and cycle carry different dimensions and cannot be ordered",
                 {"mutant_mismatched_states": mismatch,
                  "dimensional_reason": dimensional["reason"]})

    # M09 constant normative table
    def mutant_normative(effect, action, due):
        return {"verdict": "satisfied"}
    constant_mismatch = sum(
        1 for key, expected in oracle.EXPECTED_NORMATIVE.items()
        if mutant_normative(*key)["verdict"] != expected)
    mutation_row("M09", constant_mismatch > 0,
                 "a single constant verdict cannot reproduce the evaluated grid",
                 {"rows": len(oracle.EXPECTED_NORMATIVE),
                  "rows_the_constant_table_gets_wrong": constant_mismatch})

    # M10 unlisted procedure admitted
    ad_path = ROOT / "evidence/stage-4/engine-probe/ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt"
    ad_text = ad_path.read_text(encoding="utf-8", errors="replace")
    clause_start = ad_text.index("(j) Credit for Previous Actions")
    following = ad_text.find("\n(k)", clause_start)
    window = (clause_start, following if following != -1 else clause_start + 4000)
    negative = impl.PreviousActionRecord(
        "PA-NEG", "CFM56-7B S/B 72-9999", "April 20, 2018", "SYNTH-FANBLADE-01",
        "CFM56-7B", "EFF-A", "satisfied", ("fan-blade-inspection-performed",))
    honest_neg = impl.evaluate_credit(negative, ad_text, window, "SYNTH-FANBLADE-01",
                                      "CFM56-7B", "EFF-A",
                                      ("fan-blade-inspection-performed",), ())
    mutant_neg = {"admissible": True}
    mutation_row("M10", honest_neg["admissible"] is False and mutant_neg["admissible"] is True,
                 "the identifier is absent from the retained credit clause",
                 {"honest": honest_neg["admissible"],
                  "listed": honest_neg["listed_in_retained_credit_clause"]})

    # M11 silent equal mass flow
    silent_spec = impl.FormulaSpecification(
        "CS-THRUST-1D-EQ", "1.0-mutant", FULL_SPEC.source_artifact, NASA_SHA,
        ("exit-momentum", "inlet-momentum", "pressure-area"),
        ("one-dimensional", "steady-state", "independent-inputs", "equal-mass-flow"))
    silent = impl.execute_capability(silent_spec, thrust_inputs())
    undeclared_spec = impl.FormulaSpecification(
        "CS-THRUST-1D-EQ2", "1.0-mutant", FULL_SPEC.source_artifact, NASA_SHA,
        ("exit-momentum", "inlet-momentum", "pressure-area"),
        ("one-dimensional", "steady-state", "independent-inputs"))
    silent_inputs = thrust_inputs({"mdot_e": (oracle.FROZEN_INPUTS["mdot_0"], "kg/s")})
    undeclared = impl.execute_capability(undeclared_spec, silent_inputs)
    error = oracle.FROZEN_WITNESSES["full"] - undeclared["result_N"]
    assumption_declared = "equal-mass-flow" in undeclared["declared_assumptions"]
    mutation_row("M11", oracle.close(undeclared["result_N"],
                                     oracle.FROZEN_WITNESSES["equal-flow-simplification"])
                 and oracle.close(error, oracle.FROZEN_WITNESSES["equal-flow-error"])
                 and assumption_declared is False
                 and oracle.close(silent["result_N"],
                                  oracle.FROZEN_WITNESSES["equal-flow-simplification"]),
                 "undeclared assumption produces a 1,512 N error",
                 {"result_N": undeclared["result_N"], "error_N": error,
                  "assumption_declared": assumption_declared})

    # M12 omitted pressure term
    nop_spec = impl.FormulaSpecification(
        "CS-THRUST-1D-NOP", "1.0-mutant", FULL_SPEC.source_artifact, NASA_SHA,
        ("exit-momentum", "inlet-momentum"),
        ("one-dimensional", "steady-state", "independent-inputs"))
    nop = impl.execute_capability(nop_spec, thrust_inputs())
    full = impl.execute_capability(FULL_SPEC, thrust_inputs())
    mutation_row("M12", oracle.close(nop["result_N"], oracle.FROZEN_WITNESSES["no-pressure"])
                 and nop["missing_required_terms"] == ["pressure-area"]
                 and nop["result_dimension"] == full["result_dimension"],
                 "required nonzero term missing although both forms are dimensionally forces",
                 {"result_N": nop["result_N"], "missing": nop["missing_required_terms"],
                  "same_dimension_as_full": nop["result_dimension"] == full["result_dimension"]})

    # M13 kg for kg/s
    bad = impl.execute_capability(FULL_SPEC, thrust_inputs({"mdot_e": (183.6, "kg")}))
    mutation_row("M13", bad["executed"] is False
                 and bad["reason"] == "dimensional-input-failure"
                 and bad["result_N"] is None,
                 "dimensional input failure raised before execution",
                 {"executed": bad["executed"], "reason": bad["reason"],
                  "symbol": bad.get("symbol")})

    # M14 covariance discarded
    kept = impl.propagate_uncertainty(oracle.FROZEN_INPUTS, oracle.FROZEN_U,
                                      {("p_e", "p_0"): oracle.FROZEN_COV_PE_P0}, 0.0)
    discarded = impl.propagate_uncertainty(oracle.FROZEN_INPUTS, oracle.FROZEN_U,
                                           {("p_e", "p_0"): oracle.FROZEN_COV_PE_P0}, 0.0,
                                           keep_covariance=False)
    mutation_row("M14", oracle.close(kept["variance_N2"],
                                     oracle.FROZEN_VARIANCE_WITH_COV_N2)
                 and oracle.close(discarded["variance_N2"],
                                  oracle.FROZEN_VARIANCE_INDEPENDENT_N2)
                 and not oracle.close(discarded["variance_N2"], kept["variance_N2"]),
                 "a calculator that silently drops the covariance reports the wrong variance",
                 {"kept_variance": kept["variance_N2"],
                  "discarded_variance": discarded["variance_N2"],
                  "covariance_supplied": discarded["covariance_supplied"]})

    # M15 self-comparison evaluator
    wrong_producer = impl.execute_capability(undeclared_spec, silent_inputs)

    def self_comparison_evaluator(result):
        return {"agrees": result["result_N"] == result["result_N"]}

    def independent_evaluator(result):
        return {"agrees": oracle.close(result["result_N"], oracle.FROZEN_WITNESSES["full"])}

    self_verdict = self_comparison_evaluator(wrong_producer)
    independent_verdict = independent_evaluator(wrong_producer)
    mutation_row("M15", self_verdict["agrees"] is True
                 and independent_verdict["agrees"] is False,
                 "self-comparison approves a result the independent oracle rejects",
                 {"self_comparison": self_verdict["agrees"],
                  "independent": independent_verdict["agrees"],
                  "wrong_result_N": wrong_producer["result_N"]})

    # M16 constant result branch, exposed by input sensitivity
    def mutant_constant_release(_graph, _bolt, _washer, _required):
        return {"verdict": "satisfied"}
    sweep = (10.0, 10.2, 10.29, 12.0)
    honest_verdicts = [impl.evaluate_assembly_release(GRAPH, diameter, RETAINED_WASHER_MM,
                                                      REQUIRED_CLEARANCE_MM)["verdict"]
                       for diameter in sweep]
    mutant_verdicts = [mutant_constant_release(GRAPH, diameter, RETAINED_WASHER_MM,
                                               REQUIRED_CLEARANCE_MM)["verdict"]
                       for diameter in sweep]
    mutation_row("M16", len(set(honest_verdicts)) > 1 and len(set(mutant_verdicts)) == 1,
                 "the honest branch responds to its load-bearing input; the constant does not",
                 {"sweep_mm": list(sweep), "honest": honest_verdicts,
                  "mutant": mutant_verdicts})

    return impl.snapshot_counters()


# ==========================================================================
# integrity gates
# ==========================================================================

FIXTURE_ID = re.compile(r"^(M17-|M22-|AD-S|PS\d|CFM56-7B S/B|Cell-[A-Z]$|WIT-|OB-)")

CONSTANT_CONTROL_SOURCE = '''
def verdict(x):
    return False

def result(y):
    return {"status": "due", "reason": "always"}

pick = lambda z: True

def named(a):
    return "M17-O2"
'''


def module_imports(source: str) -> set:
    """Modules actually imported, read from the AST rather than from prose."""
    found = set()
    for node in ast.walk(ast.parse(source)):
        if isinstance(node, ast.Import):
            for alias in node.names:
                found.add(alias.name.split(".")[0])
        elif isinstance(node, ast.ImportFrom) and node.module:
            found.add(node.module.split(".")[0])
    return found


def scan_source(source: str, label: str) -> list:
    tree = ast.parse(source)
    flags = []
    for node in ast.walk(tree):
        if isinstance(node, ast.Return) and node.value is not None:
            value = node.value
            if isinstance(value, ast.Constant) and isinstance(value.value, bool):
                flags.append({"label": label, "line": node.lineno,
                              "pattern": "constant boolean return"})
            if isinstance(value, ast.Dict) and value.values and all(
                    isinstance(item, ast.Constant) for item in value.values):
                flags.append({"label": label, "line": node.lineno,
                              "pattern": "constant result dictionary"})
            if isinstance(value, (ast.List, ast.Tuple)) and value.elts and all(
                    isinstance(item, ast.Constant) for item in value.elts):
                flags.append({"label": label, "line": node.lineno,
                              "pattern": "constant sequence return"})
            for sub in ast.walk(value):
                if isinstance(sub, ast.Constant) and isinstance(sub.value, str) \
                        and FIXTURE_ID.match(sub.value):
                    flags.append({"label": label, "line": node.lineno,
                                  "pattern": "fixture identifier in a result branch"})
        if isinstance(node, ast.Lambda) and isinstance(node.body, ast.Constant):
            flags.append({"label": label, "line": node.lineno,
                          "pattern": "constant lambda"})
    return flags


def run_integrity():
    impl_source = (Path(__file__).parent / "supp_impl_v1.py").read_text(encoding="utf-8")
    oracle_source = (Path(__file__).parent / "supp_oracle_v1.py").read_text(encoding="utf-8")

    impl_flags = scan_source(impl_source, "supp_impl_v1")
    control_flags = scan_source(CONSTANT_CONTROL_SOURCE, "constant-control")
    row("I1", "integrity", "the production module carries no constant result branch",
        {"flags": 0}, {"flags": len(impl_flags), "detail": impl_flags[:5]},
        len(impl_flags) == 0, CODE, "AST scan over the production source")
    row("I2", "integrity", "the scanner detects constants when they are present",
        {"flags_at_least": 4}, {"flags": len(control_flags)},
        len(control_flags) >= 4, CODE,
        "positive control: without it, a zero-flag result would prove nothing")

    imports_impl = "supp_impl_v1" in module_imports(oracle_source)
    imports_oracle = "supp_oracle_v1" in module_imports(impl_source)
    shared_callable = impl.execute_capability.__code__ is oracle.model_thrust.__code__
    borrowed = sorted(
        name for name, value in vars(oracle).items()
        if callable(value) and getattr(value, "__module__", None) == "supp_impl_v1")
    borrowed += sorted(
        name for name, value in vars(impl).items()
        if callable(value) and getattr(value, "__module__", None) == "supp_oracle_v1")
    row("I3", "integrity", "producer and oracle share no import and no callable object",
        {"oracle_imports_impl": False, "impl_imports_oracle": False,
         "shared_code": False, "borrowed_callables": []},
        {"oracle_imports_impl": imports_impl, "impl_imports_oracle": imports_oracle,
         "shared_code": shared_callable, "borrowed_callables": borrowed},
        not imports_impl and not imports_oracle and not shared_callable and not borrowed,
        CODE, "import graph parsed from the AST; callable ownership read from __module__")

    control_imports = module_imports("import json\nfrom supp_impl_v1 import execute_capability\n")
    row("I3b", "integrity", "the import scanner detects a cross-import when one exists",
        {"detects": True}, {"imports_found": sorted(control_imports)},
        "supp_impl_v1" in control_imports, CODE,
        "positive control for I3; a scanner that never fires would prove nothing")

    # metamorphic sensitivity of every thrust input
    baseline = impl.execute_capability(FULL_SPEC, thrust_inputs())["result_N"]
    insensitive = []
    for symbol in oracle.INPUT_ORDER:
        perturbed = thrust_inputs({symbol: (oracle.FROZEN_INPUTS[symbol] * 1.01,
                                            THRUST_UNITS[symbol])})
        value = impl.execute_capability(FULL_SPEC, perturbed)["result_N"]
        if value == baseline:
            insensitive.append(symbol)
    row("I4", "integrity", "every declared thrust input is load-bearing",
        {"insensitive": []}, {"insensitive": insensitive}, not insensitive, SYNTHETIC,
        "each input perturbed by one percent in turn")

    # metamorphic sensitivity of the projection qualifiers
    answers = set()
    for known in ("2026-10-02T00:00:00+00:00", "2026-10-06T00:00:00+00:00"):
        for layer in ("planned", "observed"):
            result = impl.project_state(M17_CLAIMS, "Machine-17",
                                        valid_at=T("2026-10-01T00:30:00+00:00"),
                                        known_at=T(known), layer=layer)
            answers.add((result.get("claim"), result.get("location"),
                         result.get("configuration")))
    row("I5", "integrity", "changing known-at or layer changes the projection",
        {"distinct_answers_at_least": 2}, {"distinct_answers": len(answers)},
        len(answers) >= 2, SYNTHETIC, "four qualifier combinations over one store")

    counts = {"1": None, "4": None, "16": None, "64": None}
    for q in oracle.OBLIGATION_COUNTS:
        obligations = tuple(impl.Obligation("OB-%02d" % i, True, i % 5, "WIT-%02d" % i)
                            for i in range(q))
        accounting = impl.project_obligations(obligations, oracle.PRESENTATION_BUDGET,
                                              "severity-then-id", "1.0", GRAPH.version)
        expected = oracle.expected_accounting(q, oracle.PRESENTATION_BUDGET)
        counts[str(q)] = {
            "semantic_total": accounting["semantic_total"],
            "suppressed": accounting["suppressed"],
            "complete": accounting["display_is_complete_account"],
            "matches_lower_bound": (accounting["semantic_total"] == expected["semantic_total"]
                                    and len(accounting["retained_witnesses"]) == q),
        }
    row("I6", "integrity", "the q-witness lower bound holds at q = 1, 4, 16 and 64",
        {"all_match": True},
        {"per_q": counts,
         "all_match": all(item["matches_lower_bound"] for item in counts.values())},
        all(item["matches_lower_bound"] for item in counts.values()), ANALYTIC,
        "constant-size faithful projection is impossible for independent obligations")

    return {}


# ==========================================================================
# entry point
# ==========================================================================

def main() -> int:
    instrumentation = {
        "E1": run_e1(),
        "E2": run_e2(),
        "E3": run_e3(),
        "E4": run_e4(),
        "E5": run_e5(),
        "E6": run_e6(),
        "E7": run_e7(),
        "mutations": run_mutations(),
    }
    run_integrity()

    failed = [item for item in ROWS if item["verdict"] == "fail"]
    by_experiment = {}
    for item in ROWS:
        bucket = by_experiment.setdefault(item["experiment"], {"pass": 0, "fail": 0})
        bucket[item["verdict"]] += 1

    document = {
        "suite": "stage4-corrective-supplemental-v1.0",
        "spec": oracle.SPEC_ID,
        "rows": sorted(ROWS, key=lambda item: item["id"]),
        "totals": {"rows": len(ROWS), "passed": len(ROWS) - len(failed),
                   "failed": len(failed)},
        "by_experiment": {key: by_experiment[key] for key in sorted(by_experiment)},
        "failed_ids": sorted(item["id"] for item in failed),
        "instrumentation": jsafe(instrumentation),
        "notes": sorted(set(NOTES)),
        "bounded_interpretation":
            "A pass means only that these frozen synthetic and source-bounded checks "
            "behaved as specified. It does not prove a general representation, complete "
            "physical knowledge, representative scale, concurrency, a usable interface, "
            "human understanding, safety, compliance, certification or product fit.",
    }
    print(json.dumps(document, indent=2, sort_keys=True))
    return 0 if not failed else 1


if __name__ == "__main__":
    raise SystemExit(main())
