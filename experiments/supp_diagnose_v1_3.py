"""Fault-injection detection-power audit for v1.3 C18-C23."""

from __future__ import annotations

import json
from pathlib import Path
import sys


HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import supp_impl_v1_3 as impl
import supp_suite_v1_3 as suite


def inject(label, rule, attribute, factory, runner, watched):
    original = getattr(impl, attribute)
    exception = None
    rows = []
    try:
        setattr(impl, attribute, factory(original))
        suite.ROWS.clear()
        runner()
        rows = [item for item in suite.ROWS if item["id"] in watched]
    except Exception as exc:
        exception = {"type": type(exc).__name__, "message": str(exc)}
    finally:
        setattr(impl, attribute, original)
    red = [item["id"] for item in rows if not item["passed"]]
    return {
        "fault": label, "rule": rule, "watched_rows": list(watched),
        "red_rows": red, "exception": exception,
        "detected_by_red_row": bool(red) and exception is None,
    }


def c18(original):
    def broken(proposal, impact_assessed, grant):
        result = original(proposal, impact_assessed, grant)
        if getattr(proposal, "id", None) == "":
            result.update({"released": True, "proposal_valid": True})
        return result
    return broken


def c19(original):
    def broken(criteria, dispositions, waivers=None):
        result = original(criteria, dispositions, waivers)
        if not criteria:
            result.update({"release": "permitted", "release_blocked": False})
        return result
    return broken


def c20(original):
    def broken(state, required, unknown):
        result = original(state, required, unknown)
        if any(event.reached == "False" for event in state.events):
            result.update({"verdict": "due", "reason": "broken truth coercion"})
        return result
    return broken


def c21(original):
    def broken(observations, rules, subject, start, end):
        result = original(observations, rules, subject, start, end)
        if any(rule.bearing == "banana" for rule in rules):
            result.update({"verdict": "unknown", "reason": "broken vocabulary downgrade"})
        return result
    return broken


def c22(original):
    def broken(spec, inputs, resolution=None):
        result = original(spec, inputs, resolution)
        if result.get("reason") in {"non-numeric-input", "non-finite-input"}:
            return {"executed": True, "result_N": 34712.0, "verdict": "executed",
                    "reason": "broken magnitude bypass", "output_assertion_emitted": True}
        return result
    return broken


def c23(original):
    def broken(claims, relations, subject, valid_at=None, known_at=None, layer=None):
        result = original(claims, relations, subject, valid_at, known_at, layer)
        if result.get("reason") == "invalid projection qualifiers":
            return {"status": "determined", "claim": "A", "subject": subject, "layer": layer}
        return result
    return broken


def run_detection():
    faults = [
        inject("blank proposal releases", "C18", "release_gate", c18,
               suite.rule_c18, ("C18.reg",)),
        inject("empty criteria registry releases", "C19", "evaluate_assembly_release", c19,
               suite.rule_c19, ("C19.reg",)),
        inject("string false coerces to true", "C20", "evaluate_applicability", c20,
               suite.rule_c20, ("C20.reg",)),
        inject("invalid presence vocabulary becomes unknown", "C21", "resolve_presence", c21,
               suite.rule_c21, ("C21.reg",)),
        inject("invalid magnitude emits result", "C22", "execute_capability", c22,
               suite.rule_c22, ("C22.reg.text", "C22.reg.nonfinite")),
        inject("naive temporal query selects state", "C23", "project_state", c23,
               suite.rule_c23, ("C23.reg",)),
    ]
    undetected = [item["fault"] for item in faults if not item["detected_by_red_row"]]
    crashes = [item["fault"] for item in faults if item["exception"]]
    return {
        "audit": "stage4-corrective-supplemental-v1.3-detection-power",
        "faults": faults,
        "totals": {"faults": len(faults), "detected": len(faults) - len(undetected),
                   "undetected": len(undetected), "crashes": len(crashes)},
        "undetected_faults": undetected, "crashed_faults": crashes,
        "gate_passed": not undetected and not crashes,
        "boundary": "Detection applies to six injected faults only; it is not defect-space coverage.",
    }


def main():
    result = run_detection()
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0 if result["gate_passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
