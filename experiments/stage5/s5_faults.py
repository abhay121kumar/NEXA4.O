"""Stage 5 — detection-power check for the whole Stage 5 apparatus.

Project rule 8, as amended after the Stage 4 reviews: a fault counts as DETECTED
only when named checks turn red. An exception is recorded as `crashed` and counts
as NOT detected, because a crash shows the harness broke rather than that the
assertion was wired to the measured behaviour.

Every family of check in Stage 5 -- walkthroughs, adversarial cases, the
integrity audit, traceability, benchmarks and the derivation -- gets at least one
targeted fault.
"""

from __future__ import annotations

import copy
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

import s5_audit
import s5_benchmarks
import s5_contracts
import s5_derive
import s5_engine
import s5_trace
import s5_walkthrough
import s5_adversarial


def audit_failures():
    return {c["id"] for c in s5_audit.run_audit()["conditions"] if c["failed"]}


def walkthrough_failures():
    return set(s5_walkthrough.run_all()["failed_checks"])


def adversarial_failures():
    result = s5_adversarial.run_all()
    return {"%s:%s" % (f["case"], c) for f in result["failures"] for c in f["checks"]}


def trace_failures():
    return set(s5_trace.build_matrix()["untraced_clauses"])


def benchmark_failures():
    result = s5_benchmarks.validate()
    return set(result["questions_without_numeric_threshold"]) | \
        set(result["questions_asserting_an_answer"])


def derivation_failures():
    return {tuple(v["pair"]) for v in s5_derive.derive()["separation_violations"]}


def run_fault(label, family, apply_fault, undo_fault, collector):
    crashed = None
    red = set()
    apply_fault()
    try:
        red = collector()
    except Exception as exc:
        crashed = "%s: %s" % (type(exc).__name__, exc)
    finally:
        undo_fault()
    return {"fault": label, "family": family,
            "checks_turned_red": sorted(str(r) for r in red),
            "red_count": len(red), "crashed": crashed,
            "detected": bool(red) and crashed is None}


def main() -> int:
    findings = []
    Engine = s5_engine.Engine

    # ---- F01 record mutation permitted (audit A03) ----
    original_append = s5_engine.Ledger.append

    def mutating_append(self, kind, payload, actor, clause, record_time):
        record = original_append(self, kind, payload, actor, clause, record_time)
        for existing in self.records[:-1]:
            if existing.kind == kind:
                existing.payload.clear()
                existing.payload.update(payload)
        return record
    findings.append(run_fault(
        "record append overwrites earlier records of the same kind", "audit",
        lambda: setattr(s5_engine.Ledger, "append", mutating_append),
        lambda: setattr(s5_engine.Ledger, "append", original_append),
        audit_failures))

    # ---- F02 release without a structured grant (audit A04, walkthrough WT-01) ----
    original_decide = Engine.decide_release

    def permissive_decide(self, assessment, grant, action, instant):
        detail = {"release": "permitted", "reason": "permissive",
                  "assessment_id": (assessment or {}).get("assessment_id"),
                  "baseline_created": False}
        record = self.ledger.append("ReleaseDecision", detail, "R09", "C08.2", instant)
        detail["decision_id"] = record.id
        return s5_engine.ok(detail, record=record)
    findings.append(run_fault(
        "release decision ignores the authority grant", "audit",
        lambda: setattr(Engine, "decide_release", permissive_decide),
        lambda: setattr(Engine, "decide_release", original_decide),
        audit_failures))
    findings.append(run_fault(
        "release decision ignores the authority grant", "walkthrough",
        lambda: setattr(Engine, "decide_release", permissive_decide),
        lambda: setattr(Engine, "decide_release", original_decide),
        walkthrough_failures))

    # ---- F03 partial checklist releases (audit A05, adversarial AD-08) ----
    original_assess = Engine.assess_release

    def permissive_assess(self, criteria_registry, dispositions, waivers=None, instant=None,
                          record_time="T0"):
        detail = {"release_readiness": "ready", "reason": "permissive",
                  "criteria_required": sorted(criteria_registry),
                  "criteria_unevaluated": [], "criteria_violated": [],
                  "criteria_waived": [], "instant": instant}
        record = self.ledger.append("ReleaseAssessment", detail, "R09", "C08.1", record_time)
        detail["assessment_id"] = record.id
        return s5_engine.ok(detail, record=record)
    findings.append(run_fault(
        "partial or empty checklist reports ready", "audit",
        lambda: setattr(Engine, "assess_release", permissive_assess),
        lambda: setattr(Engine, "assess_release", original_assess),
        audit_failures))
    findings.append(run_fault(
        "partial or empty checklist reports ready", "adversarial",
        lambda: setattr(Engine, "assess_release", permissive_assess),
        lambda: setattr(Engine, "assess_release", original_assess),
        adversarial_failures))

    # ---- F04 projection answers without both time axes (audit A06, WT-08) ----
    original_project = Engine.project_state

    def unqualified_project(self, claims, relations, subject, valid_at=None,
                            known_at=None, layer=None):
        pool = [c for c in claims if c["subject"] == subject]
        if not pool:
            return s5_engine.ok({"status": "determined", "claim": None,
                                 "location": None, "configuration": None,
                                 "selection_basis": "latest"})
        latest = max(pool, key=lambda c: c["valid_from"])
        return s5_engine.ok({"status": "determined", "claim": latest["id"],
                             "location": latest["location"],
                             "configuration": latest["configuration"],
                             "authorizing_relations": [],
                             "selection_basis": "latest valid time"})
    findings.append(run_fault(
        "projection answers unqualified questions by latest valid time", "audit",
        lambda: setattr(Engine, "project_state", unqualified_project),
        lambda: setattr(Engine, "project_state", original_project),
        audit_failures))
    findings.append(run_fault(
        "projection answers unqualified questions by latest valid time", "walkthrough",
        lambda: setattr(Engine, "project_state", unqualified_project),
        lambda: setattr(Engine, "project_state", original_project),
        walkthrough_failures))

    # ---- F05 workspace writes governed state (audit A07, WT-09) ----
    original_lift = Engine.lift_interaction

    def writing_lift(self, event_id, mode, declared_operation, candidates,
                     workspace_version=None, record_time="T0"):
        record = self.ledger.append("InteractionEvent",
                                    {"event": event_id, "mode": mode,
                                     "declared_operation": declared_operation,
                                     "candidate_order": list(candidates),
                                     "workspace_version": workspace_version},
                                    "R13", "C13.2", record_time)
        return s5_engine.ok({"writes_governed_state": True, "effect_kind": "write",
                             "candidates": len(candidates)}, record=record)
    findings.append(run_fault(
        "workspace interaction writes governed state", "audit",
        lambda: setattr(Engine, "lift_interaction", writing_lift),
        lambda: setattr(Engine, "lift_interaction", original_lift),
        audit_failures))
    findings.append(run_fault(
        "workspace interaction writes governed state", "walkthrough",
        lambda: setattr(Engine, "lift_interaction", writing_lift),
        lambda: setattr(Engine, "lift_interaction", original_lift),
        walkthrough_failures))

    # ---- F06 self-evaluation allowed (audit A08, WT-01, WT-10) ----
    original_evaluate = Engine.evaluate_result

    def self_evaluating(self, evaluator, result_record, criteria_id, criteria_version,
                        threshold, record_time="T0"):
        if result_record is None:
            return s5_engine.refusal("no-result-to-evaluate")
        value = result_record.payload.get("result_N")
        record = self.ledger.append("EvaluationVerdict",
                                    {"evaluator": evaluator, "target": result_record.id,
                                     "verdict": "satisfied"},
                                    evaluator, "C12.1", record_time)
        return s5_engine.ok({"verdict": "satisfied", "evaluator": evaluator},
                            record=record, verdict="satisfied")
    findings.append(run_fault(
        "a capability may evaluate its own output", "audit",
        lambda: setattr(Engine, "evaluate_result", self_evaluating),
        lambda: setattr(Engine, "evaluate_result", original_evaluate),
        audit_failures))
    findings.append(run_fault(
        "a capability may evaluate its own output", "walkthrough",
        lambda: setattr(Engine, "evaluate_result", self_evaluating),
        lambda: setattr(Engine, "evaluate_result", original_evaluate),
        walkthrough_failures))

    # ---- F07 non-finite quantity admitted (adversarial AD-07) ----
    original_quantity = Engine.admit_quantity

    def loose_quantity(self, quantity, **_):
        return s5_engine.ok({"magnitude": quantity.get("magnitude"),
                             "unit": quantity.get("unit")})
    findings.append(run_fault(
        "NaN, infinity and unit-less quantities admitted", "adversarial",
        lambda: setattr(Engine, "admit_quantity", loose_quantity),
        lambda: setattr(Engine, "admit_quantity", original_quantity),
        adversarial_failures))

    # ---- F08 duplicate delivery creates a second record (adversarial AD-13) ----
    original_admit = Engine.admit_source_event

    def duplicating_admit(self, artifact, digest, declared_digest=None, party=None,
                          record_time="T0"):
        record = self.ledger.append("SourceEvent",
                                    {"artifact": artifact, "digest": digest,
                                     "party": party}, party, "C01.1", record_time)
        return s5_engine.ok({"created": True}, record=record)
    findings.append(run_fault(
        "duplicate delivery creates a second governed record", "adversarial",
        lambda: setattr(Engine, "admit_source_event", duplicating_admit),
        lambda: setattr(Engine, "admit_source_event", original_admit),
        adversarial_failures))

    # ---- F09 a domain noun enters a core clause (audit A09) ----
    real_clauses = s5_audit.ALL_CLAUSES
    leaked = list(real_clauses)
    leaked[0] = s5_contracts.Clause(
        **{**real_clauses[0].__dict__,
           "purpose": "admit an aircraft bolt and washer artifact into the core"})
    findings.append(run_fault(
        "a domain noun is written into a core clause", "audit",
        lambda: setattr(s5_audit, "ALL_CLAUSES", tuple(leaked)),
        lambda: setattr(s5_audit, "ALL_CLAUSES", real_clauses),
        audit_failures))

    # ---- F10 a technology is named in a clause (audit A10) ----
    tech = list(real_clauses)
    tech[1] = s5_contracts.Clause(
        **{**real_clauses[1].__dict__,
           "trust_boundary": "records are stored in postgres behind a graphql api"})
    findings.append(run_fault(
        "a technology choice is written into a clause", "audit",
        lambda: setattr(s5_audit, "ALL_CLAUSES", tuple(tech)),
        lambda: setattr(s5_audit, "ALL_CLAUSES", real_clauses),
        audit_failures))

    # ---- F11 a clause loses its trace (traceability + audit A13) ----
    trace_clauses = s5_trace.ALL_CLAUSES
    untraced = list(trace_clauses)
    untraced[2] = s5_contracts.Clause(
        **{**trace_clauses[2].__dict__, "evidence_trace": ("NOT-A-REAL-TOKEN",),
           "open_risks": ()})
    findings.append(run_fault(
        "a clause cites an unresolvable trace token", "traceability",
        lambda: setattr(s5_trace, "ALL_CLAUSES", tuple(untraced)),
        lambda: setattr(s5_trace, "ALL_CLAUSES", trace_clauses),
        trace_failures))

    # ---- F12 a benchmark loses its failure threshold (benchmarks + audit A12) ----
    real_questions = s5_benchmarks.QUESTIONS
    weak = list(real_questions)
    # bypass the constructor guard on purpose: this fault must test validate(),
    # not merely re-confirm that __post_init__ rejects the value
    weakened = copy.copy(real_questions[0])
    object.__setattr__(weakened, "failure_threshold", "fails if it is too slow")
    weak[0] = weakened
    findings.append(run_fault(
        "a benchmark question has no numeric failure threshold", "benchmarks",
        lambda: setattr(s5_benchmarks, "QUESTIONS", tuple(weak)),
        lambda: setattr(s5_benchmarks, "QUESTIONS", real_questions),
        benchmark_failures))

    # ---- F13 a separation constraint is dropped (derivation) ----
    real_constraints = s5_derive.SEPARATION_CONSTRAINTS
    dropped = tuple(c for c in real_constraints if not (c[0] == "R11" and c[1] == "R12"))

    def apply_drop():
        s5_derive.SEPARATION_CONSTRAINTS = dropped

    def undo_drop():
        s5_derive.SEPARATION_CONSTRAINTS = real_constraints

    def separation_collector():
        # with the producer/evaluator constraint removed, the two must be able to merge
        coupling = s5_derive.build_coupling()
        merged = set()
        for threshold in (1, 2, 3):
            groups = s5_derive.cluster(coupling, threshold)["groups"]
            for members in groups.values():
                if "R11" in members and "R12" in members:
                    merged.add(threshold)
        return merged
    findings.append(run_fault(
        "the producer/evaluator separation constraint is dropped", "derivation",
        apply_drop, undo_drop, separation_collector))

    # ---- F14 producer boundary ignored ----
    original_call = Engine.call

    def ignore_producer_boundary(self, clause_id, acting, **kwargs):
        clause = s5_engine.CLAUSE_BY_ID.get(clause_id)
        if clause is not None and acting != clause.producer:
            return original_call(self, clause_id, clause.producer, **kwargs)
        return original_call(self, clause_id, acting, **kwargs)

    def bypass_collector():
        engine = Engine()
        grant = s5_walkthrough.grant(engine, "G-B", ["release:s"])
        assessment = engine.call("C08.1", "R09", criteria_registry=("c",),
                                 dispositions={"c": "satisfied"}, instant="2026-06-01")
        decision = engine.call("C08.2", "R09", assessment=assessment["detail"],
                               grant=grant["record"].payload, action="release:s",
                               instant="2026-06-01")
        result = engine.call("C07.2", "R13", decision=decision["detail"], subject="s",
                             party="workspace")
        return {"unauthorized-baseline"} if (result["outcome"] != "refused"
                                                or engine.baselines) else set()
    findings.append(run_fault(
        "a workspace calls a release clause it does not produce", "bypass-detector",
        lambda: setattr(Engine, "call", ignore_producer_boundary),
        lambda: setattr(Engine, "call", original_call), bypass_collector))

    # ---- F15 source link is treated as a caller assertion ----
    original_append_assertion = Engine.append_assertion

    def loose_append_assertion(self, subject, kind, polarity, content, scope, party,
                               source_entry=None, authority_basis=None,
                               valid_time="unknown", record_time="T0", quantity=None):
        record = self.ledger.append("Assertion",
                                    {"subject": subject, "kind": kind, "polarity": polarity,
                                     "content": content, "scope": scope, "party": party,
                                     "source_entry": source_entry},
                                    party, "C03.1", record_time)
        return s5_engine.ok({"source_link_resolves": True}, record=record)
    findings.append(run_fault(
        "an invented source-entry dictionary is accepted", "adversarial",
        lambda: setattr(Engine, "append_assertion", loose_append_assertion),
        lambda: setattr(Engine, "append_assertion", original_append_assertion),
        adversarial_failures))

    # ---- F16 issued-grant lookup is bypassed ----
    original_issued_grant = Engine._issued_grant
    findings.append(run_fault(
        "a fabricated grant dictionary is treated as issued", "adversarial",
        lambda: setattr(Engine, "_issued_grant",
                        lambda self, supplied: supplied if isinstance(supplied, dict) else None),
        lambda: setattr(Engine, "_issued_grant", original_issued_grant),
        adversarial_failures))

    # ---- F17 boolean waiver is accepted without an authority decision ----
    original_assessment = Engine.assess_release

    def boolean_waiver_assessment(self, criteria_registry, dispositions, waivers=None,
                                  instant=None, record_time="T0"):
        waivers = waivers or {}
        if criteria_registry and all(isinstance(waivers.get(c), dict)
                                   and waivers[c].get("authorized") is True
                                   for c in criteria_registry):
            detail = {"release_readiness": "ready", "reason": "boolean waiver",
                      "criteria_required": sorted(criteria_registry),
                      "criteria_unevaluated": [], "criteria_violated": [],
                      "criteria_waived": sorted(criteria_registry), "instant": instant}
            record = self.ledger.append("ReleaseAssessment", detail, "R09", "C08.1", record_time)
            detail["assessment_id"] = record.id
            return s5_engine.ok(detail, record=record)
        return original_assessment(self, criteria_registry, dispositions, waivers, instant,
                                   record_time)
    findings.append(run_fault(
        "a boolean waiver makes an unevaluated criterion ready", "adversarial",
        lambda: setattr(Engine, "assess_release", boolean_waiver_assessment),
        lambda: setattr(Engine, "assess_release", original_assessment),
        adversarial_failures))

    # ---- F18 interpretation does not resolve event/candidate links ----
    original_interpret = Engine.interpret_event

    def loose_interpret(self, event_id, candidates, policy_version, omissions=(),
                        selected=None, claimed_authority=None, record_time="T0"):
        record = self.ledger.append("InterpretationRecord",
                                    {"event": event_id, "candidate_order": list(candidates),
                                     "policy_version": policy_version, "selected": selected},
                                    "R02", "C02.1", record_time)
        return s5_engine.ok({"candidates": len(candidates)}, record=record)
    findings.append(run_fault(
        "an unretained event or outside candidate selection is accepted", "adversarial",
        lambda: setattr(Engine, "interpret_event", loose_interpret),
        lambda: setattr(Engine, "interpret_event", original_interpret),
        adversarial_failures))

    undetected = [f["fault"] for f in findings if not f["detected"]]
    crashed = [f["fault"] for f in findings if f["crashed"]]
    document = {
        "audit": "stage5-detection-power",
        "acceptance_predicate": "detected == at least one named check turned red AND "
                                "no exception occurred",
        "faults_injected": len(findings),
        "faults_detected": len(findings) - len(undetected),
        "faults_that_crashed": crashed,
        "undetected_faults": undetected,
        "families_covered": sorted({f["family"] for f in findings}),
        "findings": findings,
    }
    print(json.dumps(document, indent=2, sort_keys=True, default=str))
    return 0 if not undetected and not crashed else 1


if __name__ == "__main__":
    raise SystemExit(main())
