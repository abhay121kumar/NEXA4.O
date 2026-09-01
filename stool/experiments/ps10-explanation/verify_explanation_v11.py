"""PS10 independent verifier v1.1 — recomputes the ENTIRE derivation graph
from the declared leaves and compares EVERY intermediate value, not only the
final margin (seventh review).

Per node:
- leaf (no inputs): its value must resolve LIVE in its source artifact
  (dotted path with [index] support), or be the pi constant (== math.pi);
- derived (formula + inputs): its value must equal the formula evaluated
  over its child values, within the frozen tolerance — for volume, mass,
  every moment term, restoring, overturning and margin;
- every node: recorded source sha must match the artifact bytes on disk,
  and the responsibility class must be one of the three.
Trail level: the margin must also resolve in the stability artifact
(double-bound), the verdict must re-derive through the threshold, and the
conditionality must be stated. Open human acts must equal the LIVE ledger's
open request set (nothing hard-coded, nothing hidden).
"""

from __future__ import annotations

import hashlib
import json
import math
import re
from pathlib import Path
from typing import Any

REL_TOL = 1e-9
ABS_TOL = 1e-12
LEDGER_REL = "ps9-interaction/run-v1.0/INTERACTION-LEDGER-v1.0.json"

# fixed arity, ordered-children evaluators for the decomposed frozen math
EVALUATORS = {
    "F-VOL-CYL": lambda v: v[0] * v[1] * v[1] * v[2],          # pi, r, h
    "F-MASS": lambda v: v[0] * v[1],                           # rho, V
    "F-TIP-MARGIN.term":
        lambda v: v[0] * v[1] * (v[2] - (v[3] * v[5] + v[4] * v[6])),
        # m, g, R, ax, ay, dx, dy
    "F-TIP-MARGIN.term_person":
        lambda v: v[0] * v[1] * (v[2] - v[3]),                 # m,g,R,off
    "F-TIP-MARGIN.restoring": lambda v: sum(v),
    "F-TIP-MARGIN.overturning": lambda v: v[0] * v[1],         # F, h
    "F-TIP-MARGIN": lambda v: v[0] - v[1],                     # rest, over
}


def _sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _close(a: float, b: float) -> bool:
    return abs(a - b) <= max(ABS_TOL, REL_TOL * max(abs(a), abs(b)))


def _walk(node: dict[str, Any]):
    yield node
    for child in node.get("inputs", []):
        yield from _walk(child)


_INDEX_RE = re.compile(r"^(.*)\[(\d+)\]$")


def _resolve(artifact: dict[str, Any], name: str):
    if name.startswith("components.") and (
            name.endswith(".mass") or name.endswith(".volume")):
        parts = name.split(".")
        return artifact["components"][parts[1]][parts[2]]["value"]
    node: Any = artifact
    for raw in name.split("."):
        index = None
        match = _INDEX_RE.match(raw)
        part = raw
        if match:
            part, index = match.group(1), int(match.group(2))
        if isinstance(node, dict):
            if part in node:
                node = node[part]
            elif "scenarios" in node:
                candidate = next(
                    (s for s in node["scenarios"]
                     if s.get("scenario_id") == part), None)
                if candidate is None:
                    return None
                node = candidate
            elif "formulas" in node and part in node.get("formulas", {}):
                node = node["formulas"][part]
            else:
                return None
        else:
            return None
        if index is not None:
            if isinstance(node, dict) and "value" in node:
                node = node["value"]
            if not isinstance(node, list) or index >= len(node):
                return None
            node = node[index]
    if isinstance(node, dict) and "value" in node:
        return node["value"]
    return node


def verify(explanation: dict[str, Any], root: Path) -> list[str]:
    diffs: list[str] = []
    cache: dict[str, tuple[dict[str, Any], str]] = {}

    def artifact(rel: str):
        if rel not in cache:
            path = root / rel
            cache[rel] = (json.loads(path.read_text(encoding="utf-8")),
                          _sha(path))
        return cache[rel]

    def check_node(node: dict[str, Any]) -> None:
        name = node.get("name", "?")
        rel = node.get("source_artifact")
        try:
            content, actual_sha = artifact(rel)
        except (OSError, TypeError, json.JSONDecodeError):
            diffs.append(f"unreadable source for node '{name}'")
            return
        if node.get("source_sha256") != actual_sha:
            diffs.append(f"node '{name}' cites sha that no longer matches "
                         f"'{rel}'")
        if node.get("responsibility") not in (
                "MACHINE_COMPUTED", "OWNER_DECLARED", "OWNER_PENDING"):
            diffs.append(f"node '{name}' lacks a responsibility class")
        value = node.get("value")
        if not isinstance(value, (int, float)) \
                or not math.isfinite(float(value)):
            diffs.append(f"node '{name}' carries a non-finite value")
            return

        inputs = node.get("inputs", [])
        formula = node.get("formula_id")
        if inputs and formula:
            evaluator = EVALUATORS.get(formula)
            if evaluator is None:
                diffs.append(f"node '{name}' uses unknown formula "
                             f"'{formula}'")
                return
            child_values = [c.get("value") for c in inputs]
            if any(not isinstance(v, (int, float)) for v in child_values):
                diffs.append(f"node '{name}' has a non-numeric operand")
                return
            recomputed = evaluator([float(v) for v in child_values])
            if not _close(recomputed, float(value)):
                diffs.append(
                    f"intermediate '{name}' declares {value} but "
                    f"recomputes to {recomputed} from its declared leaves")
        elif name == "constants.pi":
            if not _close(float(value), math.pi):
                diffs.append("constants.pi is not pi")
        else:
            lookup = name
            if lookup.startswith("F-STABILITY-VERDICT"):
                lookup = "formulas." + lookup
            resolved = _resolve(content, lookup)
            if resolved is None:
                diffs.append(f"node '{name}' has no live source in "
                             f"'{rel}' — an authored value")
            elif isinstance(resolved, (int, float)) \
                    and not _close(float(resolved), float(value)):
                diffs.append(f"leaf '{name}' value {value} differs from "
                             f"its source {resolved}")

    threshold = None
    for trail in explanation.get("verdict_trails", []):
        sid = trail["scenario_id"]
        for node in list(_walk(trail["margin"])) + [trail["verdict_rule"]]:
            check_node(node)
        # the margin is double-bound: recomputed above AND resolvable
        stability, _ = artifact(
            "ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json")
        anchor = next(s for s in stability["scenarios"]
                      if s["scenario_id"] == sid)
        if not _close(anchor["stability_margin"]["value"],
                      trail["margin"]["value"]):
            diffs.append(f"margin for {sid} differs from the stability "
                         f"artifact")
        threshold = trail["verdict_rule"]["value"]
        margin = trail["margin"]["value"]
        expected = ("BOUNDED_SCENARIO_SATISFIED" if margin >= threshold
                    else "BOUNDED_SCENARIO_NOT_SATISFIED" if margin < 0
                    else "UNDERDETERMINED")
        if trail["verdict"] != expected:
            diffs.append(f"verdict for {sid} does not re-derive")
        if "no-sliding" not in trail.get("conditional_on", ""):
            diffs.append(f"{sid} explanation omits the no-sliding "
                         f"conditionality")
        # graph completeness: the decomposition steps must all be present
        formulas_present = {n.get("formula_id")
                            for n in _walk(trail["margin"])}
        for required in ("F-VOL-CYL", "F-MASS", "F-TIP-MARGIN.term",
                         "F-TIP-MARGIN.term_person",
                         "F-TIP-MARGIN.restoring",
                         "F-TIP-MARGIN.overturning", "F-TIP-MARGIN"):
            if required not in formulas_present:
                diffs.append(f"{sid} derivation omits the {required} step")

    # open human acts must equal the LIVE ledger's open request set
    ledger_path = root / LEDGER_REL
    open_ids: set[str] = set()
    if ledger_path.exists():
        events = json.loads(ledger_path.read_text(encoding="utf-8"))
        ids = {e["record"]["record_id"] for e in events}
        for event in events:
            record = event["record"]
            if record["kind"] == "PROPOSAL" \
                    and record["content"].get("state") == "PROPOSED":
                rid = record["record_id"]
                if f"{rid}--accepted" not in ids \
                        and f"{rid}--rejected" not in ids:
                    open_ids.add(rid)
    recorded_open = {h.get("subject") for h in explanation.get("holds", [])
                     if h.get("type") == "OPEN_HUMAN_ACT"}
    for rid in open_ids - recorded_open:
        diffs.append(f"HOLD report omits the open act '{rid}' present in "
                     f"the live ledger")
    for rid in recorded_open - open_ids:
        diffs.append(f"HOLD report claims an open act '{rid}' the live "
                     f"ledger does not hold open")

    kinds = {(h.get("type"), str(h.get("missing_value_name",
                                       h.get("subject", ""))))
             for h in explanation.get("holds", [])}
    if not any(t == "INFORMATION_REQUEST"
               and "friction_coefficient_mu" in s for t, s in kinds):
        diffs.append("HOLD report omits the mu INFORMATION_REQUEST")
    if not any(t == "HOLD" and "column_mass_scale" in s for t, s in kinds):
        diffs.append("HOLD report omits the column-mass HOLD")

    pending_text = " ".join(
        explanation.get("responsibility", {}).get("OWNER_PENDING", [])
    ).lower()
    for required in ("mu", "observation", "purpose"):
        if required not in pending_text:
            diffs.append(f"responsibility record omits the pending owner "
                         f"item containing '{required}'")
    for rid in open_ids:
        if rid not in pending_text:
            diffs.append(f"responsibility record omits the open judgment "
                         f"on '{rid}'")
    return diffs
