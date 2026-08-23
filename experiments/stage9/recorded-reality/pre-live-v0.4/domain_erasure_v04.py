"""Stage 9 mechanical domain-erasure gate.

The universal recorded-reality contract must stay meaningful after every sample and
tool term is removed. This module enforces that mechanically instead of asserting it:
each declared universal-contract file is scanned for the frozen forbidden terms with
word-boundary matching, and each declared sample-population file must actually contain
at least one sample term so the split cannot be used to hide a domain-laden contract
file in the permitted list.

The policy file itself is never scanned: it necessarily contains the forbidden terms.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path
from typing import Any


class DomainErasureError(ValueError):
    pass


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_policy(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise DomainErasureError(f"unreadable policy: {exc}") from exc
    if not isinstance(value, dict):
        raise DomainErasureError("policy must be an object")
    for key in ("policy_version", "forbidden_case_insensitive_terms", "universal_contract_files", "declared_sample_population_files"):
        if key not in value:
            raise DomainErasureError(f"policy is missing {key}")
    terms = value["forbidden_case_insensitive_terms"]
    if not isinstance(terms, list) or not terms or any(not isinstance(term, str) or not term for term in terms):
        raise DomainErasureError("forbidden term list is malformed")
    for key in ("universal_contract_files", "declared_sample_population_files"):
        listing = value[key]
        if not isinstance(listing, list) or any(not isinstance(item, str) or not item for item in listing):
            raise DomainErasureError(f"{key} is malformed")
    if not value["universal_contract_files"]:
        raise DomainErasureError("universal_contract_files must not be empty")
    overlap = set(value["universal_contract_files"]) & set(value["declared_sample_population_files"])
    if overlap:
        raise DomainErasureError(f"a file cannot be both universal and sample-population: {sorted(overlap)}")
    return value


def term_present(text: str, term: str) -> bool:
    return re.search(rf"(?<![A-Za-z0-9_]){re.escape(term)}(?![A-Za-z0-9_])", text, re.I) is not None


def read_text(root: Path, relative: str) -> str:
    target = (root / relative).resolve()
    try:
        target.relative_to(root.resolve())
    except ValueError as exc:
        raise DomainErasureError(f"declared file escapes the project root: {relative}") from exc
    try:
        return target.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        raise DomainErasureError(f"declared file is unreadable: {relative}") from exc


def check(root: Path, policy: dict[str, Any]) -> dict[str, Any]:
    terms = policy["forbidden_case_insensitive_terms"]
    failures: list[dict[str, Any]] = []
    contract_checked: list[dict[str, Any]] = []
    for relative in policy["universal_contract_files"]:
        text = read_text(root, relative)
        hits = sorted(term for term in terms if term_present(text, term))
        contract_checked.append({"path": relative, "sha256": sha256(root / relative), "sample_terms": hits})
        if hits:
            failures.append({"path": relative, "reason": "UNIVERSAL_CONTRACT_CONTAINS_SAMPLE_TERM", "terms": hits})
    sample_checked: list[dict[str, Any]] = []
    for relative in policy["declared_sample_population_files"]:
        text = read_text(root, relative)
        hits = sorted(term for term in terms if term_present(text, term))
        sample_checked.append({"path": relative, "sha256": sha256(root / relative), "sample_terms": hits})
        if not hits:
            failures.append({"path": relative, "reason": "DECLARED_SAMPLE_FILE_HAS_NO_SAMPLE_TERM"})
    return {
        "status": "PASS" if not failures else "FAIL",
        "policy_version": policy["policy_version"],
        "forbidden_terms": len(terms),
        "universal_contract_files_checked": len(contract_checked),
        "declared_sample_population_files_checked": len(sample_checked),
        "universal_contract_files": contract_checked,
        "declared_sample_population_files": sample_checked,
        "failures": failures,
        "meaning": (
            "PASS means every declared universal-contract file is free of the frozen sample and tool "
            "terms, and every file exempted as sample population genuinely is sample population. It "
            "does not judge whether the contract is otherwise correct."
        ),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--policy", type=Path, required=True)
    args = parser.parse_args()
    try:
        result = check(args.project_root.resolve(), load_policy(args.policy))
    except DomainErasureError as exc:
        print(json.dumps({"status": "INVALID", "error": str(exc)}, sort_keys=True))
        return 3
    print(json.dumps(result, sort_keys=True))
    return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
