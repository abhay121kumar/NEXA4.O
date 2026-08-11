"""Stage 5 — aggregate every step into one deterministic result document.

Emits the complete Stage 5 machine result on stdout. No timestamps, sorted keys,
so two runs are byte-identical.
"""

from __future__ import annotations

import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

from s5_adversarial import run_all as run_adversarial
from s5_audit import run_audit
from s5_benchmarks import QUESTIONS, validate as validate_benchmarks
from s5_contracts import (ALL_CLAUSES, CONTRACTS, INVARIANTS, RESPONSIBILITIES,
                          SEPARATION_CONSTRAINTS, catalogue_summary)
from s5_derive import derive
from s5_evidence import build_ledger
from s5_trace import build_matrix
from s5_walkthrough import run_all as run_walkthroughs


# step 1 -- the opening record, held as data until the freeze step
OPENING_RECORD = {
    "stage": 5,
    "opened_on_owner_instruction": True,
    "stage_4_status": "APPROVED AND CLOSED BY NANDHA, 9 August 2026",
    "stage_5_purpose": "design the real architecture from what Stage 4 proved and "
                       "disproved, and write versioned component contracts",
    "completion_condition": "contracts and architecture reviewed and approved by the "
                            "owner, with every contract clause traced to evidence, a "
                            "charter principle, or an explicit open-risk marker",
    "this_stage_is_not": ["production implementation", "database/language/UI selection",
                          "product-domain selection", "the BRD",
                          "human usability research", "exchange testing"],
    "stage_6_status": "not started; product-domain selection has not begun",
    "benchmark_policy": "benchmark questions are written now; most benchmarks run later, "
                        "when implementation choices exist",
}

# step 2 -- the frozen working plan, held as data until the freeze step
WORKING_PLAN = {
    "inputs": ["docs/charter/FOUNDING-CHARTER.md (locked, unmodified)",
               "docs/charter/EXECUTION-ROADMAP.md (locked, unmodified)",
               "docs/research/STAGE-1-FOUNDATIONAL-RESEARCH.md",
               "docs/cases/STAGE-2-*.md",
               "docs/design/STAGE-3-PROVISIONAL-DESIGN.md (v0.4 approved)",
               "docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md and runs/"],
    "outputs": ["findings and failed-assumptions register", "revised architecture",
                "contract catalogue", "benchmark-question list",
                "clause-level traceability matrix", "open-risk register",
                "Stage 5 review"],
    "review_order": ["evidence ledger", "failed assumptions", "candidate decisions",
                     "responsibilities", "architecture", "contracts", "invariants",
                     "walkthroughs", "adversarial review", "benchmarks",
                     "traceability", "integrity audit", "freeze", "owner review"],
    "traceability_rule": "every clause traces to a charter principle, Stage 1-4 evidence, "
                         "or an explicit open risk; an untraced clause is removed, "
                         "justified, or marked open risk",
    "acceptance": "all walkthroughs pass with zero boundary bypasses; all adversarial "
                  "cases hold; all integrity conditions pass; every clause traced; "
                  "every injected fault turns a named check red without crashing",
    "rejection": "any integrity condition fails, any clause is untraced, any benchmark "
                 "lacks a numeric failure threshold, or any fault goes undetected",
    "versioning": "contracts carry an explicit version field; v0.1 remains historical "
                  "and v0.2 is the corrective baseline under review; no locked charter "
                  "or roadmap file is edited",
    "boundaries_not_pulled_forward": ["Stage 6 domain selection", "Stage 7 exchange",
                                      "technology selection", "human usability research",
                                      "scale and concurrency claims"],
}

# step 5 -- candidate-design decisions, each with evidence and a written reason
CANDIDATE_DECISIONS = (
    {"candidate": "aircraft v0.5 additions",
     "decision": "keep domain-private",
     "reason": "the additions are expressed in aircraft vocabulary (bulletins, blades, "
               "effectivity). The generic behaviour they exercise -- applicability "
               "predicates, previous-action credit, structured normative effect -- is "
               "already carried generically by C09/C12/C15. Admitting the vocabulary "
               "would violate the entry-domain firewall.",
     "evidence": ["P1", "FA-09"], "owner_judgment_required": True},
    {"candidate": "later Stage 3 learning candidates",
     "decision": "defer as open risk",
     "reason": "they survived authored fixtures only. FA-09 forbids inferring adequacy "
               "from a passing authored fixture, so survival is not admission.",
     "evidence": ["FA-09", "UD-03"], "owner_judgment_required": True},
    {"candidate": "supplemental authority and release machinery",
     "decision": "admit into baseline",
     "reason": "scoped, time-bounded authority and enumerated release criteria are the "
               "direct replacement rules for two independently reproduced failures "
               "(FA-06 partial-checklist release, FA-07 field-only authority).",
     "evidence": ["FA-06", "FA-07", "CF-05"], "owner_judgment_required": False},
    {"candidate": "formula and applicability records",
     "decision": "admit into baseline",
     "reason": "the versioned term registry is the only mechanism shown to catch a "
               "same-dimension missing term (FA-04), and the execution gate is what "
               "makes refusal-without-output real (CF-09).",
     "evidence": ["FA-04", "CF-06", "CF-09"], "owner_judgment_required": False},
    {"candidate": "candidate projection and interval structures",
     "decision": "admit into baseline",
     "reason": "bitemporal projection with named relations is the replacement for "
               "implicit latest-wins (FA-02) and was exercised by every walkthrough "
               "that asked a current-state question.",
     "evidence": ["CF-03", "FA-02"], "owner_judgment_required": False},
    {"candidate": "proposed simple/expert projection rules",
     "decision": "defer as open risk",
     "reason": "any claim that a simplified view is usable is a human claim, and no "
               "person has used anything. The only rule admitted is mechanical: a "
               "simplified view may not hide a release-blocking condition.",
     "evidence": ["UD-01", "UD-02", "FA-11"], "owner_judgment_required": True},
    {"candidate": "Charter H4 single-status wording",
     "decision": "reject for the baseline, escalate to owner governance",
     "reason": "Stage 5 uses the evidence-supported multi-dimensional contract because "
               "FA-01 reproduced the loss of a real simultaneous fact. Stage 5 does NOT "
               "amend the charter: the wording change is a separate owner decision and "
               "the locked file is untouched.",
     "evidence": ["FA-01", "CF-01"], "owner_judgment_required": True},
)


def build() -> dict:
    ledger = build_ledger()
    derivation = derive()
    walkthroughs = run_walkthroughs()
    adversarial = run_adversarial()
    matrix = build_matrix()
    benchmarks = validate_benchmarks()
    audit = run_audit()

    gates = {
        "ledger_valid": ledger["ledger_valid"],
        "walkthroughs_passed": walkthroughs["all_passed"],
        "zero_boundary_bypasses": not walkthroughs["boundary_bypasses"],
        "adversarial_all_held": adversarial["all_held"],
        "traceability_valid": matrix["matrix_valid"],
        "benchmarks_valid": benchmarks["valid"],
        "audit_passed": audit["audit_passed"],
        "risk_register_complete": audit["open_risk_register"]["register_complete"],
        "derivation_valid": derivation["derivation_valid"],
    }

    return {
        "stage": "stage-5-architecture-and-contracts",
        "step_01_opening_record": OPENING_RECORD,
        "step_02_working_plan": WORKING_PLAN,
        "step_03_04_evidence_ledger": ledger,
        "step_05_candidate_decisions": list(CANDIDATE_DECISIONS),
        "step_06_07_responsibilities_and_derivation": derivation,
        "step_08_09_contract_catalogue": {
            "summary": catalogue_summary(),
            "contracts": [{"id": c.id, "family": c.family,
                           "responsibilities": list(c.responsibilities),
                           "clauses": [clause.__dict__ for clause in c.clauses]}
                          for c in CONTRACTS],
        },
        "step_10_cross_contract_invariants": [i.__dict__ for i in INVARIANTS],
        "step_10_separation_constraints": [
            {"pair": [a, b], "invariant": inv, "why": why}
            for a, b, inv, why in SEPARATION_CONSTRAINTS],
        "step_11_walkthroughs": walkthroughs,
        "step_12_adversarial_review": adversarial,
        "step_13_benchmark_questions": {
            "validation": benchmarks,
            "questions": [q.__dict__ for q in QUESTIONS]},
        "step_14_traceability_matrix": matrix,
        "step_15_integrity_audit": audit,
        "gates": gates,
        "all_gates_passed": all(gates.values()),
        "bounded_interpretation":
            "Stage 5 output is an architecture and contract baseline traced to prior "
            "evidence. It selects no technology and no product domain, implements "
            "nothing, and proves no human, scale, concurrency, certification or "
            "exchange property. This apparatus checks selected contract paths against "
            "authored scenarios; it is not a product-runtime security proof.",
    }


if __name__ == "__main__":
    document = build()
    print(json.dumps(document, indent=2, sort_keys=True, default=str))
    raise SystemExit(0 if document["all_gates_passed"] else 1)
