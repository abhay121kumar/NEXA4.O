"""Independent recomputation verifier for the Stage 14 evidence state.

Separate implementation: re-derives every possibility's grade, claim count,
undetermined set and independence from the same frozen inputs and compares.
"""

from __future__ import annotations

from typing import Any

SUPPORTED = "SUPPORTED_AS_SOURCE_LITERAL"
UNDET = {"UNDETERMINED_SEMANTIC_PRESENCE", "LEGAL_ACCESS_STATUS_UNDETERMINED"}


def rederive(register: dict[str, Any], reality_pkg: dict[str, Any],
             gap_state: dict[str, Any], constraint_state: dict[str, Any],
             consequence_state: dict[str, Any],
             capability: dict[str, Any]) -> dict[str, Any]:
    for relation in constraint_state.get("quantitative_relations", []):
        assert relation.get("result") == "CONSISTENT", relation
    reality = {a["assertion_id"]: a for a in reality_pkg.get("assertions", [])}
    constraints = {c["constraint_id"]: c
                   for c in constraint_state.get("constraints", [])}
    per = constraint_state.get("per_possibility_constraints", {})
    pairs = {(c["possibility_id"], c["constraint_id"])
             for c in consequence_state.get("consequences", [])}
    dims = gap_state.get("results", {})
    out = {}
    for possibility in register.get("possibilities", []):
        pid = possibility["possibility_id"]
        row = dims[possibility["generated_from_dimension"]]
        undetermined = []
        n_claims = 1  # dimension outcome
        if row["outcome"] == "GAP_UNDETERMINED":
            undetermined.append(f"CLM-{pid}--dimension-outcome")
        else:
            assert row["outcome"] in {"PURPOSE_ALREADY_SATISFIED",
                                      "GAP_ESTABLISHED"}, row["outcome"]
        basis = sorted(possibility.get("basis_reality_assertions", []))
        assert basis == sorted(row.get("trace", {})
                               .get("reality_assertions", [])), pid
        sources: set[str] = set()
        holds_reality = row["outcome"] != "GAP_UNDETERMINED"
        for aid in basis:
            n_claims += 1
            verdict = reality[aid]["evidence_verdict"]
            if verdict == SUPPORTED:
                sources.update(reality[aid].get("typed_predicate", {})
                               .get("source_ids", []))
            elif verdict in UNDET:
                undetermined.append(f"CLM-{pid}--basis-{aid}")
            else:
                raise AssertionError(verdict)
        capability_backed = False
        for cid in per.get(pid, []):
            constraint = constraints[cid]
            assert constraint.get("provenance_verified"), cid
            assert (pid, cid) in pairs, (pid, cid)
            n_claims += 2
            if constraint["provenance"].get("type") == "capability_grade":
                capability_backed = True
        if undetermined:
            grade = "UNDETERMINED_DEPENDENT"
        elif (basis and all(reality[a]["evidence_verdict"] == SUPPORTED
                            for a in basis)) or capability_backed:
            grade = "ESTABLISHED_BASIS"
        else:
            grade = "PARTIAL_BASIS"
        out[pid] = {"grade": grade, "claim_count": n_claims,
                    "undetermined": sorted(undetermined),
                    "independence": ("CORROBORATED_MULTI_SOURCE"
                                     if len(sources) >= 2 else
                                     "SINGLE_SOURCE" if sources
                                     else "NO_SOURCE_ATOMS")}
    return out


def verify_against(state: dict[str, Any], register: dict[str, Any],
                   reality_pkg: dict[str, Any], gap_state: dict[str, Any],
                   constraint_state: dict[str, Any],
                   consequence_state: dict[str, Any],
                   capability: dict[str, Any]) -> list[str]:
    try:
        mine = rederive(register, reality_pkg, gap_state, constraint_state,
                        consequence_state, capability)
    except (AssertionError, KeyError) as exc:
        return [f"independent rederivation failed: {exc!r}"]
    diffs: list[str] = []
    theirs = {g["possibility_id"]: g for g in state.get("grades", [])}
    for pid in sorted(set(theirs) | set(mine)):
        if pid not in theirs or pid not in mine:
            diffs.append(f"grade on one side only: {pid}")
            continue
        t, m = theirs[pid], mine[pid]
        if t["grade"] != m["grade"]:
            diffs.append(f"grade differs: {pid}: {t['grade']} vs {m['grade']}")
        if t["claim_count"] != m["claim_count"]:
            diffs.append(f"claim count differs: {pid}")
        if sorted(t.get("undetermined_claims", [])) != m["undetermined"]:
            diffs.append(f"undetermined set differs: {pid}")
        if t.get("independence") != m["independence"]:
            diffs.append(f"independence differs: {pid}")
    return diffs
