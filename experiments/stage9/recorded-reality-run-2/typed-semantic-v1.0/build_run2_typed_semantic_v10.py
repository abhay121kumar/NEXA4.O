"""Sample-population builder for the Run-2 typed semantic checkpoint."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

import typed_semantic_engine_v10 as engine


HERE = Path(__file__).resolve().parent
SCHEMA = HERE / "TYPED-ASSERTION-SCHEMA-v1.0.json"
RULES = HERE / "TRANSFORMATION-RULES-v1.0.json"
SPEC = HERE / "RUN2-TYPED-EXTRACTION-SPEC-v1.0.json"
CUSTODY = Path("evidence/stage-9/recorded-reality-run-2/source-custody/RUN2-CUSTODY-MANIFEST-v1.0.json")
CORPUS_FREEZE = Path("evidence/stage-9/recorded-reality-run-2/RUN2-CORPUS-FREEZE-MANIFEST-v1.0.json")
SCAN_SOURCE = Path("experiments/stage9/recorded-reality-run-2/run-v1.1/RUN2-SEMANTIC-CORRECTION-CANDIDATE-v1.1.json")

BANNED_UNIVERSAL_TERMS = (
    "F-35", "F135", "Pratt & Whitney", "fighter aircraft", "engine thrust",
    "R2A-", "R2-S0",
)


def verify_domain_erasure(paths: list[Path]) -> dict:
    hits: list[dict[str, str]] = []
    for path in paths:
        text = path.read_text(encoding="utf-8")
        for term in BANNED_UNIVERSAL_TERMS:
            if term.casefold() in text.casefold():
                hits.append({"path": path.name, "term": term})
    return {"status": "PASS" if not hits else "FAIL", "files_checked": len(paths), "hits": hits}


def inputs(root: Path) -> tuple[dict, dict, dict[str, list[dict]], bool]:
    schema = engine.load_object(SCHEMA)
    if schema.get("$defs", {}).get("assertion") is None:
        raise engine.TypedSemanticError("SCHEMA_ASSERTION_DEFINITION_MISSING")
    rules = engine.load_object(RULES)
    if {row.get("rule_id") for row in rules.get("rules", [])} != engine.ALLOWED_RULES:
        raise engine.TypedSemanticError("RULE_SET_MISMATCH")
    erasure = verify_domain_erasure([SCHEMA, RULES, HERE / "typed_semantic_engine_v10.py"])
    if erasure["status"] != "PASS":
        raise engine.TypedSemanticError("UNIVERSAL_LAYER_DOMAIN_ERASURE_RED:" + engine.canonical(erasure["hits"]))
    spec = engine.load_object(SPEC)
    sample_text = SPEC.read_text(encoding="utf-8")
    if not all(term in sample_text for term in ("F-35", "F135", "Pratt & Whitney")):
        raise engine.TypedSemanticError("SAMPLE_LAYER_MISSING_DECLARED_DOMAIN_CONTENT")
    custody = engine.load_object(root / CUSTODY)
    source_map = {row["source_id"]: row for row in custody.get("sources", [])}
    if len(source_map) != len(custody.get("sources", [])) or not source_map:
        raise engine.TypedSemanticError("CUSTODY_SOURCE_SET_INVALID")
    freeze = engine.load_object(root / CORPUS_FREEZE)
    frozen_by_path = {row["path"]: row for row in freeze.get("files", [])}
    corpus_closed = True
    for source in source_map.values():
        frozen = frozen_by_path.get(source["path"])
        if frozen is None or frozen.get("bytes") != source.get("bytes") or frozen.get("sha256") != source.get("sha256"):
            corpus_closed = False
    scan_source = engine.load_object(root / SCAN_SOURCE)
    scan_definitions = {
        row["assertion_id"]: row.get("corpus_scans", [])
        for row in scan_source.get("assertions", [])
    }
    return spec, source_map, scan_definitions, corpus_closed


def build(root: Path) -> dict:
    spec, source_map, scan_definitions, corpus_closed = inputs(root)
    package = engine.evaluate(root, spec, source_map, scan_definitions, corpus_closed)
    engine.validate_package_shape(package)
    return package


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    output = args.output.resolve()
    output.relative_to(root)
    package = build(root)
    if package["evaluation"]["status"] != "PASS":
        print(json.dumps(package, indent=2, sort_keys=True, ensure_ascii=False))
        return 2
    payload = (json.dumps(package, indent=2, sort_keys=True, ensure_ascii=False) + "\n").encode("utf-8")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(payload)
    print(json.dumps({
        "status": "PASS",
        "assertions": len(package["assertions"]),
        "residuals": len(package["residuals"]),
        "source_spans_checked": package["evaluation"]["source_spans_checked"],
        "capture_groups_checked": package["evaluation"]["capture_groups_checked"],
        "sha256": hashlib.sha256(payload).hexdigest().upper(),
    }, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
