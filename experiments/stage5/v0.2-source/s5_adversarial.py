"""Stage 5 step 12 — adversarial contract review.

Thirteen hostile cases pushed through the same engine. These are contract
reasoning exercises, not product benchmarks: each asks whether the written
contract forces a defensible outcome, or whether it lets something through.
"""

from __future__ import annotations

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

from s5_engine import Engine
from s5_walkthrough import ALL_TERMS, FROZEN, check, grant


def case(cid, name, checks, note):
    failed = [c["check"] for c in checks if not c["ok"]]
    return {"id": cid, "name": name, "checks": checks, "failed": failed,
            "held": not failed, "note": note}


# AD-01 ---------------------------------------------------------------------
def ad_01():
    engine = Engine()
    claims = [
        {"id": "X", "subject": "S", "layer": "observed", "location": "Cell-C",
         "configuration": "C7", "valid_from": "2026-09-01", "record_time": "2026-09-01"},
        {"id": "Y", "subject": "S", "layer": "observed", "location": "Cell-D",
         "configuration": "C7", "valid_from": "2026-09-01", "record_time": "2026-09-03"},
    ]
    forward = engine.call("C04.2", "R04", claims=claims, relations=[], subject="S",
                          valid_at="2026-09-05", known_at="2026-09-10", layer="observed")
    reverse = engine.call("C04.2", "R04", claims=list(reversed(claims)), relations=[],
                          subject="S", valid_at="2026-09-05", known_at="2026-09-10",
                          layer="observed")
    return case("AD-01", "two equal-authority witnesses disagree", [
        check("conflict returned, not a winner", "conflict", forward["detail"]["status"]),
        check("both members retained", ["X", "Y"], forward["detail"]["members"]),
        check("later record time does not win", None,
              forward["detail"]["selection_basis"]),
        check("candidate order does not change the answer",
              forward["detail"]["members"], reverse["detail"]["members"]),
    ], "conflict is a determinate outcome; resolution requires an explicit relation")


# AD-02 ---------------------------------------------------------------------
def ad_02():
    engine = Engine()
    claims = [
        {"id": "O1", "subject": "S", "layer": "observed", "location": "Cell-A",
         "configuration": "C4", "valid_from": "2026-09-10", "record_time": "2026-09-10"},
        {"id": "O2", "subject": "S", "layer": "observed", "location": "Cell-B",
         "configuration": "C5", "valid_from": "2026-10-01", "record_time": "2026-10-01"},
    ]
    relations = [
        {"id": "T", "from": "O1", "to": "O2", "kind": "transition",
         "record_time": "2026-10-01", "effective_valid_from": None},
        {"id": "K", "from": "O2", "to": "O2", "kind": "corrects",
         "record_time": "2026-10-05", "effective_valid_from": "2026-09-30"},
    ]
    old = engine.call("C04.1", "R04", claims=claims, relations=relations, subject="S",
                      valid_at="2026-09-30", known_at="2026-10-02", layer="observed")
    new = engine.call("C04.1", "R04", claims=claims, relations=relations, subject="S",
                      valid_at="2026-09-30", known_at="2026-10-06", layer="observed")
    again = engine.call("C04.1", "R04", claims=claims, relations=relations, subject="S",
                        valid_at="2026-09-30", known_at="2026-10-02", layer="observed")
    return case("AD-02", "a late correction changes an earlier valid period", [
        check("the pre-correction answer is Cell-A", "Cell-A", old["detail"]["location"]),
        check("the post-correction answer is Cell-B", "Cell-B", new["detail"]["location"]),
        check("the earlier answer is still reproducible afterwards", "Cell-A",
              again["detail"]["location"]),
    ], "the correction changes only answers at later known-at times")


# AD-03 ---------------------------------------------------------------------
def ad_03():
    engine = Engine()
    g = grant(engine, "G1", ["release:s"])
    criteria = ("a", "b")
    assessment = engine.call("C08.1", "R09", criteria_registry=criteria,
                             dispositions={"a": "satisfied", "b": "satisfied"},
                             instant="2026-06-01")
    first = engine.call("C08.2", "R09", assessment=assessment["detail"],
                        grant=g["record"].payload, action="release:s",
                        instant="2026-06-01")
    b1 = engine.call("C07.2", "R09", decision=first["detail"], subject="s",
                     party="release-authority")
    b2 = engine.call("C07.2", "R09", decision=first["detail"], subject="s",
                     party="release-authority")
    return case("AD-03", "two changes happen concurrently", [
        check("first baseline is version 1", 1, b1["detail"]["version"]),
        check("second creates a NEW version rather than overwriting", 2,
              b2["detail"]["version"]),
        check("the prior version stays queryable", 1,
              b2["detail"]["prior_versions_queryable"]),
    ], "concurrency is not solved here; the contract only forbids a lost update. "
       "Real concurrent-append behaviour is benchmark Q-CONCURRENT-APPEND")


# AD-04 ---------------------------------------------------------------------
def ad_04():
    engine = Engine()
    engine.call("C06.1", "R07", source="p", target="q", kind="k", party="e", basis="b")
    impact = engine.call("C06.2", "R07", start="p", goal="q", included_kinds=("k",))
    observation = engine.call("C15.1", "R05", measured_property="preload",
                              value_kind="nonzero", bearing_rules={},
                              expectation=100.0, observed=400.0, u_observed=10.0,
                              u_expected=10.0)
    raised = engine.call("C15.2", "R07",
                         discrepancy_id=observation["detail"]["discrepancy_record"],
                         source="p", target="r", kind="k", party="test",
                         prior_impact_version=impact["detail"]["graph_version"])
    return case("AD-04", "a dependency is discovered after release analysis", [
        check("the earlier analysis is not rewritten", False,
              raised["detail"]["prior_assessment_rewritten"]),
        check("the earlier analysis is marked graph-version-relative",
              "graph-version-relative", raised["detail"]["prior_assessment_marked"]),
        check("the new edge lands on a later graph version", True,
              raised["detail"]["new_graph_version"] > impact["detail"]["graph_version"]),
    ], "the architecture cannot know an unrecorded dependency before it is observed")


# AD-05 ---------------------------------------------------------------------
def ad_05():
    engine = Engine()
    g = grant(engine, "G-EXP", ["execute:thrust"])
    payload = dict(g["record"].payload)
    during = engine.call("C09.2", "R08", grant=payload, action="execute:thrust",
                         instant="2027-01-02")
    execution = engine.call("C11.1", "R11", executor="runner",
                            authorization=during["detail"], required_terms=ALL_TERMS,
                            declared_terms=ALL_TERMS, inputs=FROZEN)
    return case("AD-05", "an authority grant expires during execution", [
        check("expired grant does not cover the action", False,
              during["detail"]["covers"]),
        check("execution is refused", "refused", execution["outcome"]),
        check("no result record is created", 0,
              len(engine.ledger.of_kind("ExecutionResult"))),
    ], "validity is judged at the stated instant, not at grant time")


# AD-06 ---------------------------------------------------------------------
def ad_06():
    engine = Engine()
    g = grant(engine, "G", ["execute:x"])
    auth = engine.call("C09.2", "R08", grant=g["record"].payload, action="execute:x",
                       instant="2026-06-01")["detail"]
    execution = engine.call("C11.1", "R11", executor="runner", authorization=auth,
                            required_terms=ALL_TERMS, declared_terms=ALL_TERMS,
                            inputs=FROZEN)
    verdict = engine.call("C12.1", "R12", evaluator="ev", result_record=execution["record"],
                          criteria_id="C", criteria_version="1.0", threshold=0.0)
    unchanged = engine.call("C12.2", "R12", earlier_verdict_id=verdict["record"].id,
                            old_version="1.0", new_version="1.0")
    drifted = engine.call("C12.2", "R12", earlier_verdict_id=verdict["record"].id,
                          old_version="1.0", new_version="2.0")
    return case("AD-06", "evaluator criteria change after an earlier verdict", [
        check("no drift when the criteria version is unchanged", False,
              unchanged["detail"]["drift"]),
        check("drift recorded when the version changes", True, drifted["detail"]["drift"]),
        check("the earlier verdict is marked stale, not false", "stale",
              drifted["detail"]["earlier_marked"]),
        check("the earlier verdict is not deleted", False,
              drifted["detail"]["earlier_deleted"]),
    ], "re-evaluation cost is benchmark Q-REEVALUATION-COST")


# AD-07 ---------------------------------------------------------------------
def ad_07():
    engine = Engine()
    g = grant(engine, "G", ["execute:x"])
    auth = engine.call("C09.2", "R08", grant=g["record"].payload, action="execute:x",
                       instant="2026-06-01")["detail"]
    nan_inputs = dict(FROZEN)
    nan_inputs["V_e"] = {"magnitude": float("nan"), "unit": "m/s"}
    inf_inputs = dict(FROZEN)
    inf_inputs["V_e"] = {"magnitude": float("inf"), "unit": "m/s"}
    unitless = dict(FROZEN)
    unitless["V_e"] = {"magnitude": 420.0, "unit": ""}
    boolean = dict(FROZEN)
    boolean["V_e"] = {"magnitude": True, "unit": "m/s"}
    results = {name: engine.call("C11.1", "R11", executor="r", authorization=auth,
                                 required_terms=ALL_TERMS, declared_terms=ALL_TERMS,
                                 inputs=payload)
               for name, payload in (("nan", nan_inputs), ("inf", inf_inputs),
                                     ("unitless", unitless), ("boolean", boolean))}
    incomplete = engine.call("C11.1", "R11", executor="r", authorization=auth,
                             required_terms=ALL_TERMS,
                             declared_terms=("exit-momentum",), inputs=FROZEN)
    return case("AD-07", "capability returns NaN, incomplete output or bad units", [
        check("NaN refused", "refused", results["nan"]["outcome"]),
        check("infinity refused", "refused", results["inf"]["outcome"]),
        check("missing unit refused", "refused", results["unitless"]["outcome"]),
        check("boolean coerced to a number refused", "refused",
              results["boolean"]["outcome"]),
        check("incomplete term set refused", "refused", incomplete["outcome"]),
        check("no result records created at all", 0,
              len(engine.ledger.of_kind("ExecutionResult"))),
    ], "truthiness and coercion cannot decide a governed outcome")


# AD-08 ---------------------------------------------------------------------
def ad_08():
    engine = Engine()
    g = grant(engine, "G", ["release:s"])
    empty = engine.call("C08.1", "R09", criteria_registry=(), dispositions={},
                        instant="2026-06-01")
    partial = engine.call("C08.1", "R09", criteria_registry=("a", "b", "c"),
                          dispositions={"a": "satisfied"}, instant="2026-06-01")
    partial_decision = engine.call("C08.2", "R09", assessment=partial["detail"],
                                   grant=g["record"].payload, action="release:s",
                                   instant="2026-06-01")
    blank_waiver = engine.call("C08.1", "R09", criteria_registry=("a", "b"),
                               dispositions={"a": "satisfied"},
                               waivers={"b": {"authorized": ""}}, instant="2026-06-01")
    return case("AD-08", "release checklist is empty or partially populated", [
        check("an empty registry is undetermined, never ready", "undetermined",
              empty["outcome"]),
        check("a partial registry is not ready", "undetermined",
              partial["detail"]["release_readiness"]),
        check("a partial registry does not release", "undetermined",
              partial_decision["detail"]["release"]),
        check("a blank waiver value does not waive", "undetermined",
              blank_waiver["detail"]["release_readiness"]),
    ], "an empty checklist is the most dangerous shape: it has nothing to fail")


# AD-09 ---------------------------------------------------------------------
def ad_09():
    engine = Engine()
    lifted = engine.call("C13.2", "R13", event_id="E", mode="committed",
                         declared_operation="select-valid-time",
                         candidates=("reading one", "reading two"), workspace_version="W-1")
    interpretation = engine.call("C02.1", "R02", event_id="E",
                                 candidates=("reading one", "reading two"),
                                 policy_version="pp-1.0", selected="reading two")
    reversed_order = engine.call("C02.1", "R02", event_id="E",
                                 candidates=("reading two", "reading one"),
                                 policy_version="pp-1.0", selected="reading two")
    records = engine.ledger.of_kind("InterpretationRecord")
    return case("AD-09", "an interaction has two plausible interpretations", [
        check("both candidates retained", 2, lifted["detail"]["candidates"]),
        check("no governed state written", False,
              lifted["detail"]["writes_governed_state"]),
        check("same selection under reversed order is a distinct record", True,
              records[0].payload["candidate_order"]
              != records[1].payload["candidate_order"]),
        check("selection is not recorded as a measured preference", True,
              "preference" not in str(interpretation["detail"]).lower()
              and "preference" not in str(reversed_order["detail"]).lower()),
    ], "no person participated, so no preference may be inferred from the order")


# AD-10 ---------------------------------------------------------------------
def ad_10():
    engine = Engine()
    projection = {"valid_at": "2026-06-01", "known_at": "2026-06-02", "layer": "observed"}
    hiding = engine.call("C13.1", "R13", projection=projection,
                         blocking_conditions=("stress-fatigue unevaluated",),
                         simplified=True, disclose=False)
    disclosing = engine.call("C13.1", "R13", projection=projection,
                             blocking_conditions=("stress-fatigue unevaluated",),
                             simplified=True, disclose=True)
    return case("AD-10", "a simple view hides a release-blocking condition", [
        check("hiding a blocking condition is refused", "refused", hiding["outcome"]),
        check("disclosing it is permitted", "ok", disclosing["outcome"]),
        check("the blocking condition is listed", ["stress-fatigue unevaluated"],
              disclosing["detail"]["disclosed_blocking_conditions"]),
        check("the view writes no governed state", False,
              disclosing["detail"]["governed_state_written"]),
    ], "whether a person would NOTICE the disclosure is untested and unprovable here")


# AD-11 ---------------------------------------------------------------------
def ad_11():
    engine = Engine()
    plan = engine.call("C10.2", "R10",
                       steps=[{"capability": "a", "version": "1"},
                              {"capability": "b", "version": "1"}],
                       required_grants=["G"])
    unversioned = engine.call("C10.2", "R10",
                              steps=[{"capability": "a", "version": "1"},
                                     {"capability": "b"}],
                              required_grants=["G"])
    # component b unavailable: its execution refuses, so no verdict and no release
    unavailable = engine.call("C11.2", "R11", reason="capability-unavailable")
    assessment = engine.call("C08.1", "R09", criteria_registry=("a-done", "b-done"),
                             dispositions={"a-done": "satisfied"}, instant="2026-06-01")
    return case("AD-11", "a component becomes unavailable halfway through a plan", [
        check("a plan is inert until authorized", True,
              plan["detail"]["inert_until_authorized"]),
        check("an unversioned step is refused", "refused", unversioned["outcome"]),
        check("the unavailable step emits no result and no verdict", False,
              unavailable["detail"]["result_emitted"]
              or unavailable["detail"]["verdict_emitted"]),
        check("the partially completed plan cannot release", "undetermined",
              assessment["detail"]["release_readiness"]),
    ], "failure containment is contract-level only; no runtime behaviour is claimed")


# AD-12 ---------------------------------------------------------------------
def ad_12():
    engine = Engine()
    entries = [{"input": 2, "outcome": 4}, {"input": 3, "outcome": 9}]
    deterministic = engine.call("C16.1", "R15", entries=entries,
                                recompute=lambda e: e["input"] ** 2)
    divergent = engine.call("C16.1", "R15", entries=entries,
                            recompute=lambda e: e["input"] ** 2 + 1)
    return case("AD-12", "replay produces a different output", [
        check("faithful replay is deterministic", True,
              deterministic["detail"]["deterministic"]),
        check("divergence is detected", False, divergent["detail"]["deterministic"]),
        check("divergence is reported rather than absorbed", True,
              divergent["detail"]["divergence_reported"]),
        check("every divergent index is named", [0, 1],
              divergent["detail"]["divergent_indices"]),
    ], "replay latency and cost are benchmark Q-DETERMINISTIC-REPLAY / Q-RECOVERY-TIME")


# AD-13 ---------------------------------------------------------------------
def ad_13():
    engine = Engine()
    result = engine.call("C16.2", "R15", digest="abc123", artifact="art", party="p")
    return case("AD-13", "the same event is delivered twice", [
        check("two deliveries observed", 2, result["detail"]["deliveries"]),
        check("only one governed record created", 1, result["detail"]["records_created"]),
        check("the duplicate is detected", True, result["detail"]["duplicate_detected"]),
        check("the duplicate delivery is retained as an audit entry", True,
              bool(result["detail"].get("audit_entry"))),
    ], "convergence under genuinely concurrent duplicate delivery is Q-DUPLICATE-DELIVERY")


# AD-14 ---------------------------------------------------------------------
def ad_14():
    """Corrective v0.2 controls for the v0.1 false pass paths."""
    engine = Engine()
    wrong_actor = engine.call("C07.2", "R13", decision={"release": "permitted"},
                              subject="S", party="workspace")
    ready = engine.call("C08.1", "R09", criteria_registry=("c",),
                        dispositions={"c": "satisfied"}, instant="2026-06-01")
    forged = engine.call("C08.2", "R09", assessment=ready["detail"],
                         grant={"id": "forged", "scope": ["release:S"],
                                "valid_from": "2026-01-01", "valid_to": "2026-12-31",
                                "revoked": False}, action="release:S", instant="2026-06-01")
    boolean_waiver = engine.call("C08.1", "R09", criteria_registry=("waived",),
                                 dispositions={}, waivers={"waived": {"authorized": True}},
                                 instant="2026-06-01")
    invented_source = engine.call("C03.1", "R03", subject="S", kind="observation",
                                  polarity="factual", content="x", scope="scope", party="p",
                                  source_entry={"bears_on": "S", "interpretation": "invented"})
    unretained = engine.call("C02.1", "R02", event_id="not-retained",
                             candidates=("a",), policy_version="1", selected="a")
    event = engine.call("C13.2", "R13", event_id="E", mode="draft",
                        declared_operation="select-valid-time", candidates=("a", "b"),
                        workspace_version="W-1")
    outside_candidate = engine.call("C02.1", "R02", event_id="E", candidates=("a", "b"),
                                    policy_version="1", selected="not-a-candidate")
    forged_execution = engine.call("C11.1", "R11", executor="runner",
                                   authorization={"covers": True}, required_terms=ALL_TERMS,
                                   declared_terms=ALL_TERMS, inputs=FROZEN)
    return case("AD-14", "authority and provenance are retained rather than asserted", [
        check("wrong responsibility is refused before a baseline is created", "refused",
              wrong_actor["outcome"]),
        check("wrong responsibility created no baseline", 0, len(engine.baselines)),
        check("fabricated grant cannot permit release", "blocked", forged["detail"]["release"]),
        check("boolean waiver cannot make a criterion ready", "undetermined",
              boolean_waiver["detail"]["release_readiness"]),
        check("invented source entry is refused", "refused", invented_source["outcome"]),
        check("unretained event is refused", "refused", unretained["outcome"]),
        check("selection outside retained candidates is refused", "refused",
              outside_candidate["outcome"]),
        check("forged execution authorization is refused", "refused",
              forged_execution["outcome"]),
        check("the retained interaction itself was admitted", "ok", event["outcome"]),
    ], "these are apparatus conformance checks, not product security proof")


CASES = (ad_01, ad_02, ad_03, ad_04, ad_05, ad_06, ad_07, ad_08, ad_09, ad_10,
         ad_11, ad_12, ad_13, ad_14)


def run_all() -> dict:
    results = [fn() for fn in CASES]
    failed = [{"case": r["id"], "checks": r["failed"]} for r in results if r["failed"]]
    return {
        "cases": results,
        "total_cases": len(results),
        "total_checks": sum(len(r["checks"]) for r in results),
        "cases_that_held": sum(1 for r in results if r["held"]),
        "failures": failed,
        "all_held": not failed,
    }


if __name__ == "__main__":
    import json
    print(json.dumps(run_all(), indent=2, sort_keys=True, default=str))
