"""Frozen second independent audit of the Stage 4 supplemental v1.1 apparatus."""

from __future__ import annotations

import ast
from datetime import datetime
import json
import os
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "experiments"))

import supp_impl_v1_1 as impl
import supp_suite_v1_1 as suite


ROWS = []


def T(value):
    return datetime.fromisoformat(value)


def row(rid, claim, expected, actual, reproduced, disposition):
    ROWS.append({
        "id": rid,
        "claim_reviewed": claim,
        "expected_counterexample": expected,
        "actual": actual,
        "audit_row_verdict": "pass" if reproduced else "fail",
        "v1_1_disposition": disposition,
    })


def literal_claim_outcomes(source):
    tree = ast.parse(source)
    found = {}
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        if not isinstance(node.func, ast.Name) or node.func.id != "claim":
            continue
        if len(node.args) < 3:
            continue
        cid = node.args[0]
        outcome = node.args[2]
        if isinstance(cid, ast.Constant) and cid.value in ("REP4", "REP5"):
            found[cid.value] = outcome.value if isinstance(outcome, ast.Constant) else "computed"
    return found


def main():
    verifier_path = ROOT / "experiments" / "verify_review_claims_v1.py"
    verifier_source = verifier_path.read_text(encoding="utf-8")
    literals = literal_claim_outcomes(verifier_source)

    row("A01", "REP4 was verified by computation rather than a typed outcome",
        {"REP4_outcome_expression": "CONFIRMED literal"},
        {"REP4_outcome_expression": literals.get("REP4")},
        literals.get("REP4") == "CONFIRMED", "VERIFICATION CLAIM REJECTED")
    row("A02", "REP5 was verified by computation rather than a typed outcome",
        {"REP5_outcome_expression": "CONFIRMED literal"},
        {"REP5_outcome_expression": literals.get("REP5")},
        literals.get("REP5") == "CONFIRMED", "VERIFICATION CLAIM REJECTED")

    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["TEMP"] = str(ROOT / ".tmp" / "stage4-final")
    env["TMP"] = env["TEMP"]
    Path(env["TEMP"]).mkdir(parents=True, exist_ok=True)
    verified = subprocess.run(
        [sys.executable, str(verifier_path)], cwd=str(ROOT), env=env,
        capture_output=True, check=False,
    )
    verification = json.loads(verified.stdout.decode("utf-8"))
    rep1 = next(item for item in verification["results"] if item["id"] == "REP1")
    e5_hits = rep1["evidence"].get("e5_change_identity_run2.py")
    a03 = (verified.returncode == 0 and verified.stderr == b""
           and rep1["verification_outcome"] == "CONFIRMED" and e5_hits == [])
    row("A03", "REP1's verifier evidenced both earlier controls named in the report",
        {"REP1_outcome": "CONFIRMED", "E5_hits": []},
        {"verifier_returncode": verified.returncode, "verifier_stderr_bytes": len(verified.stderr),
         "REP1_outcome": rep1["verification_outcome"], "E5_hits": e5_hits,
         "bitemporal_hits": rep1["evidence"].get("exp_bitemporal_scale.py")},
        a03, "EVIDENCE NARROWED; UNIVERSAL CLAIM STILL REFUTED")

    proposal = impl.ChangeProposal("P", "S", "x", "1", "2", "high", "E")
    release = impl.release_gate(proposal, True, "")
    row("A04", "high-consequence release requires real scoped authority",
        {"empty_authority_released": True}, release,
        release["released"] is True, "IMPLEMENTATION DEFECT")

    equal_spec = impl.FormulaSpecification(
        "EQ", "1", suite.FULL_SPEC.source_artifact, suite.NASA_SHA,
        tuple(impl.REQUIRED_TERMS), ("equal-mass-flow",),
    )
    empty_resolution = impl.AuthorizedResolution("AR", "specification", "", "", "")
    resolved = impl.execute_capability(
        equal_spec, suite.thrust_inputs({"mdot_e": (200.0, "kg/s")}), empty_resolution,
    )
    row("A05", "formula conflict resolution requires real authority",
        {"empty_authority_executed": True, "result_emitted": True}, resolved,
        resolved["executed"] is True and resolved["output_assertion_emitted"] is True,
        "IMPLEMENTATION DEFECT")

    claim_a = impl.LocatedStateClaim(
        "A", "M", "L1", "F", "C1", "present", "observed",
        T("2026-01-01T00:00:00+00:00"), T("2026-01-01T01:00:00+00:00"),
        "E1", "P1", "S1",
    )
    claim_b = impl.LocatedStateClaim(
        "B", "M", "L2", "F", "C2", "present", "observed",
        T("2026-01-02T00:00:00+00:00"), T("2026-01-02T01:00:00+00:00"),
        "E2", "P2", "S2",
    )
    empty_relation = impl.StateRelation(
        "R", "A", "B", "transition", T("2026-01-02T00:00:00+00:00"),
        T("2026-01-02T01:30:00+00:00"), "",
    )
    relation_result = impl.project_state(
        (claim_a, claim_b), (empty_relation,), "M",
        T("2026-01-03T00:00:00+00:00"), T("2026-01-03T00:00:00+00:00"), "observed",
    )
    row("A06", "state displacement requires real authority",
        {"empty_authority_status": "determined", "selected": "B"}, relation_result,
        relation_result.get("status") == "determined" and relation_result.get("claim") == "B",
        "IMPLEMENTATION DEFECT")

    forward = impl.StateRelation(
        "R1", "A", "B", "transition", T("2026-01-02T00:00:00+00:00"),
        T("2026-01-02T01:30:00+00:00"), "authority",
    )
    backward = impl.StateRelation(
        "R2", "B", "A", "transition", T("2026-01-02T00:00:00+00:00"),
        T("2026-01-02T01:30:00+00:00"), "authority",
    )
    cycle_exception = None
    cycle_value = None
    try:
        cycle_value = impl.project_state(
            (claim_a, claim_b), (forward, backward), "M",
            T("2026-01-03T00:00:00+00:00"), T("2026-01-03T00:00:00+00:00"), "observed",
        )
    except Exception as exc:
        cycle_exception = {"type": type(exc).__name__, "message": str(exc)}
    row("A07", "cyclic state displacement returns an honest non-success verdict",
        {"exception": "IndexError"}, {"exception": cycle_exception, "result": cycle_value},
        cycle_exception is not None, "IMPLEMENTATION DEFECT")

    required = ("calendar-threshold-reached", "cycle-threshold-reached")
    unknown = "unknown-cycle-113-day-threshold-reached"
    calendar_true = impl.ThresholdEvent("calendar-threshold-reached", "day", True)
    calendar_false = impl.ThresholdEvent("calendar-threshold-reached", "day", False)
    cycle_true = impl.ThresholdEvent("cycle-threshold-reached", "cycle", True)
    first_order = impl.evaluate_applicability(
        impl.MaintenanceState("D1", True, (calendar_true, calendar_false, cycle_true)),
        required, unknown,
    )
    second_order = impl.evaluate_applicability(
        impl.MaintenanceState("D2", True, (calendar_false, calendar_true, cycle_true)),
        required, unknown,
    )
    row("A08", "duplicate threshold events do not use input order as truth",
        {"order_dependent": True},
        {"true_then_false": first_order["verdict"], "false_then_true": second_order["verdict"]},
        first_order["verdict"] != second_order["verdict"], "IMPLEMENTATION DEFECT")

    observation = (impl.PresenceObservation(
        "O", "S", "power", "zero", T("2026-01-01T12:00:00+00:00"), "0",
    ),)
    absent_rule = impl.PresenceBearingRule("power", "zero-implies-absent")
    no_rule = impl.PresenceBearingRule("power", "no-bearing")
    presence_1 = impl.resolve_presence(
        observation, (absent_rule, no_rule), "S",
        T("2026-01-01T00:00:00+00:00"), T("2026-01-02T00:00:00+00:00"),
    )
    presence_2 = impl.resolve_presence(
        observation, (no_rule, absent_rule), "S",
        T("2026-01-01T00:00:00+00:00"), T("2026-01-02T00:00:00+00:00"),
    )
    row("A09", "duplicate presence-bearing rules do not use input order as truth",
        {"order_dependent": True},
        {"absent_then_none": presence_1["verdict"], "none_then_absent": presence_2["verdict"]},
        presence_1["verdict"] != presence_2["verdict"], "IMPLEMENTATION DEFECT")

    unknown_exception = None
    unknown_value = None
    try:
        unknown_value = impl.execute_capability(
            suite.FULL_SPEC, suite.thrust_inputs({"mdot_e": (183.6, "slug/hour")}),
        )
    except Exception as exc:
        unknown_exception = {"type": type(exc).__name__, "message": str(exc)}
    row("A10", "unknown input units fail without crashing",
        {"exception": "KeyError"}, {"exception": unknown_exception, "result": unknown_value},
        unknown_exception is not None, "IMPLEMENTATION DEFECT")

    extra_spec = impl.FormulaSpecification(
        "EX", "1", suite.FULL_SPEC.source_artifact, suite.NASA_SHA,
        tuple(impl.REQUIRED_TERMS) + ("invented-term",), (),
    )
    extra_result = impl.execute_capability(extra_spec, suite.thrust_inputs())
    row("A11", "the source-term registry rejects undeclared extra terms",
        {"executed": True, "invented_term_ignored": True}, extra_result,
        extra_result["executed"] is True and "invented-term" not in extra_result["terms_executed"],
        "IMPLEMENTATION DEFECT")

    criteria = ("washer", "nut")
    unknown_release = impl.evaluate_assembly_release(
        criteria, {"washer": "satisfied", "nut": "undetermined"},
    )
    invalid_release = impl.evaluate_assembly_release(
        criteria, {"washer": "satisfied", "nut": "banana"},
    )
    row("A12", "only valid satisfied dispositions can permit release",
        {"undetermined_release": "permitted", "invalid_release": "permitted"},
        {"undetermined": unknown_release, "invalid": invalid_release},
        unknown_release["release"] == "permitted" or invalid_release["release"] == "permitted",
        "IMPLEMENTATION DEFECT")

    waiver_release = impl.evaluate_assembly_release(
        criteria, {"washer": "satisfied"}, {"nut": {"authorized": True}},
    )
    row("A13", "waivers require qualified scoped authority and provenance",
        {"scopeless_waiver_release": "permitted"}, waiver_release,
        waiver_release["release"] == "permitted", "IMPLEMENTATION DEFECT")

    failed = [item["id"] for item in ROWS if item["audit_row_verdict"] == "fail"]
    implementation_defects = sum(
        1 for item in ROWS if item["v1_1_disposition"] == "IMPLEMENTATION DEFECT"
    )
    document = {
        "audit": "stage4-supplement-v1.1-second-independent-audit",
        "specification": "docs/experiments/STAGE-4-SUPPLEMENT-v1.1-SECOND-AUDIT-SPEC-v1.0.md",
        "rows": ROWS,
        "totals": {
            "rows": len(ROWS),
            "passed": len(ROWS) - len(failed),
            "failed": len(failed),
            "implementation_defects_reproduced": implementation_defects,
            "verification_or_evidence_defects_reproduced": len(ROWS) - implementation_defects,
        },
        "failed_ids": failed,
        "audit_run_verdict": "pass" if not failed else "fail",
        "v1_1_current_assessment": "NOT CLEAN" if implementation_defects else "NO IMPLEMENTATION DEFECT REPRODUCED",
        "boundary": "This audit checks the v1.1 apparatus and verification claims. It establishes no design, human, scale, safety, compliance or certification conclusion.",
    }
    print(json.dumps(document, indent=2, sort_keys=True))
    return 0 if not failed else 1


if __name__ == "__main__":
    raise SystemExit(main())
