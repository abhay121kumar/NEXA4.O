from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path


PACKAGE_ROOT = Path(__file__).resolve().parent
POLICY_NAME = "DOMAIN-ERASURE-POLICY-v0.1.json"
MANIFEST_NAME = "PACKAGE-MANIFEST-v0.1.json"

REQUIRED_FILES = {
    "APPEND-ONLY-EVENT-CONTRACT-v0.1.md",
    "README.md",
    "PURPOSE-STATE-SCHEMA-v0.1.json",
    "EVENT-SCHEMA-v0.1.json",
    "INTERPRETATION-PROMPT-CONTRACT-v0.1.md",
    "HUMAN-JUDGMENT-CONTRACT-v0.1.md",
    POLICY_NAME,
    "SESSION-TEMPLATE-v0.1.json",
    "validate_pre_live_package.py",
    "test_validate_pre_live_package.py",
}


class PackageError(ValueError):
    pass


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> object:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise PackageError(f"invalid JSON {path.name}: {exc}") from exc


def _word_present(text: str, term: str) -> bool:
    return re.search(rf"(?<![A-Za-z0-9_]){re.escape(term)}(?![A-Za-z0-9_])", text, re.I) is not None


def validate(root: Path, require_manifest: bool = False) -> dict[str, object]:
    root = root.resolve()
    if not root.is_dir():
        raise PackageError("package root is not a directory")

    present = {path.name for path in root.iterdir() if path.is_file()}
    missing = sorted(REQUIRED_FILES - present)
    if missing:
        raise PackageError(f"missing required files: {missing}")

    policy = load_json(root / POLICY_NAME)
    if not isinstance(policy, dict):
        raise PackageError("domain-erasure policy must be an object")

    semantic_files = policy.get("semantic_files")
    forbidden_terms = policy.get("forbidden_case_insensitive_terms")
    forbidden_keys = policy.get("forbidden_template_keys")
    if not all(isinstance(value, list) for value in (semantic_files, forbidden_terms, forbidden_keys)):
        raise PackageError("domain-erasure policy lists are malformed")

    for name in semantic_files:
        if not isinstance(name, str) or name not in REQUIRED_FILES:
            raise PackageError(f"invalid semantic file declaration: {name!r}")
        text = (root / name).read_text(encoding="utf-8")
        hits = [term for term in forbidden_terms if isinstance(term, str) and _word_present(text, term)]
        if hits:
            raise PackageError(f"domain-erasure failure in {name}: {hits}")

    template = load_json(root / "SESSION-TEMPLATE-v0.1.json")
    if not isinstance(template, dict):
        raise PackageError("session template must be an object")
    if template.get("events") != [] or template.get("purpose_state") is not None or template.get("closure") is not None:
        raise PackageError("session template contains pre-live content")
    runtime = template.get("runtime")
    if not isinstance(runtime, dict) or any(value is not None for value in runtime.values()):
        raise PackageError("session runtime identities/times must be blank")
    serialized_template = json.dumps(template, sort_keys=True).lower()
    key_hits = [key for key in forbidden_keys if isinstance(key, str) and key.lower() in serialized_template]
    if key_hits:
        raise PackageError(f"forbidden pre-live template keys: {key_hits}")

    purpose_schema = load_json(root / "PURPOSE-STATE-SCHEMA-v0.1.json")
    event_schema = load_json(root / "EVENT-SCHEMA-v0.1.json")
    required_purpose = set(purpose_schema.get("required", [])) if isinstance(purpose_schema, dict) else set()
    if {"original_expression", "human_judgment", "purpose_state", "stage_boundary"} - required_purpose:
        raise PackageError("purpose schema omits mandatory boundaries")
    event_types = (
        event_schema.get("properties", {}).get("event_type", {}).get("enum", [])
        if isinstance(event_schema, dict)
        else []
    )
    if "HUMAN_JUDGMENT_RECORDED" not in event_types or "REFINEMENT_RECORDED" not in event_types:
        raise PackageError("event schema omits judgment/refinement separation")

    manifest_checked = False
    if require_manifest:
        unexpected = sorted(present - REQUIRED_FILES - {MANIFEST_NAME})
        if unexpected:
            raise PackageError(f"unexpected files in frozen package: {unexpected}")
        manifest_path = root / MANIFEST_NAME
        if not manifest_path.is_file():
            raise PackageError("frozen manifest is missing")
        manifest = load_json(manifest_path)
        entries = manifest.get("files") if isinstance(manifest, dict) else None
        if not isinstance(entries, list):
            raise PackageError("manifest files list is malformed")
        expected = REQUIRED_FILES
        names = {entry.get("path") for entry in entries if isinstance(entry, dict)}
        if names != expected:
            raise PackageError("manifest inventory does not exactly match required files")
        for entry in entries:
            name = entry["path"]
            path = root / name
            if entry.get("bytes") != path.stat().st_size or entry.get("sha256") != sha256(path):
                raise PackageError(f"manifest mismatch: {name}")
        manifest_checked = True

    return {
        "status": "PASS",
        "required_files": len(REQUIRED_FILES),
        "semantic_files": len(semantic_files),
        "manifest_checked": manifest_checked,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--package", type=Path, default=PACKAGE_ROOT)
    parser.add_argument("--require-manifest", action="store_true")
    args = parser.parse_args()
    try:
        result = validate(args.package, require_manifest=args.require_manifest)
    except PackageError as exc:
        print(json.dumps({"status": "FAIL", "error": str(exc)}, sort_keys=True))
        return 2
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
