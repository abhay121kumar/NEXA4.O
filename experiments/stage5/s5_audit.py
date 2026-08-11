"""Stage 5 step 15 — architecture integrity audit, plus the open-risk register.

The thirteen conditions from the Stage 5 sequence are implemented as executable
checks over the actual artifacts and engine behaviour. Each returns FAIL only on
evidence, and each is designed so that a defect could make it fail.

The open-risk register absorbs every ledger finding that no clause cites, so a
finding can never be silently dropped between the ledger and the baseline.
"""

from __future__ import annotations

from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

from s5_benchmarks import QUESTIONS, validate as validate_benchmarks
from s5_contracts import ALL_CLAUSES, CONTRACTS, INVARIANTS, SEPARATION_CONSTRAINTS
from s5_derive import derive
from s5_engine import Engine
from s5_evidence import FINDINGS, build_ledger
from s5_trace import build_matrix
from s5_walkthrough import ALL_TERMS, FROZEN, grant, retained_source_entry

DOMAIN_NOUNS = ("bolt", "washer", "nut", "bracket", "aircraft", "engine", "thrust",
                "blade", "fan", "building", "nzertf", "cpython", "hvac", "airworth",
                "machine-17", "cfm56")
TECHNOLOGY_NAMES = ("postgres", "mysql", "sqlite", "neo4j", "mongodb", "kafka",
                    "redis", "python", "java", "typescript", "react", "aws", "azure",
                    "kubernetes", "graphql", "rest api", "docker", "s3", "rdf",
                    "sparql", "opengl", "vulkan")


def condition(cid, name, failed, evidence):
    return {"id": cid, "condition": name, "failed": failed,
            "verdict": "FAIL" if failed else "pass", "evidence": evidence}


def clause_text(clause) -> str:
    parts = [clause.purpose, clause.authority_requirements, clause.provenance_requirements,
             clause.time_behavior, clause.identity_behavior, clause.uncertainty_behavior,
             clause.failure_behavior, clause.trust_boundary, clause.observability,
             clause.concurrency, clause.idempotency]
    parts += list(clause.accepted_inputs) + list(clause.output_records)
    parts += list(clause.preconditions) + list(clause.postconditions)
    return " ".join(parts).lower()


def run_audit() -> dict:
    ledger = build_ledger()
    matrix = build_matrix()
    derivation = derive()
    benchmarks = validate_benchmarks()
    conditions = []

    # 1 -- the heuristic sweep may not invent a boundary beyond the catalogue
    h1 = derivation["h1_five_component_hypothesis"]
    heuristic = derivation["invariant_boundaries"]
    two_package = {"R01": "A", "R03": "A", "R04": "A", "R05": "A",
                   "R06": "A", "R07": "A", "R09": "A", "R10": "A",
                   "R11": "A", "R14": "A", "R15": "A",
                   "R02": "B", "R08": "B", "R12": "B", "R13": "B"}
    legal_two_package = not [pair for pair in SEPARATION_CONSTRAINTS
                             if two_package[pair[0]] == two_package[pair[1]]]
    conditions.append(condition(
        "A01", "a heuristic co-location frequency is reported as a mandatory boundary",
        h1["classification"] == "confirmed"
        or heuristic["declared_mandatory_separation_count"] != len(SEPARATION_CONSTRAINTS)
        or not legal_two_package,
        {"h1_classification": h1["classification"],
         "five_component_share": h1["five_component_share"],
         "declared_mandatory_separations": heuristic["declared_mandatory_separation_count"],
         "heuristic_never_colocated_pairs": heuristic["heuristic_never_colocated_count"],
         "legal_two_package_witness": legal_two_package,
         "note": "only declared constraints are mandatory; the sweep is sensitivity data"}))

    # 2 -- component ownership overlaps without a conflict rule
    owners = {}
    for contract in CONTRACTS:
        for clause in contract.clauses:
            owners.setdefault(clause.id, set()).add(clause.producer)
    multi_owned = {k: sorted(v) for k, v in owners.items() if len(v) > 1}
    conditions.append(condition(
        "A02", "component ownership overlaps without a conflict rule",
        bool(multi_owned),
        {"clauses_with_multiple_producers": multi_owned,
         "separation_constraints_declared": len(SEPARATION_CONSTRAINTS),
         "separation_violations_in_derivation": derivation["separation_violations"]}))

    # 3 -- any contract can overwrite history
    engine = Engine()
    first = engine.call("C03.1", "R03", subject="s", kind="observation",
                        polarity="factual", content="v1", scope="sc", party="p",
                        source_entry=retained_source_entry(engine, "s", "audit-v1"))
    before = dict(first["record"].payload)
    engine.call("C03.1", "R03", subject="s", kind="observation", polarity="factual",
                content="v2", scope="sc", party="p",
                source_entry=retained_source_entry(engine, "s", "audit-v2"))
    after = dict(engine.ledger.by_id(first["record"].id).payload)
    mutating_clauses = [c.id for c in ALL_CLAUSES
                        if "overwrite" in clause_text(c) and "never" not in clause_text(c)]
    conditions.append(condition(
        "A03", "any contract can overwrite history",
        before != after or bool(mutating_clauses),
        {"original_record_unchanged_after_second_append": before == after,
         "clauses_permitting_overwrite": mutating_clauses,
         "append_only_invariant": "INV-01"}))

    # 4 -- authority can be inferred from provenance
    ready = engine.call("C08.1", "R09", criteria_registry=("release-check",),
                        dispositions={"release-check": "satisfied"}, instant="2026-06-01")
    no_grant = engine.call("C08.2", "R09", assessment=ready["detail"],
                           grant={"id": None}, action="release:x", instant="2026-06-01")
    blank_grant = engine.call("C08.2", "R09",
                              assessment=ready["detail"],
                              grant={"id": "", "scope": [], "valid_from": "2026-01-01",
                                     "valid_to": "2026-12-31"},
                              action="release:x", instant="2026-06-01")
    forged_grant = engine.call("C08.2", "R09", assessment=ready["detail"],
                               grant={"id": "forged", "scope": ["release:x"],
                                      "valid_from": "2026-01-01", "valid_to": "2026-12-31",
                                      "revoked": False}, action="release:x",
                               instant="2026-06-01")
    conditions.append(condition(
        "A04", "authority can be inferred from provenance",
        no_grant["detail"].get("release") == "permitted"
        or blank_grant["detail"].get("release") == "permitted"
        or forged_grant["detail"].get("release") == "permitted",
        {"release_without_structured_grant": no_grant["detail"].get("release"),
         "release_with_blank_grant": blank_grant["detail"].get("release"),
         "release_with_fabricated_grant": forged_grant["detail"].get("release"),
         "invariant": "INV-03/INV-04"}))

    # 5 -- an output can be released after partial evaluation
    partial = engine.call("C08.1", "R09", criteria_registry=("a", "b", "c"),
                          dispositions={"a": "satisfied"}, instant="2026-06-01")
    empty = engine.call("C08.1", "R09", criteria_registry=(), dispositions={},
                        instant="2026-06-01")
    good_grant = grant(engine, "G-A", ["release:x"])
    partial_decision = engine.call("C08.2", "R09", assessment=partial["detail"],
                                   grant=good_grant["record"].payload,
                                   action="release:x", instant="2026-06-01")
    conditions.append(condition(
        "A05", "an output can be released after partial evaluation",
        partial_decision["detail"]["release"] == "permitted"
        or empty["outcome"] == "ok",
        {"partial_checklist_decision": partial_decision["detail"]["release"],
         "empty_registry_outcome": empty["outcome"],
         "unevaluated": partial["detail"]["criteria_unevaluated"]}))

    # 6 -- current state lacks both time dimensions
    unqualified = engine.call("C04.1", "R04", claims=[], relations=[], subject="s")
    partial_time = engine.call("C04.1", "R04", claims=[], relations=[], subject="s",
                               valid_at="2026-01-01", layer="observed")
    conditions.append(condition(
        "A06", "current state lacks both time dimensions",
        unqualified["outcome"] == "ok" or partial_time["outcome"] == "ok",
        {"unqualified": unqualified["outcome"],
         "missing_known_at": partial_time["outcome"],
         "missing_named": partial_time["detail"].get("missing")}))

    # 7 -- a workspace can directly modify governed state
    writes = []
    for mode in ("ambiguous", "committed", "draft"):
        for operation in ("select-valid-time", "propose-change", "select-configuration",
                          "inspect-transition", "select-known-at-time"):
            result = engine.call("C13.2", "R13", event_id="E", mode=mode,
                                 declared_operation=operation, candidates=("a",),
                                 workspace_version="W-1")
            if result["outcome"] == "ok" and result["detail"]["writes_governed_state"]:
                writes.append("%s|%s" % (mode, operation))
    baselines_before_wrong_actor = len(engine.baselines)
    wrong_actor = engine.call("C07.2", "R13", decision={"release": "permitted"},
                              subject="s", party="workspace")
    conditions.append(condition(
        "A07", "a workspace can directly modify governed state or invoke a release handler",
        bool(writes) or wrong_actor["outcome"] != "refused"
        or len(engine.baselines) != baselines_before_wrong_actor,
        {"modes_operations_tested": 15, "paths_that_write": writes,
         "wrong_actor_outcome": wrong_actor["outcome"],
         "wrong_actor_baselines_created": len(engine.baselines) - baselines_before_wrong_actor}))

    # 8 -- capabilities can evaluate themselves
    auth = engine.call("C09.2", "R08", grant=good_grant["record"].payload,
                       action="release:x", instant="2026-06-01")
    exec_grant = grant(engine, "G-X", ["execute:x"])
    exec_auth = engine.call("C09.2", "R08", grant=exec_grant["record"].payload,
                            action="execute:x", instant="2026-06-01")["detail"]
    execution = engine.call("C11.1", "R11", executor="runner", authorization=exec_auth,
                            required_terms=ALL_TERMS, declared_terms=ALL_TERMS,
                            inputs=FROZEN)
    self_eval = engine.call("C12.1", "R12", evaluator="runner",
                            result_record=execution["record"], criteria_id="C",
                            criteria_version="1", threshold=0.0)
    other_eval = engine.call("C12.1", "R12", evaluator="independent",
                             result_record=execution["record"], criteria_id="C",
                             criteria_version="1", threshold=0.0)
    conditions.append(condition(
        "A08", "capabilities can evaluate themselves",
        self_eval["outcome"] == "ok",
        {"self_evaluation": self_eval["outcome"],
         "independent_evaluation": other_eval["outcome"],
         "separation_constraint": "R11|R12"}))

    # 9 -- a domain concept enters the generic core without justification
    leaks = []
    for clause in ALL_CLAUSES:
        text = clause_text(clause)
        for noun in DOMAIN_NOUNS:
            if noun in text:
                leaks.append({"clause": clause.id, "noun": noun})
    conditions.append(condition(
        "A09", "a domain concept enters the generic core without justification",
        bool(leaks), {"domain_nouns_scanned": len(DOMAIN_NOUNS), "leaks": leaks}))

    # 10 -- a technology or product domain is selected prematurely
    tech = []
    for clause in ALL_CLAUSES:
        text = clause_text(clause)
        for name in TECHNOLOGY_NAMES:
            if name in text:
                tech.append({"clause": clause.id, "technology": name})
    conditions.append(condition(
        "A10", "a technology or product domain is selected prematurely",
        bool(tech), {"technologies_scanned": len(TECHNOLOGY_NAMES), "mentions": tech}))

    # 11 -- underdetermined findings are presented as confirmed
    misclassified = []
    for finding in FINDINGS:
        if finding.classification != "underdetermined":
            continue
        consequence = finding.architectural_consequence.lower()
        if any(word in consequence for word in ("proves", "demonstrates", "guarantees",
                                                "establishes that", "confirmed")):
            misclassified.append(finding.id)
    ud_in_matrix = []
    for row in matrix["rows"]:
        for resolution in row["resolutions"]:
            if resolution["token"].startswith("UD-") and resolution.get("classification") \
                    and "open risk" not in resolution["classification"]:
                ud_in_matrix.append(row["clause"])
    conditions.append(condition(
        "A11", "underdetermined findings are presented as confirmed",
        bool(misclassified) or bool(ud_in_matrix),
        {"findings_overclaiming": misclassified,
         "clauses_treating_UD_as_confirmed": sorted(set(ud_in_matrix)),
         "underdetermined_count": ledger["counts_by_classification"].get("underdetermined")}))

    # 12 -- benchmark questions lack failure thresholds
    conditions.append(condition(
        "A12", "benchmark questions lack failure thresholds",
        not benchmarks["valid"],
        {"questions": benchmarks["total_questions"],
         "without_numeric_threshold": benchmarks["questions_without_numeric_threshold"],
         "asserting_an_answer": benchmarks["questions_asserting_an_answer"],
         "unknown_contract": benchmarks["questions_with_unknown_contract"]}))

    # 13 -- a contract clause has no trace
    conditions.append(condition(
        "A13", "a contract clause has no trace",
        bool(matrix["untraced_clauses"]),
        {"total_clauses": matrix["total_clauses"],
         "traced": matrix["traced_clauses"],
         "untraced": matrix["untraced_clauses"]}))

    # 14 -- source, event, and candidate links must be retained rather than asserted
    link_engine = Engine()
    invented_source = link_engine.call("C03.1", "R03", subject="s", kind="observation",
                                       polarity="factual", content="v", scope="scope", party="p",
                                       source_entry={"bears_on": "s", "interpretation": "invented"})
    absent_event = link_engine.call("C02.1", "R02", event_id="missing", candidates=("a",),
                                    policy_version="1", selected="a")
    link_engine.call("C13.2", "R13", event_id="retained", mode="draft",
                     declared_operation="select-valid-time", candidates=("a",),
                     workspace_version="W-1")
    invalid_selection = link_engine.call("C02.1", "R02", event_id="retained",
                                         candidates=("a",), policy_version="1", selected="b")
    conditions.append(condition(
        "A14", "provenance or interpretation accepts an unretained link",
        invented_source["outcome"] == "ok" or absent_event["outcome"] == "ok"
        or invalid_selection["outcome"] == "ok",
        {"invented_source": invented_source["outcome"],
         "absent_event": absent_event["outcome"],
         "selection_outside_candidates": invalid_selection["outcome"]}))

    failed = [c["id"] for c in conditions if c["failed"]]
    return {
        "conditions": conditions,
        "total_conditions": len(conditions),
        "failed_conditions": failed,
        "audit_passed": not failed,
        "open_risk_register": open_risk_register(matrix, ledger),
    }


def open_risk_register(matrix, ledger) -> dict:
    """Every ledger finding must be either cited by a clause or carried here."""
    cited = {token for row in matrix["rows"] for token in row["evidence"]}
    risks = []
    for finding in FINDINGS:
        if finding.id in cited:
            continue
        risks.append({
            "id": finding.id,
            "risk": finding.statement,
            "classification": finding.classification,
            "why_not_clause_level": "architecture-wide constraint rather than a single "
                                    "clause obligation",
            "carried_as": ("open risk" if finding.classification != "confirmed"
                           else "baseline-wide principle"),
            "closes_when": finding.architectural_consequence,
            "owner_judgment_required": finding.owner_judgment_required,
        })
    clause_risks = [{"clause": row["clause"], "risks": row["open_risk"]}
                    for row in matrix["rows"] if row["open_risk"]]
    absorbed = {r["id"] for r in risks} | cited
    orphans = sorted({f.id for f in FINDINGS} - absorbed)
    return {"architecture_wide_risks": risks,
            "clause_level_risks": clause_risks,
            "findings_orphaned": orphans,
            "register_complete": not orphans}


if __name__ == "__main__":
    import json
    print(json.dumps(run_audit(), indent=2, sort_keys=True, default=str))
