"""PS10 independent verifier v1.2 — semantically typed and fail-closed.

Eighth-review corrections:
- UNITS: every derived node's unit must equal its formula's output unit,
  and its children's units must match the formula's ordered input-unit
  signature (re-declared here independently of the engine). A unit
  substitution anywhere is a finding (v1.1 accepted margin unit "kg").
- LEAF UNITS: a leaf's unit must equal the unit recorded beside its value
  in the source artifact.
- STRUCTURE: exact arity; the expected node-name set per trail is computed
  from the frozen definition, and missing, duplicate or extra nodes are
  findings.
- FAIL CLOSED: every structural problem is caught and reported as a named
  finding — a crash never counts (v1.1 raised IndexError on a deleted
  operand).
- FOUR TRAILS: baseline and proposal scopes for both scenarios, each margin
  resolving live in its own anchor artifact.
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
# the authoritative REAL-session ledger (run-v1.0 is superseded as
# real-session evidence; see its LEDGER-SUPERSESSION-NOTE.md)
LEDGER_REL = ("ps9-interaction/run-v1.1/"
              "REAL-SESSION-LEDGER-v1.1.json")
STABILITY_REL = "ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json"
PROPOSAL_REL = "ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json"
DEFINITION_REL = "ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"

# independently re-declared signatures: ordered input units and output unit
SIGNATURES = {
    "F-VOL-CYL": (["dimensionless", "m", "m"], "m^3",
                  lambda v: v[0] * v[1] * v[1] * v[2]),
    "F-MASS": (["kg/m^3", "m^3"], "kg", lambda v: v[0] * v[1]),
    "F-TIP-MARGIN.term": (
        ["kg", "m/s^2", "m", "m", "m", "unit-vector", "unit-vector"],
        "N*m",
        lambda v: v[0] * v[1] * (v[2] - (v[3] * v[5] + v[4] * v[6]))),
    "F-TIP-MARGIN.term_person": (["kg", "m/s^2", "m", "m"], "N*m",
                                 lambda v: v[0] * v[1] * (v[2] - v[3])),
    "F-TIP-MARGIN.restoring": ("variadic:N*m", "N*m", lambda v: sum(v)),
    "F-TIP-MARGIN.overturning": (["N", "m"], "N*m",
                                 lambda v: v[0] * v[1]),
    "F-TIP-MARGIN": (["N*m", "N*m"], "N*m", lambda v: v[0] - v[1]),
}
PI_UNIT = "dimensionless"
_INDEX_RE = re.compile(r"^(.*)\[(\d+)\]$")


def _sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _close(a: float, b: float) -> bool:
    return abs(a - b) <= max(ABS_TOL, REL_TOL * max(abs(a), abs(b)))


def _walk(node: dict[str, Any]):
    yield node
    for child in node.get("inputs", []) or []:
        if isinstance(child, dict):
            yield from _walk(child)


def _strip_scope(name: str) -> str:
    """Node names are scope-prefixed (BASELINE.… / PS001-PROPOSAL-1.…);
    resolution happens against the artifact, so the scope is dropped."""
    for prefix in ("BASELINE.", ):
        if name.startswith(prefix):
            return name[len(prefix):]
    if name.startswith("proposals."):
        return name
    parts = name.split(".", 1)
    if len(parts) == 2 and parts[0].startswith("PS001-PROPOSAL"):
        return parts[1]
    return name


def _resolve(artifact: Any, name: str):
    """Walks a dotted path, indexing lists of scenario/proposal records by
    their id and supporting [n] on vector values. Returns (value, unit)."""
    node: Any = artifact
    for raw in name.split("."):
        index = None
        part = raw
        match = _INDEX_RE.match(raw)
        if match:
            part, index = match.group(1), int(match.group(2))
        if isinstance(node, list):
            found = None
            for entry in node:
                if isinstance(entry, dict) and (
                        entry.get("scenario_id") == part
                        or entry.get("proposal_id") == part):
                    found = entry
                    break
            if found is None:
                return None, None
            node = found
        elif isinstance(node, dict):
            if part in node:
                node = node[part]
            elif "scenarios" in node and isinstance(node["scenarios"],
                                                    list):
                found = None
                for entry in node["scenarios"]:
                    if entry.get("scenario_id") == part:
                        found = entry
                        break
                if found is None:
                    return None, None
                node = found
            elif "formulas" in node and part in node.get("formulas", {}):
                node = node["formulas"][part]
            else:
                return None, None
        else:
            return None, None
        if index is not None:
            if isinstance(node, dict) and "value" in node:
                unit = node.get("unit")
                node = node["value"]
                if isinstance(node, list) and index < len(node):
                    return node[index], unit
                return None, None
            if isinstance(node, list) and index < len(node):
                node = node[index]
            else:
                return None, None
    if isinstance(node, dict) and "value" in node:
        return node["value"], node.get("unit")
    return node, None


def verify(explanation: dict[str, Any], root: Path) -> list[str]:
    diffs: list[str] = []
    cache: dict[str, tuple[Any, str]] = {}

    def artifact(rel: str):
        if rel not in cache:
            path = root / rel
            cache[rel] = (json.loads(path.read_text(encoding="utf-8")),
                          _sha(path))
        return cache[rel]

    def check_node(node: Any, trail_id: str) -> None:
        # every structural problem becomes a NAMED finding, never a crash
        if not isinstance(node, dict):
            diffs.append(f"{trail_id}: non-object node in the graph")
            return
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
        unit = node.get("unit")
        if not unit:
            diffs.append(f"node '{name}' carries no unit")
        value = node.get("value")
        if not isinstance(value, (int, float)) \
                or isinstance(value, bool) \
                or not math.isfinite(float(value)):
            diffs.append(f"node '{name}' carries a non-finite value")
            return

        inputs = node.get("inputs")
        formula = node.get("formula_id")
        if inputs:
            if not formula:
                diffs.append(f"node '{name}' has operands but no formula")
                return
            signature = SIGNATURES.get(formula)
            if signature is None:
                diffs.append(f"node '{name}' uses unknown formula "
                             f"'{formula}'")
                return
            input_units, output_unit, evaluator = signature
            if unit != output_unit:
                diffs.append(
                    f"unit substitution on '{name}': {formula} produces "
                    f"'{output_unit}', node declares '{unit}'")
            if not all(isinstance(child, dict) for child in inputs):
                diffs.append(f"node '{name}' has a non-object operand")
                return
            child_units = [child.get("unit") for child in inputs]
            if isinstance(input_units, str) \
                    and input_units.startswith("variadic:"):
                required = input_units.split(":", 1)[1]
                if len(inputs) < 2:
                    diffs.append(f"node '{name}': {formula} needs at least "
                                 f"two operands, got {len(inputs)}")
                    return
                for position, child_unit in enumerate(child_units):
                    if child_unit != required:
                        diffs.append(
                            f"unit substitution on '{name}' operand "
                            f"{position}: expected '{required}', got "
                            f"'{child_unit}'")
            else:
                if len(inputs) != len(input_units):
                    diffs.append(
                        f"arity violation on '{name}': {formula} takes "
                        f"{len(input_units)} operands, got {len(inputs)}")
                    return
                for position, (child_unit, expected) in enumerate(
                        zip(child_units, input_units)):
                    if child_unit != expected:
                        diffs.append(
                            f"unit substitution on '{name}' operand "
                            f"{position}: expected '{expected}', got "
                            f"'{child_unit}'")
            child_values = [child.get("value") for child in inputs]
            if any(not isinstance(v, (int, float)) or isinstance(v, bool)
                   or not math.isfinite(float(v)) for v in child_values):
                diffs.append(f"node '{name}' has a non-numeric operand")
                return
            try:
                recomputed = evaluator([float(v) for v in child_values])
            except (IndexError, TypeError, ZeroDivisionError) as exc:
                diffs.append(f"node '{name}' cannot be recomputed: "
                             f"{exc!r}")
                return
            if not _close(recomputed, float(value)):
                diffs.append(
                    f"intermediate '{name}' declares {value} but "
                    f"recomputes to {recomputed} from its declared leaves")
        elif name.endswith("constants.pi") or name == "constants.pi":
            if unit != PI_UNIT:
                diffs.append(f"unit substitution on '{name}': pi is "
                             f"'{PI_UNIT}'")
            if not _close(float(value), math.pi):
                diffs.append("constants.pi is not pi")
        else:
            lookup = _strip_scope(name)
            if lookup.startswith("F-STABILITY-VERDICT"):
                lookup = "formulas." + lookup
            resolved, source_unit = _resolve(content, lookup)
            if resolved is None:
                diffs.append(f"leaf '{name}' has no live source in "
                             f"'{rel}' — an authored value")
            else:
                if isinstance(resolved, (int, float)) \
                        and not _close(float(resolved), float(value)):
                    diffs.append(f"leaf '{name}' value {value} differs "
                                 f"from its source {resolved}")
                if source_unit and unit != source_unit:
                    diffs.append(
                        f"unit substitution on leaf '{name}': the source "
                        f"records '{source_unit}', node declares '{unit}'")

    trails = explanation.get("verdict_trails")
    if not isinstance(trails, list) or not trails:
        return diffs + ["explanation carries no verdict trails"]

    try:
        definition, _ = artifact(DEFINITION_REL)
        component_names = sorted(definition["components"])
        scenario_ids = sorted(s["scenario_id"]
                              for s in definition["scenarios"])
        proposal_state, _ = artifact(PROPOSAL_REL)
        proposal_ids = [p["proposal_id"]
                        for p in proposal_state["proposals"]]
    except (OSError, KeyError, json.JSONDecodeError) as exc:
        return diffs + [f"frozen evidence unreadable: {exc!r}"]

    # FOUR trails: every (scope, scenario) pair must be explained
    expected_scopes = ["BASELINE"] + proposal_ids
    expected_pairs = {(scope, sid) for scope in expected_scopes
                      for sid in scenario_ids}
    seen_pairs = set()

    for trail in trails:
        if not isinstance(trail, dict):
            diffs.append("non-object trail in the explanation")
            continue
        scope = trail.get("scope", "?")
        sid = trail.get("scenario_id", "?")
        trail_id = f"{scope}/{sid}"
        if (scope, sid) in seen_pairs:
            diffs.append(f"duplicate trail: {trail_id}")
        seen_pairs.add((scope, sid))
        margin = trail.get("margin")
        rule = trail.get("verdict_rule")
        if not isinstance(margin, dict) or not isinstance(rule, dict):
            diffs.append(f"{trail_id}: malformed trail (missing margin or "
                         f"verdict rule)")
            continue

        nodes = list(_walk(margin))
        for node in nodes + [rule]:
            check_node(node, trail_id)

        # structural completeness by NAME. A leaf legitimately appears in
        # several branches (gravity, pi, a shared density) — the graph is a
        # DAG rendered as a tree — so the rule is CONSISTENCY: one name may
        # never carry two different values, units or sources.
        names = [node.get("name") for node in nodes]
        by_name: dict[str, set] = {}
        for node in nodes:
            by_name.setdefault(node.get("name"), set()).add(
                (node.get("value"), node.get("unit"),
                 node.get("source_sha256")))
        for name, variants in sorted(by_name.items()):
            if len(variants) > 1:
                diffs.append(
                    f"{trail_id}: node '{name}' appears with "
                    f"{len(variants)} different value/unit/source "
                    f"combinations")
        required_names = {f"{scope}.{sid}.restoring_moment",
                          f"{scope}.{sid}.overturning_moment",
                          f"{scope}.{sid}.term.person_proxy",
                          "constants.pi"}
        for component in component_names:
            required_names.add(f"{scope}.{sid}.term.{component}")
            required_names.add(f"{scope}.components.{component}.mass")
            required_names.add(f"{scope}.components.{component}.volume")
        missing = required_names - set(names)
        if missing:
            diffs.append(f"{trail_id}: derivation omits {sorted(missing)}")

        # required formula steps
        formulas_present = {node.get("formula_id") for node in nodes}
        for required in ("F-VOL-CYL", "F-MASS", "F-TIP-MARGIN.term",
                         "F-TIP-MARGIN.term_person",
                         "F-TIP-MARGIN.restoring",
                         "F-TIP-MARGIN.overturning", "F-TIP-MARGIN"):
            if required not in formulas_present:
                diffs.append(f"{trail_id}: omits the {required} step")

        # the margin must ALSO resolve live in its anchor artifact
        try:
            content, _ = artifact(margin.get("source_artifact"))
            resolved, _unit = _resolve(content,
                                       _strip_scope(margin.get("name", "")))
            if resolved is None:
                diffs.append(f"{trail_id}: the margin has no live anchor "
                             f"in {margin.get('source_artifact')}")
            elif not _close(float(resolved), float(margin["value"])):
                diffs.append(f"{trail_id}: margin differs from its anchor "
                             f"artifact")
        except (OSError, TypeError, ValueError, json.JSONDecodeError):
            diffs.append(f"{trail_id}: the margin anchor is unreadable")

        threshold = rule.get("value")
        margin_value = margin.get("value")
        if isinstance(threshold, (int, float)) \
                and isinstance(margin_value, (int, float)):
            expected_verdict = (
                "BOUNDED_SCENARIO_SATISFIED" if margin_value >= threshold
                else "BOUNDED_SCENARIO_NOT_SATISFIED"
                if margin_value < 0 else "UNDERDETERMINED")
            if trail.get("verdict") != expected_verdict:
                diffs.append(f"{trail_id}: verdict does not re-derive")
        if "no-sliding" not in str(trail.get("conditional_on", "")):
            diffs.append(f"{trail_id}: omits the no-sliding conditionality")

    for pair in sorted(expected_pairs - seen_pairs):
        diffs.append(f"no trail explains {pair[0]}/{pair[1]} — the "
                     f"proposal result a person can see must be explained")

    # ---- live-ledger open acts ----
    ledger_path = root / LEDGER_REL
    open_ids: set[str] = set()
    if ledger_path.exists():
        try:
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
        except (OSError, json.JSONDecodeError, KeyError):
            diffs.append("live ledger unreadable")
    holds = explanation.get("holds", [])
    recorded_open = {h.get("subject") for h in holds
                     if h.get("type") == "OPEN_HUMAN_ACT"}
    for rid in open_ids - recorded_open:
        diffs.append(f"HOLD report omits the open act '{rid}' present in "
                     f"the live ledger")
    for rid in recorded_open - open_ids:
        diffs.append(f"HOLD report claims an open act '{rid}' the live "
                     f"ledger does not hold open")

    kinds = {(h.get("type"), str(h.get("missing_value_name",
                                       h.get("subject", ""))))
             for h in holds}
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
