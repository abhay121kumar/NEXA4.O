"""Adversarial audit for the automated Run-2 semantic-review preflight.

All altered artifacts live in a temporary directory inside the D-drive project and
are removed automatically. The frozen originals are read-only inputs.
"""

from __future__ import annotations

import copy
import hashlib
import importlib.util
import json
import tempfile
from pathlib import Path
from unittest.mock import patch


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SPEC = importlib.util.spec_from_file_location("review", HERE / "run2_semantic_review_cli_v11.py")
REVIEW = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(REVIEW)

CONFIG_PATH = HERE / "RUN2-SEMANTIC-REVIEW-CONFIG-v1.1.json"
FREEZE_PATH = HERE / "RUN2-SEMANTIC-REVIEW-CONTROLS-FREEZE-v1.1.json"
CANDIDATE_PATH = HERE / "run-v1.1" / "RUN2-SEMANTIC-CORRECTION-CANDIDATE-v1.1.json"


def write_json(path: Path, value: dict) -> None:
    path.write_text(json.dumps(value, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def frozen_row(path: Path) -> dict:
    return {
        "path": path.relative_to(ROOT).as_posix(),
        "bytes": path.stat().st_size,
        "sha256": hashlib.sha256(path.read_bytes()).hexdigest().upper(),
    }


def prepare(temp: Path, config: dict, candidate: dict | None = None) -> tuple[Path, Path]:
    local_config = temp / "config.json"
    local_freeze = temp / "freeze.json"
    freeze = json.loads(FREEZE_PATH.read_text(encoding="utf-8"))
    if candidate is not None:
        local_candidate = temp / "candidate.json"
        write_json(local_candidate, candidate)
        config["candidate_path"] = local_candidate.relative_to(ROOT).as_posix()
        config["candidate_sha256"] = hashlib.sha256(local_candidate.read_bytes()).hexdigest().upper()
        freeze["files"].append(frozen_row(local_candidate))
    write_json(local_config, config)
    freeze["files"].append(frozen_row(local_config))
    write_json(local_freeze, freeze)
    return local_config, local_freeze


def expect_red(name: str, expected: str, config: dict, candidate: dict | None = None, mutate_freeze=None) -> dict:
    with tempfile.TemporaryDirectory(prefix="preflight-audit-", dir=HERE) as raw:
        temp = Path(raw)
        config_path, freeze_path = prepare(temp, config, candidate)
        if mutate_freeze is not None:
            freeze = json.loads(freeze_path.read_text(encoding="utf-8"))
            mutate_freeze(freeze, temp)
            write_json(freeze_path, freeze)
        try:
            REVIEW.automated_preflight(ROOT, config_path, freeze_path)
        except REVIEW.ReviewError as exc:
            observed = str(exc)
            return {
                "name": name,
                "status": "PASS" if expected in observed else "FAIL",
                "expected_reason": expected,
                "observed_reason": observed,
            }
        return {"name": name, "status": "FAIL", "expected_reason": expected, "observed_reason": "NO_ERROR"}


def main() -> int:
    base_config = json.loads(CONFIG_PATH.read_text(encoding="utf-8"))
    base_candidate = json.loads(CANDIDATE_PATH.read_text(encoding="utf-8"))
    results: list[dict] = []

    wrong_hash = copy.deepcopy(base_config)
    wrong_hash["candidate_sha256"] = "0" * 64
    results.append(expect_red("wrong_candidate_hash", "CANDIDATE_CONFIG_HASH_MISMATCH", wrong_hash))

    quote_tamper = copy.deepcopy(base_candidate)
    quote_tamper["assertions"][0]["evidence"][0]["verbatim_quote"] += " fabricated"
    results.append(expect_red("altered_quote", "MECHANICAL_QUOTE_NOT_EXACTLY_ONCE_ON_FRESH_PAGE", copy.deepcopy(base_config), quote_tamper))

    scan_tamper = copy.deepcopy(base_candidate)
    scan_tamper["assertions"][8]["corpus_scans"][0]["measured_hits"][0]["hits"] = 99
    results.append(expect_red("altered_scan_count", "MECHANICAL_SCAN_HITS_MISMATCH", copy.deepcopy(base_config), scan_tamper))

    def add_missing(freeze: dict, temp: Path) -> None:
        freeze["files"].append({
            "path": (temp / "does-not-exist.bin").relative_to(ROOT).as_posix(),
            "bytes": 0,
            "sha256": "0" * 64,
        })

    results.append(expect_red("missing_required_file", "REQUIRED_FILE_MISSING", copy.deepcopy(base_config), mutate_freeze=add_missing))

    escaped = copy.deepcopy(base_config)
    escaped["candidate_path"] = "../outside-candidate.json"
    results.append(expect_red("path_escape", "PATH_OUTSIDE_PROJECT", escaped))

    with tempfile.TemporaryDirectory(prefix="review-smoke-", dir=HERE) as raw:
        temp = Path(raw)
        inputs: list[str] = []
        for assertion in base_candidate["assertions"]:
            if assertion.get("evidence"):
                inputs.append("")
            inputs.append("ACCEPT synthetic interface exercise only")
        inputs.append("PASS synthetic boundary exercise only")
        launched: list[Path] = []
        with patch("builtins.input", side_effect=inputs):
            exit_code = REVIEW.run(
                ROOT,
                CONFIG_PATH,
                FREEZE_PATH,
                temp / "checkpoint.json",
                temp / "complete.json",
                launcher=launched.append,
            )
        output = json.loads((temp / "complete.json").read_text(encoding="utf-8"))
        smoke_ok = (
            exit_code == 0
            and output.get("session_state") == "COMPLETE_NOT_A_RUN2_CLOSURE"
            and len(output.get("judgments", [])) == 11
            and output.get("boundary_judgment", {}).get("judgment") == "PASS"
            and len(launched) == 8
        )
        results.append({
            "name": "synthetic_end_to_end_session",
            "status": "PASS" if smoke_ok else "FAIL",
            "expected_reason": "11 judgments, separate boundary, 8 automatic source launches, non-closure output",
            "observed_reason": (
                f"exit={exit_code};judgments={len(output.get('judgments', []))};"
                f"boundary={output.get('boundary_judgment', {}).get('judgment')};"
                f"launches={len(launched)};state={output.get('session_state')}"
            ),
        })

    passed = sum(row["status"] == "PASS" for row in results)
    report = {
        "schema_version": "run2-semantic-review-preflight-adversarial-audit-v1.1",
        "checks": len(results),
        "passed": passed,
        "failed": len(results) - passed,
        "status": "PASS" if passed == len(results) else "FAIL",
        "results": results,
    }
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0 if report["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
