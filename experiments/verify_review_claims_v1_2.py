"""Computed repairs for REP1, REP4 and REP5 against immutable v1 artifacts.

The earlier verifier typed the outcome for REP4 and REP5.  This verifier derives
all three outcomes from source inspection and execution.  It deliberately does
not claim design adequacy.
"""

from __future__ import annotations

import ast
import json
from pathlib import Path
import sys


HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))

import supp_impl_v1 as producer
import supp_oracle_v1 as oracle


NASA_SHA = "56E5DD99146A728757747AB1D24713EB506A28CD9160A8E4D819993F0B4D748C"
UNITS = {
    "mdot_e": "kg/s", "V_e": "m/s", "mdot_0": "kg/s", "V_0": "m/s",
    "p_e": "Pa", "p_0": "Pa", "A_e": "m^2",
}


def imports(path: Path) -> set[str]:
    tree = ast.parse(path.read_text(encoding="utf-8"))
    found = set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Import):
            found.update(alias.name for alias in node.names)
        elif isinstance(node, ast.ImportFrom) and node.module:
            found.add(node.module)
    return found


def literal_witness(path: Path) -> dict:
    tree = ast.parse(path.read_text(encoding="utf-8"))
    for node in ast.walk(tree):
        if not isinstance(node, ast.Assign):
            continue
        for target in node.targets:
            if not isinstance(target, ast.Name) or target.id != "FROZEN_WITNESSES":
                continue
            if not isinstance(node.value, ast.Dict):
                continue
            for key, value in zip(node.value.keys, node.value.values):
                if isinstance(key, ast.Constant) and key.value == "full":
                    return {
                        "node_type": type(value).__name__,
                        "is_literal": isinstance(value, ast.Constant),
                        "value": value.value if isinstance(value, ast.Constant) else None,
                    }
    return {"node_type": None, "is_literal": False, "value": None}


def exact_markers(path: Path, markers: tuple[str, ...]) -> dict:
    source = path.read_text(encoding="utf-8")
    return {marker: marker in source for marker in markers}


def main() -> int:
    e5_markers = exact_markers(HERE / "e5_change_identity_run2.py", (
        'without_coupling = [e for e in edges if e.kind != "sensible-heat"]',
        "negative_affected, _, _ = traverse(R1.subject, without_coupling)",
        "negative_detected = not expected <= negative_affected",
        "and expected <= affected and completeness == \"complete\" and negative_detected",
    ))
    time_markers = exact_markers(HERE / "exp_bitemporal_scale.py", (
        "def project_wrong(recs, by_valid, valid_at, known_at):",
        "# ignores known_at entirely",
        "ndiff = sum(1 for a, b in zip(good, bad) if a != b)",
        'R["SCALE-negctl"] = ndiff > 0',
    ))
    rep1_ok = all(e5_markers.values()) and all(time_markers.values())

    values = dict(oracle.FROZEN_INPUTS)
    inputs = {symbol: (values[symbol], UNITS[symbol]) for symbol in oracle.INPUT_ORDER}
    full_spec = producer.FormulaSpecification(
        "FULL", "v1", "nasa", NASA_SHA,
        ("exit-momentum", "inlet-momentum", "pressure-area"),
        ("one-dimensional", "steady-state"),
    )
    producer_result = producer.execute_capability(full_spec, inputs)
    oracle_result = oracle.model_thrust(values)
    producer_imports = imports(HERE / "supp_impl_v1.py")
    oracle_imports = imports(HERE / "supp_oracle_v1.py")
    witness = literal_witness(HERE / "supp_oracle_v1.py")
    rep4_ok = (
        producer_result["result_N"] == 34712.0
        and oracle_result == 34712.0
        and producer.execute_capability.__code__.co_code != oracle.model_thrust.__code__.co_code
        and "supp_oracle_v1" not in producer_imports
        and "supp_impl_v1" not in oracle_imports
        and witness == {"node_type": "Constant", "is_literal": True, "value": 34712.0}
    )

    no_pressure_spec = producer.FormulaSpecification(
        "NO-PRESSURE", "v1", "nasa", NASA_SHA,
        ("exit-momentum", "inlet-momentum"), ("one-dimensional",),
    )
    no_pressure = producer.execute_capability(no_pressure_spec, inputs)
    rep5_ok = (
        producer_result["result_dimension"] == no_pressure["result_dimension"]
        and no_pressure["missing_required_terms"] == ["pressure-area"]
    )

    results = [
        {
            "id": "REP1",
            "verification_outcome": "CONFIRMED" if rep1_ok else "REFUTED",
            "computed": rep1_ok,
            "evidence": {"e5_markers": e5_markers, "bitemporal_markers": time_markers},
        },
        {
            "id": "REP4",
            "verification_outcome": "CONFIRMED" if rep4_ok else "REFUTED",
            "computed": rep4_ok,
            "evidence": {
                "producer_N": producer_result["result_N"], "oracle_N": oracle_result,
                "code_objects_differ": producer.execute_capability.__code__.co_code != oracle.model_thrust.__code__.co_code,
                "producer_imports_oracle": "supp_oracle_v1" in producer_imports,
                "oracle_imports_producer": "supp_impl_v1" in oracle_imports,
                "third_item": witness,
            },
        },
        {
            "id": "REP5",
            "verification_outcome": "CONFIRMED" if rep5_ok else "REFUTED",
            "computed": rep5_ok,
            "evidence": {
                "full_dimension": producer_result["result_dimension"],
                "pressure_omitted_dimension": no_pressure["result_dimension"],
                "missing_required_terms": no_pressure["missing_required_terms"],
            },
        },
    ]
    passed = sum(item["computed"] for item in results)
    print(json.dumps({
        "verification": "computed-review-repairs-against-immutable-v1",
        "results": results,
        "totals": {"rows": len(results), "passed": passed, "failed": len(results) - passed},
        "boundary": "These rows repair verification evidence. They establish no design, human, safety, certification or physical-truth conclusion.",
    }, indent=2, sort_keys=True))
    return 0 if passed == len(results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
