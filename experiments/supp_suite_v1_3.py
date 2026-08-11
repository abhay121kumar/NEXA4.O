"""Deterministic C18-C23 boundary-hardening suite."""

from __future__ import annotations

from datetime import datetime
import json
from pathlib import Path
import sys


HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import supp_impl_v1_3 as impl
import supp_suite_v1_2 as prior


ROWS = []


def T(value):
    return datetime.fromisoformat(value)


def row(rid, rule, case, claim, expected, actual, passed, cannot_prove):
    ROWS.append({
        "id": rid, "rule": rule, "case": case, "claim": claim,
        "expected": expected, "actual": actual, "passed": bool(passed),
        "evidence_class": "boundary rule plus synthetic input",
        "cannot_prove": cannot_prove,
    })


def rule_c18():
    good = impl.release_gate(prior.proposal(), True, prior.good_grant())
    row("C18.pos", "C18", "positive", "admitted proposal can reach qualified release gate",
        True, good, good["released"] is True and good["proposal_valid"] is True,
        "real authority, safe release, or complete Stage 3 proposal admission")
    blank = impl.ChangeProposal("", "", "", "", "", "high", "")
    rejected = impl.release_gate(blank, True, prior.good_grant())
    row("C18.reg", "C18", "regression", "blank proposal cannot release", False, rejected,
        rejected["released"] is False and rejected["proposal_valid"] is False,
        "real authority, safe release, or complete Stage 3 proposal admission")
    bad_class = impl.ChangeProposal("P", "S", "x", "1", "2", "banana", "E")
    boundary = impl.release_gate(bad_class, True, prior.good_grant())
    row("C18.bound", "C18", "boundary", "undeclared consequence class cannot release", False,
        boundary, boundary["released"] is False and boundary["proposal_valid"] is False,
        "real authority, safe release, or complete Stage 3 proposal admission")


def rule_c19():
    good = impl.evaluate_assembly_release(("washer", "nut"),
                                          {"washer": "satisfied", "nut": "satisfied"})
    row("C19.pos", "C19", "positive", "non-empty satisfied registry permits", "permitted",
        good, good["release"] == "permitted", "real assembly safety or checklist completeness")
    empty = impl.evaluate_assembly_release((), {})
    row("C19.reg", "C19", "regression", "empty registry cannot release", "undetermined",
        empty, empty["release"] == "undetermined" and empty["release_blocked"] is True,
        "real assembly safety or checklist completeness")
    extra = impl.evaluate_assembly_release(("washer",),
                                           {"washer": "satisfied", "unregistered": "satisfied"})
    row("C19.bound", "C19", "boundary", "unregistered disposition prevents release", "undetermined",
        extra, extra["release"] == "undetermined"
        and extra["extraneous_dispositions"] == ["unregistered"],
        "real assembly safety or checklist completeness")


def rule_c20():
    req = ("calendar-threshold-reached", "cycle-threshold-reached")
    unknown = "unknown-cycle-113-day-threshold-reached"
    good_state = impl.MaintenanceState("S1", True, (
        impl.ThresholdEvent(req[0], "day", False),
        impl.ThresholdEvent(req[1], "cycle", True)))
    good = impl.evaluate_applicability(good_state, req, unknown)
    row("C20.pos", "C20", "positive", "Boolean false remains not-yet-due", "not-yet-due",
        good, good["verdict"] == "not-yet-due", "actual maintenance applicability")
    string_state = impl.MaintenanceState("S2", True, (
        impl.ThresholdEvent(req[0], "day", "False"),
        impl.ThresholdEvent(req[1], "cycle", True)))
    string_result = impl.evaluate_applicability(string_state, req, unknown)
    row("C20.reg", "C20", "regression", "string False is invalid, not truthy", "invalid",
        string_result, string_result["verdict"] == "invalid", "actual maintenance applicability")
    integer_state = impl.MaintenanceState("S3", True, (
        impl.ThresholdEvent(req[0], "day", 1),
        impl.ThresholdEvent(req[1], "cycle", True)))
    integer_result = impl.evaluate_applicability(integer_state, req, unknown)
    row("C20.bound", "C20", "boundary", "integer one is not Boolean true", "invalid",
        integer_result, integer_result["verdict"] == "invalid", "actual maintenance applicability")


def presence_inputs(value_kind="zero", bearing="zero-implies-absent", naive=False):
    stamp = T("2026-01-01T12:00:00" if naive else "2026-01-01T12:00:00+00:00")
    observation = (impl.PresenceObservation("O", "S", "power", value_kind, stamp, "sample"),)
    rules = (impl.PresenceBearingRule("power", bearing),)
    start = T("2026-01-01T00:00:00+00:00")
    end = T("2026-01-02T00:00:00+00:00")
    return observation, rules, start, end


def rule_c21():
    obs, rules, start, end = presence_inputs()
    good = impl.resolve_presence(obs, rules, "S", start, end)
    row("C21.pos", "C21", "positive", "declared bearing interprets measured zero", "absent",
        good, good["verdict"] == "absent", "actual subject presence")
    obs, rules, start, end = presence_inputs(bearing="banana")
    invalid_rule = impl.resolve_presence(obs, rules, "S", start, end)
    row("C21.reg", "C21", "regression", "undeclared bearing is invalid, not unknown", "invalid",
        invalid_rule, invalid_rule["verdict"] == "invalid", "actual subject presence")
    obs, rules, start, end = presence_inputs(naive=True)
    invalid_time = impl.resolve_presence(obs, rules, "S", start, end)
    row("C21.bound", "C21", "boundary", "offset-naive observation is invalid", "invalid",
        invalid_time, invalid_time["verdict"] == "invalid", "actual subject presence")


def rule_c22():
    good = impl.execute_capability(prior.full_spec(), prior.inputs())
    row("C22.pos", "C22", "positive", "finite numeric admitted formula executes", 34712.0,
        good, good["executed"] is True and good["result_N"] == 34712.0,
        "physical adequacy or measured thrust")
    text = impl.execute_capability(prior.full_spec(), prior.inputs({"mdot_e": ("183.6", "kg/s")}))
    row("C22.reg.text", "C22", "regression", "text magnitude refuses without crash", "non-numeric-input",
        text, text["executed"] is False and text["reason"] == "non-numeric-input",
        "physical adequacy or measured thrust")
    nonfinite = [
        impl.execute_capability(prior.full_spec(), prior.inputs({"mdot_e": (float("nan"), "kg/s")})),
        impl.execute_capability(prior.full_spec(), prior.inputs({"mdot_e": (float("inf"), "kg/s")})),
    ]
    row("C22.reg.nonfinite", "C22", "regression", "NaN and Infinity refuse without output", "non-finite-input",
        nonfinite, all(item["executed"] is False and item["reason"] == "non-finite-input"
                       and item["result_N"] is None for item in nonfinite),
        "physical adequacy or measured thrust")
    bad_spec = impl.FormulaSpecification("", "", "", "not-a-hash",
                                         tuple(impl.REQUIRED_TERMS), ())
    rejected = impl.execute_capability(bad_spec, prior.inputs())
    row("C22.bound", "C22", "boundary", "unadmitted formula metadata refuses", "invalid-formula-specification",
        rejected, rejected["executed"] is False
        and rejected["reason"] == "invalid-formula-specification"
        and set(rejected["invalid_fields"]) == {"id", "version", "source_artifact", "source_sha256"},
        "physical adequacy or source truth")


def rule_c23():
    a, b, relation = prior.claims_and_relation()
    good = impl.project_state(
        (a, b), (relation,), "M-17", T("2026-01-03T00:00:00+00:00"),
        T("2026-01-03T00:00:00+00:00"), "observed")
    row("C23.pos", "C23", "positive", "qualified request preserves v1.2 projection", "B",
        good, good["status"] == "determined" and good["claim"] == "B",
        "world-complete state or actual installation")
    naive = impl.project_state((a,), (), "M-17", T("2026-01-03T00:00:00"),
                               T("2026-01-03T00:00:00"), "observed")
    row("C23.reg", "C23", "regression", "offset-naive request refuses without crash", "invalid",
        naive, naive["status"] == "invalid" and set(naive["invalid_qualifiers"]) == {"valid_at", "known_at"},
        "world-complete state or actual installation")
    duplicate = impl.StateRelation("R-DUP", "A", "B", "transition",
                                   T("2026-01-02T00:00:00+00:00"),
                                   T("2026-01-02T02:00:00+00:00"), "basis")
    duplicate_2 = impl.StateRelation("R-DUP", "A", "B", "transition",
                                     T("2026-01-02T00:00:00+00:00"),
                                     T("2026-01-02T02:00:00+00:00"), "basis")
    invalid = impl.project_state((a, b), (duplicate, duplicate_2), "M-17",
                                 T("2026-01-03T00:00:00+00:00"),
                                 T("2026-01-03T00:00:00+00:00"), "observed")
    row("C23.bound", "C23", "boundary", "duplicate relation identity is invalid", "invalid",
        invalid, invalid["status"] == "invalid" and invalid["duplicate_relation_ids"] == ["R-DUP"],
        "world-complete state or actual installation")


def run_suite():
    ROWS.clear()
    rule_c18(); rule_c19(); rule_c20(); rule_c21(); rule_c22(); rule_c23()
    failed = [item["id"] for item in ROWS if not item["passed"]]
    return {
        "suite": "stage4-corrective-supplemental-v1.3",
        "rows": ROWS,
        "totals": {"rows": len(ROWS), "passed": len(ROWS) - len(failed), "failed": len(failed)},
        "failed_ids": failed,
        "human_participation": False,
        "design_adequacy": "not-established",
        "boundary": "Bounded boundary guards only; not exhaustive input validation or evidence of design adequacy.",
    }


def main():
    result = run_suite()
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0 if not result["failed_ids"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
