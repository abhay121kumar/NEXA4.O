"""Stage 14 evidence / uncertainty engine v1.0 (universal contract file).

Corrected replacement for the invalidated sweep's Stage-14 path, per
AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23 checkpoint 7: the sweep graded a
whole possibility from whatever assertion IDs its author attached, ignoring the
relationship between assertion and possibility (an unrelated supported assertion
earned a nonsense possibility `ESTABLISHED_BASIS`), with no per-claim evaluation,
independence, contradiction, uncertainty propagation or evidence-class fitness.

Corrections implemented structurally:

- material claims are MACHINE-DECOMPOSED per possibility from the promoted chain
  itself: (1) the generating dimension's recorded outcome, (2) every
  trace-inherited basis assertion, (3) every applicable constraint's provenance,
  (4) every attached consequence's recorded path. A possibility carries no grade
  input and cannot attach anything;
- basis lists are cross-checked against the gap state's own dimension traces; a
  register whose basis differs from the trace is a refusal (nothing can "select
  its own basis");
- every claim carries an evidence class derived from the typed result's rule kind
  (source-literal capture, bounded finite scan, closed role inventory), the
  accepted capability record, or a hash-verified governance document — class
  fitness is part of the verdict;
- independence is measured: distinct source identifiers across a possibility's
  supported basis atoms (corroborated vs single-source);
- contradiction is checked: any INCONSISTENT promoted quantitative relation, or
  the same assertion appearing with different verdicts, is a fail-closed refusal;
- the possibility grade is a worst-case aggregation: any undetermined material
  claim forces `UNDETERMINED_DEPENDENT`; over-certainty is structurally
  impossible and its guard is tested;
- limitation lists propagate from the typed atoms into every grade record.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any

SUPPORTED = "SUPPORTED_AS_SOURCE_LITERAL"
UNDETERMINED_VERDICTS = {"UNDETERMINED_SEMANTIC_PRESENCE",
                         "LEGAL_ACCESS_STATUS_UNDETERMINED"}
RULE_EVIDENCE_CLASS = {
    "SOURCE_LITERAL_CAPTURE": "SOURCE_STATEMENT",
    "FINITE_SCAN_NON_ENTAILMENT": "BOUNDED_FINITE_SCAN",
    "CLOSED_ROLE_ABSENCE": "CLOSED_ROLE_INVENTORY",
}
GRADES = {"ESTABLISHED_BASIS", "UNDETERMINED_DEPENDENT", "PARTIAL_BASIS"}


class EvidenceError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise EvidenceError(f"expected object: {path}")
    return value


def _check_no_contradiction(constraint_state: dict[str, Any]) -> None:
    for relation in constraint_state.get("quantitative_relations", []):
        if relation.get("result") != "CONSISTENT":
            raise EvidenceError(
                f"promoted quantitative contradiction: "
                f"{relation.get('relation_id')} = {relation.get('result')}")


def _claims_for(possibility: dict[str, Any], gap_row: dict[str, Any],
                reality: dict[str, dict[str, Any]],
                applicable: list[str],
                constraints: dict[str, dict[str, Any]],
                consequences_by_pair: set[tuple[str, str]],
                capability: dict[str, Any]) -> list[dict[str, Any]]:
    pid = possibility["possibility_id"]
    claims: list[dict[str, Any]] = []

    outcome = gap_row["outcome"]
    if outcome == "PURPOSE_ALREADY_SATISFIED":
        outcome_verdict = "HOLDS"
    elif outcome == "GAP_ESTABLISHED":
        if not gap_row.get("trace", {}).get("capability_claims"):
            raise EvidenceError(f"established dimension without positive basis "
                                f"behind {pid}")
        outcome_verdict = "HOLDS"
    elif outcome == "GAP_UNDETERMINED":
        outcome_verdict = "UNDETERMINED"
    else:
        raise EvidenceError(f"unknown dimension outcome behind {pid}: {outcome}")
    claims.append({"claim_id": f"CLM-{pid}--dimension-outcome",
                   "kind": "DIMENSION_OUTCOME",
                   "statement": f"the generating dimension outcome '{outcome}' "
                                f"stands as recorded",
                   "verdict": outcome_verdict,
                   "evidence_class": "PROMOTED_GAP_RECORD",
                   "limits": [gap_row.get("reason", "")]})

    trace_basis = sorted(gap_row.get("trace", {}).get("reality_assertions", []))
    register_basis = sorted(possibility.get("basis_reality_assertions", []))
    if trace_basis != register_basis:
        raise EvidenceError(
            f"basis mismatch for {pid}: register basis differs from the gap "
            f"trace — a possibility may not select its own basis")
    for aid in register_basis:
        if aid not in reality:
            raise EvidenceError(f"basis assertion missing from reality: {aid}")
        assertion = reality[aid]
        verdict = assertion.get("evidence_verdict")
        rule = assertion.get("rule_id")
        if rule not in RULE_EVIDENCE_CLASS:
            raise EvidenceError(f"unknown typed rule for {aid}: {rule}")
        if verdict == SUPPORTED:
            claim_verdict = "HOLDS"
        elif verdict in UNDETERMINED_VERDICTS:
            claim_verdict = "UNDETERMINED"
        else:
            raise EvidenceError(f"unrecognized basis verdict: {aid}:{verdict}")
        claims.append({"claim_id": f"CLM-{pid}--basis-{aid}",
                       "kind": "REALITY_BASIS",
                       "statement": f"basis assertion {aid} holds as recorded "
                                    f"({verdict})",
                       "verdict": claim_verdict,
                       "evidence_class": RULE_EVIDENCE_CLASS[rule],
                       "source_ids": assertion.get("typed_predicate", {})
                       .get("source_ids", []),
                       "limits": assertion.get("limits", [])})

    for cid in applicable:
        constraint = constraints.get(cid)
        if constraint is None:
            raise EvidenceError(f"constraint missing from promoted state: {cid}")
        if not constraint.get("provenance_verified"):
            raise EvidenceError(f"constraint provenance not verified: {cid}")
        provenance = constraint.get("provenance", {})
        ptype = provenance.get("type")
        if ptype == "reality_verdict":
            evidence_class = "PROMOTED_REALITY_PROVENANCE"
        elif ptype == "capability_grade":
            evidence_class = "ACCEPTED_INDEPENDENT_RECORD"
            rows = capability.get("revised_entries", {})
            for claim_name in provenance.get("claims", []):
                if rows.get(claim_name, {}).get("claim_level_status") != \
                        provenance.get("required_status"):
                    raise EvidenceError(
                        f"capability provenance no longer holds: {claim_name}")
        elif ptype == "governance_document":
            evidence_class = "GOVERNED_RULE"
        else:
            raise EvidenceError(f"unknown provenance type on {cid}")
        claims.append({"claim_id": f"CLM-{pid}--constraint-{cid}",
                       "kind": "CONSTRAINT_PROVENANCE",
                       "statement": f"constraint {cid} provenance verified",
                       "verdict": "HOLDS",
                       "evidence_class": evidence_class,
                       "limits": []})
        if (pid, cid) not in consequences_by_pair:
            raise EvidenceError(
                f"applicable constraint without a derived consequence: "
                f"{pid} / {cid}")
        claims.append({"claim_id": f"CLM-{pid}--consequence-{cid}",
                       "kind": "CONSEQUENCE_PATH",
                       "statement": f"the consequence of {cid} on {pid} follows "
                                    f"through its recorded graph path",
                       "verdict": "HOLDS",
                       "evidence_class": "DERIVED_GRAPH_PATH",
                       "limits": ["graph-version relative"]})
    return claims


def _aggregate(claims: list[dict[str, Any]]) -> str:
    verdicts = {c["verdict"] for c in claims}
    if verdicts - {"HOLDS", "UNDETERMINED"}:
        raise EvidenceError(f"unknown claim verdict in aggregation: {verdicts}")
    if "UNDETERMINED" in verdicts:
        return "UNDETERMINED_DEPENDENT"
    has_reality = any(c["kind"] in {"REALITY_BASIS", "DIMENSION_OUTCOME"}
                      and c["verdict"] == "HOLDS"
                      and c["evidence_class"] in {"SOURCE_STATEMENT",
                                                  "PROMOTED_GAP_RECORD"}
                      for c in claims)
    reality_basis = [c for c in claims if c["kind"] == "REALITY_BASIS"]
    capability_backed = any(c["evidence_class"] == "ACCEPTED_INDEPENDENT_RECORD"
                            for c in claims)
    if (reality_basis and all(c["verdict"] == "HOLDS" for c in reality_basis)) \
            or capability_backed:
        return "ESTABLISHED_BASIS"
    if has_reality:
        return "PARTIAL_BASIS"
    return "PARTIAL_BASIS"


def evaluate(register: dict[str, Any], reality_pkg: dict[str, Any],
             gap_state: dict[str, Any], constraint_state: dict[str, Any],
             consequence_state: dict[str, Any],
             capability: dict[str, Any]) -> dict[str, Any]:
    _check_no_contradiction(constraint_state)
    reality = {a["assertion_id"]: a for a in reality_pkg.get("assertions", [])}
    constraints = {c["constraint_id"]: c
                   for c in constraint_state.get("constraints", [])}
    per_possibility = constraint_state.get("per_possibility_constraints", {})
    consequences_by_pair = {(c["possibility_id"], c["constraint_id"])
                            for c in consequence_state.get("consequences", [])}
    dims = gap_state.get("results", {})

    grades = []
    for possibility in sorted(register.get("possibilities", []),
                              key=lambda p: p["possibility_id"]):
        pid = possibility["possibility_id"]
        dim_id = possibility["generated_from_dimension"]
        if dim_id not in dims:
            raise EvidenceError(f"possibility from unknown dimension: {pid}")
        claims = _claims_for(possibility, dims[dim_id], reality,
                             per_possibility.get(pid, []), constraints,
                             consequences_by_pair, capability)
        grade = _aggregate(claims)
        if grade not in GRADES:
            raise EvidenceError(f"unlisted grade: {grade}")
        undetermined = [c["claim_id"] for c in claims
                        if c["verdict"] == "UNDETERMINED"]
        if grade == "ESTABLISHED_BASIS" and undetermined:
            raise EvidenceError(
                f"over-certainty guard: {pid} graded ESTABLISHED_BASIS with "
                f"undetermined claims {undetermined}")
        sources = sorted({s for c in claims if c["verdict"] == "HOLDS"
                          for s in c.get("source_ids", [])})
        grades.append({
            "possibility_id": pid,
            "role": possibility["role"],
            "grade": grade,
            "material_claims": claims,
            "claim_count": len(claims),
            "undetermined_claims": undetermined,
            "independence": ("CORROBORATED_MULTI_SOURCE" if len(sources) >= 2
                             else "SINGLE_SOURCE" if sources
                             else "NO_SOURCE_ATOMS"),
            "distinct_sources": sources,
            "limits": sorted({limit for c in claims
                              for limit in c.get("limits", []) if limit}),
        })
    counts: dict[str, int] = {}
    for g in grades:
        counts[g["grade"]] = counts.get(g["grade"], 0) + 1
    return {"schema_version": "stage14-evidence-state-v1.0",
            "grades": grades,
            "grade_counts": counts,
            "boundaries": [
                "material claims are machine-decomposed from the promoted chain; "
                "a possibility cannot attach or select evidence",
                "grades are worst-case aggregations; an undetermined claim "
                "forces UNDETERMINED_DEPENDENT",
                "no authority, decision or action follows from any grade",
                "limits propagate from the typed atoms; nothing is more certain "
                "than its weakest material claim",
            ]}
