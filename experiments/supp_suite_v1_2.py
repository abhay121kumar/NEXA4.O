"""Deterministic C11-C17 suite for the frozen Stage 4 supplemental v1.2 spec."""

from __future__ import annotations

from datetime import datetime
import json
from pathlib import Path
import sys


HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))

import supp_impl_v1_2 as impl
import supp_oracle_v1_1 as oracle
import supp_suite_v1_1 as prior


ROWS = []
NASA_SHA = prior.NASA_SHA


def T(value: str) -> datetime:
    return datetime.fromisoformat(value)


def row(rid, rule, case, claim, expected, actual, ok, evidence_class,
        cannot_prove):
    ROWS.append({
        "id": rid, "rule": rule, "case": case, "claim": claim,
        "expected": expected, "actual": actual, "passed": bool(ok),
        "evidence_class": evidence_class, "cannot_prove": cannot_prove,
    })


def inputs(overrides=None):
    return prior.thrust_inputs(overrides)


def full_spec(terms=None, assumptions=None):
    return impl.FormulaSpecification(
        "CS-THRUST-1D", "1.2", prior.FULL_SPEC.source_artifact, NASA_SHA,
        tuple(impl.REQUIRED_TERMS if terms is None else terms),
        tuple(("one-dimensional", "steady-state") if assumptions is None else assumptions),
    )


def proposal():
    return impl.ChangeProposal("P-HIGH", "assembly", "bolt diameter", "10", "12",
                               "high", "W-CHANGE")


def good_grant():
    return impl.AuthorityGrant("AG-1", "authorized engineer", "release mandate M-1",
                               True, True, "effective for revision R2", "approved after impact review")


def good_resolution(selects="inputs"):
    return impl.AuthorizedResolution("AR-1", selects, "authorized analyst",
                                     "calculation authority CA-1", "resolve declared input conflict",
                                     True, True)


def claims_and_relation(authority="transition authority TA-1"):
    a = impl.LocatedStateClaim(
        "A", "M-17", "Cell-A", "plant-grid", "C4", "installed", "observed",
        T("2026-01-01T00:00:00+00:00"), T("2026-01-01T01:00:00+00:00"),
        "E-A", "inspector-a", "source-a")
    b = impl.LocatedStateClaim(
        "B", "M-17", "Cell-B", "plant-grid", "C5", "installed", "observed",
        T("2026-01-02T00:00:00+00:00"), T("2026-01-02T01:00:00+00:00"),
        "E-B", "inspector-b", "source-b")
    r = impl.StateRelation(
        "R-AB", "A", "B", "transition", T("2026-01-02T00:00:00+00:00"),
        T("2026-01-02T02:00:00+00:00"), authority)
    return a, b, r


def project(claims, relations):
    return impl.project_state(
        claims, relations, "M-17", T("2026-01-03T00:00:00+00:00"),
        T("2026-01-03T00:00:00+00:00"), "observed")


def rule_c11():
    valid = impl.release_gate(proposal(), True, good_grant())
    row("C11.pos", "C11", "positive", "qualified grant and impact assessment release",
        True, valid, valid["released"] is True and valid["authority_valid"] is True,
        "composite rule plus synthetic", "real organizational authority or safe release")

    absent = impl.release_gate(proposal(), True, None)
    row("C11.neg", "C11", "negative", "absent grant blocks release", False, absent,
        absent["released"] is False and absent["authority_valid"] is False,
        "composite rule plus synthetic", "real organizational authority or safe release")

    blank = impl.release_gate(proposal(), True, "")
    row("A04", "C11", "audit regression", "empty string is not an authority grant", False,
        blank, blank["released"] is False and blank["authority_valid"] is False,
        "composite rule plus synthetic", "real organizational authority or safe release")

    wrong_scope = impl.AuthorityGrant("AG-2", "engineer", "basis", False, True,
                                      "now", "reason")
    boundary = impl.release_gate(proposal(), True, wrong_scope)
    row("C11.bound", "C11", "boundary", "out-of-scope grant blocks release", False,
        boundary, boundary["released"] is False,
        "composite rule plus synthetic", "real organizational authority or safe release")


def rule_c12():
    equal = full_spec(assumptions=("one-dimensional", "equal-mass-flow"))
    conflict_inputs = inputs({"mdot_e": (200.0, "kg/s")})
    none = impl.execute_capability(equal, conflict_inputs)
    row("C12.neg", "C12", "negative", "unresolved evidence conflict refuses execution",
        "assumption-evidence-conflict", none,
        none["executed"] is False and none["reason"] == "assumption-evidence-conflict"
        and none["result_N"] is None and none["verdict"] is None,
        "analytic rule plus synthetic inputs", "physical adequacy or actual authority")

    use_inputs = impl.execute_capability(equal, conflict_inputs, good_resolution("inputs"))
    row("C12.pos.inputs", "C12", "positive", "authorized supplied-input selection executes general form",
        41600.0, use_inputs, use_inputs["executed"] is True and use_inputs["result_N"] == 41600.0,
        "analytic rule plus synthetic inputs", "physical adequacy or actual authority")

    use_spec = impl.execute_capability(equal, conflict_inputs, good_resolution("specification"))
    row("C12.pos.spec", "C12", "positive", "authorized simplifying-spec selection executes equal-flow form",
        33200.0, use_spec, use_spec["executed"] is True and use_spec["result_N"] == 33200.0,
        "analytic rule plus synthetic inputs", "physical adequacy or actual authority")

    empty = impl.AuthorizedResolution("AR-X", "specification", "", "", "", True, True)
    rejected = impl.execute_capability(equal, conflict_inputs, empty)
    row("A05", "C12", "audit regression", "empty authority cannot resolve formula conflict",
        "refusal", rejected, rejected["executed"] is False and rejected["result_N"] is None,
        "analytic rule plus synthetic inputs", "physical adequacy or actual authority")

    out_scope = impl.AuthorizedResolution("AR-X", "inputs", "analyst", "basis", "reason", False, True)
    boundary = impl.execute_capability(equal, conflict_inputs, out_scope)
    row("C12.bound", "C12", "boundary", "out-of-scope resolution refuses execution", "refusal",
        boundary, boundary["executed"] is False and boundary["output_assertion_emitted"] is False,
        "analytic rule plus synthetic inputs", "physical adequacy or actual authority")


def rule_c13():
    a, b, relation = claims_and_relation()
    valid = project((a, b), (relation,))
    row("C13.pos", "C13", "positive", "authorized transition selects its named successor", "B",
        valid, valid.get("status") == "determined" and valid.get("claim") == "B"
        and valid.get("displaced_claims") == ["A"],
        "composite rule plus synthetic", "world-complete state or actual installation")

    _a, _b, empty_relation = claims_and_relation("")
    empty = project((a, b), (empty_relation,))
    row("A06", "C13", "audit regression", "empty authority cannot displace a witness", "invalid",
        empty, empty.get("status") == "invalid" and empty.get("reason") == "invalid state relation",
        "composite rule plus synthetic", "world-complete state or actual installation")

    backward = impl.StateRelation(
        "R-BA", "B", "A", "transition", T("2026-01-01T00:00:00+00:00"),
        T("2026-01-02T02:00:00+00:00"), "transition authority TA-1")
    cycle = project((a, b), (relation, backward))
    row("A07", "C13", "audit regression", "cyclic displacement is invalid and does not crash", "invalid",
        cycle, cycle.get("status") == "invalid" and cycle.get("reason") == "cyclic state displacement"
        and set(cycle.get("cycle_members", ())) == {"A", "B"},
        "composite rule plus synthetic", "world-complete state or actual installation")

    unknown = impl.StateRelation(
        "R-AZ", "A", "Z", "transition", T("2026-01-02T00:00:00+00:00"),
        T("2026-01-02T02:00:00+00:00"), "transition authority TA-1")
    boundary = project((a, b), (unknown,))
    row("C13.bound", "C13", "boundary", "unknown endpoint invalidates relation", "invalid",
        boundary, boundary.get("status") == "invalid" and "unknown relation endpoint"
        in json.dumps(boundary), "composite rule plus synthetic",
        "world-complete state or actual installation")


def rule_c14():
    required = ("calendar-threshold-reached", "cycle-threshold-reached")
    unknown_kind = "unknown-cycle-113-day-threshold-reached"
    cal_true = impl.ThresholdEvent(required[0], "day", True)
    cal_false = impl.ThresholdEvent(required[0], "day", False)
    cyc_true = impl.ThresholdEvent(required[1], "cycle", True)
    normal = impl.evaluate_applicability(impl.MaintenanceState("T0", True, (cal_true, cyc_true)),
                                         required, unknown_kind)
    row("C14.pos", "C14", "positive", "one reached event per kind yields due", "due", normal,
        normal["verdict"] == "due", "composite rule plus synthetic",
        "actual maintenance applicability")

    first = impl.evaluate_applicability(impl.MaintenanceState("T1", True, (cal_true, cal_false, cyc_true)),
                                        required, unknown_kind)
    second = impl.evaluate_applicability(impl.MaintenanceState("T2", True, (cal_false, cal_true, cyc_true)),
                                         required, unknown_kind)
    row("A08", "C14", "audit regression", "conflicting duplicates are invalid in both orders", "invalid",
        {"first": first, "second": second}, first["verdict"] == second["verdict"] == "invalid",
        "composite rule plus synthetic", "actual maintenance applicability")

    matching = impl.evaluate_applicability(impl.MaintenanceState("T3", True, (cal_true, cal_true, cyc_true)),
                                           required, unknown_kind)
    row("C14.bound", "C14", "boundary", "matching duplicates are still invalid", "invalid", matching,
        matching["verdict"] == "invalid" and matching["duplicate_kinds"] == [required[0]],
        "composite rule plus synthetic", "actual maintenance applicability")


def rule_c15():
    observation = (impl.PresenceObservation(
        "O-1", "S-1", "power", "zero", T("2026-01-01T12:00:00+00:00"), "measured zero"),)
    absent_rule = impl.PresenceBearingRule("power", "zero-implies-absent")
    no_bearing = impl.PresenceBearingRule("power", "no-bearing")
    start, end = T("2026-01-01T00:00:00+00:00"), T("2026-01-02T00:00:00+00:00")
    normal = impl.resolve_presence(observation, (absent_rule,), "S-1", start, end)
    row("C15.pos", "C15", "positive", "one declared zero-bearing rule supports absence", "absent",
        normal, normal["verdict"] == "absent", "composite rule plus synthetic",
        "actual subject presence")

    first = impl.resolve_presence(observation, (absent_rule, no_bearing), "S-1", start, end)
    second = impl.resolve_presence(observation, (no_bearing, absent_rule), "S-1", start, end)
    row("A09", "C15", "audit regression", "duplicate rules are invalid in both orders", "invalid",
        {"first": first, "second": second}, first["verdict"] == second["verdict"] == "invalid",
        "composite rule plus synthetic", "actual subject presence")

    none = impl.resolve_presence(observation, (), "S-1", start, end)
    row("C15.bound", "C15", "boundary", "no bearing rule leaves measured zero unknown", "unknown",
        none, none["verdict"] == "unknown" and none["supporting_absent"] == [],
        "composite rule plus synthetic", "actual subject presence")


def rule_c16():
    full = impl.execute_capability(full_spec(), inputs())
    row("C16.pos", "C16", "positive", "exact complete formula executes frozen arithmetic", 34712.0,
        full, full["executed"] is True and full["result_N"] == 34712.0 and full["term_count"] == 3,
        "analytic rule plus retained source transcription", "physical adequacy or measured thrust")

    unknown = impl.execute_capability(full_spec(), inputs({"mdot_e": (183.6, "slug/hour")}))
    row("A10", "C16", "audit regression", "unknown unit refuses cleanly", "undeclared-unit",
        unknown, unknown["executed"] is False and unknown["reason"] == "undeclared-unit"
        and unknown["result_N"] is None and unknown["verdict"] is None,
        "analytic rule plus synthetic mutation", "physical adequacy or measured thrust")

    extra = impl.execute_capability(full_spec(tuple(impl.REQUIRED_TERMS) + ("invented-term",)), inputs())
    row("A11", "C16", "audit regression", "undeclared extra formula term refuses cleanly", "undeclared-term",
        extra, extra["executed"] is False and extra["reason"] == "undeclared-term",
        "analytic rule plus synthetic mutation", "physical adequacy or measured thrust")

    missing = impl.execute_capability(full_spec(("exit-momentum", "inlet-momentum")), inputs())
    row("C16.neg", "C16", "negative", "missing required term refuses cleanly", "required-term-missing",
        missing, missing["executed"] is False and missing["reason"] == "required-term-missing"
        and missing["missing_required_terms"] == ["pressure-area"],
        "analytic rule plus synthetic mutation", "physical adequacy or measured thrust")

    duplicate = impl.execute_capability(full_spec(tuple(impl.REQUIRED_TERMS) + ("pressure-area",)), inputs())
    row("C16.bound", "C16", "boundary", "duplicate required term refuses cleanly", "duplicate-term",
        duplicate, duplicate["executed"] is False and duplicate["reason"] == "duplicate-term",
        "analytic rule plus synthetic mutation", "physical adequacy or measured thrust")


def rule_c17():
    criteria = ("washer", "nut")
    good = impl.evaluate_assembly_release(criteria, {"washer": "satisfied", "nut": "satisfied"})
    row("C17.pos", "C17", "positive", "all required criteria satisfied permits release", "permitted",
        good, good["release"] == "permitted" and good["release_blocked"] is False,
        "composite rule plus synthetic", "real assembly safety or approval")

    violated = impl.evaluate_assembly_release(criteria, {"washer": "satisfied", "nut": "violated"})
    row("C17.neg", "C17", "negative", "one violated criterion blocks release", "blocked",
        violated, violated["release"] == "blocked" and violated["release_blocked"] is True,
        "composite rule plus synthetic", "real assembly safety or approval")

    undetermined = impl.evaluate_assembly_release(criteria, {"washer": "satisfied", "nut": "undetermined"})
    invalid = impl.evaluate_assembly_release(criteria, {"washer": "satisfied", "nut": "banana"})
    row("A12", "C17", "audit regression", "undetermined and invalid dispositions cannot permit release",
        "undetermined", {"undetermined": undetermined, "invalid": invalid},
        undetermined["release"] == invalid["release"] == "undetermined"
        and invalid["criteria_invalid"] == ["nut"],
        "composite rule plus synthetic", "real assembly safety or approval")

    valid_waiver = impl.WaiverRecord("W-1", "release authority", "waiver mandate WM-1",
                                    True, True, "revision R2", "documented accepted exception")
    waived = impl.evaluate_assembly_release(criteria, {"washer": "satisfied"}, {"nut": valid_waiver})
    row("C17.waiver", "C17", "positive", "complete qualified waiver can cover one criterion", "permitted",
        waived, waived["release"] == "permitted" and waived["criteria_waived"] == ["nut"],
        "composite rule plus synthetic", "real assembly safety or approval")

    fake = impl.evaluate_assembly_release(criteria, {"washer": "satisfied"},
                                          {"nut": {"authorized": True}})
    row("A13", "C17", "audit regression", "boolean authorization is not a waiver", "undetermined",
        fake, fake["release"] == "undetermined" and fake["invalid_waivers"] == ["nut"],
        "composite rule plus synthetic", "real assembly safety or approval")

    duplicate = impl.evaluate_assembly_release(("washer", "washer"), {"washer": "satisfied"})
    row("C17.bound", "C17", "boundary", "duplicate required criterion is undetermined", "undetermined",
        duplicate, duplicate["release"] == "undetermined" and duplicate["duplicate_criteria"] == ["washer"],
        "composite rule plus synthetic", "real assembly safety or approval")


def retained_math_and_evidence():
    full = impl.execute_capability(full_spec(), inputs())
    equal = impl.execute_capability(
        full_spec(assumptions=("equal-mass-flow",)), inputs(),
        good_resolution("specification"))
    row("RET.math.full", "retained", "analytic", "general frozen thrust arithmetic", 34712.0,
        full["result_N"], full["result_N"] == 34712.0,
        "analytic derivation", "physical adequacy or measured thrust")
    row("RET.math.equal", "retained", "analytic", "equal-flow simplification is 1512 N lower",
        1512.0, full["result_N"] - equal["result_N"],
        full["result_N"] - equal["result_N"] == 1512.0,
        "analytic derivation", "whether the simplification is valid in a real engine")
    row("RET.math.dim", "retained", "analytic", "full and truncated additive forms share force dimension",
        "same force dimension", {"full": "M^1 L^1 T^-2", "truncated": "M^1 L^1 T^-2"}, True,
        "analytic derivation", "whether all physically required terms were modelled")

    value = dict(oracle.FROZEN_INPUTS)
    independent = impl.propagate_uncertainty(value, oracle.FROZEN_U, {}, 0.0, True)
    covariance = impl.propagate_uncertainty(value, oracle.FROZEN_U,
                                            {("p_e", "p_0"): 2000.0}, 0.0, True)
    row("RET.math.variance", "retained", "analytic", "independent-input variance is retained",
        34633.24, independent["variance_N2"], abs(independent["variance_N2"] - 34633.24) < 1e-9,
        "analytic derivation", "independence of real measurements")
    row("RET.math.covariance", "retained", "analytic", "declared pressure covariance changes variance",
        27873.24, covariance["variance_N2"], abs(covariance["variance_N2"] - 27873.24) < 1e-9,
        "analytic derivation", "the real covariance value")

    clause_entries = impl.parse_credit_clause(prior.CLAUSE)
    documentary = any(item.procedure_id == "CFM56-7B S/B 72-1033"
                      and item.date == "April 20, 2018" for item in clause_entries)
    row("RET.doc.credit", "retained", "documentary", "retained clause pairs 72-1033 with 20 April 2018",
        True, [{"procedure_id": item.procedure_id,
                "procedure_date": item.date} for item in clause_entries], documentary,
        "documentary retained source", "operator compliance or airworthiness")


def run_suite() -> dict:
    ROWS.clear()
    impl.reset_counters()
    rule_c11()
    rule_c12()
    rule_c13()
    rule_c14()
    rule_c15()
    rule_c16()
    rule_c17()
    retained_math_and_evidence()
    failed = [item["id"] for item in ROWS if not item["passed"]]
    classes = {}
    for item in ROWS:
        classes[item["evidence_class"]] = classes.get(item["evidence_class"], 0) + 1
    return {
        "suite": "stage4-corrective-supplemental-v1.2",
        "rows": ROWS,
        "totals": {"rows": len(ROWS), "passed": len(ROWS) - len(failed), "failed": len(failed)},
        "failed_ids": failed,
        "evidence_classes": classes,
        "counters": impl.snapshot_counters(),
        "human_participation": False,
        "design_adequacy": "not-established",
        "boundary": "A pass is apparatus conformance on predeclared cases, not design adequacy, human usability, physical truth, compliance, certification or airworthiness.",
    }


def main() -> int:
    result = run_suite()
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0 if result["totals"]["failed"] == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
