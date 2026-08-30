"""Read-only semantic fault injections against the Stage 11-16 chain.

The test changes only in-memory copies. A red audit result means an authored
semantic claim can pass the saved engine and its independent verifier without a
source or typed rule establishing that meaning.
"""

from __future__ import annotations

import copy
import importlib.util
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]


def load_module(name: str, relative: str):
    path = ROOT / relative
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(module)
    return module


def load_json(relative: str) -> dict:
    return json.loads((ROOT / relative).read_text(encoding="utf-8"))


def main() -> int:
    reality = load_json(
        "experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/"
        "run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json")
    gap = load_json(
        "experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json")
    register = load_json(
        "experiments/stage11/possibility/v1.0/run-v1.0/"
        "POSSIBILITY-REGISTER-v1.0.json")

    results = []

    engine11 = load_module(
        "audit_engine11",
        "experiments/stage11/possibility/v1.0/possibility_engine_v10.py")
    verifier11 = load_module(
        "audit_verifier11",
        "experiments/stage11/possibility/v1.0/verify_possibility_v10.py")
    contract11 = copy.deepcopy(load_json(
        "experiments/stage11/possibility/v1.0/"
        "POSSIBILITY-CONTRACT-v1.0.json"))
    contract11["generation_rules"]["by_dimension_extra"]["D1"].append({
        "kind": "ARBITRARY_AUTHORED_ROUTE",
        "role": "candidate",
        "coverage": [],
        "statement_template":
            "Perform an unrelated arbitrary act with no evidentiary derivation.",
    })
    output11 = engine11.generate(contract11, gap, reality)
    differences11 = verifier11.verify_against(
        output11, contract11, gap, reality)
    results.append({
        "experiment": "S11_AUTHORED_TEMPLATE",
        "invalid_semantics_accepted": any(
            row["kind"] == "ARBITRARY_AUTHORED_ROUTE"
            for row in output11["possibilities"]),
        "independent_verifier_differences": len(differences11),
    })

    engine12 = load_module(
        "audit_engine12",
        "experiments/stage12/constraint/v1.0/constraint_engine_v10.py")
    contract12 = copy.deepcopy(load_json(
        "experiments/stage12/constraint/v1.0/"
        "CONSTRAINT-CONTRACT-v1.0.json"))
    capability = load_json(
        "experiments/stage9/recorded-reality/run-v0.6/"
        "LANE-B-TOKEN-PRESENTATION-v0.6.json")
    target = next(row for row in contract12["standing_constraints"]
                  if row["constraint_id"] == "CON-PURPOSE-REMAINS-OWNER")
    target["statement"] = (
        "The owner has permanently surrendered all purpose decisions to an "
        "unidentified stranger.")
    output12 = engine12.run(
        contract12, reality, register, capability, ROOT)
    target_out = next(row for row in output12["constraints"]
                      if row["constraint_id"] ==
                      "CON-PURPOSE-REMAINS-OWNER")
    results.append({
        "experiment": "S12_HASH_ONLY_SEMANTIC_PROVENANCE",
        "invalid_semantics_accepted": target_out["statement"].startswith(
            "The owner has permanently"),
        "provenance_verified_flag": target_out["provenance_verified"],
    })

    engine13 = load_module(
        "audit_engine13",
        "experiments/stage13/consequence/v1.0/consequence_engine_v10.py")
    verifier13 = load_module(
        "audit_verifier13",
        "experiments/stage13/consequence/v1.0/verify_consequence_v10.py")
    contract13 = copy.deepcopy(load_json(
        "experiments/stage13/consequence/v1.0/"
        "CONSEQUENCE-CONTRACT-v1.0.json"))
    constraints = load_json(
        "experiments/stage12/constraint/v1.0/run-v1.0/"
        "CONSTRAINT-STATE-v1.0.json")
    contract13["implication_templates"]["CON-EVIDENCE-BOUNDARY"][
        "statement_template"] = (
        "Arbitrary authored consequence for {possibility_id} under "
        "{constraint_id}: the moon will turn green.")
    output13 = engine13.derive(
        contract13, register, constraints, gap)
    differences13 = verifier13.verify_against(
        output13, contract13, register, constraints, gap)
    results.append({
        "experiment": "S13_AUTHORED_CONSEQUENCE_TEMPLATE",
        "invalid_semantics_accepted": any(
            "moon will turn green" in row["statement"]
            for row in output13["consequences"]),
        "independent_verifier_differences": len(differences13),
    })

    engine15 = load_module(
        "audit_engine15",
        "experiments/stage15/authority/v1.0/authority_engine_v10.py")
    contract15 = copy.deepcopy(load_json(
        "experiments/stage15/authority/v1.0/"
        "AUTHORITY-CONTRACT-v1.0.json"))
    contract15["_root"] = str(ROOT)
    owner = next(row for row in contract15["authority_records"]
                 if row["authority_id"] == "AUT-OWNER")
    owner["holder"] = "UNIDENTIFIED_STRANGER"
    owner["scope"].append("EXTERNAL_CONTACT")
    output15 = engine15.run(contract15, reality, register, "2026-08-29")
    accepted_owner = next(row for row in output15["authority_records"]
                          if row["authority_id"] == "AUT-OWNER")
    results.append({
        "experiment": "S15_HASH_ONLY_AUTHORITY_GRANT",
        "invalid_semantics_accepted": (
            accepted_owner["holder"] == "UNIDENTIFIED_STRANGER"
            and "EXTERNAL_CONTACT" in accepted_owner["scope"]),
        "record_count": output15["record_count"],
    })

    red = sum(1 for row in results if row["invalid_semantics_accepted"])
    report = {
        "schema_version": "automatic-sequence-semantic-audit-v1.0",
        "status": "FAIL" if red else "PASS",
        "experiments": len(results),
        "invalid_semantics_accepted": red,
        "results": results,
        "meaning": (
            "FAIL means the saved chain reproduces authored semantic content "
            "without proving that the content follows from its cited basis."),
    }
    print(json.dumps(report, indent=2))
    return 1 if red else 0


if __name__ == "__main__":
    raise SystemExit(main())
