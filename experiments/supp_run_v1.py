"""Formal run harness for the Stage 4 corrective supplemental specification v1.0.

Order of operations, per specification section 4:

1. verify the frozen specification hash and every retained-source hash;
2. retain implementation, oracle and suite hashes;
3. execute the suite twice and require byte-identical output;
4. rerun the authoritative E1-E7 regression and require unchanged hashes;
5. emit the run package.

Everything is written inside the project directory.
"""

from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "docs" / "experiments" / "runs"

FROZEN_SPEC = ("docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md",
               "8AB214E08D16F2800D478C937C4BF1B3D1DEF35EB2176C83E5C57C49794E13C5")

RETAINED_SOURCES = (
    ("evidence/stage-4/aircraft-engine-stress/nasa-thrust-equation-2026-08-08.html",
     "56E5DD99146A728757747AB1D24713EB506A28CD9160A8E4D819993F0B4D748C"),
    ("evidence/stage-4/engine-probe/ad-2018-09-10_fr-2018-09338_pub2018-05-02.txt",
     "969FEBC652CA08960E8979F0BF3C14C6326D71D510348C2054DDDBA18AE0062A"),
    ("evidence/stage-4/engine-probe/ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt",
     "89D35A22F471A5780CA33B6A975D67731F377CDB547E1C0C1C959F99E2734757"),
)

CUSTODY_REFERENCES = (
    ("docs/design/STAGE-3-SUPPLEMENTAL-LEARNING-CANDIDATES.md",
     "8DCF552C8529C751026665A18208B4A7A8B4916BDE28154D89665D176147BAE9"),
    ("docs/experiments/runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md",
     "BF8A78D78AE442FA6C1CF23B81780F352A6C382882C38298A9CFE483CA7CD9F3"),
)

IMPLEMENTATION_FILES = (
    "experiments/supp_impl_v1.py",
    "experiments/supp_oracle_v1.py",
    "experiments/supp_suite_v1.py",
    "experiments/supp_run_v1.py",
)


def digest_file(path: Path) -> str:
    return sha256(path.read_bytes()).hexdigest().upper()


def check_hashes(pairs, label):
    results = []
    for relative, expected in pairs:
        path = ROOT / relative
        actual = digest_file(path) if path.exists() else None
        results.append({
            "group": label,
            "path": relative,
            "expected_sha256": expected,
            "actual_sha256": actual,
            "match": actual == expected,
        })
    return results


def run_suite():
    completed = subprocess.run(
        [sys.executable, str(ROOT / "experiments" / "supp_suite_v1.py")],
        cwd=ROOT, capture_output=True, text=True, encoding="utf-8",
        errors="replace", check=False)
    return completed


def main() -> int:
    integrity = []
    integrity += check_hashes([FROZEN_SPEC], "frozen-specification")
    integrity += check_hashes(RETAINED_SOURCES, "retained-source")
    integrity += check_hashes(CUSTODY_REFERENCES, "custody-reference")

    specification_integrity_ok = all(item["match"] for item in integrity)

    implementation_hashes = {
        relative: digest_file(ROOT / relative) for relative in IMPLEMENTATION_FILES
    }

    if not specification_integrity_ok:
        package = {
            "suite": "stage4-corrective-supplemental-v1.0",
            "run_verdict": "invalid",
            "reason": "specification-integrity failure: a frozen hash did not match",
            "hash_checks": integrity,
        }
        (RUNS / "SUPP-RUN-1-package.json").write_text(
            json.dumps(package, indent=2, sort_keys=True), encoding="utf-8")
        print(json.dumps(package, indent=2, sort_keys=True))
        return 1

    first = run_suite()
    second = run_suite()

    first_bytes = first.stdout.encode("utf-8")
    second_bytes = second.stdout.encode("utf-8")
    deterministic = first_bytes == second_bytes

    raw_path = RUNS / "SUPP-RUN-1-output.txt"
    raw_path.write_text(first.stdout, encoding="utf-8", newline="\n")

    regression = subprocess.run(
        [sys.executable, str(ROOT / "experiments" / "rerun_stage4_final_suite.py")],
        cwd=ROOT, capture_output=True, text=True, encoding="utf-8",
        errors="replace", check=False)
    try:
        regression_document = json.loads(regression.stdout)
    except json.JSONDecodeError:
        regression_document = {"overall_pass": False,
                               "error": "regression output was not JSON",
                               "stderr_tail": regression.stderr[-2000:]}

    try:
        suite_document = json.loads(first.stdout)
        totals = suite_document["totals"]
        failed_ids = suite_document["failed_ids"]
    except (json.JSONDecodeError, KeyError):
        totals = None
        failed_ids = None

    suite_ok = first.returncode == 0 and totals is not None and totals["failed"] == 0
    regression_ok = bool(regression_document.get("overall_pass"))

    if not deterministic:
        verdict = "invalid"
        reason = "two runs from the same frozen inputs were not byte-identical"
    elif not regression_ok:
        verdict = "invalid"
        reason = "the authoritative E1-E7 regression did not reproduce its approved hashes"
    elif suite_ok:
        verdict = "pass"
        reason = "every frozen scenario and mandatory mutation behaved as specified"
    else:
        verdict = "fail"
        reason = "at least one frozen scenario or mandatory mutation did not behave as specified"

    package = {
        "suite": "stage4-corrective-supplemental-v1.0",
        "specification": FROZEN_SPEC[0],
        "run_verdict": verdict,
        "reason": reason,
        "hash_checks": integrity,
        "implementation_sha256": implementation_hashes,
        "raw_output_sha256": sha256(first_bytes).hexdigest().upper(),
        "raw_output_path": "docs/experiments/runs/SUPP-RUN-1-output.txt",
        "two_run_determinism": {
            "runs": 2,
            "byte_identical": deterministic,
            "first_sha256": sha256(first_bytes).hexdigest().upper(),
            "second_sha256": sha256(second_bytes).hexdigest().upper(),
            "declared_runtime_metadata_excluded": [],
        },
        "suite_totals": totals,
        "suite_failed_ids": failed_ids,
        "suite_exit_code": first.returncode,
        "authoritative_regression": regression_document,
        "bounded_interpretation":
            "This package records that the frozen synthetic and source-bounded checks "
            "executed as specified and that the seven authoritative experiments still "
            "reproduce their approved outputs byte for byte. It establishes no human, "
            "product, certification or world claim. Stage 4 remains open.",
    }

    (RUNS / "SUPP-RUN-1-package.json").write_text(
        json.dumps(package, indent=2, sort_keys=True), encoding="utf-8", newline="\n")
    print(json.dumps({key: package[key] for key in
                      ("run_verdict", "reason", "suite_totals", "suite_failed_ids",
                       "two_run_determinism", "raw_output_sha256")},
                     indent=2, sort_keys=True))
    print("regression overall_pass:", regression_document.get("overall_pass"))
    return 0 if verdict == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
