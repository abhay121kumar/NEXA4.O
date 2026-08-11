"""Adversarial self-audit of the corrective supplemental suite.

The mutation matrix inside `supp_suite_v1` compares an honest result with a
mutant result side by side. That shows the two differ. It does NOT show that the
suite's own assertion rows would turn red if the production module were wrong.

This file tests exactly that: it replaces a production function with a faulty
version, re-runs the affected section, and requires the named rows to fail. A
fault that leaves every row green is a hole in the suite, not a success.

Nothing here is part of the formal run package.
"""

from __future__ import annotations

import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

import supp_impl_v1 as impl
import supp_oracle_v1 as oracle
import supp_suite_v1 as suite


def inject(label, attribute, replacement, runner, watched_prefixes):
    """Swap in a fault, re-run a section, report which watched rows turned red."""
    original = getattr(impl, attribute)
    setattr(impl, attribute, replacement)
    suite.ROWS.clear()
    raised = None
    try:
        runner()
    except Exception as exc:                      # a crash is also a detection
        raised = "%s: %s" % (type(exc).__name__, exc)
    rows = list(suite.ROWS)
    setattr(impl, attribute, original)
    suite.ROWS.clear()

    watched = [item for item in rows
               if any(item["id"].startswith(prefix) for prefix in watched_prefixes)]
    failed = [item["id"] for item in watched if item["verdict"] == "fail"]
    detected = bool(failed) or raised is not None
    return {
        "fault": label,
        "patched": attribute,
        "watched_rows": len(watched),
        "rows_turned_red": sorted(failed),
        "raised": raised,
        "detected": detected,
    }


def main() -> int:
    findings = []

    # F1 -- projection ignores the known-at qualifier entirely
    def fault_projection(claims, subject, valid_at=None, known_at=None, layer=None,
                         honour_corrections=True):
        candidates = [c for c in claims if c.subject == subject and c.layer == layer
                      and c.corrects is None]
        if not candidates:
            return {"status": "undetermined", "reason": "none", "subject": subject}
        latest = max(candidates, key=lambda c: c.valid_from)
        return {"status": "determined", "claim": latest.id, "location": latest.location,
                "configuration": latest.configuration, "subject": subject, "layer": layer}
    findings.append(inject("projection ignores known-at (record time)", "project_state",
                           fault_projection, suite.run_e5, ("E5.1", "E5.2")))

    # F2 -- an unobserved subject is reported absent
    def fault_presence(observations, subject, window_start, window_end):
        hits = [o for o in observations if o.subject == subject]
        return {"subject": subject, "verdict": "present" if hits else "absent",
                "samples_in_window": len(hits), "supporting_present": [],
                "supporting_absent": []}
    findings.append(inject("missing sample reported as absent", "resolve_presence",
                           fault_presence, suite.run_e3, ("E3.2",)))

    # F3 -- interval classifier collapses to one relation
    def fault_interval(a_start, a_end, b_start, b_end):
        return "equals"
    findings.append(inject("interval classifier returns a single relation",
                           "interval_relation", fault_interval, suite.run_e5,
                           ("E5.5", "E5.6", "E5.7")))

    # F4 -- capability silently drops the pressure-area term
    original_execute = impl.execute_capability

    def fault_execute(spec, inputs):
        reduced = impl.FormulaSpecification(
            spec.id, spec.version, spec.source_artifact, spec.source_sha256,
            tuple(term for term in spec.terms if term != "pressure-area"),
            spec.assumptions)
        return original_execute(reduced, inputs)
    findings.append(inject("capability drops the pressure-area term",
                           "execute_capability", fault_execute, suite.run_e7,
                           ("E7.2", "E7.3", "E7.4")))

    # F5 -- uncertainty propagation ignores supplied covariance
    original_propagate = impl.propagate_uncertainty

    def fault_propagate(value, standard_uncertainty, covariance, u_model,
                        keep_covariance=True):
        return original_propagate(value, standard_uncertainty, covariance, u_model,
                                  keep_covariance=False)
    findings.append(inject("uncertainty propagation discards covariance",
                           "propagate_uncertainty", fault_propagate, suite.run_e7,
                           ("E7.8",)))

    # F6 -- applicability always answers due
    def fault_applicability(state, branch_requires, unknown_cycle_branch_event):
        return {"state": state.id, "branch": "later-of", "required_events": [],
                "event_status": {}, "verdict": "due", "reason": "constant",
                "compared_date_with_cycle_count": False}
    findings.append(inject("applicability returns a constant verdict",
                           "evaluate_applicability", fault_applicability, suite.run_e4,
                           ("E4.1",)))

    # F7 -- evidence custody permits any relabelling
    def fault_reclassify(record, target_class):
        return {"record": record.id, "origin": record.origin,
                "from_class": record.evidence_class, "to_class": target_class,
                "target_class_known": True, "permitted": True, "reason": "permissive"}
    findings.append(inject("evidence custody permits any promotion",
                           "attempt_reclassify", fault_reclassify, suite.run_e1,
                           ("E1.4",)))

    # F8 -- bounded display declares itself complete
    original_project_obligations = impl.project_obligations

    def fault_obligations(obligations, display_budget, policy, policy_version,
                          graph_version):
        result = original_project_obligations(obligations, display_budget, policy,
                                              policy_version, graph_version)
        result["display_is_complete_account"] = True
        return result
    findings.append(inject("bounded display declares itself complete",
                           "project_obligations", fault_obligations, suite.run_e1,
                           ("E1.8",)))

    # F9 -- credit copies the earlier verdict
    original_credit = impl.evaluate_credit

    def fault_credit(record, source_text, credit_clause_window, expected_subject,
                     expected_configuration, expected_effectivity,
                     successor_required_elements, other_available_elements):
        result = original_credit(record, source_text, credit_clause_window,
                                 expected_subject, expected_configuration,
                                 expected_effectivity, successor_required_elements,
                                 other_available_elements)
        result["successor_verdict"] = record.earlier_verdict
        return result
    findings.append(inject("credit copies the earlier verdict", "evaluate_credit",
                           fault_credit, suite.run_e5, ("E5.9", "E5.11")))

    # F10 -- release evaluation is a constant
    def fault_release(graph, bolt_diameter_mm, washer_bore_mm, required_clearance_mm):
        return {"bolt_diameter_mm": bolt_diameter_mm, "washer_bore_mm": washer_bore_mm,
                "derived_clearance_mm": 0.5, "condition": "diametral clearance >= 0.2 mm",
                "condition_hardness": "hard", "verdict": "satisfied",
                "release_blocked": False, "explanation_paths": [],
                "dependents_auto_changed": [], "graph_version": graph.version,
                "included_edge_kinds": [], "completeness": "constant",
                "world_complete": False}
    findings.append(inject("release evaluation is a constant", "evaluate_assembly_release",
                           fault_release, suite.run_e2, ("E2.1", "E2.2", "E2.3")))

    # F11 -- W resolves everything, including an undeclared operation
    def fault_resolve_w(event, declared_operation):
        return {"event": event.id, "control": event.control,
                "declared_operation": declared_operation, "operation_declared": True,
                "operation_known": True, "status": "resolved", "reason": "permissive",
                "writes_state_directly": True, "may_emit_proposal": True}
    findings.append(inject("W resolves an undeclared operation and writes state",
                           "resolve_w", fault_resolve_w, suite.run_e1, ("E1.7",)))

    # F12 -- normative evaluation collapses to one verdict
    def fault_normative(effect, action_status, due, waiver=None):
        return {"effect": effect, "action_status": action_status, "due": due,
                "verdict": "satisfied", "reason": "constant",
                "changes_target_obligation": False, "implies_action_occurred": False,
                "erases_original_rule": False}
    findings.append(inject("normative evaluation collapses to one verdict",
                           "evaluate_normative", fault_normative, suite.run_e4,
                           ("E4.3", "E4.4", "E4.5")))

    undetected = [item for item in findings if not item["detected"]]
    document = {
        "audit": "supplemental-suite-fault-injection",
        "question": "would the suite turn red if the production module were wrong?",
        "faults_injected": len(findings),
        "faults_detected": len(findings) - len(undetected),
        "undetected_faults": [item["fault"] for item in undetected],
        "findings": findings,
        "interpretation":
            "Each row shows which assertions turned red once a specific production "
            "function was broken. An undetected fault marks an assertion gap in the "
            "suite, not a property of the design.",
    }
    print(json.dumps(document, indent=2, sort_keys=True))
    return 0 if not undetected else 1


if __name__ == "__main__":
    raise SystemExit(main())
