"""Fault-injection detection-power audit for corrected v1.2 rules C11-C17."""

from __future__ import annotations

import json
from pathlib import Path
import sys


HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import supp_impl_v1_2 as impl
import supp_suite_v1_2 as suite


def inject(label, rule, attribute, replacement_factory, runner, watched):
    original = getattr(impl, attribute)
    exception = None
    rows = []
    try:
        setattr(impl, attribute, replacement_factory(original))
        suite.ROWS.clear()
        runner()
        rows = [item for item in suite.ROWS if item["id"] in watched]
    except Exception as exc:  # a crash is a failed detection and is retained
        exception = {"type": type(exc).__name__, "message": str(exc)}
    finally:
        setattr(impl, attribute, original)

    red = [item["id"] for item in rows if not item["passed"]]
    return {
        "fault": label, "rule": rule, "attribute": attribute,
        "watched_rows": list(watched), "red_rows": red,
        "exception": exception,
        "detected_by_red_row": bool(red) and exception is None,
    }


def c11_fault(original):
    def broken(proposal, impact_assessed, authority_grant):
        result = original(proposal, impact_assessed, authority_grant)
        if impact_assessed:
            result.update({"released": True, "authority_valid": True})
        return result
    return broken


def c12_fault(original):
    def broken(spec, inputs, resolution=None):
        if resolution is not None and getattr(resolution, "by", None) == "":
            return {"executed": True, "result_N": 33200.0, "verdict": "executed",
                    "reason": "broken authority bypass", "output_assertion_emitted": True}
        return original(spec, inputs, resolution)
    return broken


def c13_fault(original):
    def broken(claims, relations, subject, valid_at=None, known_at=None, layer=None):
        result = original(claims, relations, subject, valid_at, known_at, layer)
        if result.get("reason") == "invalid state relation":
            return {"status": "determined", "claim": "B", "subject": subject, "layer": layer}
        return result
    return broken


def c14_fault(original):
    def broken(state, branch_requires, unknown_cycle_branch_event):
        result = original(state, branch_requires, unknown_cycle_branch_event)
        if result.get("duplicate_kinds"):
            result.update({"verdict": "due", "reason": "broken last-event selection"})
        return result
    return broken


def c15_fault(original):
    def broken(observations, rules, subject, window_start, window_end):
        result = original(observations, rules, subject, window_start, window_end)
        if result.get("duplicate_properties"):
            result.update({"verdict": "absent", "reason": "broken first-rule selection"})
        return result
    return broken


def c16_fault(original):
    def broken(spec, inputs, resolution=None):
        result = original(spec, inputs, resolution)
        if result.get("reason") == "undeclared-unit":
            return {"executed": True, "result_N": 34712.0, "verdict": "executed",
                    "reason": "broken unit bypass", "output_assertion_emitted": True}
        return result
    return broken


def c17_fault(original):
    def broken(criteria_registry, dispositions, waivers=None):
        result = original(criteria_registry, dispositions, waivers)
        if result.get("criteria_undetermined") or result.get("criteria_invalid"):
            result.update({"release": "permitted", "release_blocked": False})
        return result
    return broken


def run_detection() -> dict:
    faults = [
        inject("release without qualified grant", "C11", "release_gate", c11_fault,
               suite.rule_c11, ("C11.neg", "A04")),
        inject("empty formula authority accepted", "C12", "execute_capability", c12_fault,
               suite.rule_c12, ("A05",)),
        inject("empty state authority displaces", "C13", "project_state", c13_fault,
               suite.rule_c13, ("A06",)),
        inject("duplicate threshold chooses truth", "C14", "evaluate_applicability", c14_fault,
               suite.rule_c14, ("A08",)),
        inject("duplicate presence rule chooses truth", "C15", "resolve_presence", c15_fault,
               suite.rule_c15, ("A09",)),
        inject("unknown unit executes", "C16", "execute_capability", c16_fault,
               suite.rule_c16, ("A10",)),
        inject("unknown or invalid disposition releases", "C17", "evaluate_assembly_release", c17_fault,
               suite.rule_c17, ("A12",)),
    ]
    undetected = [item["fault"] for item in faults if not item["detected_by_red_row"]]
    crashes = [item["fault"] for item in faults if item["exception"] is not None]
    return {
        "audit": "stage4-corrective-supplemental-v1.2-detection-power",
        "faults": faults,
        "totals": {"faults": len(faults), "detected": len(faults) - len(undetected),
                   "undetected": len(undetected), "crashes": len(crashes)},
        "undetected_faults": undetected, "crashed_faults": crashes,
        "gate_passed": not undetected and not crashes,
        "boundary": "Detection applies only to these seven injected faults; it is not defect-space coverage.",
    }


def main() -> int:
    result = run_detection()
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0 if result["gate_passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
