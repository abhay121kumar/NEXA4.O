"""Formal runner for the frozen Stage 4 supplemental v1.1 second audit."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "docs" / "experiments" / "runs"
AUDIT = ROOT / "experiments" / "supp_v1_1_second_audit_v1.py"

EXPECTED = {
    "docs/experiments/STAGE-4-SUPPLEMENT-v1.1-SECOND-AUDIT-SPEC-v1.0.md": "6C7C3C6D172B2646B9F68BDD4257DE99579ACFCB1B1F6C4730697388BB1F93A4",
    "docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1-REQUIRED-CORRECTIONS.md": "C4B1321E7A612C79920AB3AA73C6B28F95CA2AC7B3CCD18BE229C9903673FA90",
    "docs/experiments/runs/SUPP-RUN-2.md": "734DF91072C7D8655BA7072BB3D2B4A40AF7BDD24162F60D8E68ED4CC3E1CA71",
    "docs/experiments/runs/SUPP-RUN-2-output.json": "95E60377250976BFEFD1CFF75CA2014DAB299E17B71ECAC5BB9DF0DAB060FC0F",
    "docs/experiments/runs/SUPP-RUN-2-detection-power.json": "D2F23B645BCC0D3458FCC71A211F51F62F6E1DE30180EF0AECE3AEB13BD8BB50",
    "experiments/verify_review_claims_v1.py": "BFFC7375A5094382288379D505C3D05AD4A6928D528FA9AA8C852936865B0126",
    "experiments/supp_impl_v1_1.py": "EFE779C36E363B7C9D36CB75196C09B9848B36351FDB87000DFFEF8CEBC9BE58",
    "experiments/supp_oracle_v1_1.py": "4999B9070460E1494BE6BCD11C52487DCE93037DD195311AB300065A6615DD6A",
    "experiments/supp_suite_v1_1.py": "40AE5BBF7F892CD544F10CF23160268D392A75C47486ACBDFC54088B5D463E16",
    "experiments/supp_diagnose_v1_1.py": "7243EAEC4610F8B1C34798BE2C13DBE51CDB4299A26218F43E9F53EFAD27D42A",
    "experiments/supp_run_v1_1.py": "6C78E2572E2405C95699D0C6EB7A6C8B31466BA0A3037C0A9F73915897392169",
    "experiments/supp_v1_1_second_audit_v1.py": "CC02BD54674E12B137D6112F1949D938EB26059C8D9BFFE4B8C30912E4A22E0C",
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def main():
    hashes = {}
    for relative, expected in sorted(EXPECTED.items()):
        actual = digest(ROOT / relative)
        hashes[relative] = {"expected": expected, "actual": actual, "match": actual == expected}
    if not all(item["match"] for item in hashes.values()):
        raise SystemExit("frozen second-audit input hash mismatch")

    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["TEMP"] = str(ROOT / ".tmp" / "stage4-final")
    env["TMP"] = env["TEMP"]
    Path(env["TEMP"]).mkdir(parents=True, exist_ok=True)
    command = [sys.executable, str(AUDIT)]
    first = subprocess.run(command, cwd=str(ROOT), env=env, capture_output=True, check=False)
    second = subprocess.run(command, cwd=str(ROOT), env=env, capture_output=True, check=False)
    gate = (first.returncode == 0 and second.returncode == 0
            and first.stderr == b"" and second.stderr == b""
            and first.stdout == second.stdout)
    if not gate:
        raise SystemExit("second-audit process or raw-byte determinism gate failed")

    result = json.loads(first.stdout.decode("utf-8"))
    if result["audit_run_verdict"] != "pass":
        raise SystemExit("one or more frozen second-audit rows failed")

    output = RUNS / "SUPP-RUN-2-SECOND-AUDIT-output.json"
    package_path = RUNS / "SUPP-RUN-2-SECOND-AUDIT-package.json"
    output.write_bytes(first.stdout)
    package = {
        "runner_verdict": "pass",
        "meaning": "the second audit ran as frozen and reproduced v1.1 defects",
        "input_hashes": hashes,
        "audit_code_sha256": digest(AUDIT),
        "runner_code_sha256": digest(Path(__file__)),
        "raw_output": str(output.relative_to(ROOT)).replace("\\", "/"),
        "raw_output_sha256": digest(output),
        "process_gate": {
            "both_exit_zero": first.returncode == second.returncode == 0,
            "both_stderr_empty": first.stderr == second.stderr == b"",
            "exit_codes": [first.returncode, second.returncode],
            "stderr_byte_counts": [len(first.stderr), len(second.stderr)],
            "determinism_basis": "original stdout bytes; text mode disabled",
            "byte_identical": first.stdout == second.stdout,
            "first_sha256": hashlib.sha256(first.stdout).hexdigest().upper(),
            "second_sha256": hashlib.sha256(second.stdout).hexdigest().upper(),
        },
        "audit_result": {
            "audit_run_verdict": result["audit_run_verdict"],
            "v1_1_current_assessment": result["v1_1_current_assessment"],
            "totals": result["totals"],
        },
    }
    package_path.write_text(json.dumps(package, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps({
        "runner_verdict": package["runner_verdict"],
        "raw_output_sha256": package["raw_output_sha256"],
        "process_gate": package["process_gate"],
        "audit_result": package["audit_result"],
    }, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
