"""PS1 proof-contract validator (universal contract file).

Validates the frozen PS-001 proof contract structurally and against the
anti-repeat discipline: no authored conclusion may hide anywhere in the contract
(forbidden result-bearing keys), every formula carries custody fields, the
adversarial registry covers every required attack family, and boundary numbers
are well-formed. Fail-closed: any defect is a refusal, never a warning.
"""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

REQUIRED_SECTIONS = [
    "human_purpose_class", "article_boundary", "conventions",
    "typed_value_statuses", "typed_value_rule", "output_vocabulary",
    "hold_reason_rule", "formulas", "independent_verification",
    "derivation_rules", "adversarial_registry", "experience_requirements_4d",
    "prohibited_claims", "closure_statement_template", "hard_stop",
    "checkpoint_discipline",
]
REQUIRED_FORMULAS = ["F-VOL-CYL", "F-MASS", "F-TOTAL-MASS", "F-COM",
                     "F-TIP-MARGIN", "F-SLIDE-CHECK", "F-STABILITY-VERDICT"]
REQUIRED_ATTACK_FAMILIES = {"A-PS2": 7, "A-PS4": 7, "A-PS5": 6, "A-PS6": 5,
                            "A-PS7": 5, "A-PS9": 5}
OUTPUT_VOCAB = ["BOUNDED_SCENARIO_SATISFIED", "BOUNDED_SCENARIO_NOT_SATISFIED",
                "PROPOSAL", "INFORMATION_REQUEST", "UNDERDETERMINED", "HOLD"]
# keys that would smuggle an authored conclusion into the contract
FORBIDDEN_KEY_TOKENS = {"expected_result", "expected_margin", "expected_verdict",
                        "answer", "precomputed", "correct_output",
                        "result_value", "expected_answer"}


class ContractError(ValueError):
    pass


def _scan_forbidden_keys(obj: Any, path: str = "") -> None:
    if isinstance(obj, dict):
        for key, value in obj.items():
            if key.lower() in FORBIDDEN_KEY_TOKENS:
                raise ContractError(
                    f"authored-conclusion key '{key}' at {path} — the contract "
                    f"may not contain answers")
            _scan_forbidden_keys(value, f"{path}/{key}")
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _scan_forbidden_keys(item, f"{path}[{i}]")


def validate(contract: dict[str, Any]) -> dict[str, Any]:
    for section in REQUIRED_SECTIONS:
        if section not in contract:
            raise ContractError(f"missing required section: {section}")
    _scan_forbidden_keys(contract)

    if contract["output_vocabulary"] != OUTPUT_VOCAB:
        raise ContractError("output vocabulary altered")

    if contract["human_purpose_class"].get("literal_live_expression",
                                           "").split(":")[0] \
            != "WITHHELD_UNTIL_PS11":
        raise ContractError("the literal live expression must stay withheld")

    formulas = contract["formulas"]
    for fid in REQUIRED_FORMULAS:
        if fid not in formulas:
            raise ContractError(f"missing formula: {fid}")
        formula = formulas[fid]
        if "statement" not in formula:
            raise ContractError(f"formula without statement: {fid}")
        if fid not in ("F-TOTAL-MASS", "F-COM", "F-STABILITY-VERDICT") \
                and "assumptions" not in formula:
            raise ContractError(f"formula without assumptions: {fid}")

    threshold = formulas["F-STABILITY-VERDICT"].get("margin_threshold", {})
    if not isinstance(threshold, dict):
        raise ContractError("margin_threshold must be a typed record, not a "
                            "bare number")
    if not (isinstance(threshold.get("value"), (int, float))
            and threshold.get("unit") == "N*m"
            and threshold.get("status") == "DECLARED_BENCHMARK_ASSUMPTION"):
        raise ContractError("margin_threshold must be a typed declared "
                            "benchmark assumption in N*m")

    conversions = contract["conventions"]["unit_conversions"]
    for unit, spec in conversions.items():
        if not isinstance(spec.get("factor"), (int, float)) \
                or spec["factor"] <= 0:
            raise ContractError(f"non-exact unit conversion: {unit}")

    tolerance = contract["independent_verification"]["numeric_tolerance"]
    if not (0 < tolerance["relative"] < 1e-3 and 0 < tolerance["absolute"] < 1e-6):
        raise ContractError("verification tolerance out of bounds")

    space = contract["derivation_rules"]["candidate_variable_space"]
    if not space:
        raise ContractError("empty candidate variable space")
    for variable, bounds in space.items():
        if not bounds["min"] < bounds["max"]:
            raise ContractError(f"invalid bounds for {variable}")

    seen: dict[str, int] = {}
    ids = set()
    for row in contract["adversarial_registry"]:
        attack_id = row["id"]
        if attack_id in ids:
            raise ContractError(f"duplicate attack id: {attack_id}")
        ids.add(attack_id)
        family = attack_id.rsplit("-", 1)[0]
        seen[family] = seen.get(family, 0) + 1
    for family, minimum in REQUIRED_ATTACK_FAMILIES.items():
        if seen.get(family, 0) < minimum:
            raise ContractError(
                f"adversarial family {family} has {seen.get(family, 0)} "
                f"attacks; requires {minimum}")

    if not contract["prohibited_claims"]:
        raise ContractError("prohibited-claims list is empty")

    experience = contract["experience_requirements_4d"]
    text = json.dumps(experience)
    if "4D" not in text or "3D" in text.replace("never described as 3D", ""):
        raise ContractError("experience section must be 4D per owner direction")
    if experience["performance_budget"]["interactive_frame_rate_min_fps"] < 30:
        raise ContractError("frame-rate budget below declared minimum")

    return {"sections": len(REQUIRED_SECTIONS),
            "formulas": len(REQUIRED_FORMULAS),
            "attacks": len(ids),
            "status": "VALID"}


def main() -> None:
    here = Path(__file__).resolve().parent
    contract = json.loads(
        (here / "PS001-PROOF-CONTRACT-v1.0.json").read_text(encoding="utf-8"))
    result = validate(contract)
    print(json.dumps(result))


if __name__ == "__main__":
    main()
