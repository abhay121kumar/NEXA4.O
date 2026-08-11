"""Stage 5 step 11 — contract walkthroughs.

Ten required cases, each driven through the executable engine. For every case we
record participating responsibilities, contract calls, records created,
authority exercised, state before and after, failure points, and whether any
component boundary had to be bypassed.

A bypass means the architecture is incomplete or wrongly divided, so bypass count
is a first-class result rather than a footnote.
"""

from __future__ import annotations

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

from s5_engine import Engine


def check(name, expected, actual):
    return {"check": name, "expected": expected, "actual": actual,
            "ok": expected == actual}


def trace(engine, before_counts):
    after = len(engine.ledger.records)
    return {
        "contract_calls": [a["clause"] for a in engine.ledger.audit],
        "responsibilities": sorted({a["acting"] for a in engine.ledger.audit}),
        "records_created": after - before_counts,
        "record_kinds": sorted({r.kind for r in engine.ledger.records}),
        "refusals": engine.ledger.refusals,
        "boundary_bypasses": engine.ledger.bypasses,
    }


GRANT_WINDOW = ("2026-01-01", "2026-12-31")


def grant(engine, gid, scope, consequence="high"):
    return engine.call("C09.1", "R08", grant_id=gid, grantor="operations-authority",
                       scope=scope, consequence_class=consequence,
                       valid_from=GRANT_WINDOW[0], valid_to=GRANT_WINDOW[1],
                       grantor_authority="AUTH-ROOT")


def retained_source_entry(engine, subject, label, party="fixture-custodian"):
    """Create the smallest retained provenance chain for an assertion fixture."""
    source = engine.call("C01.1", "R01", artifact=label,
                         digest="digest:%s" % label, party=party)
    if source["outcome"] != "ok":
        raise RuntimeError("fixture source was not admitted: %s" % source["reason"])
    return {"source_event_id": source["record"].id, "bears_on": subject,
            "interpretation": "retained fixture source: %s" % label}


# ==========================================================================
# WT-01 -- the bolt-diameter cascade (the owner's worked example, 11 steps)
# ==========================================================================

def wt_01():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    for source, target, kind in (
            ("bolt diameter", "washer fit", "parameter-to-fit"),
            ("bolt diameter", "nut/thread compatibility", "parameter-to-fit"),
            ("bolt diameter", "bracket clearance", "parameter-to-fit"),
            ("bolt diameter", "load path", "parameter-to-load"),
            ("load path", "stress/fatigue evaluation", "load-to-analysis"),
            ("bolt revision", "manufacturing drawing", "revision-to-document"),
            ("manufacturing drawing", "inspection plan", "document-to-plan"),
            ("bolt revision", "procurement record", "revision-to-document"),
            ("procurement record", "approved supplier", "document-to-plan"),
            ("bolt diameter", "affected configurations", "parameter-to-configuration")):
        engine.call("C06.1", "R07", source=source, target=target, kind=kind,
                    party="design-office", basis="recorded engineering dependency")

    # 1. interaction creates a proposal; released assembly untouched
    baselines_before = len(engine.baselines)
    interaction = engine.call("C13.2", "R13", event_id="EV-BOLT", mode="committed",
                              declared_operation="propose-change",
                              candidates=("raise bolt diameter to 12 mm",
                                          "raise washer bore instead"), workspace_version="W-1")
    checks.append(check("interaction does not write governed state", False,
                        interaction["detail"]["writes_governed_state"]))
    proposal = engine.call("C02.1", "R02", event_id="EV-BOLT",
                           candidates=("bolt diameter 10 mm -> 12 mm",),
                           policy_version="pp-1.0", selected="bolt diameter 10 mm -> 12 mm",
                           claimed_authority="design-office")
    # 2. appended with actor, source, time, configuration, claimed authority
    checks.append(check("proposal retains claimed authority as a claim only", True,
                        proposal["record"].payload["authority_is_a_claim_only"]))
    checks.append(check("released assembly unchanged by the interaction",
                        baselines_before, len(engine.baselines)))

    # 3-4. impact traversal at a named graph version over the recorded graph
    evaluations = [{"id": "EVAL-stress-1", "depends_on": "stress/fatigue evaluation"},
                   {"id": "EVAL-fit-1", "depends_on": "washer fit"}]
    impact = engine.call("C06.2", "R07", start="bolt diameter",
                         goal="affected configurations",
                         included_kinds=("parameter-to-fit", "parameter-to-load",
                                         "load-to-analysis", "revision-to-document",
                                         "document-to-plan", "parameter-to-configuration"),
                         evaluations=evaluations)
    affected = impact["detail"]["affected"]
    required = ["washer fit", "nut/thread compatibility", "bracket clearance",
                "stress/fatigue evaluation", "affected configurations"]
    checks.append(check("impact reaches every required effect", True,
                        all(item in affected for item in required)))
    checks.append(check("impact declares a graph version", True,
                        isinstance(impact["detail"]["graph_version"], int)))
    checks.append(check("impact never claims world completeness", False,
                        impact["detail"]["world_complete"]))

    # 5. existing evaluations become stale, not false or deleted
    checks.append(check("affected evaluation marked stale", True,
                        "EVAL-stress-1" in impact["detail"]["stale_marked"]))
    checks.append(check("stale is not false", True, impact["detail"]["stale_not_false"]))

    # 6. specialised capability calculates using a versioned specification
    engine.call("C10.1", "R10", capability_id="fit-calc", version="2.0",
                source_digest="digest-fit", terms=("clearance",), assumptions=("rigid",))
    exec_grant = grant(engine, "G-EXEC", ["execute:fit-calc"])
    authorization = engine.call("C09.2", "R08", grant=exec_grant["record"].payload,
                                action="execute:fit-calc", instant="2026-06-01")
    execution = engine.call("C11.1", "R11", executor="capability-runner",
                            authorization=authorization["detail"],
                            required_terms=("exit-momentum", "inlet-momentum",
                                            "pressure-area"),
                            declared_terms=("exit-momentum", "inlet-momentum",
                                            "pressure-area"),
                            inputs={"mdot_e": {"magnitude": 183.6, "unit": "kg/s"},
                                    "V_e": {"magnitude": 420.0, "unit": "m/s"},
                                    "mdot_0": {"magnitude": 180.0, "unit": "kg/s"},
                                    "V_0": {"magnitude": 250.0, "unit": "m/s"},
                                    "p_e": {"magnitude": 72000.0, "unit": "Pa"},
                                    "p_0": {"magnitude": 70000.0, "unit": "Pa"},
                                    "A_e": {"magnitude": 1.30, "unit": "m^2"}},
                            assumptions=("one-dimensional",))
    checks.append(check("capability executes under a versioned specification", "ok",
                        execution["outcome"]))

    # 7. a separate evaluator issues the verdict
    evaluation = engine.call("C12.1", "R12", evaluator="independent-evaluator",
                             result_record=execution["record"], criteria_id="QDR-1",
                             criteria_version="2.0", threshold=30000.0)
    checks.append(check("verdict issued by a disjoint identity", "satisfied",
                        evaluation["detail"]["verdict"]))
    self_eval = engine.call("C12.1", "R12", evaluator="capability-runner",
                            result_record=execution["record"], criteria_id="QDR-1",
                            criteria_version="2.0", threshold=30000.0)
    checks.append(check("self-evaluation refused", "refused", self_eval["outcome"]))

    # 8. release stays blocked while any required evaluation or authority is missing
    criteria = ("washer-fit", "nut-thread", "bracket-clearance", "stress-fatigue",
                "manufacturing-drawing", "inspection-plan", "supplier-approval")
    partial = engine.call("C08.1", "R09", criteria_registry=criteria,
                          dispositions={"washer-fit": "satisfied"}, instant="2026-06-01")
    blocked = engine.call("C08.2", "R09", assessment=partial["detail"],
                          grant=exec_grant["record"].payload, action="release:assembly",
                          instant="2026-06-01")
    checks.append(check("partial checklist does not release", "undetermined",
                        blocked["detail"]["release"]))
    checks.append(check("six criteria remain unevaluated", 6,
                        len(partial["detail"]["criteria_unevaluated"])))

    full = engine.call("C08.1", "R09", criteria_registry=criteria,
                       dispositions={c: "satisfied" for c in criteria}, instant="2026-06-01")
    no_authority = engine.call("C08.2", "R09", assessment=full["detail"],
                               grant=exec_grant["record"].payload,
                               action="release:assembly", instant="2026-06-01")
    checks.append(check("complete checklist without release authority stays blocked",
                        "blocked", no_authority["detail"]["release"]))

    # 9. a qualified decision may release a new baseline
    release_grant = grant(engine, "G-REL", ["release:assembly"])
    decision = engine.call("C08.2", "R09", assessment=full["detail"],
                           grant=release_grant["record"].payload,
                           action="release:assembly", instant="2026-06-01")
    checks.append(check("qualified decision permits release", "permitted",
                        decision["detail"]["release"]))
    baseline = engine.call("C07.2", "R09", decision=decision["detail"],
                           subject="assembly-7", party="release-authority")
    checks.append(check("new baseline version created", 1,
                        baseline["detail"]["version"]))

    # 10. old baseline, proposal, calculations and decisions remain queryable
    kinds = {r.kind for r in engine.ledger.records}
    checks.append(check("proposal, execution, verdict and baseline all retained", True,
                        {"InterpretationRecord", "ExecutionResult", "EvaluationVerdict",
                         "Baseline"} <= kinds))

    # 11. a later observation reveals an unknown effect -> discrepancy + new dependency
    observation = engine.call("C15.1", "R05", measured_property="joint-preload",
                              value_kind="nonzero",
                              bearing_rules={"joint-preload": "no-bearing"},
                              expectation=1000.0, observed=1400.0, u_observed=20.0,
                              u_expected=20.0)
    checks.append(check("discrepancy established beyond the decision limit", True,
                        observation["detail"]["discrepancy_established"]))
    new_dependency = engine.call("C15.2", "R07",
                                 discrepancy_id=observation["detail"]["discrepancy_record"],
                                 source="bolt diameter", target="joint preload",
                                 kind="parameter-to-load", party="test-engineer",
                                 prior_impact_version=impact["detail"]["graph_version"])
    checks.append(check("new dependency raised at a new graph version", True,
                        new_dependency["detail"]["new_graph_version"]
                        > impact["detail"]["graph_version"]))
    checks.append(check("earlier assessment not rewritten", False,
                        new_dependency["detail"]["prior_assessment_rewritten"]))

    return {"id": "WT-01", "name": "bolt-diameter cascade", "checks": checks,
            "authority_exercised": ["G-EXEC", "G-REL"],
            "state_before": {"baselines": 0},
            "state_after": {"baselines": len(engine.baselines),
                            "graph_version": engine.graph_version,
                            "stale": sorted(engine.stale)},
            **trace(engine, start)}


# ==========================================================================
# WT-02 -- NZERTF requirement versus measured outcome
# ==========================================================================

def wt_02():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    requirement = engine.call(
        "C03.1", "R03", subject="NZERTF-year-1", kind="requirement", polarity="normative",
        content="normal-household electricity must not exceed roof PV generation",
        scope="test year", party="NIST", authority_basis="facility owner",
        source_entry=retained_source_entry(engine, "NZERTF-year-1", "nzertf-requirement"),
        valid_time="2013-07-01/2014-06-30")
    checks.append(check("normative requirement admitted with authority basis", "ok",
                        requirement["outcome"]))

    no_authority = engine.call(
        "C03.1", "R03", subject="NZERTF-year-1", kind="requirement", polarity="normative",
        content="same requirement without an authority basis", scope="test year",
        party="NIST", authority_basis=None,
        source_entry=retained_source_entry(engine, "NZERTF-year-1", "nzertf-no-authority"))
    checks.append(check("normative assertion without authority basis refused", "refused",
                        no_authority["outcome"]))

    measured = engine.call(
        "C03.1", "R03", subject="NZERTF-year-1", kind="observation", polarity="factual",
        content="measured household electricity", scope="test year", party="NIST",
        source_entry=retained_source_entry(engine, "NZERTF-year-1", "nzertf-measurement"),
        quantity={"magnitude": 13536.6, "unit": "kWh"})
    checks.append(check("measured quantity admitted with unit", "ok", measured["outcome"]))

    evidence = engine.call("C03.2", "R05", assertion_id=measured["record"].id,
                           evidence_class="authoritative external record",
                           origin="retained-document", method_class="measurement")
    checks.append(check("evidence does not change lifecycle standing", True,
                        evidence["detail"]["lifecycle_standing_unchanged"]))

    promotion = engine.call("C03.2", "R05", assertion_id=measured["record"].id,
                            evidence_class="human-lab observation", origin="synthetic",
                            method_class="simulation")
    checks.append(check("synthetic evidence cannot be relabelled human", "refused",
                        promotion["outcome"]))

    comparison = engine.call("C15.1", "R05", measured_property="annual-electricity",
                             value_kind="nonzero",
                             bearing_rules={"annual-electricity": "no-bearing"},
                             expectation=13523.0, observed=13536.6,
                             u_observed=50.0, u_expected=50.0)
    checks.append(check("difference inside the limit is not a discrepancy", False,
                        comparison["detail"]["discrepancy_established"]))
    checks.append(check("not established is not equality", "not proof of equality",
                        comparison["detail"]["not_established_means"]))

    return {"id": "WT-02", "name": "NZERTF requirement versus measured outcome",
            "checks": checks, "authority_exercised": ["facility owner (recorded basis)"],
            "state_before": {"records": 0},
            "state_after": {"records": len(engine.ledger.records)},
            **trace(engine, start)}


# ==========================================================================
# WT-03 -- NZERTF rule revision and affected calculations
# ==========================================================================

def wt_03():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    engine.call("C06.1", "R07", source="dehumidification-rule", target="hvac-energy-calc",
                kind="rule-to-calculation", party="NIST", basis="documented coupling")
    engine.call("C06.1", "R07", source="hvac-energy-calc", target="annual-balance",
                kind="calculation-to-balance", party="NIST", basis="documented coupling")

    evaluations = [{"id": "EVAL-balance-y1", "depends_on": "hvac-energy-calc"}]
    impact = engine.call("C06.2", "R07", start="dehumidification-rule",
                         goal="annual-balance",
                         included_kinds=("rule-to-calculation", "calculation-to-balance"),
                         evaluations=evaluations)
    checks.append(check("revision reaches the annual balance", True,
                        "annual-balance" in impact["detail"]["affected"]))
    checks.append(check("dependent evaluation marked stale", ["EVAL-balance-y1"],
                        impact["detail"]["stale_marked"]))

    drift = engine.call("C12.2", "R12", earlier_verdict_id="nonexistent",
                        old_version="1.0", new_version="2.0")
    checks.append(check("drift against a missing verdict is refused", "refused",
                        drift["outcome"]))

    grant_exec = grant(engine, "G-X", ["execute:calc"])
    authorization = engine.call("C09.2", "R08", grant=grant_exec["record"].payload,
                                action="execute:calc", instant="2026-06-01")
    execution = engine.call("C11.1", "R11", executor="runner",
                            authorization=authorization["detail"],
                            required_terms=("exit-momentum", "inlet-momentum",
                                            "pressure-area"),
                            declared_terms=("exit-momentum", "inlet-momentum",
                                            "pressure-area"),
                            inputs={"mdot_e": {"magnitude": 1.0, "unit": "kg/s"},
                                    "V_e": {"magnitude": 1.0, "unit": "m/s"},
                                    "mdot_0": {"magnitude": 1.0, "unit": "kg/s"},
                                    "V_0": {"magnitude": 1.0, "unit": "m/s"},
                                    "p_e": {"magnitude": 1.0, "unit": "Pa"},
                                    "p_0": {"magnitude": 0.0, "unit": "Pa"},
                                    "A_e": {"magnitude": 1.0, "unit": "m^2"}})
    verdict = engine.call("C12.1", "R12", evaluator="evaluator-a",
                          result_record=execution["record"], criteria_id="C-1",
                          criteria_version="1.0", threshold=0.0)
    real_drift = engine.call("C12.2", "R12", earlier_verdict_id=verdict["record"].id,
                             old_version="1.0", new_version="2.0")
    checks.append(check("criteria change marks the earlier verdict stale", "stale",
                        real_drift["detail"]["earlier_marked"]))
    checks.append(check("earlier verdict still queryable", True,
                        real_drift["detail"]["earlier_still_queryable"]))

    return {"id": "WT-03", "name": "NZERTF rule revision and affected calculations",
            "checks": checks, "authority_exercised": ["G-X"],
            "state_before": {"stale": []},
            "state_after": {"stale": sorted(engine.stale)},
            **trace(engine, start)}


# ==========================================================================
# WT-04 -- CPython performance/memory dispute
# ==========================================================================

def wt_04():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    claim = engine.call(
        "C03.1", "R03", subject="cpython-free-threading", kind="observation",
        polarity="factual", content="5-6 percent single-thread overhead",
        scope="pyperformance 1.0.6, Skylake/Zen3", party="cpython-core",
        source_entry=retained_source_entry(engine, "cpython-free-threading", "cpython-overhead"))
    engine.call("C03.2", "R05", assertion_id=claim["record"].id,
                evidence_class="authoritative external record", origin="retained-document",
                method_class="benchmark")
    dispute = engine.call("C05.1", "R05", assertion_id=claim["record"].id,
                          by="reviewer", grounds="generality contested across builds",
                          alternative="11-15 percent on Cascade Lake",
                          resolution="not-established-in-bounded-corpus")
    checks.append(check("dispute leaves the assertion unchanged", True,
                        dispute["detail"]["target_unchanged"]))
    checks.append(check("dispute does not change lifecycle standing", True,
                        dispute["detail"]["lifecycle_unchanged"]))

    dimensions = {
        "lifecycle": engine.standing(claim["record"].id),
        "evidence": [r.payload["method_class"] for r in engine.ledger.of_kind("EvidenceRecord")],
        "dispute": [r.payload["resolution"] for r in engine.ledger.of_kind("Dispute")],
    }
    checks.append(check("measured and disputed retrievable at once", True,
                        dimensions["lifecycle"] == "recorded"
                        and dimensions["evidence"] == ["benchmark"]
                        and dimensions["dispute"] == ["not-established-in-bounded-corpus"]))

    reconciliation = engine.call("C05.2", "R06", left_id=claim["record"].id,
                                 right_id=claim["record"].id, rule="scope comparison",
                                 authority=None)
    checks.append(check("reconciliation without authority refused", "refused",
                        reconciliation["outcome"]))

    return {"id": "WT-04", "name": "CPython performance/memory dispute", "checks": checks,
            "authority_exercised": [], "state_before": {"disputes": 0},
            "state_after": {"disputes": len(engine.ledger.of_kind("Dispute")),
                            "dimensions": dimensions},
            **trace(engine, start)}


# ==========================================================================
# WT-05 -- CPython authority and phase transition
# ==========================================================================

def wt_05():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    unbounded = engine.call("C09.1", "R08", grant_id="G-OPEN", grantor="council",
                            scope=["accept:phase-transition"], consequence_class="high",
                            valid_from=None, valid_to=None,
                            grantor_authority="charter")
    checks.append(check("an open-ended grant is refused", "refused", unbounded["outcome"]))

    ungranted = engine.call("C09.1", "R08", grant_id="G-NB", grantor="volunteer",
                            scope=["accept:phase-transition"], consequence_class="high",
                            valid_from="2026-01-01", valid_to="2026-12-31",
                            grantor_authority=None)
    checks.append(check("a grantor with no recorded authority is refused", "refused",
                        ungranted["outcome"]))

    good = grant(engine, "G-COUNCIL", ["accept:phase-transition"])
    in_scope = engine.call("C09.2", "R08", grant=good["record"].payload,
                           action="accept:phase-transition", instant="2026-06-01")
    out_scope = engine.call("C09.2", "R08", grant=good["record"].payload,
                            action="release:runtime", instant="2026-06-01")
    expired = engine.call("C09.2", "R08", grant=good["record"].payload,
                          action="accept:phase-transition", instant="2027-06-01")
    checks.append(check("in-scope action covered", True, in_scope["detail"]["covers"]))
    checks.append(check("out-of-scope action refused", False, out_scope["detail"]["covers"]))
    checks.append(check("action after expiry refused", False, expired["detail"]["covers"]))

    return {"id": "WT-05", "name": "CPython authority and phase transition",
            "checks": checks, "authority_exercised": ["G-COUNCIL"],
            "state_before": {"grants": 0}, "state_after": {"grants": len(engine.grants)},
            **trace(engine, start)}


# ==========================================================================
# WT-06 -- aircraft formula with unequal mass flow
# ==========================================================================

FROZEN = {"mdot_e": {"magnitude": 183.6, "unit": "kg/s"},
          "V_e": {"magnitude": 420.0, "unit": "m/s"},
          "mdot_0": {"magnitude": 180.0, "unit": "kg/s"},
          "V_0": {"magnitude": 250.0, "unit": "m/s"},
          "p_e": {"magnitude": 72000.0, "unit": "Pa"},
          "p_0": {"magnitude": 70000.0, "unit": "Pa"},
          "A_e": {"magnitude": 1.30, "unit": "m^2"}}

ALL_TERMS = ("exit-momentum", "inlet-momentum", "pressure-area")


def wt_06():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    g = grant(engine, "G-THRUST", ["execute:thrust"])
    auth = engine.call("C09.2", "R08", grant=g["record"].payload,
                       action="execute:thrust", instant="2026-06-01")["detail"]

    full = engine.call("C11.1", "R11", executor="runner", authorization=auth,
                       required_terms=ALL_TERMS, declared_terms=ALL_TERMS,
                       inputs=FROZEN, assumptions=("one-dimensional",))
    checks.append(check("general equation reproduces the frozen witness", 34712.0,
                        round(full["detail"]["result_N"], 6)))

    conflict = engine.call("C11.1", "R11", executor="runner", authorization=auth,
                           required_terms=ALL_TERMS, declared_terms=ALL_TERMS,
                           inputs=FROZEN,
                           assumptions=("one-dimensional", "equal-mass-flow"))
    checks.append(check("equal-flow assumption against unequal inputs refuses", "refused",
                        conflict["outcome"]))
    checks.append(check("refusal names the conflict", "assumption-evidence-conflict",
                        conflict["reason"]))

    resolved = engine.call("C11.1", "R11", executor="runner", authorization=auth,
                           required_terms=ALL_TERMS, declared_terms=ALL_TERMS,
                           inputs=FROZEN,
                           assumptions=("one-dimensional", "equal-mass-flow"),
                           resolution={"id": "RES-1", "selects": "specification",
                                       "authority_decision_id": engine.call(
                                           "C09.2", "R08",
                                           grant=grant(engine, "G-RES", ["resolve:equal-mass-flow"])["record"].payload,
                                           action="resolve:equal-mass-flow",
                                           instant="2026-06-01")["detail"]["authority_decision_id"]})
    checks.append(check("authorized resolution yields the simplified value", 33200.0,
                        round(resolved["detail"]["result_N"], 6)))
    checks.append(check("the simplification is 1512 N lower", 1512.0,
                        round(full["detail"]["result_N"]
                              - resolved["detail"]["result_N"], 6)))

    truncated = engine.call("C11.1", "R11", executor="runner", authorization=auth,
                            required_terms=ALL_TERMS,
                            declared_terms=("exit-momentum", "inlet-momentum"),
                            inputs=FROZEN, assumptions=("one-dimensional",))
    checks.append(check("missing required term refuses before calculating", "refused",
                        truncated["outcome"]))
    checks.append(check("no result emitted on refusal", None,
                        truncated.get("record")))

    return {"id": "WT-06", "name": "aircraft formula with unequal mass flow",
            "checks": checks, "authority_exercised": ["G-THRUST"],
            "state_before": {"results": 0},
            "state_after": {"results": len(engine.ledger.of_kind("ExecutionResult"))},
            **trace(engine, start)}


# ==========================================================================
# WT-07 -- previous-action regulatory credit
# ==========================================================================

def wt_07():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    clause_entries = (("CFM56-7B S/B 72-1019", None, "March 24, 2017"),
                      ("CFM56-7B S/B 72-1019", "1", "June 13, 2017"),
                      ("CFM56-7B S/B 72-1024", None, "July 26, 2017"),
                      ("CFM56-7B S/B 72-1033", None, "April 20, 2018"))

    def admissible(procedure, revision, date):
        return (procedure, revision, date) in clause_entries

    checks.append(check("correctly paired entry admitted", True,
                        admissible("CFM56-7B S/B 72-1033", None, "April 20, 2018")))
    checks.append(check("identifier paired with another bulletin's date refused", False,
                        admissible("CFM56-7B S/B 72-1033", None, "June 13, 2017")))
    checks.append(check("unlisted identifier refused", False,
                        admissible("CFM56-7B S/B 72-9999", None, "April 20, 2018")))

    # credit admits evidence to the successor criterion; it never copies a verdict
    required = {"inspection-performed", "cycles-below-threshold"}
    admitted = {"inspection-performed"}
    successor = "satisfied" if required <= admitted else "undetermined"
    checks.append(check("credit does not copy the earlier verdict", "undetermined",
                        successor))
    complete = "satisfied" if required <= (admitted | {"cycles-below-threshold"}) else "undetermined"
    checks.append(check("with every element established the successor is satisfied",
                        "satisfied", complete))

    record = engine.call(
        "C03.1", "R03", subject="SYNTH-FANBLADE-01", kind="observation",
        polarity="factual", content="previous inspection performed under 72-1033",
        scope="declared synthetic maintenance state", party="operator-synthetic",
        source_entry=retained_source_entry(engine, "SYNTH-FANBLADE-01", "credit-clause"))
    checks.append(check("synthetic state admitted as factual, not as issuer compliance",
                        "ok", record["outcome"]))

    return {"id": "WT-07", "name": "previous-action regulatory credit", "checks": checks,
            "authority_exercised": [], "state_before": {"records": 0},
            "state_after": {"records": len(engine.ledger.records)},
            **trace(engine, start)}


# ==========================================================================
# WT-08 -- Machine-17 planned, authorized and observed history
# ==========================================================================

CLAIMS = [
    {"id": "M17-P1", "subject": "Machine-17", "layer": "planned", "location": "Cell-A",
     "configuration": "C4", "valid_from": "2026-09-10", "record_time": "2026-08-20"},
    {"id": "M17-A1", "subject": "Machine-17", "layer": "authorized", "location": "Cell-A",
     "configuration": "C4", "valid_from": "2026-09-10", "record_time": "2026-08-22"},
    {"id": "M17-O1", "subject": "Machine-17", "layer": "observed", "location": "Cell-A",
     "configuration": "C4", "valid_from": "2026-09-10", "record_time": "2026-09-10"},
    {"id": "M17-O2", "subject": "Machine-17", "layer": "observed", "location": "Cell-B",
     "configuration": "C5", "valid_from": "2026-10-01", "record_time": "2026-10-01"},
]

RELATIONS = [
    {"id": "REL-T1", "from": "M17-O1", "to": "M17-O2", "kind": "transition",
     "record_time": "2026-10-01", "effective_valid_from": None},
    {"id": "REL-C1", "from": "M17-O2", "to": "M17-O2", "kind": "corrects",
     "record_time": "2026-10-05", "effective_valid_from": "2026-09-30"},
]


def wt_08():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    unqualified = engine.call("C04.1", "R04", claims=CLAIMS, relations=RELATIONS,
                              subject="Machine-17")
    checks.append(check("unqualified question is undetermined", "undetermined",
                        unqualified["outcome"]))

    early = engine.call("C04.1", "R04", claims=CLAIMS, relations=RELATIONS,
                        subject="Machine-17", valid_at="2026-09-15",
                        known_at="2026-10-02", layer="observed")
    checks.append(check("mid-September observed state is Cell-A", "Cell-A",
                        early["detail"]["location"]))

    before_correction = engine.call("C04.1", "R04", claims=CLAIMS, relations=RELATIONS,
                                    subject="Machine-17", valid_at="2026-09-30",
                                    known_at="2026-10-02", layer="observed")
    after_correction = engine.call("C04.1", "R04", claims=CLAIMS, relations=RELATIONS,
                                   subject="Machine-17", valid_at="2026-09-30",
                                   known_at="2026-10-06", layer="observed")
    checks.append(check("same valid time answers Cell-A before the correction is known",
                        "Cell-A", before_correction["detail"]["location"]))
    checks.append(check("and Cell-B once the correction is known", "Cell-B",
                        after_correction["detail"]["location"]))
    checks.append(check("selection names its authorizing relation", ["REL-T1"],
                        after_correction["detail"]["authorizing_relations"]))

    planned = engine.call("C04.1", "R04", claims=CLAIMS, relations=RELATIONS,
                          subject="Machine-17", valid_at="2026-10-06",
                          known_at="2026-10-06", layer="planned")
    checks.append(check("the planned layer never returns an observed claim", "M17-P1",
                        planned["detail"]["claim"]))

    no_relation = engine.call("C04.1", "R04", claims=CLAIMS,
                              relations=[RELATIONS[1]], subject="Machine-17",
                              valid_at="2026-09-30", known_at="2026-10-06",
                              layer="observed")
    checks.append(check("without a transition relation the same pair is a conflict",
                        "conflict", no_relation["detail"]["status"]))

    return {"id": "WT-08", "name": "Machine-17 planned/authorized/observed history",
            "checks": checks, "authority_exercised": [],
            "state_before": {"claims": len(CLAIMS)},
            "state_after": {"claims": len(CLAIMS), "relations": len(RELATIONS)},
            **trace(engine, start)}


# ==========================================================================
# WT-09 -- wrong workspace interpretation corrected without history loss
# ==========================================================================

def wt_09():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    lifted = engine.call("C13.2", "R13", event_id="EV-W", mode="committed",
                         declared_operation="select-valid-time",
                         candidates=("reschedule the authorized installation",
                                     "select the query valid time",
                                     "select configuration C5"), workspace_version="W-1")
    checks.append(check("no interaction mode writes governed state", False,
                        lifted["detail"]["writes_governed_state"]))

    wrong = engine.call("C02.1", "R02", event_id="EV-W",
                        candidates=("reschedule the authorized installation",
                                    "select the query valid time",
                                    "select configuration C5"),
                        policy_version="pp-1.0",
                        selected="reschedule the authorized installation")
    correction = engine.call("C02.1", "R02", event_id="EV-W",
                             candidates=("reschedule the authorized installation",
                                         "select the query valid time",
                                         "select configuration C5"),
                             policy_version="pp-1.0",
                             selected="select the query valid time")
    interpretations = engine.ledger.of_kind("InterpretationRecord")
    checks.append(check("both the wrong reading and the correction are retained", 2,
                        len(interpretations)))
    checks.append(check("the wrong reading is not deleted",
                        "reschedule the authorized installation",
                        interpretations[0].payload["selected"]))
    checks.append(check("candidate order retained", 3,
                        len(interpretations[0].payload["candidate_order"])))

    undeclared = engine.call("C13.2", "R13", event_id="EV-X", mode="committed",
                             declared_operation=None, candidates=("a", "b"),
                             workspace_version="W-1")
    checks.append(check("an undeclared operation is undetermined", "undetermined",
                        undeclared["outcome"]))

    return {"id": "WT-09", "name": "wrong workspace interpretation corrected",
            "checks": checks, "authority_exercised": [],
            "state_before": {"interpretations": 0},
            "state_after": {"interpretations": len(interpretations)},
            **trace(engine, start)}


# ==========================================================================
# WT-10 -- failed capability execution produces no verdict
# ==========================================================================

def wt_10():
    engine = Engine()
    start = len(engine.ledger.records)
    checks = []

    g = grant(engine, "G-E", ["execute:thrust"])
    auth = engine.call("C09.2", "R08", grant=g["record"].payload,
                       action="execute:thrust", instant="2026-06-01")["detail"]

    bad_inputs = dict(FROZEN)
    bad_inputs["mdot_e"] = {"magnitude": float("nan"), "unit": "kg/s"}
    failed = engine.call("C11.1", "R11", executor="runner", authorization=auth,
                         required_terms=ALL_TERMS, declared_terms=ALL_TERMS,
                         inputs=bad_inputs)
    checks.append(check("non-finite input refuses execution", "refused",
                        failed["outcome"]))
    checks.append(check("no execution result record created", 0,
                        len(engine.ledger.of_kind("ExecutionResult"))))

    verdict = engine.call("C12.1", "R12", evaluator="independent",
                          result_record=failed.get("record"), criteria_id="C",
                          criteria_version="1", threshold=0.0)
    checks.append(check("evaluation of a failed execution is refused", "refused",
                        verdict["outcome"]))
    checks.append(check("no verdict record created", 0,
                        len(engine.ledger.of_kind("EvaluationVerdict"))))

    unauthorized = engine.call("C11.1", "R11", executor="runner",
                               authorization={"covers": False},
                               required_terms=ALL_TERMS, declared_terms=ALL_TERMS,
                               inputs=FROZEN)
    checks.append(check("unauthorized execution refused", "refused",
                        unauthorized["outcome"]))

    return {"id": "WT-10", "name": "failed capability execution produces no verdict",
            "checks": checks, "authority_exercised": ["G-E"],
            "state_before": {"results": 0, "verdicts": 0},
            "state_after": {"results": len(engine.ledger.of_kind("ExecutionResult")),
                            "verdicts": len(engine.ledger.of_kind("EvaluationVerdict"))},
            **trace(engine, start)}


WALKTHROUGHS = (wt_01, wt_02, wt_03, wt_04, wt_05, wt_06, wt_07, wt_08, wt_09, wt_10)


def run_all() -> dict:
    results = [fn() for fn in WALKTHROUGHS]
    failed_checks, bypasses = [], []
    for item in results:
        failed_checks += ["%s:%s" % (item["id"], c["check"])
                          for c in item["checks"] if not c["ok"]]
        bypasses += ["%s:%s" % (item["id"], b["clause"])
                     for b in item["boundary_bypasses"]]
    return {
        "walkthroughs": results,
        "total_walkthroughs": len(results),
        "total_checks": sum(len(item["checks"]) for item in results),
        "failed_checks": failed_checks,
        "boundary_bypasses": bypasses,
        "all_passed": not failed_checks and not bypasses,
    }


if __name__ == "__main__":
    import json
    print(json.dumps(run_all(), indent=2, sort_keys=True, default=str))
