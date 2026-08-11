"""Formal frozen runner for Stage 4 corrective supplemental v1.2."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "docs" / "experiments" / "runs"

EXPECTED_HASHES = {
    "docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.2-SPEC.md": "7B2323CB2662AFCD80B9EA248D5B79675BF18ADA288C2D042A2AAD6A49EBFC5B",
    "experiments/verify_review_claims_v1_2.py": "A8F56931017D1A90AF0F86E93AF7476E2FA1F6DD309A31FB23D3E9F0345AEC48",
    "experiments/supp_impl_v1_2.py": "65BEE8C8F09CD7A579FE0E5C161D8E7FD355A32113770E0A217F254982712778",
    "experiments/supp_suite_v1_2.py": "49E854DA4B66261DAD500DF6241B8538B8971D15FA8B09C4B721B008F6C5EE00",
    "experiments/supp_diagnose_v1_2.py": "BCAEFAB9108DD9618601DB1CC2B667462D55F14D76F972AB924DBD81674C203B",
    "experiments/supp_impl_v1_1.py": "EFE779C36E363B7C9D36CB75196C09B9848B36351FDB87000DFFEF8CEBC9BE58",
    "experiments/supp_oracle_v1_1.py": "4999B9070460E1494BE6BCD11C52487DCE93037DD195311AB300065A6615DD6A",
    "experiments/supp_suite_v1_1.py": "40AE5BBF7F892CD544F10CF23160268D392A75C47486ACBDFC54088B5D463E16",
    "experiments/rerun_stage4_final_suite.py": "BA13546DC9E369B219DA144F9070C52DAB41ED06DD00EE87EA9C99AD05624706",
}
V1_1_STDOUT_SHA256 = "95E60377250976BFEFD1CFF75CA2014DAB299E17B71ECAC5BB9DF0DAB060FC0F"


def sha_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def sha_file(path: Path) -> str:
    return sha_bytes(path.read_bytes())


def execute(script: str) -> subprocess.CompletedProcess:
    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["TEMP"] = str(ROOT / ".tmp" / "stage4-v1.2")
    env["TMP"] = env["TEMP"]
    Path(env["TEMP"]).mkdir(parents=True, exist_ok=True)
    return subprocess.run(
        [sys.executable, str(ROOT / "experiments" / script)], cwd=str(ROOT),
        env=env, capture_output=True, check=False)


def process_record(run: subprocess.CompletedProcess) -> dict:
    return {
        "returncode": run.returncode,
        "stderr_bytes": len(run.stderr),
        "stdout_bytes": len(run.stdout),
        "stdout_sha256": sha_bytes(run.stdout),
        "gate_passed": run.returncode == 0 and run.stderr == b"",
    }


def main() -> int:
    RUNS.mkdir(parents=True, exist_ok=True)
    source_hashes = {}
    for relative, expected in EXPECTED_HASHES.items():
        actual = sha_file(ROOT / relative)
        source_hashes[relative] = {"expected": expected, "actual": actual,
                                   "match": actual == expected}
    sources_match = all(item["match"] for item in source_hashes.values())

    verifier = execute("verify_review_claims_v1_2.py")
    first = execute("supp_suite_v1_2.py")
    second = execute("supp_suite_v1_2.py")
    prior = execute("supp_suite_v1_1.py")
    detection = execute("supp_diagnose_v1_2.py")
    regression = execute("rerun_stage4_final_suite.py")

    parsed = {}
    parse_errors = {}
    for name, run in (("verifier", verifier), ("suite_first", first),
                      ("suite_second", second), ("detection", detection),
                      ("regression", regression)):
        try:
            parsed[name] = json.loads(run.stdout.decode("utf-8"))
        except Exception as exc:
            parsed[name] = None
            parse_errors[name] = {"type": type(exc).__name__, "message": str(exc)}

    byte_identical = first.stdout == second.stdout
    verifier_gate = (
        verifier.returncode == 0 and verifier.stderr == b""
        and parsed["verifier"] is not None
        and parsed["verifier"]["totals"] == {"failed": 0, "passed": 3, "rows": 3}
    )
    suite_gate = (
        first.returncode == second.returncode == 0
        and first.stderr == second.stderr == b""
        and byte_identical
        and parsed["suite_first"] is not None
        and parsed["suite_first"]["totals"]["failed"] == 0
    )
    prior_gate = (
        prior.returncode == 0 and prior.stderr == b""
        and sha_bytes(prior.stdout) == V1_1_STDOUT_SHA256
    )
    detection_gate = (
        detection.returncode == 0 and detection.stderr == b""
        and parsed["detection"] is not None
        and parsed["detection"]["gate_passed"] is True
        and parsed["detection"]["totals"]["undetected"] == 0
        and parsed["detection"]["totals"]["crashes"] == 0
    )
    regression_gate = (
        regression.returncode == 0 and regression.stderr == b""
        and parsed["regression"] is not None
        and parsed["regression"]["overall_pass"] is True
        and len(parsed["regression"]["results"]) == 7
        and all(item["historical_output_byte_identical"]
                for item in parsed["regression"]["results"])
    )

    gates = {
        "source_hashes": sources_match,
        "computed_verifier_3_of_3": verifier_gate,
        "v1_2_process_and_assertions": suite_gate,
        "v1_2_original_stdout_byte_identical": byte_identical,
        "v1_1_exact_stdout_reproduced": prior_gate,
        "detection_power_7_of_7_zero_crashes": detection_gate,
        "authoritative_e1_e7_unchanged_7_of_7": regression_gate,
    }
    overall = all(gates.values()) and not parse_errors

    (RUNS / "SUPP-RUN-3-output.json").write_bytes(first.stdout)
    (RUNS / "SUPP-RUN-3-verification.json").write_bytes(verifier.stdout)
    (RUNS / "SUPP-RUN-3-detection-power.json").write_bytes(detection.stdout)
    package = {
        "run": "SUPP-RUN-3",
        "specification": "docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.2-SPEC.md",
        "source_hashes": source_hashes,
        "runner_sha256": sha_file(Path(__file__)),
        "processes": {
            "verifier": process_record(verifier),
            "suite_first": process_record(first),
            "suite_second": process_record(second),
            "v1_1_carry_forward": process_record(prior),
            "detection": process_record(detection),
            "authoritative_regression": process_record(regression),
        },
        "gates": gates,
        "parse_errors": parse_errors,
        "v1_2_totals": (None if parsed["suite_first"] is None
                         else parsed["suite_first"]["totals"]),
        "detection_totals": (None if parsed["detection"] is None
                             else parsed["detection"]["totals"]),
        "authoritative_regression": (None if parsed["regression"] is None else {
            "overall_pass": parsed["regression"]["overall_pass"],
            "experiments": [
                {"experiment": item["experiment"], "pass": item["pass"],
                 "historical_output_byte_identical": item["historical_output_byte_identical"]}
                for item in parsed["regression"]["results"]
            ],
        }),
        "development_failures_retained": [
            "computed verifier attempt 1 rejected an incorrectly transcribed exact source marker",
            "suite attempt 1 stopped because the equal-flow retained row omitted its now-required authority record",
            "suite attempt 2 stopped because the uncertainty fixture referenced a non-existent constant name",
            "suite attempt 3 stopped because the documentary row used incorrect CreditClauseEntry field names",
        ],
        "overall_pass": overall,
        "boundary": "This is apparatus conformance on predeclared cases. It establishes no general design adequacy, human usability, scale, concurrency, physical truth, compliance, certification or airworthiness.",
    }
    package_bytes = (json.dumps(package, indent=2, sort_keys=True) + "\n").encode("utf-8")
    (RUNS / "SUPP-RUN-3-package.json").write_bytes(package_bytes)
    print(package_bytes.decode("utf-8"), end="")
    return 0 if overall else 1


if __name__ == "__main__":
    raise SystemExit(main())
