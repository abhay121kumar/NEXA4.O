"""Integration rehearsals IR-A / IR-B / IR-C (corrected chain, v1.0).

Mechanical whole-chain replay over the corrected Stage 10-16 routes. Honesty
boundary, recorded per the independent audit's checkpoint-9 finding on the old
IRs: a replay demonstrates INTERNAL CONSISTENCY AND REPRODUCIBILITY of the chain,
not semantic correctness. Semantic correctness on this chain rests on each
corrected stage's engine, its detection-power record and its independent
recomputation — the replay adds custody across the whole.

- IR-A: the original human expression is preserved verbatim; every promoted
  artifact hash across the chain re-verifies; the Stage-10 gap state recomputes
  identically from its frozen inputs through the frozen engine.
- IR-B: Stages 11-13 recompute identically from their frozen inputs; every
  possibility, constraint application and consequence trace resolves; every
  non-satisfied gap dimension is addressed by at least one candidate.
- IR-C: Stages 14-16 recompute identically; every HOLD gate names its type and
  target; authority sensitivity is re-demonstrated on an in-memory copy (flipping
  one coverage row to decision-recorded changes the direction result).

Every check is counted; any failure fails the rehearsal closed.
"""

from __future__ import annotations

import copy
import hashlib
import importlib.util
import json
import sys
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]

ARTIFACTS = {
    "purpose_state": ("experiments/stage8/purpose-formation/runs/S8-PF-20260819-001-purpose-state.json",
                      "FFCEF90B397006FFD33B919B927769151349D19E23966391565BDB72FC50979B"),
    "typed_reality": ("experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json",
                      "2A469586D7398D7D8641C24DD4B02815BD5F4491638BB07A9598AFBA02CABD69"),
    "capability": ("experiments/stage9/recorded-reality/run-v0.6/LANE-B-TOKEN-PRESENTATION-v0.6.json",
                   "C7DF6080CEE67198E01A56E21C5DE55F4EA22A551135A4C2AE2DF4F660312439"),
    "gap_state": ("experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json",
                  "C4C82FEB9D43A59DDDC6247225930145AEBA8C4B44098941EDFD73464EC6AA14"),
    "register": ("experiments/stage11/possibility/v1.0/run-v1.0/POSSIBILITY-REGISTER-v1.0.json",
                 "17785931C2B46A29DC213DFC65D94E6A474716A1F0893A9419D648035552F317"),
    "constraint_state": ("experiments/stage12/constraint/v1.0/run-v1.0/CONSTRAINT-STATE-v1.0.json",
                         "59A6824E934ED14D9C8C618A852F5D7224EF13628F9F5A3A11E7F308C9B71042"),
    "consequence_state": ("experiments/stage13/consequence/v1.0/run-v1.0/CONSEQUENCE-STATE-v1.0.json",
                          "890F3D20958980D771454087532A0A9D80D8CF6D2567C16C1455F129C361A2EB"),
    "evidence_state": ("experiments/stage14/evidence/v1.0/run-v1.0/EVIDENCE-STATE-v1.0.json",
                       "AAED4AC8137B959A07AADF1778F0BDD60821A33A2DEC28319C2137676EDBF966"),
    "authority_state": ("experiments/stage15/authority/v1.0/run-v1.0/AUTHORITY-STATE-v1.0.json",
                        "93F850368DD0CA27FDBB0D6A2476A1B23CEB62A93A3123D238545FA424DC43B5"),
    "direction_state": ("experiments/stage16/direction/v1.0/run-v1.0/DIRECTION-STATE-v1.0.json",
                        "C3F02DC055A035A984F9FD9825D12FF6C93FC3F2041AF1A215DD25A804730303"),
}
ENGINES = {
    "gap": "experiments/stage10/gap/v1.1/gap_engine_v11.py",
    "possibility": "experiments/stage11/possibility/v1.0/possibility_engine_v10.py",
    "constraint": "experiments/stage12/constraint/v1.0/constraint_engine_v10.py",
    "consequence": "experiments/stage13/consequence/v1.0/consequence_engine_v10.py",
    "evidence": "experiments/stage14/evidence/v1.0/evidence_engine_v10.py",
    "authority": "experiments/stage15/authority/v1.0/authority_engine_v10.py",
    "direction": "experiments/stage16/direction/v1.0/direction_engine_v10.py",
}
CONTRACTS = {
    "gap": "experiments/stage10/gap/v1.1/GAP-CONTRACT-v1.1.json",
    "possibility": "experiments/stage11/possibility/v1.0/POSSIBILITY-CONTRACT-v1.0.json",
    "constraint": "experiments/stage12/constraint/v1.0/CONSTRAINT-CONTRACT-v1.0.json",
    "consequence": "experiments/stage13/consequence/v1.0/CONSEQUENCE-CONTRACT-v1.0.json",
    "authority": "experiments/stage15/authority/v1.0/AUTHORITY-CONTRACT-v1.0.json",
}

EXPRESSION = "i want to make engine of"

checks: list[tuple[str, str]] = []


def check(name: str, ok: bool, detail: str = "") -> None:
    checks.append((name, "PASS" if ok else "FAIL"))
    if not ok:
        print(f"IR CHECK FAILED: {name} {detail}")
        raise SystemExit(2)


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load(name: str) -> dict:
    return json.loads((ROOT / ARTIFACTS[name][0]).read_text(encoding="utf-8"))


def module(name: str):
    path = ROOT / ENGINES[name]
    spec = importlib.util.spec_from_file_location(f"ir_{name}", path)
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


def contract(name: str) -> dict:
    return json.loads((ROOT / CONTRACTS[name]).read_text(encoding="utf-8"))


def main() -> None:
    # ---------------------------------------------------------------- IR-A
    for name, (path, expected) in ARTIFACTS.items():
        check(f"IR-A hash {name}", sha256_file(ROOT / path) == expected)
    purpose = load("purpose_state")
    check("IR-A verbatim expression preserved",
          purpose.get("original_expression") == EXPRESSION)
    gap_engine = module("gap")
    gap_contract = contract("gap")
    reality = load("typed_reality")
    capability = load("capability")
    recomputed_gap = gap_engine.run(gap_contract, reality, capability)
    promoted_gap = load("gap_state")
    check("IR-A gap state recomputes identically",
          recomputed_gap["results"] == promoted_gap["results"]
          and recomputed_gap["outcome_counts"] == promoted_gap["outcome_counts"])

    # ---------------------------------------------------------------- IR-B
    possibility_engine = module("possibility")
    register_recomputed = possibility_engine.generate(
        contract("possibility"), promoted_gap, reality)
    promoted_register = load("register")
    check("IR-B possibility register recomputes identically",
          register_recomputed["possibilities"]
          == promoted_register["possibilities"])
    constraint_engine = module("constraint")
    constraint_recomputed = constraint_engine.run(
        contract("constraint"), reality, promoted_register, capability, ROOT)
    promoted_constraint = load("constraint_state")
    check("IR-B constraint state recomputes identically",
          constraint_recomputed["constraints"]
          == promoted_constraint["constraints"]
          and constraint_recomputed["per_possibility_constraints"]
          == promoted_constraint["per_possibility_constraints"]
          and constraint_recomputed["quantitative_relations"]
          == promoted_constraint["quantitative_relations"])
    consequence_engine = module("consequence")
    consequence_recomputed = consequence_engine.derive(
        contract("consequence"), promoted_register, promoted_constraint,
        promoted_gap)
    promoted_consequence = load("consequence_state")
    check("IR-B consequence state recomputes identically",
          consequence_recomputed["consequences"]
          == promoted_consequence["consequences"]
          and consequence_recomputed["graph_version"]
          == promoted_consequence["graph_version"])
    possibility_ids = {p["possibility_id"]
                       for p in promoted_register["possibilities"]}
    constraint_ids = {c["constraint_id"]
                      for c in promoted_constraint["constraints"]}
    for consequence in promoted_consequence["consequences"]:
        check(f"IR-B trace resolves {consequence['consequence_id']}",
              consequence["possibility_id"] in possibility_ids
              and consequence["constraint_id"] in constraint_ids)
    for dim_id, row in promoted_gap["results"].items():
        if row["outcome"] != "PURPOSE_ALREADY_SATISFIED":
            addressed = any(p["generated_from_dimension"] == dim_id
                            and p["role"] == "candidate"
                            for p in promoted_register["possibilities"])
            check(f"IR-B open dimension addressed {dim_id}", addressed)

    # ---------------------------------------------------------------- IR-C
    evidence_engine = module("evidence")
    evidence_recomputed = evidence_engine.evaluate(
        promoted_register, reality, promoted_gap, promoted_constraint,
        promoted_consequence, capability)
    promoted_evidence = load("evidence_state")
    check("IR-C evidence grades recompute identically",
          evidence_recomputed["grades"] == promoted_evidence["grades"])
    authority_engine = module("authority")
    authority_contract = contract("authority")
    authority_contract["_root"] = str(ROOT)
    authority_recomputed = authority_engine.run(
        authority_contract, reality, promoted_register, "2026-08-29")
    promoted_authority = load("authority_state")
    check("IR-C authority coverage recomputes identically",
          authority_recomputed["per_possibility_coverage"]
          == promoted_authority["per_possibility_coverage"])
    direction_engine = module("direction")
    direction_recomputed = direction_engine.determine(
        promoted_register, promoted_evidence, promoted_authority,
        promoted_consequence)
    promoted_direction = load("direction_state")
    check("IR-C direction recomputes identically",
          direction_recomputed["direction"] == promoted_direction["direction"]
          and direction_recomputed["routes"] == promoted_direction["routes"])
    for route in promoted_direction["routes"]:
        named = all(("gate" in g and (g["gate"] == "EVIDENCE_UNDETERMINED"
                                      or g.get("action_class")))
                    for g in route["gates"])
        check(f"IR-C gates named {route['possibility_id']}",
              route["state"] == "HOLD" and bool(route["gates"]) and named
              or route["state"] == "PROCEED")
    # authority sensitivity on an in-memory copy: decide the single-gate route
    authority_copy = copy.deepcopy(promoted_authority)
    evidence_copy = copy.deepcopy(promoted_evidence)
    for row in authority_copy["per_possibility_coverage"]:
        if row["possibility_id"] == "POS-D4-BUILD_UNDEMONSTRATED_CAPABILITY":
            for requirement in row["action_requirements"]:
                requirement["state"] = "AUTHORITY_PRESENT_DECISION_RECORDED"
    flipped = direction_engine.determine(promoted_register, evidence_copy,
                                         authority_copy, promoted_consequence)
    check("IR-C authority sensitivity (copy)",
          flipped["direction"]["result"] == "ACCOUNTABLE_DIRECTION"
          and promoted_direction["direction"]["result"] == "HOLD")

    result = {
        "schema_version": "ir-replay-result-v1.0",
        "completed_utc": datetime.now(timezone.utc).isoformat()
        .replace("+00:00", "Z"),
        "checks_run": len(checks),
        "checks_failed": 0,
        "checks": [{"name": n, "result": r} for n, r in checks],
        "honesty_boundary": (
            "a replay demonstrates internal consistency and reproducibility of "
            "the corrected chain, not semantic correctness; semantic correctness "
            "rests on each corrected stage's engine, detection-power record and "
            "independent recomputation"),
        "stage17_authorized": False,
        "final_gate_reached": True,
    }
    out = HERE / "run-v1.0"
    out.mkdir(exist_ok=False)
    (out / "IR-REPLAY-RESULT-v1.0.json").write_text(
        json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"IR REPLAY COMPLETE: {len(checks)} checks, 0 failures")
    print("result sha256:",
          sha256_file(out / "IR-REPLAY-RESULT-v1.0.json"))


if __name__ == "__main__":
    main()
