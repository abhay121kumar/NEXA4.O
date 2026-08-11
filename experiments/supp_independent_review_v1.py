"""Independent adversarial review of SUPP-RUN-1.

The review rows pass when the predeclared discriminator in
SUPP-RUN-1-INDEPENDENT-REVIEW-SPEC-v1.0.md is reproduced.  A review pass can
therefore reject an original supplemental claim.
"""

from __future__ import annotations

import ast
import hashlib
import inspect
import json
import os
from dataclasses import fields as dataclass_fields
from datetime import datetime
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "experiments"))

import core_model
import supp_impl_v1 as impl
import supp_oracle_v1 as oracle
import supp_suite_v1 as suite


EXPECTED_RAW_SHA256 = "9423E3765BA73B9A2B9332CEE14F8917792852E610DB5A61027F22D7D37F8292"
ROWS = []


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def add_row(rid, claim, expected, actual, passed, disposition, reason):
    ROWS.append({
        "id": rid,
        "claim_reviewed": claim,
        "expected_discriminator": expected,
        "actual": actual,
        "review_row_verdict": "pass" if passed else "fail",
        "original_claim_disposition": disposition,
        "reason": reason,
    })


def iso(text):
    return datetime.fromisoformat(text)


def run_review():
    # R01: execute the untouched suite; validate the process, not only stdout.
    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["TEMP"] = str(ROOT / ".tmp" / "supp-review")
    env["TMP"] = env["TEMP"]
    (ROOT / ".tmp" / "supp-review").mkdir(parents=True, exist_ok=True)
    proc = subprocess.run(
        [sys.executable, str(ROOT / "experiments" / "supp_suite_v1.py")],
        cwd=str(ROOT), env=env, capture_output=True, text=True, encoding="utf-8",
        errors="replace", check=False,
    )
    normalized_stdout = proc.stdout.encode("utf-8")
    stdout_hash = sha256_bytes(normalized_stdout)
    r01_ok = proc.returncode == 0 and proc.stderr == "" and stdout_hash == EXPECTED_RAW_SHA256
    add_row(
        "R01", "untouched supplemental suite reproduces its raw stdout",
        {"returncode": 0, "stderr_bytes": 0, "stdout_sha256": EXPECTED_RAW_SHA256},
        {"returncode": proc.returncode, "stderr_bytes": len(proc.stderr.encode("utf-8")),
         "stdout_sha256": stdout_hash},
        r01_ok, "LIMIT ONLY",
        "Repeatability of the same harness is preserved; omitted adversarial cases remain outside that result.",
    )

    # R02: field presence was counted as linkage, but no linked record exists.
    source_fields = [field.name for field in dataclass_fields(impl.SourceEntry)]
    core_fields = [field.name for field in dataclass_fields(core_model.Assertion)]
    suite_tree = ast.parse((ROOT / "experiments" / "supp_suite_v1.py").read_text(encoding="utf-8"))
    source_calls = sum(
        1 for node in ast.walk(suite_tree)
        if isinstance(node, ast.Call) and (
            isinstance(node.func, ast.Name) and node.func.id == "SourceEntry"
            or isinstance(node.func, ast.Attribute) and node.func.attr == "SourceEntry"
        )
    )
    link_names = {"assertion_id", "bears_on", "subject_assertion", "assertion"}
    has_link = bool(link_names.intersection(source_fields))
    r02_ok = (
        "source_entry" not in core_fields and "interpretation" not in core_fields
        and not has_link and source_calls == 0
    )
    add_row(
        "R02", "E1.1 retains source entry and interpretation through an actual link",
        {"core_fields_missing": ["source_entry", "interpretation"], "source_entry_has_assertion_link": False,
         "source_entry_instances": 0},
        {"core_assertion_fields": core_fields, "source_entry_fields": source_fields,
         "source_entry_has_assertion_link": has_link, "source_entry_instances": source_calls},
        r02_ok, "ORIGINAL CLAIM REJECTED",
        "The suite checks field names in two classes but never constructs or links a SourceEntry to an assertion.",
    )

    # R03: a committed propose-change can write directly.
    w_event = impl.RawInteractionEvent("ADV-W", "W", "a", "b", "committed", "WS-X", "v1")
    w_result = impl.resolve_w(w_event, "propose-change")
    r03_ok = w_result["writes_state_directly"] is True
    add_row(
        "R03", "W manipulation cannot directly rewrite governed state",
        {"counterexample_writes_state_directly": True}, w_result,
        r03_ok, "ORIGINAL CLAIM REJECTED",
        "The general function violates the frozen rule even though the ambiguous fixture itself writes nothing.",
    )

    # R04: typed threshold unit is stored but not checked.
    unit_state = impl.MaintenanceState("ADV-UNIT", True, (
        impl.ThresholdEvent("calendar-threshold-reached", "cycle", True),
        impl.ThresholdEvent("cycle-threshold-reached", "day", True),
    ))
    unit_result = impl.evaluate_applicability(unit_state, suite.AD_BRANCH_REQUIRES, suite.AD_UNKNOWN_BRANCH)
    r04_ok = unit_result["verdict"] == "due"
    add_row(
        "R04", "calendar and accumulated-use threshold units are enforced",
        {"swapped_units_result": "due"},
        {"event_units": ["cycle", "day"], "evaluator_result": unit_result},
        r04_ok, "ORIGINAL CLAIM REJECTED",
        "The evaluator indexes events by kind and never reads ThresholdEvent.unit.",
    )

    # R05: procedure ID and date are searched independently across the whole clause.
    ad_path = ROOT / "evidence" / "stage-4" / "engine-probe" / "ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt"
    ad_text = ad_path.read_text(encoding="utf-8", errors="replace")
    clause_start = ad_text.index("(j) Credit for Previous Actions")
    following = ad_text.find("\n(k)", clause_start)
    clause_window = (clause_start, following if following != -1 else clause_start + 4000)
    hybrid = impl.PreviousActionRecord(
        "ADV-HYBRID", "CFM56-7B S/B 72-1033", "March 24, 2017",
        "SYNTH-FANBLADE-01", "CFM56-7B", "EFF-A", "satisfied",
        ("fan-blade-inspection-performed",),
    )
    hybrid_result = impl.evaluate_credit(
        hybrid, ad_text, clause_window, "SYNTH-FANBLADE-01", "CFM56-7B", "EFF-A",
        ("fan-blade-inspection-performed",), (),
    )
    r05_ok = hybrid_result["listed_in_retained_credit_clause"] and hybrid_result["admissible"]
    add_row(
        "R05", "previous-action credit binds the procedure identifier to its own date",
        {"hybrid_pair_listed": True, "hybrid_pair_admissible": True}, hybrid_result,
        r05_ok, "ORIGINAL CLAIM REJECTED",
        "The identifier and date occur in the same clause but belong to different listed procedures.",
    )

    # R06: missing required term is reported yet output still emitted.
    incomplete_spec = impl.FormulaSpecification(
        "ADV-NOP", "1", suite.FULL_SPEC.source_artifact, suite.NASA_SHA,
        ("exit-momentum", "inlet-momentum"),
        ("one-dimensional", "steady-state", "independent-inputs"),
    )
    incomplete = impl.execute_capability(incomplete_spec, suite.thrust_inputs())
    r06_ok = (
        incomplete["missing_required_terms"] == ["pressure-area"]
        and incomplete["executed"] is True
        and incomplete["output_assertion_emitted"] is True
    )
    add_row(
        "R06", "a missing required formula term blocks execution and output",
        {"missing": ["pressure-area"], "executed": True, "output_assertion_emitted": True},
        incomplete, r06_ok, "ORIGINAL CLAIM REJECTED",
        "M12 displays the omission but the production capability does not enforce the required-term registry.",
    )

    # R07: a declared simplification silently overwrites contradictory input.
    equal_spec = impl.FormulaSpecification(
        "ADV-EQ", "1", suite.FULL_SPEC.source_artifact, suite.NASA_SHA,
        ("exit-momentum", "inlet-momentum", "pressure-area"),
        ("one-dimensional", "steady-state", "independent-inputs", "equal-mass-flow"),
    )
    equal_inputs = suite.thrust_inputs({"mdot_e": (200.0, "kg/s")})
    equal_result = impl.execute_capability(equal_spec, equal_inputs)
    r07_ok = (
        equal_inputs["mdot_e"][0] != equal_inputs["mdot_0"][0]
        and equal_result["executed"] is True
        and equal_result["output_assertion_emitted"] is True
        and oracle.close(equal_result["result_N"], oracle.FROZEN_WITNESSES["equal-flow-simplification"])
    )
    add_row(
        "R07", "a declared simplification cannot silently replace contradictory supplied evidence",
        {"supplied_mdot_e": 200.0, "supplied_mdot_0": 180.0, "emitted_result_N": 33200.0},
        {"supplied_mdot_e": equal_inputs["mdot_e"][0], "supplied_mdot_0": equal_inputs["mdot_0"][0],
         "execution": equal_result},
        r07_ok, "ORIGINAL CLAIM REJECTED",
        "The assumption is declared, but its conflict with the supplied record is neither exposed nor authorized.",
    )

    # R08: zero of an arbitrary property cannot prove subject absence.
    zero_obs = (impl.PresenceObservation(
        "ADV-ZERO", "temperature-sensor", "measured-zero",
        iso("2026-09-01T12:00:00+00:00"), "temperature measured 0 C",
    ),)
    zero_result = impl.resolve_presence(
        zero_obs, "temperature-sensor", iso("2026-09-01T00:00:00+00:00"),
        iso("2026-09-02T00:00:00+00:00"),
    )
    r08_ok = zero_result["verdict"] == "absent"
    add_row(
        "R08", "measured zero supports absence only under a declared presence boundary",
        {"generic_measured_zero_result": "absent"}, zero_result,
        r08_ok, "ORIGINAL CLAIM REJECTED",
        "The resolver maps the label measured-zero to subject absence without recording what was measured.",
    )

    # R09: different valid times cause implicit latest-wins without a transition relation.
    claims = (
        impl.LocatedStateClaim(
            "ADV-A", "M", "Cell-A", "F", "C1", "present", "observed",
            iso("2026-09-01T00:00:00+00:00"), iso("2026-09-01T01:00:00+00:00"),
            "EA", "P1", "S1",
        ),
        impl.LocatedStateClaim(
            "ADV-B", "M", "Cell-B", "F", "C2", "present", "observed",
            iso("2026-09-02T00:00:00+00:00"), iso("2026-09-02T01:00:00+00:00"),
            "EB", "P2", "S2",
        ),
    )
    latest_result = impl.project_state(
        claims, "M", iso("2026-09-03T00:00:00+00:00"),
        iso("2026-09-03T00:00:00+00:00"), "observed",
    )
    r09_ok = latest_result.get("status") == "determined" and latest_result.get("claim") == "ADV-B"
    add_row(
        "R09", "incompatible witnesses require an explicit relation before one becomes current",
        {"status": "determined", "claim": "ADV-B"}, latest_result,
        r09_ok, "ORIGINAL CLAIM REJECTED",
        "Conflict preservation is implemented only for equal valid_from values; otherwise max(valid_from) silently wins.",
    )

    # R10: a local washer condition is labelled as the whole assembly release.
    release = impl.evaluate_assembly_release(
        suite.GRAPH, suite.PROPOSED_BOLT_MM, suite.CONTROL_WASHER_MM, suite.REQUIRED_CLEARANCE_MM,
    )
    r10_ok = release["verdict"] == "satisfied" and release["release_blocked"] is False
    add_row(
        "R10", "a satisfied washer condition does not release an unevaluated whole assembly",
        {"whole_release_label": "satisfied", "release_blocked": False}, release,
        r10_ok, "ORIGINAL CLAIM REJECTED",
        "Nut/thread, bracket, stress/fatigue, drawing, inspection and supplier paths remain unevaluated.",
    )

    # R11: formal runner checks only the first subprocess process status.
    runner_source = (ROOT / "experiments" / "supp_run_v1.py").read_text(encoding="utf-8")
    runner_actual = {
        "checks_first_returncode": "first.returncode" in runner_source,
        "checks_second_returncode": "second.returncode" in runner_source,
        "checks_first_stderr": "first.stderr" in runner_source,
        "checks_second_stderr": "second.stderr" in runner_source,
    }
    r11_ok = (
        runner_actual["checks_first_returncode"]
        and not runner_actual["checks_second_returncode"]
        and not runner_actual["checks_first_stderr"]
        and not runner_actual["checks_second_stderr"]
    )
    add_row(
        "R11", "formal two-run gate validates both process exits and stderr streams",
        {"checks_first_returncode": True, "checks_second_returncode": False,
         "checks_first_stderr": False, "checks_second_stderr": False},
        runner_actual, r11_ok, "ORIGINAL CLAIM REJECTED",
        "Observed stdout equality survives, but the formal gate is incomplete.",
    )

    # R12: current fault rows turn red, but the diagnostic definition also accepts crashes.
    diagnose_source = (ROOT / "experiments" / "supp_diagnose_v1.py").read_text(encoding="utf-8")
    accepts_exception = "detected = bool(failed) or raised is not None" in diagnose_source
    fault_data = json.loads((ROOT / "docs" / "experiments" / "runs" / "SUPP-RUN-1-fault-injection.json").read_text(encoding="utf-8-sig"))
    current_all_red = all(item.get("rows_turned_red") for item in fault_data["findings"])
    add_row(
        "R12", "fault detection requires named assertions to turn red; a crash is not enough",
        {"diagnostic_accepts_exception_without_red_row": True, "current_faults_all_have_red_rows": True},
        {"diagnostic_accepts_exception_without_red_row": accepts_exception,
         "current_faults_all_have_red_rows": current_all_red},
        accepts_exception and current_all_red, "LIMIT ONLY",
        "The recorded 12/12 result survives; the acceptance predicate is too weak for future runs.",
    )

    # R13: earlier suites already contained implementation-level negative controls.
    e5_source = (ROOT / "experiments" / "e5_change_identity_run2.py").read_text(encoding="utf-8")
    bt_source = (ROOT / "experiments" / "exp_bitemporal_scale.py").read_text(encoding="utf-8")
    historical = {
        "e5_removed_dependency_and_required_detection": (
            'e.kind != "sensible-heat"' in e5_source
            and "negative_detected = not expected <= negative_affected" in e5_source
            and "and negative_detected" in e5_source
        ),
        "bitemporal_ran_wrong_projector_and_required_difference": (
            "def project_wrong" in bt_source
            and "ignores known_at entirely" in bt_source
            and 'R["SCALE-negctl"] = ndiff > 0' in bt_source
        ),
    }
    add_row(
        "R13", "no earlier suite tested whether a deliberately wrong implementation changed a result",
        {"earlier_detection_power_counterexamples": 2}, historical,
        all(historical.values()), "ORIGINAL CLAIM REJECTED",
        "Monkeypatch and module-reload searches cover one technique, not all negative-control techniques.",
    )

    # R14: source rule plus synthetic state was classified as pure external record.
    raw = json.loads((ROOT / "docs" / "experiments" / "runs" / "SUPP-RUN-1-output.txt").read_text(encoding="utf-8"))
    external_rows = [item for item in raw["rows"] if item["evidence_class"] == "authoritative external record"]
    synthetic_application_ids = sorted(
        item["id"] for item in external_rows
        if item["id"].startswith("E4.1.AD-S") or item["id"] == "E5.11"
    )
    add_row(
        "R14", "rows labelled authoritative external record contain only documentary observations",
        {"external_rows": 8, "synthetic_or_composite_rows": 6},
        {"external_rows": len(external_rows), "synthetic_or_composite_ids": synthetic_application_ids},
        len(external_rows) == 8 and len(synthetic_application_ids) == 6,
        "ORIGINAL CLAIM REJECTED",
        "Five maintenance states and the unlisted-procedure control are synthetic applications over retained text.",
    )

    # R15: the original S1 breadth obligation was already executed.
    e1_report = (ROOT / "docs" / "experiments" / "runs" / "E1-RUN-3.md").read_text(encoding="utf-8")
    registry = (ROOT / "docs" / "experiments" / "P1-V2-VERIFIED-REGISTRY.md").read_text(encoding="utf-8")
    breadth = {
        "e1_records_twenty": "20 retained issuer/canonical records" in e1_report,
        "e1_assertions_eighty": "All 80 principal assertions" in e1_report,
        "registry_records_twenty": "20 dated issuer/canonical" in registry,
        "registry_assertions_eighty": "80 brief assertions" in registry,
    }
    add_row(
        "R15", "the original roughly-twenty-real-brief S1 obligation is still unpaid",
        {"retained_records": 20, "linked_assertions": 80}, breadth,
        all(breadth.values()), "ORIGINAL CLAIM REJECTED",
        "A future design-blind corpus would be a stronger new test, not completion of the already executed S1 breadth run.",
    )

    # R16: two computations plus a literal witness are not three independent routes.
    producer = impl.execute_capability(suite.FULL_SPEC, suite.thrust_inputs())
    oracle_value = oracle.model_thrust(dict(oracle.FROZEN_INPUTS))
    witness = oracle.FROZEN_WITNESSES["full"]
    oracle_source = (ROOT / "experiments" / "supp_oracle_v1.py").read_text(encoding="utf-8")
    witness_literal = '"full": 34712.0' in oracle_source
    arithmetic = {
        "producer_N": producer["result_N"],
        "oracle_N": oracle_value,
        "frozen_witness_N": witness,
        "separately_implemented_computations": 2,
        "frozen_witness_is_prewritten_literal": witness_literal,
    }
    add_row(
        "R16", "34,712 N was confirmed by three independent computational routes",
        {"two_computations_equal": True, "third_item_is_literal": True}, arithmetic,
        producer["result_N"] == oracle_value == witness and witness_literal,
        "ORIGINAL CLAIM REJECTED",
        "The arithmetic survives under the frozen synthetic inputs; the route count and physical-validation wording do not.",
    )

    # R17: dimensions cannot detect omission; the structural term registry can.
    no_pressure = impl.execute_capability(incomplete_spec, suite.thrust_inputs())
    dimension_result = {
        "full_dimension": producer["result_dimension"],
        "no_pressure_dimension": no_pressure["result_dimension"],
        "dimensions_equal": producer["result_dimension"] == no_pressure["result_dimension"],
        "registry_reports_missing": no_pressure["missing_required_terms"],
    }
    add_row(
        "R17", "both structural and dimensional checking were falsified for term completeness",
        {"dimensions_equal": True, "registry_reports_missing": ["pressure-area"]},
        dimension_result,
        dimension_result["dimensions_equal"] and dimension_result["registry_reports_missing"] == ["pressure-area"],
        "ORIGINAL CLAIM REJECTED",
        "Only dimensional sufficiency is falsified; source/version term comparison is a structural/content check and remains necessary.",
    )

    dispositions = {}
    for item in ROWS:
        key = item["original_claim_disposition"]
        dispositions[key] = dispositions.get(key, 0) + 1
    failed_rows = [item["id"] for item in ROWS if item["review_row_verdict"] == "fail"]
    return {
        "review": "SUPP-RUN-1 independent adversarial review",
        "specification": "docs/experiments/SUPP-RUN-1-INDEPENDENT-REVIEW-SPEC-v1.0.md",
        "rows": ROWS,
        "totals": {
            "review_rows": len(ROWS),
            "review_rows_passed": len(ROWS) - len(failed_rows),
            "review_rows_failed": len(failed_rows),
            "dispositions": dispositions,
        },
        "review_run_verdict": "pass" if not failed_rows else "fail",
        "original_supplement_current_assessment": (
            "NOT CLEAN - FORMAL CONFORMANCE PASS WITH REJECTED CLAIMS"
            if dispositions.get("ORIGINAL CLAIM REJECTED", 0) else "NO REJECTION FOUND"
        ),
        "failed_review_row_ids": failed_rows,
        "boundary": (
            "The review tests the v1 apparatus and report. It does not validate the design, "
            "human use, scale, concurrency, storage, certification, compliance, or airworthiness."
        ),
    }


if __name__ == "__main__":
    print(json.dumps(run_review(), indent=2, sort_keys=True, ensure_ascii=False))
