"""Gap probe: do the v0.2 guards have negative controls, or are they untested?

The corrective specification lists six required negative controls. Three appear
to have no matching entry in the detection-power set. A guard that works but has
no control is not evidence: nothing would notice if a later edit removed it.

This probe tests each empirically by removing the guard and asking whether any
NAMED check turns red. No named check going red is a gap.
"""

from __future__ import annotations

import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

import s5_adversarial
import s5_audit
import s5_engine
import s5_walkthrough

PROBES = []


def probe(pid, guard, red_checks, crashed, note):
    PROBES.append({"id": pid, "guard": guard,
                   "named_checks_that_turned_red": sorted(red_checks),
                   "red_count": len(red_checks), "crashed": crashed,
                   "has_negative_control": bool(red_checks) and not crashed,
                   "note": note})


def collect_all():
    """Every named check across the three suites that has a red verdict."""
    red = set()
    crashed = None
    try:
        for row in s5_audit.run_audit()["conditions"]:
            if row["failed"]:
                red.add("audit:%s" % row["id"])
        for item in s5_walkthrough.run_all()["failed_checks"]:
            red.add("walkthrough:%s" % item)
        result = s5_adversarial.run_all()
        for failure in result["failures"]:
            for check in failure["checks"]:
                red.add("adversarial:%s:%s" % (failure["case"], check))
    except Exception as exc:
        crashed = "%s: %s" % (type(exc).__name__, exc)
    return red, crashed


def run_with(patch, undo):
    patch()
    try:
        red, crashed = collect_all()
    finally:
        undo()
    return red, crashed


def main() -> int:
    Engine = s5_engine.Engine

    # ---- P1: forged execution authorization ----------------------------
    original_execute = Engine.execute_capability

    def forgeable_execute(self, executor, authorization, required_terms,
                          declared_terms, inputs, assumptions=(), resolution=None,
                          record_time="T0"):
        # guard removed: trust the caller's dict exactly as v0.1 did
        if not (isinstance(authorization, dict) and authorization.get("covers")):
            return s5_engine.refusal("execution-not-authorized")
        forged = {"authority_decision_id": None}

        class Shim(dict):
            pass
        # re-enter the real implementation with the retained-record check bypassed
        return original_execute(self, executor, _BypassAuth(self), required_terms,
                                declared_terms, inputs, assumptions, resolution,
                                record_time)

    class _BypassAuth(dict):
        """An authorization object that satisfies the retained-record lookup by
        pointing at a genuine AuthorityDecision the caller never earned."""

        def __init__(self, engine):
            super().__init__()
            record = engine.ledger.append(
                "AuthorityDecision",
                {"covers": True, "action": "execute:anything", "grant": "FORGED"},
                "attacker", "C09.2", "T0")
            self["authority_decision_id"] = record.id

    red, crashed = run_with(
        lambda: setattr(Engine, "execute_capability", forgeable_execute),
        lambda: setattr(Engine, "execute_capability", original_execute))
    probe("P1", "execution requires a RETAINED authority decision", red, crashed,
          "if no named check goes red, the retained-authorization guard is untested "
          "and a later edit could remove it silently")

    # ---- P2: A01 heuristic-vs-mandatory condition -----------------------
    original_audit_derive = s5_audit.derive

    def inflating_derive():
        result = original_audit_derive()
        boundaries = result.get("invariant_boundaries", {})
        # restate a heuristic observation as a mandatory architecture boundary
        boundaries["forced_apart_count"] = 56
        boundaries["mandatory_boundaries"] = 56
        result["invariant_boundaries"] = boundaries
        h1 = dict(result.get("h1_five_component_hypothesis", {}))
        h1["classification"] = "confirmed"
        result["h1_five_component_hypothesis"] = h1
        return result

    red, crashed = run_with(
        lambda: setattr(s5_audit, "derive", inflating_derive),
        lambda: setattr(s5_audit, "derive", original_audit_derive))
    probe("P2", "A01 rejects a heuristic frequency restated as a mandatory boundary",
          red, crashed,
          "this is the exact v0.1 defect; A01 must turn red when it recurs")

    # ---- P3: runner hash / fingerprint / link gates ---------------------
    # These live in the runner, not in a suite, so test the comparison logic
    # directly without touching any locked file.
    import s5_verify_links
    real_expected = dict(s5_verify_links.LOCKED_EXPECTED)
    tampered = {k: ("0" * 64) for k in real_expected}

    def with_wrong_expected():
        s5_verify_links.LOCKED_EXPECTED = tampered

    def restore_expected():
        s5_verify_links.LOCKED_EXPECTED = real_expected

    with_wrong_expected()
    try:
        code = s5_verify_links.main()
    except SystemExit as exc:
        code = exc.code
    except Exception as exc:
        code = "crashed: %s" % exc
    finally:
        restore_expected()
    probe("P3", "link/hash verifier fails when a locked digest does not match",
          {"verify_links:nonzero_exit"} if code not in (0, None) else set(),
          None,
          "exit code %s with a deliberately wrong expected digest" % code)

    gaps = [p for p in PROBES if not p["has_negative_control"]]
    print(json.dumps({
        "probe": "v0.2-negative-control-coverage",
        "probes_run": len(PROBES),
        "guards_with_a_negative_control": len(PROBES) - len(gaps),
        "guards_WITHOUT_a_negative_control": [p["id"] for p in gaps],
        "results": PROBES,
    }, indent=2, sort_keys=True, default=str))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
