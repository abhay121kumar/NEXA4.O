"""Stage 16 direction / HOLD engine v1.0 (universal contract file).

Corrected replacement for the invalidated sweep's Stage-16 path, per
AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23 checkpoint 9: the sweep's
``determine_direction`` received the authority register but never read it (empty
authority and denied external action produced identical results), and its HOLD was
driven by developer-typed booleans on authored consequences.

Corrections implemented structurally:

- the route state is a pure function of the promoted chain: evidence grades
  (Stage 14), authority coverage (Stage 15) and derived consequences (Stage 13).
  No boolean can be typed into this engine; there is no free input;
- authority is load-bearing: a route PROCEEDS only when its evidence grade is
  ``ESTABLISHED_BASIS`` AND every required action class carries
  ``AUTHORITY_PRESENT_DECISION_RECORDED``. Removing or altering an authority row
  changes the gates and therefore the result — tested;
- every HOLD gate is named and typed (awaiting decision, counterpart not
  established, authority absent, evidence undetermined) with its holder or
  undetermined claims exposed;
- a context possibility (nothing needs changing) is reported as context, never a
  proceed candidate;
- information requests are derived from the undetermined claims of
  information-resolution routes, not authored;
- selection is reproducible: the engine is deterministic over the frozen inputs,
  and an independent verifier re-derives the whole direction state.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any

PROCEED_GRADE = "ESTABLISHED_BASIS"
DECIDED = "AUTHORITY_PRESENT_DECISION_RECORDED"
AWAITING = "AUTHORITY_PRESENT_NO_DECISION_RECORDED"
COUNTERPART = "COUNTERPART_AUTHORITY_NOT_ESTABLISHED"
ABSENT = "AUTHORITY_ABSENT_HOLD"
KNOWN_COVERAGE = {DECIDED, AWAITING, COUNTERPART, ABSENT}
KNOWN_GRADES = {"ESTABLISHED_BASIS", "UNDETERMINED_DEPENDENT", "PARTIAL_BASIS"}


class DirectionError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise DirectionError(f"expected object: {path}")
    return value


def determine(register: dict[str, Any], evidence_state: dict[str, Any],
              authority_state: dict[str, Any],
              consequence_state: dict[str, Any]) -> dict[str, Any]:
    grades = {g["possibility_id"]: g for g in evidence_state.get("grades", [])}
    coverage = {row["possibility_id"]: row["action_requirements"]
                for row in authority_state.get("per_possibility_coverage", [])}
    consequences: dict[str, list[dict[str, Any]]] = {}
    for consequence in consequence_state.get("consequences", []):
        consequences.setdefault(consequence["possibility_id"], []).append(
            {"consequence_id": consequence["consequence_id"],
             "responsible_surprise": consequence["responsible_surprise"]})

    routes = []
    context_rows = []
    proceed_candidates = []
    information_requests = []
    for possibility in sorted(register.get("possibilities", []),
                              key=lambda p: p["possibility_id"]):
        pid = possibility["possibility_id"]
        if pid not in grades:
            raise DirectionError(f"possibility without an evidence grade: {pid}")
        grade_row = grades[pid]
        if grade_row["grade"] not in KNOWN_GRADES:
            raise DirectionError(f"unknown grade for {pid}")
        if possibility["role"] == "context":
            context_rows.append({
                "possibility_id": pid,
                "grade": grade_row["grade"],
                "note": "nothing needs changing on this element; context, not a "
                        "direction"})
            continue
        if pid not in coverage:
            raise DirectionError(f"candidate without authority coverage: {pid} — "
                                 f"the authority state was not read or is "
                                 f"incomplete")
        gates = []
        if grade_row["grade"] != PROCEED_GRADE:
            gates.append({"gate": "EVIDENCE_UNDETERMINED",
                          "undetermined_claims":
                          grade_row.get("undetermined_claims", [])})
        for requirement in coverage[pid]:
            state = requirement["state"]
            if state not in KNOWN_COVERAGE:
                raise DirectionError(f"unknown coverage state on {pid}: {state}")
            if state == AWAITING:
                gates.append({"gate": "AWAITING_DECISION",
                              "action_class": requirement["action_class"],
                              "holder": requirement.get("granted_by", "")})
            elif state == COUNTERPART:
                gates.append({"gate": "COUNTERPART_NOT_ESTABLISHED",
                              "action_class": requirement["action_class"],
                              "counterpart": requirement.get("counterpart", "")})
            elif state == ABSENT:
                gates.append({"gate": "AUTHORITY_ABSENT",
                              "action_class": requirement["action_class"]})
        route = {
            "possibility_id": pid,
            "kind": possibility["kind"],
            "grade": grade_row["grade"],
            "gates": gates,
            "state": "PROCEED" if not gates else "HOLD",
            "consequences": sorted(consequences.get(pid, []),
                                   key=lambda c: c["consequence_id"]),
            "surprise_count": sum(1 for c in consequences.get(pid, [])
                                  if c["responsible_surprise"]),
        }
        routes.append(route)
        if route["state"] == "PROCEED":
            proceed_candidates.append(pid)
        if "OBTAIN_MISSING_INFORMATION" in possibility["kind"] \
                or "DETERMINATION" in possibility["kind"]:
            for claim_id in grade_row.get("undetermined_claims", []):
                information_requests.append({"route": pid,
                                             "undetermined_claim": claim_id})

    if not routes:
        raise DirectionError("no candidate routes to determine")
    if proceed_candidates:
        direction = {"result": "ACCOUNTABLE_DIRECTION",
                     "proceed_candidates": sorted(proceed_candidates)}
    else:
        direction = {
            "result": "HOLD",
            "reason": "every gap-closing route carries at least one named gate: "
                      "an owner decision not yet recorded, a counterpart whose "
                      "authority is not established, or evidence that is "
                      "undetermined",
            "proceed_candidates": []}

    return {
        "schema_version": "stage16-direction-state-v1.0",
        "direction": direction,
        "routes": routes,
        "route_count": len(routes),
        "context": context_rows,
        "information_requests": sorted(information_requests,
                                       key=lambda r: (r["route"],
                                                      r["undetermined_claim"])),
        "boundaries": [
            "the direction is computed from the promoted chain only; no typed "
            "boolean or authored input exists",
            "a HOLD names every gate with its holder, counterpart or "
            "undetermined claims",
            "no real-world execution follows; a direction is not an action and "
            "no route became true",
            "the nothing-needs-changing context is preserved as context, never "
            "a proceed candidate",
        ],
    }
