"""Stage 5 step 14 — clause-level traceability matrix.

Every contract clause must trace to a charter principle, Stage 1 evidence, a
Stage 2 fixture requirement, a Stage 3 semantic rule, a Stage 4 confirmed
finding, a Stage 4 failed assumption, or an explicitly marked open risk.

Trace tokens are RESOLVED, not assumed:
  * CF-/FA-/UD- tokens must exist in the evidence ledger and their own citations
    must have verified;
  * P0-P8 and H1-H10 must actually appear in the locked charter file;
  * INV- tokens resolve transitively through the invariant's own evidence.

An untraced clause is reported and fails the matrix.
"""

from __future__ import annotations

from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

from s5_contracts import ALL_CLAUSES, INVARIANTS
from s5_evidence import FINDINGS, build_ledger

ROOT = Path(__file__).resolve().parents[2]
CHARTER = ROOT / "docs/charter/FOUNDING-CHARTER.md"

FINDING_BY_ID = {f.id: f for f in FINDINGS}
INVARIANT_BY_ID = {i.id: i for i in INVARIANTS}

CLASS_OF = {"CF": "Stage 4 confirmed finding",
            "FA": "Stage 4 failed assumption",
            "UD": "Stage 4 underdetermined finding (open risk)"}


def charter_tokens() -> set:
    """Principles and hypotheses actually present in the locked charter."""
    if not CHARTER.exists():
        return set()
    text = CHARTER.read_text(encoding="utf-8", errors="replace")
    found = set()
    for match in re.finditer(r"\*\*(P[0-8]|H(?:10|[1-9]))\s*[-—]", text):
        found.add(match.group(1))
    return found


CHARTER_TOKENS = charter_tokens()


def resolve(token: str, ledger_ok: set, depth: int = 0) -> dict:
    if depth > 3:
        return {"token": token, "resolved": False, "reason": "trace cycle too deep"}
    prefix = token.split("-")[0]
    if prefix in CLASS_OF:
        if token not in FINDING_BY_ID:
            return {"token": token, "resolved": False,
                    "reason": "no such finding in the ledger"}
        if token not in ledger_ok:
            return {"token": token, "resolved": False,
                    "reason": "finding exists but its own citation did not verify"}
        return {"token": token, "resolved": True, "classification": CLASS_OF[prefix],
                "requirement": FINDING_BY_ID[token].statement}
    if re.fullmatch(r"P[0-8]|H(?:10|[1-9])", token):
        present = token in CHARTER_TOKENS
        return {"token": token, "resolved": present,
                "classification": "charter principle" if token.startswith("P")
                                  else "charter hypothesis",
                "requirement": "locked charter clause %s" % token,
                "reason": "" if present else "not found in the locked charter"}
    if token in INVARIANT_BY_ID:
        inner = [resolve(t, ledger_ok, depth + 1)
                 for t in INVARIANT_BY_ID[token].evidence]
        resolved = all(item["resolved"] for item in inner)
        return {"token": token, "resolved": resolved,
                "classification": "cross-contract invariant (transitive)",
                "requirement": INVARIANT_BY_ID[token].statement,
                "via": [item["token"] for item in inner],
                "reason": "" if resolved else "invariant's own evidence did not resolve"}
    return {"token": token, "resolved": False, "reason": "unknown trace token"}


def build_matrix() -> dict:
    ledger = build_ledger()
    ledger_ok = {row["id"] for row in ledger["findings"] if row["citations_verified"]}

    rows, untraced = [], []
    for clause in ALL_CLAUSES:
        resolutions = [resolve(token, ledger_ok) for token in clause.evidence_trace]
        invalid_trace = bool(resolutions) and not all(item["resolved"] for item in resolutions)
        traced = bool(resolutions) and not invalid_trace
        open_risk = list(clause.open_risks)
        if not resolutions and open_risk:
            traced = True  # an explicit risk may stand in for a deliberately absent trace
        # An explicit risk may qualify an untraced clause, but never excuse an
        # invented or unresolved token supplied as evidence.
        if not traced:
            untraced.append(clause.id)
        rows.append({
            "clause": clause.id,
            "contract": clause.contract,
            "requirement": clause.purpose,
            "evidence": [item["token"] for item in resolutions],
            "resolutions": resolutions,
            "classification": sorted({item.get("classification", "unresolved")
                                      for item in resolutions}),
            "boundary": clause.trust_boundary,
            "open_risk": open_risk,
            "benchmark_dependencies": list(clause.benchmark_dependencies),
            "traced": traced,
        })

    by_class = {}
    for row in rows:
        for label in row["classification"]:
            by_class[label] = by_class.get(label, 0) + 1

    findings_used = {t for row in rows for t in row["evidence"]}
    ledger_findings = {f.id for f in FINDINGS}
    unused_findings = sorted(ledger_findings - findings_used)

    return {
        "rows": rows,
        "total_clauses": len(rows),
        "traced_clauses": sum(1 for r in rows if r["traced"]),
        "untraced_clauses": untraced,
        "classification_counts": {k: by_class[k] for k in sorted(by_class)},
        "charter_tokens_found_in_locked_file": sorted(CHARTER_TOKENS),
        "ledger_findings_not_cited_by_any_clause": unused_findings,
        "clauses_with_open_risk": [r["clause"] for r in rows if r["open_risk"]],
        "clauses_with_benchmark_dependency": [r["clause"] for r in rows
                                              if r["benchmark_dependencies"]],
        "matrix_valid": not untraced,
    }


if __name__ == "__main__":
    import json
    print(json.dumps(build_matrix(), indent=2, sort_keys=True, default=str))
