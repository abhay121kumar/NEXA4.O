"""HARNESS v1.1 — Stage 4 corrective supplemental suite, corrected after review.

Every corrected rule C1-C10 carries a positive case, a negative case, a boundary
case and an explicit scope statement saying what the row cannot prove. Each
R02-R11 review counterexample is a named regression row that must now behave
correctly.

Evidence classes distinguish a pure documentary observation from a composite row
that applies an external rule to a synthetic state — the misclassification the
review caught.

Deterministic JSON on stdout. No timestamps.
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

import supp_impl_v1_1 as impl
import supp_oracle_v1_1 as oracle


ROOT = Path(__file__).resolve().parents[1]
ROWS = []
NOTES = []

ANALYTIC = "analytic derivation"
CODE = "source-code inspection"
SYNTHETIC = "synthetic counterexample/sensitivity"
SOURCE_DOC = "authoritative external record"
COMPOSITE = "external rule applied to synthetic state (composite)"


def jsafe(value):
    if isinstance(value, dict):
        return {str(k): jsafe(v) for k, v in sorted(value.items(), key=lambda kv: str(kv[0]))}
    if isinstance(value, (list, tuple)):
        return [jsafe(v) for v in value]
    if isinstance(value, (str, int, float, bool)) or value is None:
        return value
    return str(value)


def row(rid, rule, case, claim, expected, actual, ok, evidence_class, scope):
    ROWS.append({"id": rid, "rule": rule, "case": case, "claim": claim,
                 "expected": jsafe(expected), "actual": jsafe(actual),
                 "verdict": "pass" if ok else "fail",
                 "evidence_class": evidence_class,
                 "cannot_prove": scope})


def T(text):
    return datetime.fromisoformat(text)


# ==========================================================================
# fixtures
# ==========================================================================

M17_CLAIMS = (
    impl.LocatedStateClaim("M17-P1", "Machine-17", "Cell-A", "plant-grid-2026", "C4",
                           "install", "planned", T("2026-09-10T08:00:00+00:00"),
                           T("2026-08-20T09:00:00+00:00"), "EVR-PLAN", "planning-office",
                           "SE-PLAN", "plan-of-record"),
    impl.LocatedStateClaim("M17-A1", "Machine-17", "Cell-A", "plant-grid-2026", "C4",
                           "installation-authorized", "authorized",
                           T("2026-09-10T08:00:00+00:00"), T("2026-08-22T09:00:00+00:00"),
                           "EVR-AUTH", "operations-authority", "SE-AUTH",
                           "operations-authority-grant-1"),
    impl.LocatedStateClaim("M17-O1", "Machine-17", "Cell-A", "plant-grid-2026", "C4",
                           "present", "observed", T("2026-09-10T08:00:00+00:00"),
                           T("2026-09-10T08:05:00+00:00"), "EVR-OBS1", "floor-inspector",
                           "SE-OBS1"),
    impl.LocatedStateClaim("M17-O2", "Machine-17", "Cell-B", "plant-grid-2026", "C5",
                           "present", "observed", T("2026-10-01T09:00:00+00:00"),
                           T("2026-10-01T09:05:00+00:00"), "EVR-OBS2", "floor-inspector",
                           "SE-OBS2"),
)

M17_RELATIONS = (
    impl.StateRelation("REL-T1", "M17-O1", "M17-O2", "transition", None,
                       T("2026-10-01T09:05:00+00:00"), "floor-inspection-custody"),
    impl.StateRelation("REL-C1", "M17-O2", "M17-O2", "corrects",
                       T("2026-09-30T23:55:00+00:00"), T("2026-10-05T12:00:00+00:00"),
                       "floor-inspection-custody"),
)

AD_PATH = ROOT / "evidence/stage-4/engine-probe/ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt"
AD_TEXT = AD_PATH.read_text(encoding="utf-8", errors="replace")
_start = AD_TEXT.index("(j) Credit for Previous Actions")
_next = AD_TEXT.find("\n(k)", _start)
CLAUSE = AD_TEXT[_start:(_next if _next != -1 else _start + 4000)]
CLAUSE_ENTRIES = impl.parse_credit_clause(CLAUSE)

NASA_SHA = "56E5DD99146A728757747AB1D24713EB506A28CD9160A8E4D819993F0B4D748C"
UNITS = {"mdot_e": "kg/s", "V_e": "m/s", "mdot_0": "kg/s", "V_0": "m/s",
         "p_e": "Pa", "p_0": "Pa", "A_e": "m^2"}

FULL_SPEC = impl.FormulaSpecification(
    "CS-THRUST-1D", "1.1",
    "evidence/stage-4/aircraft-engine-stress/nasa-thrust-equation-2026-08-08.html",
    NASA_SHA, ("exit-momentum", "inlet-momentum", "pressure-area"),
    ("one-dimensional", "steady-state", "independent-inputs"))


def thrust_inputs(overrides=None):
    values = dict(oracle.FROZEN_INPUTS)
    units = dict(UNITS)
    for symbol, (magnitude, unit) in (overrides or {}).items():
        values[symbol], units[symbol] = magnitude, unit
    return {s: (values[s], units[s]) for s in oracle.INPUT_ORDER}


ASSEMBLY_CRITERIA = ("washer-fit-clearance", "nut-thread-compatibility",
                     "bracket-clearance", "stress-fatigue-evaluation",
                     "manufacturing-drawing", "inspection-plan", "approved-supplier")

GRAPH = impl.DependencyGraph(
    version="bolt-graph-v1.1",
    included_edge_kinds=("parameter-to-fit", "fit-to-gate", "parameter-to-load",
                         "load-to-analysis", "analysis-to-gate", "revision-to-document",
                         "document-to-plan"),
    edges=(impl.DependencyEdge("bolt diameter", "washer fit", "parameter-to-fit"),
           impl.DependencyEdge("washer fit", "assembly release gate", "fit-to-gate"),
           impl.DependencyEdge("bolt diameter", "nut/thread compatibility", "parameter-to-fit"),
           impl.DependencyEdge("nut/thread compatibility", "assembly release gate", "fit-to-gate"),
           impl.DependencyEdge("bolt diameter", "bracket clearance", "parameter-to-fit"),
           impl.DependencyEdge("bracket clearance", "assembly release gate", "fit-to-gate"),
           impl.DependencyEdge("bolt diameter", "load path", "parameter-to-load"),
           impl.DependencyEdge("load path", "stress/fatigue evaluation", "load-to-analysis"),
           impl.DependencyEdge("stress/fatigue evaluation", "assembly release gate",
                               "analysis-to-gate"),
           impl.DependencyEdge("bolt revision", "manufacturing drawing", "revision-to-document"),
           impl.DependencyEdge("manufacturing drawing", "inspection plan", "document-to-plan")))


# ==========================================================================
# C1 / R02 -- real source linkage
# ==========================================================================

def rule_c1():
    records = impl.RecordSet()
    records.add_assertion("A-1", {"content": "Machine-17 observed at Cell-A"})
    good = records.add_source_entry(impl.SourceEntry(
        "SE-1", "A-1", "floor-log-2026-09-10.txt", "0" * 64,
        "manual typing of a floor inspection log", "floor-inspector",
        T("2026-09-10T08:05:00+00:00")))
    forward = records.entries_for("A-1")
    backward = records.assertion_for("SE-1")
    report = records.custody_report("A-1")
    row("C1.pos", "C1", "positive",
        "a constructed source entry resolves to its assertion in both directions",
        {"link_resolves": True, "forward": ["SE-1"], "backward": "A-1",
         "custody": "linked"},
        {"link_resolves": good["link_resolves"], "forward": forward,
         "backward": backward, "custody": report["custody"]},
        good["link_resolves"] and forward == ["SE-1"] and backward == "A-1"
        and report["custody"] == "linked", CODE,
        "cannot prove that a real importer would populate the interpretation correctly")

    dangling = records.add_source_entry(impl.SourceEntry(
        "SE-2", "A-MISSING", "other.txt", "1" * 64, "import", "party",
        T("2026-09-10T08:05:00+00:00")))
    row("C1.neg", "C1", "negative", "a dangling link is detected, not silently accepted",
        {"link_resolves": False, "backward": None},
        {"link_resolves": dangling["link_resolves"],
         "backward": records.assertion_for("SE-2")},
        dangling["link_resolves"] is False and records.assertion_for("SE-2") is None,
        CODE, "cannot prove every dangling-link shape is caught, only this one")

    records.add_assertion("A-2", {"content": "unsourced claim"})
    orphan = records.custody_report("A-2")
    row("C1.bound", "C1", "boundary",
        "an assertion with no source entry is reported unsourced",
        {"custody": "unsourced", "source_entries": []},
        {"custody": orphan["custody"], "source_entries": orphan["source_entries"]},
        orphan["custody"] == "unsourced" and orphan["source_entries"] == [], CODE,
        "cannot prove unsourced assertions are rejected by any wider policy")

    row("R02", "C1", "review-regression",
        "R02: source-entry records were defined but never linked or constructed",
        {"link_field_present": True, "objects_constructed": "> 0",
         "round_trip": True},
        {"link_field_present": "bears_on_assertion_id" in
         {f.name for f in dataclass_fields(impl.SourceEntry)},
         "objects_constructed": len(records.source_entries),
         "round_trip": report["round_trip_entries"] == ["SE-1"]},
        "bears_on_assertion_id" in {f.name for f in dataclass_fields(impl.SourceEntry)}
        and len(records.source_entries) > 0
        and report["round_trip_entries"] == ["SE-1"], CODE,
        "cannot prove the v0.4 envelope itself carries the field; the apparatus does")


# ==========================================================================
# C2 / R03 -- proposal-only interaction
# ==========================================================================

def rule_c2():
    modes = ("ambiguous", "committed", "draft")
    operations = list(impl.W_OPERATIONS) + [None, "not-an-operation"]
    writes, table = [], {}
    for mode in modes:
        for operation in operations:
            event = impl.RawInteractionEvent("W-%s" % mode, "W", "a", "b", mode, "WS", "v1")
            result = impl.resolve_w(event, operation)
            table["%s|%s" % (mode, operation)] = result["effect_kind"]
            if result["writes_state_directly"]:
                writes.append("%s|%s" % (mode, operation))
    row("C2.pos", "C2", "positive",
        "no operation in any mode writes governed state directly",
        {"modes_writing_state": []}, {"modes_writing_state": writes,
                                      "distinct_effect_kinds": sorted(set(table.values()))},
        not writes and len(set(table.values())) >= 3, CODE,
        "cannot prove a different interface would not add a writing path")

    committed_propose = impl.resolve_w(
        impl.RawInteractionEvent("W-C", "W", "a", "b", "committed", "WS", "v1"),
        "propose-change")
    row("R03", "C2", "review-regression",
        "R03: propose-change with a committed mode wrote governed state",
        {"writes_state_directly": False, "may_emit_proposal": True,
         "effect_kind": "proposal"},
        {"writes_state_directly": committed_propose["writes_state_directly"],
         "may_emit_proposal": committed_propose["may_emit_proposal"],
         "effect_kind": committed_propose["effect_kind"]},
        committed_propose["writes_state_directly"] is False
        and committed_propose["may_emit_proposal"] is True, CODE,
        "cannot prove a person would understand the proposal/commit distinction")

    proposal = impl.ChangeProposal("CP-1", "assembly-7", "bolt diameter", "10.0 mm",
                                   "12.0 mm", "high", "W-C")
    blocked = impl.release_gate(proposal, False, None)
    partial = impl.release_gate(proposal, True, None)
    allowed = impl.release_gate(proposal, True, "operations-authority-grant-1")
    row("C2.neg", "C2", "negative",
        "release needs both impact assessment and an authority grant",
        {"neither": False, "impact_only": False, "both": True},
        {"neither": blocked["released"], "impact_only": partial["released"],
         "both": allowed["released"]},
        blocked["released"] is False and partial["released"] is False
        and allowed["released"] is True, CODE,
        "cannot prove the authority grant itself was legitimately issued")

    unknown_op = impl.resolve_w(
        impl.RawInteractionEvent("W-U", "W", "a", "b", "committed", "WS", "v1"),
        "not-an-operation")
    row("C2.bound", "C2", "boundary",
        "an unknown operation is undetermined with no effect",
        {"status": "undetermined", "effect_kind": "none"},
        {"status": unknown_op["status"], "effect_kind": unknown_op["effect_kind"]},
        unknown_op["status"] == "undetermined" and unknown_op["effect_kind"] == "none",
        CODE, "cannot enumerate every operation a real interface might expose")


# ==========================================================================
# C3 / R04 -- threshold kind/unit pair
# ==========================================================================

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
        impl.ThresholdEvent("unknown-cycle-113-day-threshold-reached", "day", True),)),
    impl.MaintenanceState("AD-S5", False, (
        impl.ThresholdEvent("unknown-cycle-113-day-threshold-reached", "day", False),)),
)

SWAPPED = impl.MaintenanceState("AD-SWAP", True, (
    impl.ThresholdEvent("calendar-threshold-reached", "cycle", True),
    impl.ThresholdEvent("cycle-threshold-reached", "day", True)))

BRANCH = ("calendar-threshold-reached", "cycle-threshold-reached")
UNKNOWN_BRANCH = "unknown-cycle-113-day-threshold-reached"


def rule_c3():
    for state in AD_STATES:
        result = impl.evaluate_applicability(state, BRANCH, UNKNOWN_BRANCH)
        exp_verdict, exp_branch = oracle.EXPECTED_APPLICABILITY[state.id]
        row("C3.pos.%s" % state.id, "C3", "positive",
            "applicability under the retained AD branch structure",
            {"verdict": exp_verdict, "branch": exp_branch},
            {"verdict": result["verdict"], "branch": result["branch"]},
            result["verdict"] == exp_verdict and result["branch"] == exp_branch,
            COMPOSITE,
            "a retained rule applied to a SYNTHETIC state; proves no operator complied")

    swapped = impl.evaluate_applicability(SWAPPED, BRANCH, UNKNOWN_BRANCH)
    exp_verdict, exp_branch = oracle.EXPECTED_APPLICABILITY["AD-SWAP"]
    row("R04", "C3", "review-regression",
        "R04: swapped threshold units still returned due",
        {"verdict": exp_verdict, "branch": exp_branch},
        {"verdict": swapped["verdict"], "branch": swapped["branch"],
         "invalid_events": swapped["invalid_events"]},
        swapped["verdict"] == "invalid" and swapped["branch"] is None
        and len(swapped["invalid_events"]) == 2, SYNTHETIC,
        "cannot prove every unit confusion is caught, only kind/unit pairing")

    mixed = impl.comparable("day", "cycle")
    same = impl.comparable("day", "s")
    row("C3.neg", "C3", "negative", "a date may not be ordered against a cycle count",
        {"day_vs_cycle": False, "day_vs_second": True},
        {"day_vs_cycle": mixed["comparable"], "day_vs_second": same["comparable"]},
        mixed["comparable"] is False and same["comparable"] is True, ANALYTIC,
        "cannot prove the unit registry is complete for other domains")

    unknown_kind = impl.validate_threshold_event(
        impl.ThresholdEvent("invented-threshold", "day", True))
    row("C3.bound", "C3", "boundary", "an undeclared threshold kind is invalid",
        {"valid": False}, {"valid": unknown_kind["valid"],
                           "reason": unknown_kind["reason"]},
        unknown_kind["valid"] is False, CODE,
        "cannot prove the declared kind set covers real directives")


# ==========================================================================
# C4 / R05 -- exact credit association
# ==========================================================================

def rule_c4():
    parsed = tuple((e.procedure_id, e.revision, e.date) for e in CLAUSE_ENTRIES)
    row("C4.parse", "C4", "positive",
        "the retained credit clause parses into structured (procedure, revision, date) entries",
        list(oracle.EXPECTED_CLAUSE_ENTRIES), list(parsed),
        parsed == oracle.EXPECTED_CLAUSE_ENTRIES, SOURCE_DOC,
        "documentary only: proves what the issuer recorded, not that anyone complied")

    required = ("fan-blade-inspection-performed", "blade-cycles-below-threshold")
    qualifying = impl.PreviousActionRecord(
        "PA-QUAL", "CFM56-7B S/B 72-1033", None, "April 20, 2018", "SYNTH-FANBLADE-01",
        "CFM56-7B", "EFF-A", "satisfied", ("fan-blade-inspection-performed",))
    good = impl.evaluate_credit(qualifying, CLAUSE_ENTRIES, "SYNTH-FANBLADE-01",
                                "CFM56-7B", "EFF-A", required, ())
    row("C4.pos", "C4", "positive", "the correctly paired bulletin and date is admitted",
        {"admissible": True, "successor_verdict": "undetermined"},
        {"admissible": good["admissible"],
         "successor_verdict": good["successor_verdict"],
         "matched": good["matched_clause_entries"]},
        good["admissible"] is True and good["successor_verdict"] == "undetermined",
        COMPOSITE,
        "synthetic subject/effectivity; credit admits evidence, never a verdict")

    mismatched = impl.PreviousActionRecord(
        "PA-MIX", "CFM56-7B S/B 72-1033", None, "June 13, 2017", "SYNTH-FANBLADE-01",
        "CFM56-7B", "EFF-A", "satisfied", ("fan-blade-inspection-performed",))
    mixed = impl.evaluate_credit(mismatched, CLAUSE_ENTRIES, "SYNTH-FANBLADE-01",
                                 "CFM56-7B", "EFF-A", required, ())
    row("R05", "C4", "review-regression",
        "R05: 72-1033 paired with 72-1019 Revision 1's date was admitted",
        {"admissible": False, "matched_clause_entries": []},
        {"admissible": mixed["admissible"],
         "matched_clause_entries": mixed["matched_clause_entries"],
         "date_belongs_to": "CFM56-7B S/B 72-1019 Revision 1"},
        mixed["admissible"] is False and mixed["matched_clause_entries"] == [],
        SYNTHETIC, "cannot prove every mis-pairing is caught, only structured association")

    unlisted = impl.PreviousActionRecord(
        "PA-NEG", "CFM56-7B S/B 72-9999", None, "April 20, 2018", "SYNTH-FANBLADE-01",
        "CFM56-7B", "EFF-A", "satisfied", ("fan-blade-inspection-performed",))
    negative = impl.evaluate_credit(unlisted, CLAUSE_ENTRIES, "SYNTH-FANBLADE-01",
                                    "CFM56-7B", "EFF-A", required, ())
    row("C4.neg", "C4", "negative", "an unlisted procedure identifier is refused",
        {"admissible": False, "elements_admitted": []},
        {"admissible": negative["admissible"],
         "elements_admitted": negative["elements_admitted"]},
        negative["admissible"] is False and negative["elements_admitted"] == [],
        SYNTHETIC, "the identifier is declared synthetic; no external claim")

    revision_record = impl.PreviousActionRecord(
        "PA-REV", "CFM56-7B S/B 72-1019", "1", "June 13, 2017", "SYNTH-FANBLADE-01",
        "CFM56-7B", "EFF-A", "satisfied",
        ("fan-blade-inspection-performed", "blade-cycles-below-threshold"))
    revision = impl.evaluate_credit(revision_record, CLAUSE_ENTRIES, "SYNTH-FANBLADE-01",
                                    "CFM56-7B", "EFF-A", required, ())
    row("C4.bound", "C4", "boundary",
        "a revision entry is admitted only with its own revision and date",
        {"admissible": True, "successor_verdict": "satisfied"},
        {"admissible": revision["admissible"],
         "successor_verdict": revision["successor_verdict"]},
        revision["admissible"] is True and revision["successor_verdict"] == "satisfied",
        COMPOSITE, "second distinct successor outcome; still a synthetic state")


# ==========================================================================
# C5 + C6 / R06 + R07 -- execution gate
# ==========================================================================

def rule_c5_c6():
    full = impl.execute_capability(FULL_SPEC, thrust_inputs())
    row("C5.pos", "C5", "positive",
        "a complete required-term set executes and reproduces the frozen witness",
        {"executed": True, "result_N": oracle.FROZEN_WITNESSES["full"]},
        {"executed": full["executed"], "result_N": full["result_N"]},
        full["executed"] and oracle.close(full["result_N"], oracle.FROZEN_WITNESSES["full"]),
        ANALYTIC,
        "frozen synthetic inputs; validates arithmetic, not engine behaviour")

    nop_spec = impl.FormulaSpecification(
        "CS-NOP", "1.1-mutant", FULL_SPEC.source_artifact, NASA_SHA,
        ("exit-momentum", "inlet-momentum"), ("one-dimensional",))
    nop = impl.execute_capability(nop_spec, thrust_inputs())
    row("R06", "C5", "review-regression",
        "R06: a formula missing pressure-area still executed and emitted 32,112 N",
        {"executed": False, "result_N": None, "verdict": None,
         "output_assertion_emitted": False},
        {"executed": nop["executed"], "result_N": nop["result_N"],
         "verdict": nop["verdict"],
         "output_assertion_emitted": nop["output_assertion_emitted"],
         "missing_required_terms": nop.get("missing_required_terms")},
        nop["executed"] is False and nop["result_N"] is None and nop["verdict"] is None
        and nop["output_assertion_emitted"] is False, CODE,
        "cannot prove the registry lists every physically required term")

    conflict_inputs = thrust_inputs({"mdot_e": (200.0, "kg/s")})
    eq_spec = impl.FormulaSpecification(
        "CS-EQ", "1.1", FULL_SPEC.source_artifact, NASA_SHA,
        ("exit-momentum", "inlet-momentum", "pressure-area"),
        ("one-dimensional", "equal-mass-flow"))
    conflict = impl.execute_capability(eq_spec, conflict_inputs)
    row("R07", "C6", "review-regression",
        "R07: a declared equal-flow assumption silently overwrote supplied inputs",
        {"executed": False, "reason": "assumption-evidence-conflict", "result_N": None},
        {"executed": conflict["executed"], "reason": conflict.get("reason"),
         "result_N": conflict["result_N"], "conflicts": conflict.get("conflicts")},
        conflict["executed"] is False
        and conflict.get("reason") == "assumption-evidence-conflict"
        and conflict["result_N"] is None, CODE,
        "cannot prove all assumption/evidence conflicts are detectable, only this class")

    resolution = impl.AuthorizedResolution(
        "RES-1", "specification", "lead-engineer", "calculation-authority-grant-1",
        "accept the equal-flow specification over the supplied exit mass flow")
    resolved = impl.execute_capability(eq_spec, conflict_inputs, resolution)
    row("C6.pos", "C6", "positive",
        "an authorized resolution allows execution and is recorded in the result",
        {"executed": True, "resolution_selects": "specification"},
        {"executed": resolved["executed"],
         "resolution_selects": resolved.get("resolution_selects"),
         "conflicts_resolved_by": resolved.get("conflicts_resolved_by"),
         "result_N": resolved["result_N"]},
        resolved["executed"] is True
        and resolved.get("resolution_selects") == "specification"
        and resolved.get("conflicts_resolved_by") == "RES-1", CODE,
        "cannot prove the resolution was technically correct, only that it is recorded")

    consistent = impl.execute_capability(
        eq_spec, thrust_inputs({"mdot_e": (180.0, "kg/s")}))
    row("C6.bound", "C6", "boundary",
        "the same assumption with consistent inputs raises no conflict",
        {"executed": True, "conflicts_resolved_by": None},
        {"executed": consistent["executed"],
         "conflicts_resolved_by": consistent.get("conflicts_resolved_by"),
         "result_N": consistent["result_N"]},
        consistent["executed"] is True
        and consistent.get("conflicts_resolved_by") is None, ANALYTIC,
        "shows the gate is conditional, not a blanket refusal")

    bad_units = impl.execute_capability(FULL_SPEC, thrust_inputs({"mdot_e": (183.6, "kg")}))
    row("C5.neg", "C5", "negative",
        "a dimensional input failure blocks execution before any term runs",
        {"executed": False, "reason": "dimensional-input-failure", "result_N": None},
        {"executed": bad_units["executed"], "reason": bad_units.get("reason"),
         "result_N": bad_units["result_N"]},
        bad_units["executed"] is False
        and bad_units.get("reason") == "dimensional-input-failure", CODE,
        "cannot prove all unit errors are caught, only declared-dimension mismatches")

    # dimensions cannot discriminate a same-dimension omission -- corrected wording
    full_dimension = full["result_dimension"]
    hypothetical_truncated = oracle.FROZEN_WITNESSES["no-pressure"]
    row("C5.dim", "C5", "boundary",
        "dimensions cannot detect a same-dimension omission; the term registry can",
        {"dimensions_discriminate": False, "registry_discriminates": True},
        {"full_dimension": full_dimension,
         "truncated_value_if_it_had_run": hypothetical_truncated,
         "dimensions_discriminate": False,
         "registry_discriminates": nop.get("reason") == "required-term-missing"},
        nop.get("reason") == "required-term-missing", ANALYTIC,
        "dimensional checking still catches unit/type errors; only sufficiency is refuted")


# ==========================================================================
# C7 / R08 -- property-aware presence
# ==========================================================================

RULES = (
    impl.PresenceBearingRule("air-temperature-c", "no-bearing"),
    impl.PresenceBearingRule("subject-detection-count", "both"),
)

WINDOW = (T("2026-09-01T00:00:00+00:00"), T("2026-09-02T00:00:00+00:00"))
AT = T("2026-09-01T12:00:00+00:00")

PRESENCE_CASES = {
    "temperature-zero-no-bearing": impl.PresenceObservation(
        "PO-1", "PS1", "air-temperature-c", "zero", AT, "temperature measured 0 C"),
    "detection-count-zero-bears": impl.PresenceObservation(
        "PO-2", "PS2", "subject-detection-count", "zero", AT, "no detections in window"),
    "detection-count-nonzero-bears": impl.PresenceObservation(
        "PO-3", "PS3", "subject-detection-count", "nonzero", AT, "detections recorded"),
    "explicit-absence": impl.PresenceObservation(
        "PO-4", "PS4", "removal-record", "explicit-absence", AT, "machine removed"),
    "explicit-presence": impl.PresenceObservation(
        "PO-5", "PS5", "installation-record", "explicit-presence", AT, "machine installed"),
}


def rule_c7():
    observations = tuple(PRESENCE_CASES.values())
    for label, observation in sorted(PRESENCE_CASES.items()):
        result = impl.resolve_presence(observations, RULES, observation.subject, *WINDOW)
        expected = oracle.EXPECTED_PRESENCE[label]
        case = "review-regression" if label == "temperature-zero-no-bearing" else "positive"
        rid = "R08" if label == "temperature-zero-no-bearing" else "C7.pos.%s" % label
        row(rid, "C7", case,
            "presence for %s" % label, expected,
            {"verdict": result["verdict"], "ignored": result["ignored_observations"]},
            result["verdict"] == expected, SYNTHETIC,
            "cannot prove real sensors declare their bearing rule")

    for label, subject in (("missing-sample", "PS8"), ("unloaded-partition", "PS9")):
        result = impl.resolve_presence(observations, RULES, subject, *WINDOW)
        row("C7.bound.%s" % label, "C7", "boundary",
            "an unobserved subject is unknown, never absent",
            oracle.EXPECTED_PRESENCE[label], result["verdict"],
            result["verdict"] == oracle.EXPECTED_PRESENCE[label], SYNTHETIC,
            "cannot prove the observation set was complete for that window")

    undeclared = impl.resolve_presence(
        (impl.PresenceObservation("PO-X", "PS7", "vibration-rms", "zero", AT, "zero rms"),),
        RULES, "PS7", *WINDOW)
    row("C7.neg", "C7", "negative",
        "a property with no declared bearing rule cannot produce absence",
        {"verdict": "unknown", "ignored_count": 1},
        {"verdict": undeclared["verdict"],
         "ignored_count": len(undeclared["ignored_observations"])},
        undeclared["verdict"] == "unknown"
        and len(undeclared["ignored_observations"]) == 1, SYNTHETIC,
        "cannot prove that ignoring the reading is the right operational policy")


# ==========================================================================
# C8 / R09 -- explicit current-state relations
# ==========================================================================

def rule_c8():
    cases = {
        "P1-sept15-known-oct2": (T("2026-09-15T00:00:00+00:00"),
                                 T("2026-10-02T00:00:00+00:00"), "observed",
                                 "Cell-A", "M17-O1"),
        "P2-oct1-0030-known-oct2": (T("2026-10-01T00:30:00+00:00"),
                                    T("2026-10-02T00:00:00+00:00"), "observed",
                                    "Cell-A", "M17-O1"),
        "P3-oct1-0030-known-oct6": (T("2026-10-01T00:30:00+00:00"),
                                    T("2026-10-06T00:00:00+00:00"), "observed",
                                    "Cell-B", "M17-O2"),
        "P4-planned-layer": (T("2026-09-15T00:00:00+00:00"),
                             T("2026-10-06T00:00:00+00:00"), "planned",
                             "Cell-A", "M17-P1"),
    }
    for name in sorted(cases):
        valid_at, known_at, layer, location, claim_id = cases[name]
        result = impl.project_state(M17_CLAIMS, M17_RELATIONS, "Machine-17",
                                    valid_at=valid_at, known_at=known_at, layer=layer)
        row("C8.pos.%s" % name, "C8", "positive",
            "bitemporal projection with an explicit relation named",
            {"status": "determined", "location": location, "claim": claim_id},
            {"status": result["status"], "location": result.get("location"),
             "claim": result.get("claim"),
             "selection_basis": result.get("selection_basis")},
            result["status"] == "determined" and result.get("location") == location
            and result.get("claim") == claim_id, SYNTHETIC,
            "cannot prove real records would carry the transition relation")

    unqualified = impl.project_state(M17_CLAIMS, M17_RELATIONS, "Machine-17")
    row("C8.bound", "C8", "boundary",
        "an unqualified question is not answered with a guessed latest value",
        {"status": "undetermined", "reason": "request-qualification"},
        {"status": unqualified["status"], "reason": unqualified["reason"],
         "missing": unqualified["missing_qualifiers"]},
        unqualified["status"] == "undetermined"
        and unqualified["reason"] == "request-qualification", CODE,
        "cannot prove a real interface would ask rather than default")

    no_relation = impl.project_state(M17_CLAIMS, (M17_RELATIONS[1],), "Machine-17",
                                     valid_at=T("2026-10-01T00:30:00+00:00"),
                                     known_at=T("2026-10-06T00:00:00+00:00"),
                                     layer="observed")
    row("R09", "C8", "review-regression",
        "R09: two incompatible claims at different valid times silently selected the later",
        {"status": "conflict", "members": ["M17-O1", "M17-O2"]},
        {"status": no_relation["status"], "members": no_relation.get("members"),
         "reason": no_relation.get("reason")},
        no_relation["status"] == "conflict"
        and no_relation.get("members") == ["M17-O1", "M17-O2"], SYNTHETIC,
        "cannot prove every missing-relation shape yields conflict, only this one")

    with_relation = impl.project_state(M17_CLAIMS, M17_RELATIONS, "Machine-17",
                                       valid_at=T("2026-10-01T00:30:00+00:00"),
                                       known_at=T("2026-10-06T00:00:00+00:00"),
                                       layer="observed")
    row("C8.neg", "C8", "negative",
        "adding the transition relation resolves the same conflict and names it",
        {"status": "determined", "claim": "M17-O2",
         "authorizing_relations": ["REL-T1"]},
        {"status": with_relation["status"], "claim": with_relation.get("claim"),
         "authorizing_relations": with_relation.get("authorizing_relations")},
        with_relation["status"] == "determined"
        and with_relation.get("authorizing_relations") == ["REL-T1"], SYNTHETIC,
        "the relation is asserted by the fixture, not derived from evidence")

    NOTES.append(
        "Fixture consequence of C8/R09: the frozen v1.0 §5.1 fixture had no explicit "
        "relation between M17-O1 and M17-O2, so under the corrected rule it yields a "
        "conflict rather than Cell-B/C5. v1.1 adds REL-T1 (transition) and models the "
        "correction as REL-C1. The v1.0 required projections are reproducible only "
        "because that relation is now stated; this is a gap in the frozen fixture, not "
        "a defect in the corrected rule.")


# ==========================================================================
# C9 / R10 -- scoped release
# ==========================================================================

def rule_c9():
    violating = impl.evaluate_clearance_condition(GRAPH, 12.0, 10.5, 0.2)
    control = impl.evaluate_clearance_condition(GRAPH, 12.0, 12.5, 0.2)
    row("C9.pos", "C9", "positive",
        "the clearance condition returns a scoped washer verdict with its path",
        {"clearance": -1.5, "verdict": "violated", "scope_is_washer_only": True},
        {"clearance": violating["derived_clearance_mm"], "verdict": violating["verdict"],
         "scope": violating["scope"], "paths": violating["explanation_paths"]},
        oracle.close(violating["derived_clearance_mm"], -1.5)
        and violating["verdict"] == "violated"
        and "washer fit only" in violating["scope"], ANALYTIC,
        "one condition only; says nothing about the rest of the assembly")

    row("C9.neg", "C9", "negative", "the 12.5 mm control satisfies the same condition",
        {"clearance": 0.5, "verdict": "satisfied"},
        {"clearance": control["derived_clearance_mm"], "verdict": control["verdict"]},
        oracle.close(control["derived_clearance_mm"], 0.5)
        and control["verdict"] == "satisfied", ANALYTIC,
        "still only the washer condition")

    washer_only = impl.evaluate_assembly_release(
        ASSEMBLY_CRITERIA, {"washer-fit-clearance": control["verdict"]})
    row("R10", "C9", "review-regression",
        "R10: a washer-only pass reported whole-assembly release as unblocked",
        {"release": "undetermined", "unevaluated_count": 6},
        {"release": washer_only["release"],
         "criteria_unevaluated": washer_only["criteria_unevaluated"],
         "release_blocked": washer_only["release_blocked"]},
        washer_only["release"] == "undetermined"
        and len(washer_only["criteria_unevaluated"]) == 6, ANALYTIC,
        "cannot prove the criteria registry lists every real release requirement")

    everything = {name: "satisfied" for name in ASSEMBLY_CRITERIA}
    permitted = impl.evaluate_assembly_release(ASSEMBLY_CRITERIA, everything)
    blocked = impl.evaluate_assembly_release(
        ASSEMBLY_CRITERIA, dict(everything, **{"stress-fatigue-evaluation": "violated"}))
    waived = impl.evaluate_assembly_release(
        ASSEMBLY_CRITERIA, {k: "satisfied" for k in ASSEMBLY_CRITERIA
                            if k != "approved-supplier"},
        waivers={"approved-supplier": {"authorized": True}})
    row("C9.bound", "C9", "boundary",
        "release takes three distinct dispositions across the same registry",
        {"all_satisfied": "permitted", "one_violated": "blocked",
         "one_waived": "permitted"},
        {"all_satisfied": permitted["release"], "one_violated": blocked["release"],
         "one_waived": waived["release"], "waived": waived["criteria_waived"]},
        permitted["release"] == "permitted" and blocked["release"] == "blocked"
        and waived["release"] == "permitted", ANALYTIC,
        "cannot prove the waiver was legitimately authorized")


# ==========================================================================
# retained core -- intervals, accounting, normative, uncertainty
# ==========================================================================

def retained_core():
    base = datetime(2026, 1, 1, tzinfo=timezone.utc)
    points = [base + timedelta(hours=i) for i in range(5)]
    intervals = [(points[a], points[b]) for a in range(5) for b in range(5) if a < b]
    exactly_one = agreement = pairs = 0
    for a1, a2 in intervals:
        for b1, b2 in intervals:
            pairs += 1
            holding = oracle.holding_relations(a1, a2, b1, b2)
            if len(holding) == 1:
                exactly_one += 1
                if holding == [interval_relation(a1, a2, b1, b2)]:
                    agreement += 1
    row("CORE.intervals", "core", "positive",
        "exactly one frozen relation holds per ordered pair and the implementation agrees",
        {"pairs": pairs, "exactly_one": pairs, "agreement": pairs},
        {"pairs": pairs, "exactly_one": exactly_one, "agreement": agreement},
        exactly_one == pairs and agreement == pairs, ANALYTIC,
        "exhaustive only over integer endpoints 0-4")

    obligations = tuple(impl.Obligation("OB-%02d" % i, True, i % 5, "WIT-%02d" % i)
                        for i in range(64))
    accounting = impl.project_obligations(obligations, oracle.PRESENTATION_BUDGET,
                                          "severity-then-id", "1.0", GRAPH.version)
    expected = oracle.expected_accounting(64, oracle.PRESENTATION_BUDGET)
    row("CORE.accounting", "core", "positive",
        "all 64 witnesses retained while presentation is bounded to 8",
        expected,
        {k: accounting[k] for k in ("semantic_total", "displayed", "suppressed",
                                    "display_is_complete_account")},
        accounting["semantic_total"] == 64 and accounting["suppressed"] == 56
        and accounting["display_is_complete_account"] is False
        and len(accounting["retained_witnesses"]) == 64, ANALYTIC,
        "counting result; says nothing about a usable display")

    grid_wrong = []
    for key, expected_verdict in sorted(oracle.EXPECTED_NORMATIVE.items(), key=lambda kv: str(kv[0])):
        actual = impl.evaluate_normative(*key)["verdict"]
        if actual != expected_verdict:
            grid_wrong.append("%s|%s|%s" % key)
    row("CORE.normative", "core", "positive",
        "the 27-row normative grid is evaluated, not tabulated",
        {"mismatches": []}, {"mismatches": grid_wrong},
        not grid_wrong, ANALYTIC, "semantic controls; not attributed to the directives")

    waive_wrong = []
    for (authorized, scope), (verdict, change) in sorted(oracle.EXPECTED_WAIVE.items()):
        result = impl.evaluate_normative("waive", "unknown", None,
                                         waiver={"authorized": authorized,
                                                 "scope_matches": scope})
        if result["verdict"] != verdict or result["changes_target_obligation"] != change:
            waive_wrong.append("%s|%s" % (authorized, scope))
    row("CORE.waive", "core", "positive",
        "only an authorized in-scope waiver changes the target obligation",
        {"mismatches": []}, {"mismatches": waive_wrong}, not waive_wrong, ANALYTIC,
        "generic semantic control")

    budget = impl.propagate_uncertainty(oracle.FROZEN_INPUTS, oracle.FROZEN_U, {}, 0.0)
    numeric = oracle.numeric_variance(oracle.FROZEN_INPUTS, oracle.FROZEN_U, {}, 0.0)
    row("CORE.uncertainty", "core", "positive",
        "two differently-derived Jacobians give the frozen variance",
        {"variance": oracle.FROZEN_VARIANCE_INDEPENDENT_N2,
         "u_F": oracle.FROZEN_U_F_N},
        {"analytic_variance": budget["variance_N2"], "numeric_variance": numeric,
         "u_F": budget["u_F_N"]},
        oracle.close(budget["variance_N2"], oracle.FROZEN_VARIANCE_INDEPENDENT_N2)
        and oracle.close(numeric, oracle.FROZEN_VARIANCE_INDEPENDENT_N2)
        and oracle.close(budget["u_F_N"], oracle.FROZEN_U_F_N), ANALYTIC,
        "independence is a declared fixture assumption, not a measured property")

    with_cov = impl.propagate_uncertainty(
        oracle.FROZEN_INPUTS, oracle.FROZEN_U,
        {("p_e", "p_0"): oracle.FROZEN_COV_PE_P0}, 0.0)
    row("CORE.covariance", "core", "negative",
        "a declared covariance changes the variance by the frozen cross term",
        {"cross": oracle.FROZEN_CROSS_TERM_N2,
         "variance": oracle.FROZEN_VARIANCE_WITH_COV_N2},
        {"cross": with_cov["cross_term_N2"], "variance": with_cov["variance_N2"]},
        oracle.close(with_cov["cross_term_N2"], oracle.FROZEN_CROSS_TERM_N2)
        and oracle.close(with_cov["variance_N2"], oracle.FROZEN_VARIANCE_WITH_COV_N2),
        ANALYTIC, "one covariance pair only")

    full_result = impl.execute_capability(FULL_SPEC, thrust_inputs())["result_N"]
    for index, spec_row in enumerate(oracle.FROZEN_DISCREPANCY_ROWS, start=1):
        modelled = (full_result if spec_row["model"] == "full"
                    else oracle.FROZEN_WITNESSES["no-pressure"])
        decision = impl.discrepancy_decision(spec_row["y"], spec_row["u_y"], modelled,
                                             budget["u_F_N"], 0.0, 2.0, 0.0)
        row("CORE.discrepancy.%d" % index, "core", "positive",
            "uncertainty reaches the discrepancy decision (%s, u_y=%s)"
            % (spec_row["model"], spec_row["u_y"]),
            {"abs_D": spec_row["abs_D"], "limit": spec_row["limit"],
             "established": spec_row["established"]},
            {"abs_D": decision["abs_difference_N"],
             "limit": decision["decision_limit_N"],
             "established": decision["discrepancy_established"]},
            oracle.close(decision["abs_difference_N"], spec_row["abs_D"])
            and oracle.close(decision["decision_limit_N"], spec_row["limit"])
            and decision["discrepancy_established"] == spec_row["established"],
            ANALYTIC,
            "the truncated model is a HYPOTHETICAL value; v1.1 refuses to execute it")


def interval_relation(a_start, a_end, b_start, b_end):
    """Overlap-measure construction, deliberately not the frozen predicate table."""
    if not (a_start < a_end and b_start < b_end):
        raise ValueError("intervals must satisfy start < end")
    overlap_start, overlap_end = max(a_start, b_start), min(a_end, b_end)
    if not overlap_start < overlap_end:
        if a_end == b_start:
            return "meets"
        if a_start == b_end:
            return "met-by"
        return "before" if a_end < b_start else "after"

    def sign(left, right):
        return -1 if left < right else (0 if left == right else 1)
    table = {(0, 0): "equals", (0, -1): "starts", (0, 1): "started-by",
             (-1, 0): "finished-by", (1, 0): "finishes", (-1, -1): "overlaps",
             (1, 1): "overlapped-by", (-1, 1): "contains", (1, -1): "during"}
    return table[(sign(a_start, b_start), sign(a_end, b_end))]


# ==========================================================================
# integrity
# ==========================================================================

def module_imports(source: str) -> set:
    found = set()
    for node in ast.walk(ast.parse(source)):
        if isinstance(node, ast.Import):
            for alias in node.names:
                found.add(alias.name.split(".")[0])
        elif isinstance(node, ast.ImportFrom) and node.module:
            found.add(node.module.split(".")[0])
    return found


def run_integrity():
    impl_source = (Path(__file__).parent / "supp_impl_v1_1.py").read_text(encoding="utf-8")
    oracle_source = (Path(__file__).parent / "supp_oracle_v1_1.py").read_text(encoding="utf-8")
    imports_impl = "supp_impl_v1_1" in module_imports(oracle_source)
    imports_oracle = "supp_oracle_v1_1" in module_imports(impl_source)
    borrowed = sorted(name for name, value in vars(oracle).items()
                      if callable(value)
                      and getattr(value, "__module__", None) == "supp_impl_v1_1")
    row("I1", "integrity", "positive",
        "producer and oracle share no import and no callable object",
        {"oracle_imports_impl": False, "impl_imports_oracle": False, "borrowed": []},
        {"oracle_imports_impl": imports_impl, "impl_imports_oracle": imports_oracle,
         "borrowed": borrowed},
        not imports_impl and not imports_oracle and not borrowed, CODE,
        "import-graph independence; not semantic independence of the two models")

    control = module_imports("from supp_impl_v1_1 import execute_capability\n")
    row("I2", "integrity", "negative", "the import scanner fires when a cross-import exists",
        {"detects": True}, {"found": sorted(control)},
        "supp_impl_v1_1" in control, CODE,
        "positive control for I1 only")

    baseline = impl.execute_capability(FULL_SPEC, thrust_inputs())["result_N"]
    insensitive = [s for s in oracle.INPUT_ORDER
                   if impl.execute_capability(
                       FULL_SPEC, thrust_inputs(
                           {s: (oracle.FROZEN_INPUTS[s] * 1.01, UNITS[s])}))["result_N"]
                   == baseline]
    row("I3", "integrity", "positive", "every declared thrust input is load-bearing",
        {"insensitive": []}, {"insensitive": insensitive}, not insensitive, SYNTHETIC,
        "one-percent perturbation only")

    counts = {}
    for q in oracle.OBLIGATION_COUNTS:
        obligations = tuple(impl.Obligation("OB-%02d" % i, True, i % 5, "WIT-%02d" % i)
                            for i in range(q))
        result = impl.project_obligations(obligations, oracle.PRESENTATION_BUDGET,
                                          "severity-then-id", "1.0", GRAPH.version)
        counts[str(q)] = (result["semantic_total"] == q
                          and len(result["retained_witnesses"]) == q)
    row("I4", "integrity", "positive",
        "the q-witness lower bound holds at q = 1, 4, 16 and 64",
        {"all": True}, {"per_q": counts, "all": all(counts.values())},
        all(counts.values()), ANALYTIC,
        "holds for independent obligations with unique necessary witnesses")


# ==========================================================================
# entry point
# ==========================================================================

def main() -> int:
    impl.reset_counters()
    rule_c1()
    rule_c2()
    rule_c3()
    rule_c4()
    rule_c5_c6()
    rule_c7()
    rule_c8()
    rule_c9()
    retained_core()
    instrumentation = impl.snapshot_counters()
    run_integrity()

    failed = [item for item in ROWS if item["verdict"] == "fail"]
    by_rule, by_class = {}, {}
    for item in ROWS:
        bucket = by_rule.setdefault(item["rule"], {"pass": 0, "fail": 0})
        bucket[item["verdict"]] += 1
        by_class[item["evidence_class"]] = by_class.get(item["evidence_class"], 0) + 1

    regressions = sorted(item["id"] for item in ROWS
                         if item["case"] == "review-regression")

    print(json.dumps({
        "suite": "stage4-corrective-supplemental-v1.1",
        "spec": oracle.SPEC_ID,
        "rows": sorted(ROWS, key=lambda item: item["id"]),
        "totals": {"rows": len(ROWS), "passed": len(ROWS) - len(failed),
                   "failed": len(failed)},
        "by_rule": {k: by_rule[k] for k in sorted(by_rule)},
        "rows_by_evidence_class": {k: by_class[k] for k in sorted(by_class)},
        "review_regression_rows": regressions,
        "failed_ids": sorted(item["id"] for item in failed),
        "instrumentation": jsafe(instrumentation),
        "notes": sorted(set(NOTES)),
        "bounded_interpretation":
            "Conformance of a corrected apparatus to authored fixtures plus retained "
            "source text. Establishes no design adequacy, no human property, no physical "
            "validity beyond the declared equation and inputs, and no certification.",
    }, indent=2, sort_keys=True))
    return 0 if not failed else 1


if __name__ == "__main__":
    raise SystemExit(main())
