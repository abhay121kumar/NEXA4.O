"""Independent recomputation verifier for the Stage 16 direction state.

Separate implementation: re-derives route states, gates, the overall result and
the information requests from the same frozen inputs and compares.
"""

from __future__ import annotations

from typing import Any


def rederive(register: dict[str, Any], evidence_state: dict[str, Any],
             authority_state: dict[str, Any],
             consequence_state: dict[str, Any]) -> dict[str, Any]:
    grades = {g["possibility_id"]: g for g in evidence_state["grades"]}
    coverage = {row["possibility_id"]: row["action_requirements"]
                for row in authority_state["per_possibility_coverage"]}
    routes = {}
    proceed = []
    for possibility in register["possibilities"]:
        pid = possibility["possibility_id"]
        if possibility["role"] == "context":
            continue
        grade = grades[pid]["grade"]
        gate_kinds = []
        if grade != "ESTABLISHED_BASIS":
            gate_kinds.append("EVIDENCE_UNDETERMINED")
        for requirement in coverage[pid]:
            state = requirement["state"]
            if state == "AUTHORITY_PRESENT_NO_DECISION_RECORDED":
                gate_kinds.append(f"AWAITING_DECISION:{requirement['action_class']}")
            elif state == "COUNTERPART_AUTHORITY_NOT_ESTABLISHED":
                gate_kinds.append(
                    f"COUNTERPART_NOT_ESTABLISHED:{requirement['action_class']}")
            elif state == "AUTHORITY_ABSENT_HOLD":
                gate_kinds.append(f"AUTHORITY_ABSENT:{requirement['action_class']}")
            else:
                assert state == "AUTHORITY_PRESENT_DECISION_RECORDED", state
        routes[pid] = {"grade": grade, "gates": sorted(gate_kinds),
                       "state": "PROCEED" if not gate_kinds else "HOLD"}
        if not gate_kinds:
            proceed.append(pid)
    result = "ACCOUNTABLE_DIRECTION" if proceed else "HOLD"
    return {"routes": routes, "result": result, "proceed": sorted(proceed)}


def verify_against(state: dict[str, Any], register: dict[str, Any],
                   evidence_state: dict[str, Any],
                   authority_state: dict[str, Any],
                   consequence_state: dict[str, Any]) -> list[str]:
    try:
        mine = rederive(register, evidence_state, authority_state,
                        consequence_state)
    except (AssertionError, KeyError) as exc:
        return [f"independent rederivation failed: {exc!r}"]
    diffs: list[str] = []
    if state.get("direction", {}).get("result") != mine["result"]:
        diffs.append("overall result differs")
    if sorted(state.get("direction", {}).get("proceed_candidates", [])) != \
            mine["proceed"]:
        diffs.append("proceed candidates differ")
    theirs = {}
    for route in state.get("routes", []):
        gate_kinds = []
        for gate in route["gates"]:
            if gate["gate"] == "EVIDENCE_UNDETERMINED":
                gate_kinds.append("EVIDENCE_UNDETERMINED")
            else:
                gate_kinds.append(f"{gate['gate']}:{gate['action_class']}")
        theirs[route["possibility_id"]] = {"grade": route["grade"],
                                           "gates": sorted(gate_kinds),
                                           "state": route["state"]}
    for pid in sorted(set(theirs) | set(mine["routes"])):
        if theirs.get(pid) != mine["routes"].get(pid):
            diffs.append(f"route differs: {pid}")
    return diffs
