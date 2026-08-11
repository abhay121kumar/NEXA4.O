"""Detection-power check for the v1.1 suite.

Corrected acceptance predicate, per the independent review's limit 2 and the
amended project rule 8: a fault counts as DETECTED only when named assertion
rows turn red. An exception is recorded as `crashed` and counts as NOT detected,
because a crash proves the harness broke, not that the assertion was wired to
the measured behaviour.

Every corrected rule C1-C9 gets at least one injected fault targeting its named
regression row.
"""

from __future__ import annotations

import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

import supp_impl_v1_1 as impl
import supp_suite_v1_1 as suite


def inject(label, rule, attribute, replacement, runner, watched_prefixes):
    original = getattr(impl, attribute)
    setattr(impl, attribute, replacement)
    suite.ROWS.clear()
    crashed = None
    try:
        runner()
    except Exception as exc:
        crashed = "%s: %s" % (type(exc).__name__, exc)
    rows = list(suite.ROWS)
    setattr(impl, attribute, original)
    suite.ROWS.clear()

    watched = [r for r in rows if any(r["id"].startswith(p) for p in watched_prefixes)]
    red = sorted(r["id"] for r in watched if r["verdict"] == "fail")
    return {
        "fault": label,
        "rule": rule,
        "patched": attribute,
        "watched_rows_reached": len(watched),
        "rows_turned_red": red,
        "crashed": crashed,
        "detected": bool(red),          # a crash alone is NOT detection
    }


def main() -> int:
    findings = []

    # C1 / R02 -- custody always claims a link
    def fault_custody(self, assertion_id):
        return {"assertion": assertion_id, "assertion_present": True,
                "source_entries": ["SE-1"], "round_trip_entries": ["SE-1"],
                "interpretations": [], "custody": "linked"}
    original_report = impl.RecordSet.custody_report
    impl.RecordSet.custody_report = fault_custody
    suite.ROWS.clear()
    crashed = None
    try:
        suite.rule_c1()
    except Exception as exc:
        crashed = "%s: %s" % (type(exc).__name__, exc)
    rows = list(suite.ROWS)
    impl.RecordSet.custody_report = original_report
    suite.ROWS.clear()
    red = sorted(r["id"] for r in rows if r["verdict"] == "fail")
    findings.append({"fault": "custody report always says linked", "rule": "C1",
                     "patched": "RecordSet.custody_report",
                     "watched_rows_reached": len(rows), "rows_turned_red": red,
                     "crashed": crashed, "detected": bool(red)})

    # C2 / R03 -- interaction writes state
    def fault_resolve_w(event, declared_operation):
        return {"event": event.id, "control": event.control, "mode": event.mode,
                "declared_operation": declared_operation, "operation_declared": True,
                "operation_known": True, "status": "resolved", "effect_kind": "write",
                "writes_state_directly": True, "may_emit_proposal": True,
                "reason": "permissive"}
    findings.append(inject("interaction writes governed state", "C2", "resolve_w",
                           fault_resolve_w, suite.rule_c2, ("C2.", "R03")))

    # C3 / R04 -- unit validation always passes
    def fault_validate(event):
        return {"kind": event.kind, "unit": event.unit, "valid": True,
                "required_units": [], "reason": "permissive"}
    findings.append(inject("threshold unit validation always passes", "C3",
                           "validate_threshold_event", fault_validate,
                           suite.rule_c3, ("C3.", "R04")))

    # C4 / R05 -- credit matches on procedure identifier alone
    original_credit = impl.evaluate_credit

    def fault_credit(record, clause_entries, *args, **kwargs):
        loosened = tuple(e for e in clause_entries
                         if e.procedure_id == record.procedure_id)
        widened = tuple(type(e)(e.procedure_id, record.revision, record.procedure_date)
                        for e in loosened)
        return original_credit(record, widened or clause_entries, *args, **kwargs)
    findings.append(inject("credit matches the procedure identifier alone", "C4",
                           "evaluate_credit", fault_credit, suite.rule_c4,
                           ("C4.", "R05")))

    # C5 / R06 -- required-term gate removed
    original_execute = impl.execute_capability

    def fault_term_gate(spec, inputs, resolution=None):
        widened = impl.FormulaSpecification(
            spec.id, spec.version, spec.source_artifact, spec.source_sha256,
            tuple(impl.REQUIRED_TERMS), spec.assumptions)
        return original_execute(widened, inputs, resolution)
    findings.append(inject("required-term gate removed", "C5", "execute_capability",
                           fault_term_gate, suite.rule_c5_c6, ("C5.", "R06")))

    # C6 / R07 -- assumption silently overwrites inputs again
    def fault_conflict_gate(spec, inputs, resolution=None):
        adjusted = dict(inputs)
        if "equal-mass-flow" in spec.assumptions:
            adjusted["mdot_e"] = adjusted["mdot_0"]
        stripped = impl.FormulaSpecification(
            spec.id, spec.version, spec.source_artifact, spec.source_sha256, spec.terms,
            tuple(a for a in spec.assumptions if a != "equal-mass-flow"))
        return original_execute(stripped, adjusted, resolution)
    findings.append(inject("assumption silently overwrites supplied inputs", "C6",
                           "execute_capability", fault_conflict_gate, suite.rule_c5_c6,
                           ("C6.", "R07")))

    # C7 / R08 -- presence ignores bearing rules
    def fault_presence(observations, rules, subject, window_start, window_end):
        hits = [o for o in observations if o.subject == subject
                and window_start <= o.at_time < window_end]
        verdict = "unknown"
        if any(o.value_kind in ("zero", "explicit-absence") for o in hits):
            verdict = "absent"
        elif hits:
            verdict = "present"
        return {"subject": subject, "verdict": verdict, "samples_in_window": len(hits),
                "supporting_present": [], "supporting_absent": [],
                "ignored_observations": []}
    findings.append(inject("presence ignores the declared bearing rule", "C7",
                           "resolve_presence", fault_presence, suite.rule_c7,
                           ("C7.", "R08")))

    # C8 / R09 -- latest valid time wins with no relation
    def fault_projection(claims, relations, subject, valid_at=None, known_at=None,
                         layer=None):
        if valid_at is None or known_at is None or layer is None:
            return {"status": "undetermined", "reason": "request-qualification",
                    "missing_qualifiers": ["x"], "subject": subject}
        applicable = [c for c in claims if c.subject == subject and c.layer == layer
                      and c.record_time <= known_at and c.valid_from <= valid_at]
        if not applicable:
            return {"status": "undetermined", "reason": "no-claim-in-scope",
                    "subject": subject, "layer": layer}
        latest = max(applicable, key=lambda c: c.valid_from)
        return {"status": "determined", "subject": subject, "layer": layer,
                "claim": latest.id, "location": latest.location,
                "configuration": latest.configuration, "frame": latest.frame,
                "reported_state": latest.reported_state,
                "effective_valid_from": latest.valid_from.isoformat(),
                "authorizing_relations": [], "displaced_claims": [],
                "selection_basis": "latest valid time"}
    findings.append(inject("latest valid time wins without any relation", "C8",
                           "project_state", fault_projection, suite.rule_c8,
                           ("C8.", "R09")))

    # C9 / R10 -- release permitted whenever anything is satisfied
    def fault_release(criteria_registry, dispositions, waivers=None):
        return {"release": "permitted", "reason": "permissive",
                "criteria_required": sorted(criteria_registry),
                "criteria_evaluated": sorted(dispositions),
                "criteria_unevaluated": [], "criteria_violated": [],
                "criteria_waived": [], "release_blocked": False}
    findings.append(inject("whole-assembly release permitted regardless", "C9",
                           "evaluate_assembly_release", fault_release, suite.rule_c9,
                           ("C9.", "R10")))

    # core -- bounded display declares itself complete
    original_obligations = impl.project_obligations

    def fault_obligations(*args, **kwargs):
        result = original_obligations(*args, **kwargs)
        result["display_is_complete_account"] = True
        return result
    findings.append(inject("bounded display declares itself complete", "core",
                           "project_obligations", fault_obligations,
                           suite.retained_core, ("CORE.accounting",)))

    # core -- covariance discarded
    original_propagate = impl.propagate_uncertainty

    def fault_propagate(value, u, covariance, u_model, keep_covariance=True):
        return original_propagate(value, u, covariance, u_model, keep_covariance=False)
    findings.append(inject("covariance discarded", "core", "propagate_uncertainty",
                           fault_propagate, suite.retained_core, ("CORE.covariance",)))

    undetected = [f for f in findings if not f["detected"]]
    crashed_faults = [f["fault"] for f in findings if f["crashed"]]

    print(json.dumps({
        "audit": "v1.1-detection-power",
        "acceptance_predicate": "detected == at least one named row turned red; "
                                "an exception is recorded as crashed and does NOT count",
        "faults_injected": len(findings),
        "faults_detected_by_red_row": len(findings) - len(undetected),
        "faults_that_crashed": crashed_faults,
        "undetected_faults": [f["fault"] for f in undetected],
        "findings": findings,
        "interpretation": "This qualifies the checker. It does not establish any design, "
                          "physical or human claim.",
    }, indent=2, sort_keys=True))
    return 0 if not undetected and not crashed_faults else 1


if __name__ == "__main__":
    raise SystemExit(main())
