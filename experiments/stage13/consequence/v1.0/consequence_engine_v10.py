"""Stage 13 consequence / relationship engine v1.0 (universal contract file).

Corrected replacement for the invalidated sweep's Stage-13 path, per
AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23 checkpoint 6: the sweep's
consequences were developer-authored constants validated only by ID resolution
(it accepted an arbitrary nonsense consequence), with no versioned relationship
graph, no named edge path, no relevance proof and no edge-removal falsification.

Corrections implemented structurally:

- consequences are NEVER accepted as instances. They are derived by traversing a
  machine-built, versioned relationship graph whose ``bounded_by`` edges come from
  the promoted Stage-12 per-possibility constraint map (not from authorship) and
  whose implication templates are frozen per constraint in the contract;
- every consequence carries its named edge path
  ``possibility --bounded_by--> constraint --implies--> consequence`` plus a
  relevance path back to the generating purpose dimension;
- "responsible surprise" is machine-computed, not asserted: a consequence is a
  surprise exactly when the constraint's reality-provenance assertion belongs to a
  DIFFERENT gap dimension's trace than the possibility's generating dimension
  (cross-dimension coupling the human did not ask about);
- edge-removal falsification is executed live on a copied graph: removing the
  required ``bounded_by`` edge must make the consequence disappear, and the result
  is recorded per surprise;
- a consequence whose possibility or constraint is absent from the promoted
  records is a structural refusal, and the independent verifier re-derives the
  whole set from the same frozen inputs.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any


class ConsequenceError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise ConsequenceError(f"expected object: {path}")
    return value


def dimension_of_assertion(gap_state: dict[str, Any]) -> dict[str, str]:
    """assertion_id -> dimension_id, from the gap state's own traces."""
    mapping: dict[str, str] = {}
    for dim_id, row in gap_state.get("results", {}).items():
        for aid in row.get("trace", {}).get("reality_assertions", []):
            mapping.setdefault(aid, dim_id)
    return mapping


def build_graph(register: dict[str, Any],
                constraint_state: dict[str, Any]) -> dict[str, Any]:
    """Versioned relationship graph. Edges come only from promoted records."""
    possibilities = {p["possibility_id"]: p
                     for p in register.get("possibilities", [])}
    constraints = {c["constraint_id"]: c
                   for c in constraint_state.get("constraints", [])}
    edges = []
    per_possibility = constraint_state.get("per_possibility_constraints", {})
    for pid, cids in sorted(per_possibility.items()):
        if pid not in possibilities:
            raise ConsequenceError(
                f"constraint state names a possibility absent from the "
                f"promoted register: {pid}")
        for cid in cids:
            if cid not in constraints:
                raise ConsequenceError(
                    f"constraint state names an unknown constraint: {cid}")
            edges.append({"edge_id": f"E-{pid}--bounded_by--{cid}",
                          "kind": "bounded_by", "from": pid, "to": cid})
    for pid, possibility in possibilities.items():
        edges.append({"edge_id": f"E-{pid}--generated_from--"
                                 f"{possibility['generated_from_dimension']}",
                      "kind": "generated_from", "from": pid,
                      "to": possibility["generated_from_dimension"]})
    canonical = json.dumps(edges, sort_keys=True).encode()
    return {"nodes_possibilities": sorted(possibilities),
            "nodes_constraints": sorted(constraints),
            "edges": edges,
            "graph_version": hashlib.sha256(canonical).hexdigest().upper()}


def _constraint_origin_dimension(constraint: dict[str, Any],
                                 assertion_dims: dict[str, str]) -> str | None:
    provenance = constraint.get("provenance", {})
    if provenance.get("type") == "reality_verdict":
        return assertion_dims.get(provenance.get("assertion_id"))
    return None  # governance/capability constraints have no reality dimension


def derive(contract: dict[str, Any], register: dict[str, Any],
           constraint_state: dict[str, Any], gap_state: dict[str, Any],
           graph: dict[str, Any] | None = None) -> dict[str, Any]:
    graph = graph or build_graph(register, constraint_state)
    possibilities = {p["possibility_id"]: p
                     for p in register.get("possibilities", [])}
    templates = contract["implication_templates"]
    contract_constraints = {c["constraint_id"]: c for c in
                            constraint_state.get("constraints", [])}
    for cid in contract_constraints:
        if cid not in templates:
            raise ConsequenceError(f"no implication template for constraint: {cid}")
    assertion_dims = dimension_of_assertion(gap_state)

    bounded_edges = [e for e in graph["edges"] if e["kind"] == "bounded_by"]
    consequences = []
    for edge in sorted(bounded_edges, key=lambda e: e["edge_id"]):
        pid, cid = edge["from"], edge["to"]
        possibility = possibilities[pid]
        if possibility["role"] != "candidate":
            raise ConsequenceError(
                f"a context possibility may not carry consequences: {pid}")
        origin_dim = _constraint_origin_dimension(contract_constraints[cid],
                                                  assertion_dims)
        own_dim = possibility["generated_from_dimension"]
        surprise = origin_dim is not None and origin_dim != own_dim
        template = templates[cid]
        statement = (template["statement_template"]
                     .replace("{possibility_id}", pid)
                     .replace("{constraint_id}", cid))
        consequences.append({
            "consequence_id": f"CSQ-{pid}--{cid}",
            "possibility_id": pid,
            "constraint_id": cid,
            "statement": statement,
            "edge_path": [edge["edge_id"],
                          f"E-{cid}--implies--CSQ-{pid}--{cid}"],
            "relevance_path": [f"E-{pid}--generated_from--{own_dim}"],
            "possibility_dimension": own_dim,
            "constraint_origin_dimension": origin_dim,
            "responsible_surprise": surprise,
            "uncertainty": template.get("uncertainty",
                                        "bounded to the promoted records"),
        })
    if not any(c["responsible_surprise"] for c in consequences):
        raise ConsequenceError(
            "no cross-dimension responsible surprise was derivable — the "
            "P2R-06 completion condition is not met on these inputs")
    return {"schema_version": "stage13-consequence-state-v1.0",
            "graph_version": graph["graph_version"],
            "edge_count": len(graph["edges"]),
            "consequence_count": len(consequences),
            "surprise_count": sum(1 for c in consequences
                                  if c["responsible_surprise"]),
            "consequences": consequences}


def falsify_by_edge_removal(contract: dict[str, Any], register: dict[str, Any],
                            constraint_state: dict[str, Any],
                            gap_state: dict[str, Any],
                            consequence: dict[str, Any]) -> dict[str, Any]:
    """Copy the graph, remove the consequence's required bounded_by edge, and
    re-derive. The consequence must disappear; anything else fails."""
    import copy as _copy
    state_copy = _copy.deepcopy(constraint_state)
    pid, cid = consequence["possibility_id"], consequence["constraint_id"]
    per = state_copy["per_possibility_constraints"]
    if cid not in per.get(pid, []):
        raise ConsequenceError("edge to remove is not present")
    per[pid] = [c for c in per[pid] if c != cid]
    graph_copy = build_graph(register, state_copy)
    try:
        rerun = derive(contract, register, state_copy, gap_state, graph_copy)
        remaining = {c["consequence_id"] for c in rerun["consequences"]}
        disappeared = consequence["consequence_id"] not in remaining
        outcome = "DISAPPEARED" if disappeared else "STILL_PRESENT"
    except ConsequenceError as exc:
        # removing the edge may make the whole state underivable (for example the
        # last surprise); that is 'becomes undetermined', which also falsifies
        outcome = f"UNDETERMINED_AFTER_REMOVAL:{exc}"
        disappeared = True
    if not disappeared:
        raise ConsequenceError(
            f"edge-removal falsification FAILED for "
            f"{consequence['consequence_id']}: consequence survived without "
            f"its required edge")
    return {"consequence_id": consequence["consequence_id"],
            "removed_edge": consequence["edge_path"][0],
            "outcome": outcome}
