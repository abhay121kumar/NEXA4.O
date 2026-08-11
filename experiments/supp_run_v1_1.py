"""Formal runner v1.1 — complete process gate (C10, review finding R11).

v1's runner checked one exit code, neither stderr stream, and compared
newline-normalized text while reporting it as a byte hash. This runner:

  * runs the suite twice and compares the ORIGINAL stdout byte streams;
  * requires BOTH exit codes to be 0;
  * requires BOTH stderr streams to be empty;
  * states explicitly which basis the determinism claim is over;
  * runs the detection-power check and requires red rows with no crashes; and
  * reruns the authoritative E1-E7 package, treating any output change as
    something to explain by versioned amendment rather than to absorb silently.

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

RETAINED_SOURCES = (
    ("evidence/stage-4/aircraft-engine-stress/nasa-thrust-equation-2026-08-08.html",
     "56E5DD99146A728757747AB1D24713EB506A28CD9160A8E4D819993F0B4D748C"),
    ("evidence/stage-4/engine-probe/ad-2018-09-10_fr-2018-09338_pub2018-05-02.txt",
     "969FEBC652CA08960E8979F0BF3C14C6326D71D510348C2054DDDBA18AE0062A"),
    ("evidence/stage-4/engine-probe/ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt",
     "89D35A22F471A5780CA33B6A975D67731F377CDB547E1C0C1C959F99E2734757"),
)

GOVERNING_DOCUMENTS = (
    "docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md",
    "docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1-REQUIRED-CORRECTIONS.md",
    "docs/experiments/runs/SUPP-RUN-1-INDEPENDENT-REVIEW.md",
)

IMPLEMENTATION_FILES = (
    "experiments/supp_impl_v1_1.py",
    "experiments/supp_oracle_v1_1.py",
    "experiments/supp_suite_v1_1.py",
    "experiments/supp_diagnose_v1_1.py",
    "experiments/supp_run_v1_1.py",
)


def digest_bytes(payload: bytes) -> str:
    return sha256(payload).hexdigest().upper()


def digest_file(path: Path) -> str:
    return digest_bytes(path.read_bytes())


def run_process(script: str):
    """Raw bytes: no text mode, so newlines are never normalized."""
    return subprocess.run([sys.executable, str(ROOT / script)], cwd=ROOT,
                          capture_output=True, check=False)


def main() -> int:
    source_checks = []
    for relative, expected in RETAINED_SOURCES:
        path = ROOT / relative
        actual = digest_file(path) if path.exists() else None
        source_checks.append({"path": relative, "expected_sha256": expected,
                              "actual_sha256": actual, "match": actual == expected})
    sources_ok = all(item["match"] for item in source_checks)

    implementation_hashes = {rel: digest_file(ROOT / rel) for rel in IMPLEMENTATION_FILES}
    governing_hashes = {rel: (digest_file(ROOT / rel) if (ROOT / rel).exists() else None)
                        for rel in GOVERNING_DOCUMENTS}

    if not sources_ok:
        package = {"suite": "stage4-corrective-supplemental-v1.1",
                   "run_verdict": "invalid",
                   "reason": "specification-integrity failure: a retained source hash "
                             "did not match",
                   "source_hash_checks": source_checks}
        (RUNS / "SUPP-RUN-2-package.json").write_text(
            json.dumps(package, indent=2, sort_keys=True), encoding="utf-8", newline="\n")
        print(json.dumps(package, indent=2, sort_keys=True))
        return 1

    first = run_process("experiments/supp_suite_v1_1.py")
    second = run_process("experiments/supp_suite_v1_1.py")

    exit_codes = [first.returncode, second.returncode]
    stderr_lengths = [len(first.stderr), len(second.stderr)]
    both_exit_zero = exit_codes == [0, 0]
    both_stderr_empty = stderr_lengths == [0, 0]
    byte_identical = first.stdout == second.stdout

    raw_path = RUNS / "SUPP-RUN-2-output.json"
    raw_path.write_bytes(first.stdout)

    diagnose = run_process("experiments/supp_diagnose_v1_1.py")
    diagnose_path = RUNS / "SUPP-RUN-2-detection-power.json"
    diagnose_path.write_bytes(diagnose.stdout)
    try:
        diagnose_document = json.loads(diagnose.stdout.decode("utf-8"))
    except (json.JSONDecodeError, UnicodeDecodeError):
        diagnose_document = {"error": "detection-power output was not JSON"}
    detection_ok = (diagnose.returncode == 0
                    and len(diagnose.stderr) == 0
                    and diagnose_document.get("faults_injected", 0) > 0
                    and diagnose_document.get("faults_detected_by_red_row")
                    == diagnose_document.get("faults_injected")
                    and not diagnose_document.get("faults_that_crashed")
                    and not diagnose_document.get("undetected_faults"))

    regression = run_process("experiments/rerun_stage4_final_suite.py")
    try:
        regression_document = json.loads(regression.stdout.decode("utf-8"))
    except (json.JSONDecodeError, UnicodeDecodeError):
        regression_document = {"overall_pass": False,
                               "error": "regression output was not JSON"}
    regression_ok = bool(regression_document.get("overall_pass"))
    changed_rows = [item["experiment"] for item in regression_document.get("results", [])
                    if not item.get("historical_output_byte_identical", False)]

    try:
        suite_document = json.loads(first.stdout.decode("utf-8"))
        totals = suite_document["totals"]
        failed_ids = suite_document["failed_ids"]
        regression_rows = suite_document.get("review_regression_rows", [])
    except (json.JSONDecodeError, UnicodeDecodeError, KeyError):
        totals, failed_ids, regression_rows = None, None, []

    suite_clean = totals is not None and totals["failed"] == 0
    all_reviews_covered = sorted(regression_rows) == [
        "R02", "R03", "R04", "R05", "R06", "R07", "R08", "R09", "R10"]

    if not (both_exit_zero and both_stderr_empty):
        verdict = "invalid"
        reason = ("process gate failed: exit codes %s, stderr byte counts %s"
                  % (exit_codes, stderr_lengths))
    elif not byte_identical:
        verdict = "invalid"
        reason = "two runs were not byte-identical over the original stdout streams"
    elif not regression_ok:
        verdict = "invalid"
        reason = ("the authoritative E1-E7 regression changed; rows %s need a versioned "
                  "amendment, not a silent pass" % (changed_rows or "unknown"))
    elif not detection_ok:
        verdict = "invalid"
        reason = ("detection-power gate failed: every injected fault must turn a named "
                  "row red with no crash")
    elif not all_reviews_covered:
        verdict = "invalid"
        reason = ("review regression rows missing; present: %s" % sorted(regression_rows))
    elif suite_clean:
        verdict = "pass"
        reason = ("every corrected rule and every R02-R10 review regression behaved as "
                  "specified, and the checker was shown able to fail")
    else:
        verdict = "fail"
        reason = "at least one row did not behave as specified"

    package = {
        "suite": "stage4-corrective-supplemental-v1.1",
        "run_verdict": verdict,
        "reason": reason,
        "source_hash_checks": source_checks,
        "governing_document_sha256": governing_hashes,
        "implementation_sha256": implementation_hashes,
        "process_gate": {
            "runs": 2,
            "exit_codes": exit_codes,
            "both_exit_zero": both_exit_zero,
            "stderr_byte_counts": stderr_lengths,
            "both_stderr_empty": both_stderr_empty,
        },
        "determinism": {
            "basis": "original stdout byte stream (text mode disabled; no newline "
                     "normalization)",
            "byte_identical": byte_identical,
            "first_sha256": digest_bytes(first.stdout),
            "second_sha256": digest_bytes(second.stdout),
        },
        "suite_totals": totals,
        "suite_failed_ids": failed_ids,
        "review_regression_rows_present": sorted(regression_rows),
        "review_regression_r11_note":
            "R11 is fixed in this runner itself and is therefore evidenced by the "
            "process_gate and determinism blocks above, not by a suite row.",
        "detection_power": {
            "gate_passed": detection_ok,
            "faults_injected": diagnose_document.get("faults_injected"),
            "detected_by_red_row": diagnose_document.get("faults_detected_by_red_row"),
            "crashed": diagnose_document.get("faults_that_crashed"),
            "undetected": diagnose_document.get("undetected_faults"),
            "artifact": "docs/experiments/runs/SUPP-RUN-2-detection-power.json",
        },
        "authoritative_regression": {
            "overall_pass": regression_ok,
            "rows_with_changed_output": changed_rows,
            "amendment_required": bool(changed_rows),
            "results": regression_document.get("results"),
        },
        "bounded_interpretation":
            "This package records that a corrected apparatus conforms to authored "
            "fixtures and retained source text, that its assertions can fail, and that "
            "the seven authoritative experiments still reproduce their approved outputs. "
            "It establishes no design adequacy, no human property, no physical validity "
            "beyond the declared equation and inputs, and no certification. Stage 4 "
            "remains open.",
    }

    (RUNS / "SUPP-RUN-2-package.json").write_text(
        json.dumps(package, indent=2, sort_keys=True), encoding="utf-8", newline="\n")
    print(json.dumps({k: package[k] for k in
                      ("run_verdict", "reason", "suite_totals", "suite_failed_ids",
                       "process_gate", "determinism", "detection_power",
                       "review_regression_rows_present")},
                     indent=2, sort_keys=True))
    print("authoritative regression overall_pass:", regression_ok,
          "| changed rows:", changed_rows)
    return 0 if verdict == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
