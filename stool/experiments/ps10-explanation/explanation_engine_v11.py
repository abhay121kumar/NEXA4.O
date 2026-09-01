"""PS10 explanation, responsibility and HOLD — v1.1 (supersedes v1.0).

Seventh-review corrections:

1. THE COMPLETE DERIVATION GRAPH. Every step of the frozen physics is a
   typed node with operands bound by identity and unit:
     radius + height + pi        -> volume        [F-VOL-CYL]
     density x volume            -> mass          [F-MASS]
     mass,g,R,axis,lean          -> moment term   [F-TIP-MARGIN.term]
     person m,g,R,offset         -> person term   [F-TIP-MARGIN.term_person]
     sum of terms                -> restoring     [F-TIP-MARGIN.restoring]
     force x height              -> overturning   [F-TIP-MARGIN.overturning]
     restoring - overturning     -> margin        [F-TIP-MARGIN]
     margin vs threshold         -> verdict       [F-STABILITY-VERDICT]
   Suffixed ids are labelled decompositions of the frozen F-TIP-MARGIN
   statement, never new formulas. pi is an explicit constant node.
   Leaf nodes resolve in their source artifacts; derived nodes are
   RECOMPUTED by the independent verifier from the declared leaves, and
   every intermediate is compared — not only the final margin.

2. LIVE LEDGER: open human acts and the pending-responsibility list are
   generated from the current PS9 ledger (open = a PROPOSED request with no
   --accepted / --rejected successor), never hard-coded.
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

DEFINITION_REL = "ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"
CONTRACT_REL = "ps1-contract/PS001-PROOF-CONTRACT-v1.1.json"
MASS_REL = "ps4-math/run-v1.3/MASS-PROPERTIES-v1.3.json"
STABILITY_REL = "ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json"
POSSIBILITY_REL = "ps6-possibility/run-v1.3/POSSIBILITY-STATE-v1.3.json"
PROPOSAL_REL = "ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json"
LEDGER_REL = "ps9-interaction/run-v1.0/INTERACTION-LEDGER-v1.0.json"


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
    """Open = a PROPOSED request record with no --accepted/--rejected
    successor in the hash-chained ledger."""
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


def build_explanation(root: Path = ROOT) -> dict[str, Any]:
    definition, def_sha = _read(root, DEFINITION_REL)
    contract, contract_sha = _read(root, CONTRACT_REL)
    mass, mass_sha = _read(root, MASS_REL)
    stability, stab_sha = _read(root, STABILITY_REL)
    possibility, poss_sha = _read(root, POSSIBILITY_REL)
    proposal_state, prop_sha = _read(root, PROPOSAL_REL)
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

    threshold = contract["formulas"]["F-STABILITY-VERDICT"][
        "margin_threshold"]
    gravity_value = definition["conventions"]["gravity"]["value"]
    support_value = definition["support_boundary"]["radius"]["value"]

    def leaf(name: str, value: Any, unit: str, rel: str, sha: str,
             cls: str = "OWNER_DECLARED") -> dict[str, Any]:
        return _node(name, value, unit, rel, sha, cls)

    pi_node = _node("constants.pi", math.pi, "dimensionless",
                    CONTRACT_REL, contract_sha, "MACHINE_COMPUTED",
                    "F-VOL-CYL.constant")

    trails = []
    for scenario in stability["scenarios"]:
        sid = scenario["scenario_id"]
        declared = next(s for s in definition["scenarios"]
                        if s["scenario_id"] == sid)
        dir_x = declared["lean_direction"]["value"][0]
        dir_y = declared["lean_direction"]["value"][1]

        term_nodes = []
        for name, component in sorted(definition["components"].items()):
            density = definition["materials"][component["material"]][
                "density"]
            volume_node = _node(
                f"components.{name}.volume",
                mass["components"][name]["volume"]["value"], "m^3",
                MASS_REL, mass_sha, "MACHINE_COMPUTED", "F-VOL-CYL",
                [pi_node,
                 leaf(f"components.{name}.radius",
                      component["radius"]["value"], "m", DEFINITION_REL,
                      def_sha),
                 leaf(f"components.{name}.height",
                      component["height"]["value"], "m", DEFINITION_REL,
                      def_sha)])
            mass_node = _node(
                f"components.{name}.mass",
                mass["components"][name]["mass"]["value"], "kg",
                MASS_REL, mass_sha, "MACHINE_COMPUTED", "F-MASS",
                [leaf(f"materials.{component['material']}.density",
                      density["value"], "kg/m^3", DEFINITION_REL, def_sha),
                 volume_node])
            projection = (component["axis_xy"]["value"][0] * dir_x
                          + component["axis_xy"]["value"][1] * dir_y)
            term_value = (mass["components"][name]["mass"]["value"]
                          * gravity_value * (support_value - projection))
            term_nodes.append(_node(
                f"{sid}.term.{name}", term_value, "N*m",
                STABILITY_REL, stab_sha, "MACHINE_COMPUTED",
                "F-TIP-MARGIN.term",
                [mass_node,
                 leaf("conventions.gravity", gravity_value, "m/s^2",
                      DEFINITION_REL, def_sha),
                 leaf("support_boundary.radius", support_value, "m",
                      DEFINITION_REL, def_sha, "MACHINE_COMPUTED"),
                 leaf(f"components.{name}.axis_xy[0]",
                      component["axis_xy"]["value"][0], "m",
                      DEFINITION_REL, def_sha),
                 leaf(f"components.{name}.axis_xy[1]",
                      component["axis_xy"]["value"][1], "m",
                      DEFINITION_REL, def_sha),
                 leaf(f"{sid}.lean_direction[0]", dir_x, "unit-vector",
                      DEFINITION_REL, def_sha),
                 leaf(f"{sid}.lean_direction[1]", dir_y, "unit-vector",
                      DEFINITION_REL, def_sha)]))
        person_mass = definition["user_load_proxy"]["person_mass"]["value"]
        person_offset = declared["person_offset_x"]["value"]
        person_term = (person_mass * gravity_value
                       * (support_value - person_offset))
        term_nodes.append(_node(
            f"{sid}.term.person_proxy", person_term, "N*m",
            STABILITY_REL, stab_sha, "MACHINE_COMPUTED",
            "F-TIP-MARGIN.term_person",
            [leaf("user_load_proxy.person_mass", person_mass, "kg",
                  DEFINITION_REL, def_sha),
             leaf("conventions.gravity", gravity_value, "m/s^2",
                  DEFINITION_REL, def_sha),
             leaf("support_boundary.radius", support_value, "m",
                  DEFINITION_REL, def_sha, "MACHINE_COMPUTED"),
             leaf(f"{sid}.person_offset_x", person_offset, "m",
                  DEFINITION_REL, def_sha)]))

        restoring_node = _node(
            f"{sid}.restoring_moment",
            scenario["restoring_moment"]["value"], "N*m", STABILITY_REL,
            stab_sha, "MACHINE_COMPUTED", "F-TIP-MARGIN.restoring",
            term_nodes)
        overturning_node = _node(
            f"{sid}.overturning_moment",
            scenario["overturning_moment"]["value"], "N*m", STABILITY_REL,
            stab_sha, "MACHINE_COMPUTED", "F-TIP-MARGIN.overturning",
            [leaf(f"{sid}.horizontal_force",
                  declared["horizontal_force"]["value"], "N",
                  DEFINITION_REL, def_sha),
             leaf(f"{sid}.force_height_z",
                  declared["force_height_z"]["value"], "m",
                  DEFINITION_REL, def_sha, "MACHINE_COMPUTED")])
        margin_node = _node(
            f"{sid}.stability_margin",
            scenario["stability_margin"]["value"], "N*m", STABILITY_REL,
            stab_sha, "MACHINE_COMPUTED", "F-TIP-MARGIN",
            [restoring_node, overturning_node])

        trails.append({
            "scenario_id": sid,
            "verdict": scenario["verdict"],
            "verdict_rule": _node(
                "F-STABILITY-VERDICT.margin_threshold",
                threshold["value"], "N*m", CONTRACT_REL, contract_sha,
                "OWNER_DECLARED"),
            "margin": margin_node,
            "conditional_on": "the declared no-sliding assumption "
                              "(friction is MISSING)",
        })

    # ---- live open acts + responsibility ----
    open_ids = open_requests_from_ledger(root)
    pending = [
        "friction coefficient mu (open INFORMATION_REQUEST)",
        "PS8 human observation of the running experience",
        "the PS11 previously unseen purpose expression",
    ]
    for rid in open_ids:
        pending.append(f"the acceptance/rejection judgment on {rid} "
                       f"(PS9 ledger)")
    responsibility = {
        "MACHINE_COMPUTED": [
            "volumes, masses and totals (PS4)",
            "moment terms, restoring/overturning moments, margins, verdict "
            "application (PS5)",
            "candidate search and least-change bisection (PS6)",
            "proposal before/after and adverse enumeration (PS7)",
            "custody verification, projection, agreement checks and the "
            "rendered-image check (PS8)",
            "ledger chain verification and session ingest (PS9)",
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
        "schema_version": "ps001-explanation-state-v1.1",
        "definition_sha256": def_sha,
        "contract_sha256": contract_sha,
        "stability_sha256": stab_sha,
        "possibility_sha256": poss_sha,
        "proposal_state_sha256": prop_sha,
        "ledger_sha256": ledger_sha,
        "verdict_trails": trails,
        "responsibility": responsibility,
        "holds": holds,
        "boundaries": [
            "every node carries its value, unit, formula identity, source "
            "artifact and hash; derived nodes are recomputed from declared "
            "leaves by the independent verifier, every intermediate "
            "compared",
            "suffixed formula ids are labelled decompositions of the "
            "frozen F-TIP-MARGIN statement, never new formulas",
            "authored benchmark model: explanations hold inside the "
            "declared assumptions only",
        ],
    }
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
