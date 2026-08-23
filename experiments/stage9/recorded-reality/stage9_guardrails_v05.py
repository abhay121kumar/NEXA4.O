from __future__ import annotations

import argparse
import importlib.util
import json
from pathlib import Path
from typing import Any


EXPECTED_RECIPE = {
    "algorithm": "SHA-256",
    "file_order": "files array order",
    "line_encoding": "UTF-8",
    "line_format": "path + NUL + decimal byte length + NUL + uppercase SHA-256 + LF",
    "aggregate": "SHA-256 of concatenated line bytes",
}
EXPECTED_HOLD_POLICY = {
    "P5-A": [],
    "P5-B": ["traceable_answer_or_hold"],
    "P5-C": [],
    "P5-D": [],
    "P5-E": [],
}
EXPECTED_UNIVERSAL = [
    "experiments/stage9/recorded-reality/pre-live-v0.4/stage9_preflight.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/P5-GRADE-RULES-v0.4.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/domain_erasure_v04.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/verify_freeze.py",
    "experiments/stage9/recorded-reality/lane_a_grounding_v04.py",
    "experiments/stage9/recorded-reality/lane_b_inventory_v04.py",
    "experiments/stage9/recorded-reality/lane_b_grade_v04.py",
    "experiments/stage9/recorded-reality/verify_stage9_result_v04.py",
    "experiments/stage9/recorded-reality/start_run_v04.py",
    "experiments/stage9/recorded-reality/build_freeze_manifest_v04.py",
]
EXPECTED_SAMPLE = [
    "experiments/stage9/recorded-reality/build_lane_a_assertions_v04.py",
    "experiments/stage9/recorded-reality/stage9_result_v04.py",
]


class GuardrailError(ValueError):
    pass


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise GuardrailError(f"expected JSON object: {path}")
    return value


def load_module(path: Path, name: str):
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise GuardrailError(f"cannot load module: {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def check_hold_policy(rules: dict[str, Any]) -> dict[str, Any]:
    claims = rules.get("claims", {})
    observed = {claim: claims.get(claim, {}).get("tokens_accepting_bounded_hold") for claim in EXPECTED_HOLD_POLICY}
    if observed != EXPECTED_HOLD_POLICY:
        raise GuardrailError(f"bounded-HOLD policy differs from fixed eligibility: {observed}")
    return {"status": "PASS", "fixed_policy": observed}


def check_domain_population(policy: dict[str, Any]) -> dict[str, Any]:
    universal = policy.get("universal_contract_files")
    sample = policy.get("declared_sample_population_files")
    if universal != EXPECTED_UNIVERSAL or sample != EXPECTED_SAMPLE:
        raise GuardrailError("domain-erasure population is incomplete, reordered or changed")
    return {"status": "PASS", "universal_files": len(universal), "sample_files": len(sample)}


def check_recipe(manifest: dict[str, Any]) -> dict[str, Any]:
    if manifest.get("aggregate_recipe") != EXPECTED_RECIPE:
        raise GuardrailError("run aggregate recipe is missing or not exact")
    return {"status": "PASS", "recipe": EXPECTED_RECIPE}


def check_promotion_scope(text: str) -> dict[str, Any]:
    required = (
        "Stage 10 must continue to use the approved Stage-8 human purpose",
        "GAP_UNDETERMINED(MATCHING_RECORDED_REALITY_FOR_PURPOSE_SUBJECT_MISSING)",
        "must not replace\nthat purpose with the Point-5 capability objective",
    )
    if any(value not in text for value in required):
        raise GuardrailError("promotion scope does not preserve the approved human purpose and underdetermined result")
    if "can determine a gap only against the **Point-5 product purpose**" in text:
        raise GuardrailError("promotion scope substitutes a product-capability objective for human purpose")
    return {"status": "PASS", "approved_purpose_preserved": True, "missing_reality_outcome": "GAP_UNDETERMINED"}


def declared_quote_term_boundary(lane_a: dict[str, Any]) -> dict[str, Any]:
    declarations = 0
    terms = 0
    for assertion in lane_a.get("assertions", []):
        values = assertion.get("predicate_terms_covered")
        if isinstance(values, list) and values:
            declarations += 1
            terms += len(values)
    if declarations != 10 or terms != 29:
        raise GuardrailError("Lane-A declared quote-term counts differ from the retained v0.4 package")
    return {
        "status": "PASS",
        "assertions_with_declared_quote_terms": declarations,
        "declared_quote_terms_present": terms,
        "mechanically_proves_complete_predicate_semantics": False,
        "complete_predicate_semantics": "PENDING_INDEPENDENT_HUMAN_REVIEW",
    }


def evaluate(root: Path, rules: dict[str, Any], policy: dict[str, Any], run_manifest: dict[str, Any], lane_a: dict[str, Any], promotion_text: str) -> dict[str, Any]:
    population = check_domain_population(policy)
    domain_module = load_module(root / "experiments/stage9/recorded-reality/pre-live-v0.4/domain_erasure_v04.py", "domain_erasure_v05_bound")
    erasure = domain_module.check(root, policy)
    if erasure.get("status") != "PASS":
        raise GuardrailError(f"domain-erasure content check failed: {erasure.get('failures')}")
    return {
        "status": "PASS",
        "hold_policy": check_hold_policy(rules),
        "domain_population": population,
        "domain_content": erasure,
        "run_recipe": check_recipe(run_manifest),
        "lane_a_term_boundary": declared_quote_term_boundary(lane_a),
        "promotion_scope": check_promotion_scope(promotion_text),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    stage = root / "experiments/stage9/recorded-reality"
    try:
        result = evaluate(
            root,
            load_json(stage / "pre-live-v0.4/P5-GRADE-RULES-v0.4.json"),
            load_json(stage / "pre-live-v0.4/DOMAIN-ERASURE-POLICY-v0.4.json"),
            load_json(stage / "run-v0.4/STAGE-9-RUN-MANIFEST-v0.4.json"),
            load_json(stage / "run-v0.4/LANE-A-ASSERTIONS-v0.4.json"),
            (root / "docs/research/purpose-to-reality/STAGE-9-PROMOTION-SCOPE-v0.1.md").read_text(encoding="utf-8"),
        )
    except (GuardrailError, OSError, UnicodeError, json.JSONDecodeError) as exc:
        print(json.dumps({"status": "FAIL", "error": str(exc)}, sort_keys=True))
        return 2
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
