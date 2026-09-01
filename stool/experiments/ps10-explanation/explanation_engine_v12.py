"""PS10 explanation, responsibility and HOLD — v1.2 (supersedes v1.1).

Eighth-review corrections:

1. SEMANTICALLY TYPED GRAPH. Every node carries its unit, and every derived
   node's formula has an exact arity and an ordered input-unit signature
   (declared in FORMULA_SIGNATURES and independently re-declared in the
   verifier). A unit substitution anywhere is now a finding, not a silent
   pass; the frozen contract's own operand/output units are the authority
   for the contract formulas, and the suffixed ids are labelled
   decompositions of the frozen F-TIP-MARGIN statement.

2. FOUR TRAILS, NOT TWO. Baseline AND proposal trails for both scenarios.
   Proposal trails recompute from the PROPOSAL definition and its own mass
   artifact, and their margin node is anchored to the PS7 after-state
   (`before_after.margins.<scenario>.after_nm`), so the proposal result a
   person can see is explained, not merely hashed.
"""

from __future__ import annotations

import hashlib
import importlib.util
import json
import math
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent

CONTRACT_REL = "ps1-contract/PS001-PROOF-CONTRACT-v1.1.json"
DEFINITION_REL = "ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"
MASS_REL = "ps4-math/run-v1.3/MASS-PROPERTIES-v1.3.json"
STABILITY_REL = "ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json"
POSSIBILITY_REL = "ps6-possibility/run-v1.3/POSSIBILITY-STATE-v1.3.json"
PROPOSAL_REL = "ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json"
PROPOSAL_DEFINITION_REL = ("ps7-proposal/run-v1.3/"
                           "PS001-DEFINITION-1.4-proposal-1.json")
PROPOSAL_MASS_REL = "ps7-proposal/run-v1.3/proposal-1-mass.json"
# the authoritative REAL-session ledger (run-v1.0 is superseded as
# real-session evidence; see its LEDGER-SUPERSESSION-NOTE.md)
LEDGER_REL = ("ps9-interaction/run-v1.1/"
              "REAL-SESSION-LEDGER-v1.1.json")

# ordered input-unit signatures and output units. The two contract formulas
# match the frozen contract; the suffixed ids are labelled decompositions
# of the frozen F-TIP-MARGIN statement, never new physics.
FORMULA_SIGNATURES = {
    "F-VOL-CYL": {"inputs": ["dimensionless", "m", "m"],
                  "output": "m^3"},
    "F-MASS": {"inputs": ["kg/m^3", "m^3"], "output": "kg"},
    "F-TIP-MARGIN.term": {
        "inputs": ["kg", "m/s^2", "m", "m", "m", "unit-vector",
                   "unit-vector"],
        "output": "N*m"},
    "F-TIP-MARGIN.term_person": {
        "inputs": ["kg", "m/s^2", "m", "m"], "output": "N*m"},
    "F-TIP-MARGIN.restoring": {"inputs": "variadic:N*m", "output": "N*m"},
    "F-TIP-MARGIN.overturning": {"inputs": ["N", "m"], "output": "N*m"},
    "F-TIP-MARGIN": {"inputs": ["N*m", "N*m"], "output": "N*m"},
}


class ExplanationError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _read(root: Path, rel: str) -> tuple[dict[str, Any], str]:
    path = root / rel
    return (json.loads(path.read_text(encoding="utf-8")),
            sha256_file(path))


def _node(name: str, value: Any, unit: str, source_rel: str,
          source_sha: str, provenance_class: str,
          formula_id: str | None = None,
          inputs: list[dict[str, Any]] | None = None) -> dict[str, Any]:
    node = {"name": name, "value": value, "unit": unit,
            "source_artifact": source_rel, "source_sha256": source_sha,
            "responsibility": provenance_class}
    if formula_id:
        node["formula_id"] = formula_id
    if inputs:
        node["inputs"] = inputs
    return node


def open_requests_from_ledger(root: Path) -> list[str]:
    ledger_path = root / LEDGER_REL
    if not ledger_path.exists():
        return []
    events = json.loads(ledger_path.read_text(encoding="utf-8"))
    ids = {e["record"]["record_id"] for e in events}
    open_ids = []
    for event in events:
        record = event["record"]
        if record["kind"] == "PROPOSAL" \
                and record["content"].get("state") == "PROPOSED":
            rid = record["record_id"]
            if f"{rid}--accepted" not in ids \
                    and f"{rid}--rejected" not in ids:
                open_ids.append(rid)
    return open_ids


def _build_trail(*, scope: str, scenario_id: str, definition: dict,
                 definition_rel: str, definition_sha: str,
                 mass: dict, mass_rel: str, mass_sha: str,
                 margin_value: float, margin_name: str,
                 margin_rel: str, margin_sha: str,
                 verdict: str, threshold_node: dict,
                 pi_node: dict) -> dict[str, Any]:
    declared = next(s for s in definition["scenarios"]
                    if s["scenario_id"] == scenario_id)
    gravity_value = definition["conventions"]["gravity"]["value"]
    support_value = definition["support_boundary"]["radius"]["value"]
    dir_x = declared["lean_direction"]["value"][0]
    dir_y = declared["lean_direction"]["value"][1]
    prefix = f"{scope}.{scenario_id}"

    def leaf(name: str, value: Any, unit: str,
             cls: str = "OWNER_DECLARED") -> dict[str, Any]:
        return _node(name, value, unit, definition_rel, definition_sha, cls)

    term_nodes = []
    for name, component in sorted(definition["components"].items()):
        density = definition["materials"][component["material"]]["density"]
        volume_node = _node(
            f"{scope}.components.{name}.volume",
            mass["components"][name]["volume"]["value"], "m^3",
            mass_rel, mass_sha, "MACHINE_COMPUTED", "F-VOL-CYL",
            [pi_node,
             leaf(f"{scope}.components.{name}.radius",
                  component["radius"]["value"], "m"),
             leaf(f"{scope}.components.{name}.height",
                  component["height"]["value"], "m")])
        mass_node = _node(
            f"{scope}.components.{name}.mass",
            mass["components"][name]["mass"]["value"], "kg",
            mass_rel, mass_sha, "MACHINE_COMPUTED", "F-MASS",
            [leaf(f"{scope}.materials.{component['material']}.density",
                  density["value"], "kg/m^3"),
             volume_node])
        projection = (component["axis_xy"]["value"][0] * dir_x
                      + component["axis_xy"]["value"][1] * dir_y)
        term_value = (mass["components"][name]["mass"]["value"]
                      * gravity_value * (support_value - projection))
        term_nodes.append(_node(
            f"{prefix}.term.{name}", term_value, "N*m",
            margin_rel, margin_sha, "MACHINE_COMPUTED",
            "F-TIP-MARGIN.term",
            [mass_node,
             leaf(f"{scope}.conventions.gravity", gravity_value, "m/s^2"),
             leaf(f"{scope}.support_boundary.radius", support_value, "m",
                  "MACHINE_COMPUTED"),
             leaf(f"{scope}.components.{name}.axis_xy[0]",
                  component["axis_xy"]["value"][0], "m"),
             leaf(f"{scope}.components.{name}.axis_xy[1]",
                  component["axis_xy"]["value"][1], "m"),
             leaf(f"{prefix}.lean_direction[0]", dir_x, "unit-vector"),
             leaf(f"{prefix}.lean_direction[1]", dir_y, "unit-vector")]))

    person_mass = definition["user_load_proxy"]["person_mass"]["value"]
    person_offset = declared["person_offset_x"]["value"]
    person_term = (person_mass * gravity_value
                   * (support_value - person_offset))
    term_nodes.append(_node(
        f"{prefix}.term.person_proxy", person_term, "N*m",
        margin_rel, margin_sha, "MACHINE_COMPUTED",
        "F-TIP-MARGIN.term_person",
        [leaf(f"{scope}.user_load_proxy.person_mass", person_mass, "kg"),
         leaf(f"{scope}.conventions.gravity", gravity_value, "m/s^2"),
         leaf(f"{scope}.support_boundary.radius", support_value, "m",
              "MACHINE_COMPUTED"),
         leaf(f"{prefix}.person_offset_x", person_offset, "m")]))

    restoring_value = sum(node["value"] for node in term_nodes)
    restoring_node = _node(
        f"{prefix}.restoring_moment", restoring_value, "N*m",
        margin_rel, margin_sha, "MACHINE_COMPUTED",
        "F-TIP-MARGIN.restoring", term_nodes)
    overturning_value = (declared["horizontal_force"]["value"]
                         * declared["force_height_z"]["value"])
    overturning_node = _node(
        f"{prefix}.overturning_moment", overturning_value, "N*m",
        margin_rel, margin_sha, "MACHINE_COMPUTED",
        "F-TIP-MARGIN.overturning",
        [leaf(f"{prefix}.horizontal_force",
              declared["horizontal_force"]["value"], "N"),
         leaf(f"{prefix}.force_height_z",
              declared["force_height_z"]["value"], "m",
              "MACHINE_COMPUTED")])
    margin_node = _node(
        margin_name, margin_value, "N*m", margin_rel, margin_sha,
        "MACHINE_COMPUTED", "F-TIP-MARGIN",
        [restoring_node, overturning_node])

    return {
        "scope": scope,
        "scenario_id": scenario_id,
        "verdict": verdict,
        "verdict_rule": threshold_node,
        "margin": margin_node,
        "conditional_on": "the declared no-sliding assumption "
                          "(friction is MISSING)",
    }


def build_explanation(root: Path = ROOT) -> dict[str, Any]:
    definition, def_sha = _read(root, DEFINITION_REL)
    contract, contract_sha = _read(root, CONTRACT_REL)
    mass, mass_sha = _read(root, MASS_REL)
    stability, stab_sha = _read(root, STABILITY_REL)
    possibility, poss_sha = _read(root, POSSIBILITY_REL)
    proposal_state, prop_sha = _read(root, PROPOSAL_REL)
    prop_definition, prop_def_sha = _read(root, PROPOSAL_DEFINITION_REL)
    prop_mass, prop_mass_sha = _read(root, PROPOSAL_MASS_REL)
    ledger_path = root / LEDGER_REL
    ledger_sha = sha256_file(ledger_path) if ledger_path.exists() else None

    if stability.get("definition_sha256") != def_sha \
            or mass.get("definition_sha256") != def_sha \
            or possibility.get("definition_sha256") != def_sha \
            or proposal_state.get("baseline_definition_sha256") != def_sha \
            or possibility.get("stability_sha256") != stab_sha \
            or proposal_state.get("possibility_sha256") != poss_sha:
        raise ExplanationError("provenance chain broken — no explanation "
                               "may be composed over unbound artifacts")
    proposal = proposal_state["proposals"][0]
    if proposal["proposal_definition_sha256"] != prop_def_sha:
        raise ExplanationError("proposal definition bytes differ from the "
                               "hash recorded in the proposal state")
    if prop_mass.get("definition_sha256") != prop_def_sha:
        raise ExplanationError("proposal mass properties do not bind the "
                               "proposal definition bytes")

    threshold = contract["formulas"]["F-STABILITY-VERDICT"][
        "margin_threshold"]
    threshold_node = _node(
        "F-STABILITY-VERDICT.margin_threshold", threshold["value"], "N*m",
        CONTRACT_REL, contract_sha, "OWNER_DECLARED")
    pi_node = _node("constants.pi", math.pi, "dimensionless",
                    CONTRACT_REL, contract_sha, "MACHINE_COMPUTED",
                    "F-VOL-CYL.constant")

    trails = []
    # ---- baseline trails ----
    for scenario in stability["scenarios"]:
        sid = scenario["scenario_id"]
        trails.append(_build_trail(
            scope="BASELINE", scenario_id=sid, definition=definition,
            definition_rel=DEFINITION_REL, definition_sha=def_sha,
            mass=mass, mass_rel=MASS_REL, mass_sha=mass_sha,
            margin_value=scenario["stability_margin"]["value"],
            margin_name=f"BASELINE.{sid}.stability_margin",
            margin_rel=STABILITY_REL, margin_sha=stab_sha,
            verdict=scenario["verdict"], threshold_node=threshold_node,
            pi_node=pi_node))
    # ---- proposal trails, anchored to the PS7 after-state ----
    for sid, row in sorted(proposal["before_after"]["margins"].items()):
        trails.append(_build_trail(
            scope=proposal["proposal_id"], scenario_id=sid,
            definition=prop_definition,
            definition_rel=PROPOSAL_DEFINITION_REL,
            definition_sha=prop_def_sha,
            mass=prop_mass, mass_rel=PROPOSAL_MASS_REL,
            mass_sha=prop_mass_sha,
            margin_value=row["after_nm"],
            margin_name=(f"proposals.{proposal['proposal_id']}"
                         f".before_after.margins.{sid}.after_nm"),
            margin_rel=PROPOSAL_REL, margin_sha=prop_sha,
            verdict=row["verdict_after"], threshold_node=threshold_node,
            pi_node=pi_node))

    open_ids = open_requests_from_ledger(root)
    pending = [
        "friction coefficient mu (open INFORMATION_REQUEST)",
        "PS8 human observation of the corrected running experience",
        "the PS11 previously unseen purpose expression",
    ]
    for rid in open_ids:
        pending.append(f"the acceptance/rejection judgment on {rid} "
                       f"(PS9 ledger)")
    responsibility = {
        "MACHINE_COMPUTED": [
            "volumes, masses and totals (PS4, and the proposal's own mass "
            "artifact)",
            "moment terms, restoring/overturning moments, margins, verdict "
            "application (PS5/PS7)",
            "candidate search and least-change bisection (PS6)",
            "proposal before/after and adverse enumeration (PS7)",
            "custody verification, projection, agreement checks, the "
            "frame-difference render check and the min-fps perf receipt "
            "(PS8)",
            "ledger chain verification and atomic session ingest (PS9)",
        ],
        "OWNER_DECLARED": [
            "benchmark geometry, materials, person proxy and scenarios "
            "(PS2 definition)",
            "the 5 N*m verdict threshold and every formula (PS1 contract)",
            "the candidate variable bounds (PS1 contract)",
            "the 4D/Unreal-C++ platform decision",
        ],
        "OWNER_PENDING": pending,
    }

    holds = []
    for request in stability.get("information_requests", []):
        holds.append({"type": "INFORMATION_REQUEST",
                      "missing_value_name": request["missing_value_name"],
                      "affects": request.get("affects_scenarios", []),
                      "source_artifact": STABILITY_REL,
                      "source_sha256": stab_sha})
    for direction in possibility.get("abstract_directions", []):
        holds.append({"type": "HOLD",
                      "reason": direction["hold_reason"],
                      "subject": f"{direction['variable']} = "
                                 f"{direction['derived_value']}",
                      "source_artifact": POSSIBILITY_REL,
                      "source_sha256": poss_sha})
    for row in possibility.get("insufficient_within_bounds", []):
        holds.append({"type": "COMPUTED_INSUFFICIENCY",
                      "subject": row["variable"],
                      "fact": row["computed_fact"],
                      "source_artifact": POSSIBILITY_REL,
                      "source_sha256": poss_sha})
    for rid in open_ids:
        holds.append({"type": "OPEN_HUMAN_ACT",
                      "subject": rid,
                      "fact": "state PROPOSED; resolution requires the "
                              "owner's recorded judgment (ACCEPT or "
                              "REJECT)",
                      "source_artifact": LEDGER_REL,
                      "source_sha256": ledger_sha})

    result = {
        "schema_version": "ps001-explanation-state-v1.2",
        "formula_signatures": FORMULA_SIGNATURES,
        "definition_sha256": def_sha,
        "contract_sha256": contract_sha,
        "stability_sha256": stab_sha,
        "possibility_sha256": poss_sha,
        "proposal_state_sha256": prop_sha,
        "proposal_definition_sha256": prop_def_sha,
        "proposal_mass_sha256": prop_mass_sha,
        "ledger_sha256": ledger_sha,
        "verdict_trails": trails,
        "responsibility": responsibility,
        "holds": holds,
        "boundaries": [
            "every node carries value, unit, formula identity, source "
            "artifact and hash; derived nodes are recomputed from declared "
            "leaves and unit-checked against the formula signature by the "
            "independent verifier, every intermediate compared",
            "suffixed formula ids are labelled decompositions of the "
            "frozen F-TIP-MARGIN statement, never new formulas",
            "baseline AND proposal results are both explained; proposal "
            "trails are anchored to the PS7 after-state",
            "authored benchmark model: explanations hold inside the "
            "declared assumptions only",
        ],
    }
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
