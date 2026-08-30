"""Independent recomputation verifier for the Stage 13 consequence state.

Separate implementation; re-derives the consequence set (including the surprise
flags and graph version) from the same frozen inputs and compares.
"""

from __future__ import annotations

import hashlib
import json
from typing import Any


def rederive(contract: dict[str, Any], register: dict[str, Any],
             constraint_state: dict[str, Any],
             gap_state: dict[str, Any]) -> dict[str, Any]:
    possibilities = {p["possibility_id"]: p
                     for p in register.get("possibilities", [])}
    templates = contract["implication_templates"]
    constraints = {c["constraint_id"]: c
                   for c in constraint_state.get("constraints", [])}
    assertion_dims: dict[str, str] = {}
    for dim_id, row in gap_state.get("results", {}).items():
        for aid in row.get("trace", {}).get("reality_assertions", []):
            assertion_dims.setdefault(aid, dim_id)

    edges = []
    for pid, cids in sorted(
            constraint_state.get("per_possibility_constraints", {}).items()):
        assert pid in possibilities, pid
        for cid in cids:
            assert cid in constraints, cid
            edges.append({"edge_id": f"E-{pid}--bounded_by--{cid}",
                          "kind": "bounded_by", "from": pid, "to": cid})
    for pid, possibility in possibilities.items():
        edges.append({"edge_id": f"E-{pid}--generated_from--"
                                 f"{possibility['generated_from_dimension']}",
                      "kind": "generated_from", "from": pid,
                      "to": possibility["generated_from_dimension"]})
    graph_version = hashlib.sha256(
        json.dumps(edges, sort_keys=True).encode()).hexdigest().upper()

    consequences = []
    for edge in sorted((e for e in edges if e["kind"] == "bounded_by"),
                       key=lambda e: e["edge_id"]):
        pid, cid = edge["from"], edge["to"]
        possibility = possibilities[pid]
        assert possibility["role"] == "candidate", pid
        provenance = constraints[cid].get("provenance", {})
        origin = (assertion_dims.get(provenance.get("assertion_id"))
                  if provenance.get("type") == "reality_verdict" else None)
        own = possibility["generated_from_dimension"]
        assert cid in templates, cid
        statement = (templates[cid]["statement_template"]
                     .replace("{possibility_id}", pid)
                     .replace("{constraint_id}", cid))
        consequences.append({
            "consequence_id": f"CSQ-{pid}--{cid}",
            "possibility_id": pid, "constraint_id": cid,
            "statement": statement,
            "responsible_surprise": origin is not None and origin != own,
        })
    assert any(c["responsible_surprise"] for c in consequences)
    return {"graph_version": graph_version, "consequences": consequences}


def verify_against(state: dict[str, Any], contract: dict[str, Any],
                   register: dict[str, Any], constraint_state: dict[str, Any],
                   gap_state: dict[str, Any]) -> list[str]:
    try:
        mine = rederive(contract, register, constraint_state, gap_state)
    except (AssertionError, KeyError) as exc:
        return [f"independent rederivation failed: {exc!r}"]
    diffs: list[str] = []
    if state.get("graph_version") != mine["graph_version"]:
        diffs.append("graph_version differs")
    theirs = {c["consequence_id"]:
              (c["statement"], c["responsible_surprise"], c["possibility_id"],
               c["constraint_id"])
              for c in state.get("consequences", [])}
    ours = {c["consequence_id"]:
            (c["statement"], c["responsible_surprise"], c["possibility_id"],
             c["constraint_id"])
            for c in mine["consequences"]}
    for cid in sorted(set(theirs) | set(ours)):
        if cid not in theirs or cid not in ours:
            diffs.append(f"consequence on one side only: {cid}")
        elif theirs[cid] != ours[cid]:
            diffs.append(f"consequence content differs: {cid}")
    return diffs
