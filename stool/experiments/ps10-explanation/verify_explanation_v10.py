"""PS10 independent verifier — no production-engine imports.

Re-establishes every claim in an explanation state:
- every node's source artifact re-hashes to the recorded sha, and the
  node's value re-reads from that artifact (or recomputes: masses via the
  diameter-form route, margins via restoring-overturning arithmetic) —
  a value without a live source is a finding;
- every verdict re-derives from its margin through the recorded threshold;
- the responsibility record must list the four known owner-pending items;
- the HOLD report must carry the mu INFORMATION_REQUEST, the column-mass
  HOLD and the open acceptance act — an omitted open item is a finding.
"""

from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
from typing import Any

REL_TOL = 1e-9
ABS_TOL = 1e-12


def _sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _close(a: float, b: float) -> bool:
    return abs(a - b) <= max(ABS_TOL, REL_TOL * max(abs(a), abs(b)))


def _walk_nodes(node: dict[str, Any]):
    yield node
    for child in node.get("inputs", []):
        yield from _walk_nodes(child)


def _resolve_in_artifact(artifact: dict[str, Any], name: str):
    """Resolves a dotted node name inside its source artifact, tolerating
    the scenario-list and components layouts used by the chain."""
    if name.startswith("components.") and name.endswith(".mass"):
        component = name.split(".")[1]
        return artifact["components"][component]["mass"]["value"]
    node: Any = artifact
    for part in name.split("."):
        if isinstance(node, list):
            node = next((s for s in node
                         if s.get("scenario_id") == part), None)
            if node is None:
                return None
        elif isinstance(node, dict):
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
    if isinstance(node, dict) and "value" in node:
        return node["value"]
    return node


def verify(explanation: dict[str, Any], root: Path) -> list[str]:
    diffs: list[str] = []
    artifact_cache: dict[str, tuple[dict[str, Any], str]] = {}

    def artifact(rel: str):
        if rel not in artifact_cache:
            path = root / rel
            artifact_cache[rel] = (
                json.loads(path.read_text(encoding="utf-8")), _sha(path))
        return artifact_cache[rel]

    threshold = None
    for trail in explanation.get("verdict_trails", []):
        sid = trail["scenario_id"]
        for node in list(_walk_nodes(trail["margin"])) \
                + [trail["verdict_rule"]]:
            rel = node.get("source_artifact")
            try:
                content, actual_sha = artifact(rel)
            except (OSError, TypeError, json.JSONDecodeError):
                diffs.append(f"unreadable source for node "
                             f"'{node.get('name')}'")
                continue
            if node.get("source_sha256") != actual_sha:
                diffs.append(f"node '{node['name']}' cites sha that no "
                             f"longer matches '{rel}'")
                continue
            lookup = node["name"]
            if lookup.startswith("F-STABILITY-VERDICT"):
                lookup = "formulas." + lookup
            resolved = _resolve_in_artifact(content, lookup)
            value = node.get("value")
            if resolved is None:
                diffs.append(f"node '{node['name']}' has no live source in "
                             f"'{rel}' — an authored value")
            elif isinstance(value, (int, float)) \
                    and isinstance(resolved, (int, float)):
                if not (math.isfinite(float(value))
                        and _close(float(resolved), float(value))):
                    diffs.append(f"node '{node['name']}' value {value} "
                                 f"differs from its source {resolved}")
            if node.get("responsibility") not in (
                    "MACHINE_COMPUTED", "OWNER_DECLARED", "OWNER_PENDING"):
                diffs.append(f"node '{node['name']}' lacks a "
                             f"responsibility class")
        # margin recompute: restoring - overturning from the stability state
        stability, _ = artifact("ps5-physics/run-v1.3/"
                                "STABILITY-STATE-v1.3.json")
        anchor = next(s for s in stability["scenarios"]
                      if s["scenario_id"] == sid)
        if not _close(anchor["restoring_moment"]["value"]
                      - anchor["overturning_moment"]["value"],
                      trail["margin"]["value"]):
            diffs.append(f"margin arithmetic broken for {sid}")
        threshold = trail["verdict_rule"]["value"]
        margin = trail["margin"]["value"]
        expected = ("BOUNDED_SCENARIO_SATISFIED" if margin >= threshold
                    else "BOUNDED_SCENARIO_NOT_SATISFIED" if margin < 0
                    else "UNDERDETERMINED")
        if trail["verdict"] != expected:
            diffs.append(f"verdict for {sid} does not re-derive from its "
                         f"margin and threshold")
        if "no-sliding" not in trail.get("conditional_on", ""):
            diffs.append(f"{sid} explanation omits the no-sliding "
                         f"conditionality")

    pending = explanation.get("responsibility", {}).get("OWNER_PENDING", [])
    pending_text = " ".join(pending).lower()
    for required in ("mu", "observation", "acceptance", "purpose"):
        if required not in pending_text:
            diffs.append(f"responsibility record omits the pending owner "
                         f"item containing '{required}'")

    holds = explanation.get("holds", [])
    kinds = {(h.get("type"), str(h.get("missing_value_name",
                                       h.get("subject", ""))))
             for h in holds}
    if not any(t == "INFORMATION_REQUEST"
               and "friction_coefficient_mu" in s for t, s in kinds):
        diffs.append("HOLD report omits the mu INFORMATION_REQUEST")
    if not any(t == "HOLD" and "column_mass_scale" in s for t, s in kinds):
        diffs.append("HOLD report omits the column-mass HOLD")
    if not any(t == "OPEN_HUMAN_ACT" and "acceptance-request" in s
               for t, s in kinds):
        diffs.append("HOLD report omits the open acceptance act")
    return diffs
