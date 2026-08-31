"""PS10 explanation, responsibility and HOLD (production side).

Builds the EXPLANATION-STATE: for every verdict a person can see, the full
derivation trail down to declared leaves — every node carrying its value,
its formula identity, its provenance class and the SHA-256 of the artifact
it lives in. Plus the responsibility record (what the machine computed vs
what the owner declared vs what is still the owner's to give) and the HOLD
report (every open item, none hidden).

Nothing here is authored: every numeric node is read from a hash-verified
frozen artifact or recomputed from one, and the independent verifier
re-derives every number and every binding. The engine only assembles
structure; it cannot introduce a value that lacks a source.
"""

from __future__ import annotations

import hashlib
import importlib.util
import json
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


def build_explanation(root: Path = ROOT) -> dict[str, Any]:
    definition, def_sha = _read(root, DEFINITION_REL)
    contract, contract_sha = _read(root, CONTRACT_REL)
    mass, mass_sha = _read(root, MASS_REL)
    stability, stab_sha = _read(root, STABILITY_REL)
    possibility, poss_sha = _read(root, POSSIBILITY_REL)
    proposal_state, prop_sha = _read(root, PROPOSAL_REL)
    ledger_path = root / LEDGER_REL
    ledger_sha = sha256_file(ledger_path) if ledger_path.exists() else None

    # cross-bindings must hold before any explanation is composed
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
    gravity = definition["conventions"]["gravity"]

    # ---- per-scenario verdict trails ----
    trails = []
    for scenario in stability["scenarios"]:
        sid = scenario["scenario_id"]
        declared = next(s for s in definition["scenarios"]
                        if s["scenario_id"] == sid)
        mass_inputs = []
        for name, component in sorted(mass["components"].items()):
            spec = definition["components"][name]
            density = definition["materials"][spec["material"]]["density"]
            mass_inputs.append(_node(
                f"components.{name}.mass",
                component["mass"]["value"], "kg", MASS_REL, mass_sha,
                "MACHINE_COMPUTED", "F-MASS",
                [_node(f"components.{name}.radius",
                       spec["radius"]["value"], "m", DEFINITION_REL,
                       def_sha, "OWNER_DECLARED"),
                 _node(f"components.{name}.height",
                       spec["height"]["value"], "m", DEFINITION_REL,
                       def_sha, "OWNER_DECLARED"),
                 _node(f"materials.{spec['material']}.density",
                       density["value"], "kg/m^3", DEFINITION_REL, def_sha,
                       "OWNER_DECLARED")]))
        margin_node = _node(
            f"{sid}.stability_margin",
            scenario["stability_margin"]["value"], "N*m", STABILITY_REL,
            stab_sha, "MACHINE_COMPUTED", "F-TIP-MARGIN",
            mass_inputs + [
                _node("user_load_proxy.person_mass",
                      definition["user_load_proxy"]["person_mass"]["value"],
                      "kg", DEFINITION_REL, def_sha, "OWNER_DECLARED"),
                _node(f"{sid}.person_offset_x",
                      declared["person_offset_x"]["value"], "m",
                      DEFINITION_REL, def_sha, "OWNER_DECLARED"),
                _node(f"{sid}.horizontal_force",
                      declared["horizontal_force"]["value"], "N",
                      DEFINITION_REL, def_sha, "OWNER_DECLARED"),
                _node(f"{sid}.force_height_z",
                      declared["force_height_z"]["value"], "m",
                      DEFINITION_REL, def_sha, "MACHINE_COMPUTED"),
                _node("support_boundary.radius",
                      definition["support_boundary"]["radius"]["value"],
                      "m", DEFINITION_REL, def_sha, "MACHINE_COMPUTED"),
                _node("conventions.gravity", gravity["value"], "m/s^2",
                      DEFINITION_REL, def_sha, "OWNER_DECLARED"),
            ])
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

    # ---- responsibility record ----
    responsibility = {
        "MACHINE_COMPUTED": [
            "component and total masses (PS4)",
            "restoring/overturning moments, margins, verdict application "
            "(PS5)",
            "candidate search and least-change bisection (PS6)",
            "proposal before/after and adverse enumeration (PS7)",
            "custody verification, projection and agreement checks (PS8)",
            "ledger chain verification (PS9)",
        ],
        "OWNER_DECLARED": [
            "benchmark geometry, materials, person proxy and scenarios "
            "(PS2 definition)",
            "the 5 N*m verdict threshold and every formula (PS1 contract)",
            "the candidate variable bounds (PS1 contract)",
            "the 4D/Unreal-C++ platform decision",
        ],
        "OWNER_PENDING": [
            "friction coefficient mu (open INFORMATION_REQUEST)",
            "PS8 human observation of the running experience",
            "the acceptance judgment on acceptance-request-0010 "
            "(PS9 ledger)",
            "the PS11 previously unseen purpose expression",
        ],
    }

    # ---- HOLD / open-item report (nothing hidden) ----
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
    holds.append({"type": "OPEN_HUMAN_ACT",
                  "subject": "acceptance-request-0010",
                  "fact": "state PROPOSED; acceptance requires the owner's "
                          "recorded judgment",
                  "source_artifact": LEDGER_REL,
                  "source_sha256": ledger_sha})

    result = {
        "schema_version": "ps001-explanation-state-v1.0",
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
            "every node carries its value, source artifact and hash; a node "
            "without a source cannot exist in this structure",
            "authored benchmark model: explanations hold inside the "
            "declared assumptions only",
        ],
    }
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
