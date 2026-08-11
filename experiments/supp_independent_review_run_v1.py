"""Formal runner for the frozen SUPP-RUN-1 independent review."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "docs" / "experiments" / "runs"
REVIEW = ROOT / "experiments" / "supp_independent_review_v1.py"

EXPECTED = {
    "docs/experiments/SUPP-RUN-1-INDEPENDENT-REVIEW-SPEC-v1.0.md": "519B6AF474790803283CC9AFAD3D8DC74A1B2B5076D500C2B9F3946478D5E7FB",
    "docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md": "8AB214E08D16F2800D478C937C4BF1B3D1DEF35EB2176C83E5C57C49794E13C5",
    "docs/experiments/runs/SUPP-RUN-1-output.txt": "9423E3765BA73B9A2B9332CEE14F8917792852E610DB5A61027F22D7D37F8292",
    "experiments/supp_impl_v1.py": "6E2F088283150BAA4C9A808339E6E8E3EF52447FF2358495544157A486361480",
    "experiments/supp_oracle_v1.py": "0C8155C1E8829D9E9C5057F4F33BBA67503C9E69515CFB9E9F0B68DABD577C78",
    "experiments/supp_suite_v1.py": "C4F6ACBEEF6B56168D3A98FCBC4EE33180BC544E9A5ABEB1F1E4EDDFC722AA6D",
    "experiments/supp_run_v1.py": "CDE47CE87E931A41E7877BCF2076821DC9031C0930CD69DDE4B3C846526C865F",
    "experiments/supp_diagnose_v1.py": "1163439A2252EED208C81BDB2CE742B6B6783CD75E3A7C28A45EED65633FD16B",
    "experiments/e5_change_identity_run2.py": "010CA1C1140CBE13F1297A1C9E29D176E7C3ECFD6C9178AB0D19AB6C65D89739",
    "experiments/exp_bitemporal_scale.py": "A2CBEB877D193FCF2551C193636D5E57681E7EEF941230D34E3902FE64A34009",
    "docs/experiments/runs/E1-RUN-3.md": "BB99EE3700DC7EB32B7E9D902AC2B21C6CFBCC8ADE3A0D4538FBE05A7E018029",
    "docs/experiments/P1-V2-VERIFIED-REGISTRY.md": "554F41EFB92A7230DAF1E3FD927F2F4C2CF853BF6F9603C5C5783C831D9C3CD3",
    "experiments/supp_independent_review_v1.py": "92B951CBBFE07A3C910AA06CF03687F1252326A10AE0B394820158694F127E1E",
}


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def main():
    validation = {}
    for relative, expected in sorted(EXPECTED.items()):
        actual = digest(ROOT / relative)
        validation[relative] = {"expected": expected, "actual": actual, "match": actual == expected}

    if not all(item["match"] for item in validation.values()):
        raise SystemExit("frozen input hash mismatch")

    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["TEMP"] = str(ROOT / ".tmp" / "supp-review")
    env["TMP"] = env["TEMP"]
    Path(env["TEMP"]).mkdir(parents=True, exist_ok=True)

    command = [sys.executable, str(REVIEW)]
    first = subprocess.run(command, cwd=str(ROOT), env=env, capture_output=True, check=False)
    second = subprocess.run(command, cwd=str(ROOT), env=env, capture_output=True, check=False)

    first_hash = hashlib.sha256(first.stdout).hexdigest().upper()
    second_hash = hashlib.sha256(second.stdout).hexdigest().upper()
    process_gate = (
        first.returncode == 0 and second.returncode == 0
        and first.stderr == b"" and second.stderr == b""
        and first.stdout == second.stdout
    )
    if not process_gate:
        raise SystemExit("independent review process/determinism gate failed")

    result = json.loads(first.stdout.decode("utf-8"))
    if result["review_run_verdict"] != "pass":
        raise SystemExit("one or more frozen independent-review rows failed")

    output_path = RUNS / "SUPP-RUN-1-INDEPENDENT-REVIEW-output.json"
    package_path = RUNS / "SUPP-RUN-1-INDEPENDENT-REVIEW-package.json"
    output_path.write_bytes(first.stdout)

    package = {
        "formal_runner_verdict": "pass",
        "meaning": "the independent review ran as frozen; it rejected original supplemental claims",
        "input_hashes": validation,
        "review_code_sha256": digest(REVIEW),
        "runner_code_sha256": digest(Path(__file__)),
        "two_run_determinism": {
            "runs": 2,
            "first_returncode": first.returncode,
            "second_returncode": second.returncode,
            "first_stderr_bytes": len(first.stderr),
            "second_stderr_bytes": len(second.stderr),
            "byte_identical": first.stdout == second.stdout,
            "first_sha256": first_hash,
            "second_sha256": second_hash,
        },
        "review_result": {
            "review_run_verdict": result["review_run_verdict"],
            "original_supplement_current_assessment": result["original_supplement_current_assessment"],
            "totals": result["totals"],
        },
        "raw_output": str(output_path.relative_to(ROOT)).replace("\\", "/"),
        "raw_output_sha256": digest(output_path),
    }
    package_path.write_text(json.dumps(package, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps({
        "formal_runner_verdict": package["formal_runner_verdict"],
        "raw_output_sha256": package["raw_output_sha256"],
        "two_run_determinism": package["two_run_determinism"],
        "review_result": package["review_result"],
    }, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
