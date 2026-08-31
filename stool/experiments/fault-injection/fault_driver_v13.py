"""Retained fault-injection driver v1.3.

Supersedes fault_driver_v12, whose classifier was proven unsound (review
2026-08-31 third pass): it rejected a crash only when EVERY test across all
suites errored, so a mutation crashing one whole suite while other suites
passed was misclassified as DETECTED.

v1.3 classification — a case counts as DETECTED only when ALL hold:
  1. the mutation applied (pattern found and file changed);
  2. the clean control ran green beforehand;
  3. every expected named test appears in its target suite's output as a
     test that RAN;
  4. every expected named test FAILED BY ASSERTION ("FAIL:"), not ERROR;
  5. no expected test ERRORed (an ERROR is a crash, never detection).

Retained per case in FAULT-RUN-RECEIPT-v1.3.json and outputs-v1.3/:
registry sha256, driver sha256 (self), per-suite file sha256s, target-file
sha256 before and after mutation, per-suite exit codes, full test output
(one file per case), and PASS/FAIL/ERROR/SKIP counts.
"""

from __future__ import annotations

import hashlib
import json
import re
import shutil
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = HERE.parent  # stool/experiments
SCRATCH = Path(r"D:\.tmp\v13-faults")
REGISTRY = HERE / "FAULT-REGISTRY-v1.3.json"
RECEIPT = HERE / "FAULT-RUN-RECEIPT-v1.3.json"
OUTPUTS = HERE / "outputs-v1.3"

SUITES = ["ps2-article/test_ps2_article_v13.py",
          "ps6-possibility/test_ps6_possibility_v13.py",
          "ps7-proposal/test_ps7_proposal_v13.py"]
IGNORE = shutil.ignore_patterns("_test_tmp*", "run-v1.0", "run-v1.1",
                                "run-v1.2", "run-v1.3", "__pycache__",
                                "NexaStool4D", "build-receipts",
                                "fault-injection", "outputs-*")

FAIL_RE = re.compile(r"^FAIL: (test_\w+)", re.MULTILINE)
ERROR_RE = re.compile(r"^ERROR: (test_\w+)", re.MULTILINE)
RAN_RE = re.compile(r"^(test_\w+) \(", re.MULTILINE)
SKIP_RE = re.compile(r"skipped[=\s]+(\d+)")


def sha_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest().upper()


def run_suite(copy_dir: Path, suite: str):
    proc = subprocess.run([sys.executable, str(copy_dir / suite), "-v"],
                          capture_output=True, text=True, timeout=900)
    return proc.returncode, proc.stdout + proc.stderr


def suite_stats(out: str) -> dict:
    ran = set(RAN_RE.findall(out))
    failed = set(FAIL_RE.findall(out))
    errored = set(ERROR_RE.findall(out))
    skipped = SKIP_RE.search(out)
    return {"ran": sorted(ran),
            "pass_count": len(ran - failed - errored),
            "fail_count": len(failed), "error_count": len(errored),
            "skip_count": int(skipped.group(1)) if skipped else 0,
            "failed": sorted(failed), "errored": sorted(errored)}


def make_copy(tag: str) -> Path:
    dest = SCRATCH / tag / "experiments"
    if dest.exists():
        shutil.rmtree(dest)
    shutil.copytree(SRC, dest, ignore=IGNORE)
    return dest


def main() -> None:
    registry = json.loads(REGISTRY.read_text(encoding="utf-8"))
    SCRATCH.mkdir(parents=True, exist_ok=True)
    OUTPUTS.mkdir(exist_ok=True)

    receipt = {
        "schema_version": "ps001-fault-run-receipt-v1.3",
        "utc": datetime.now(timezone.utc).isoformat(),
        "registry_sha256": sha_file(REGISTRY),
        "driver_sha256": sha_file(Path(__file__)),
        "suite_sha256": {s: sha_file(SRC / s) for s in SUITES},
        "scratch_root": str(SCRATCH),
        "clean_control": {},
        "cases": [],
    }

    clean = make_copy("clean-control")
    clean_green = True
    for suite in SUITES:
        code, out = run_suite(clean, suite)
        stats = suite_stats(out)
        receipt["clean_control"][suite] = {"exit_code": code, **stats}
        clean_green &= (code == 0 and stats["error_count"] == 0
                        and stats["fail_count"] == 0)
        print(f"CLEAN {suite}: exit {code}, {stats['pass_count']} pass")
    if not clean_green:
        receipt["all_detected"] = False
        RECEIPT.write_text(json.dumps(receipt, indent=1), encoding="utf-8")
        print("CLEAN CONTROL NOT GREEN — aborting")
        sys.exit(2)

    all_ok = True
    for case in registry["cases"]:
        copy_dir = make_copy(case["id"])
        target = copy_dir / case["file"]
        before_sha = sha_file(target)
        text = target.read_text(encoding="utf-8")
        row = {"id": case["id"], "claim": case["claim"],
               "file": case["file"], "target_sha256_before": before_sha}
        if case["old"] not in text:
            row["outcome"] = "MUTATION_NO_OP"
            all_ok = False
        else:
            target.write_text(text.replace(case["old"], case["new"], 1),
                              encoding="utf-8")
            row["target_sha256_after"] = sha_file(target)
            suite = case["target_suite"]
            code, out = run_suite(copy_dir, suite)
            out_file = OUTPUTS / f"{case['id']}.log"
            out_file.write_text(out, encoding="utf-8")
            stats = suite_stats(out)
            row.update({"target_suite": suite, "exit_code": code,
                        "output_file": out_file.name, **{
                            k: stats[k] for k in
                            ("pass_count", "fail_count", "error_count",
                             "skip_count", "failed", "errored")}})
            expected = set(case["expected_red_tests"])
            ran = set(stats["ran"])
            failed = set(stats["failed"])
            errored = set(stats["errored"])
            problems = []
            if not expected <= ran:
                problems.append(f"expected tests did not run: "
                                f"{sorted(expected - ran)}")
            if expected & errored:
                problems.append(f"expected tests ERRORED (crash, not "
                                f"detection): {sorted(expected & errored)}")
            not_failed = expected - failed
            if not_failed and not (expected & errored):
                problems.append(f"expected tests did not fail: "
                                f"{sorted(not_failed)}")
            row["expected_red_tests"] = sorted(expected)
            if problems:
                row["outcome"] = "NOT_DETECTED"
                row["problems"] = problems
                all_ok = False
            else:
                row["outcome"] = "DETECTED"
        receipt["cases"].append(row)
        print(f"{case['id']}: {row['outcome']}"
              + (f" ({'; '.join(row.get('problems', []))})"
                 if row.get("problems") else ""))

    receipt["all_detected"] = all_ok
    RECEIPT.write_text(json.dumps(receipt, indent=1), encoding="utf-8")
    print("\nRECEIPT:", RECEIPT.name)
    print("SUMMARY:", "ALL FAULTS DETECTED" if all_ok else "PROBLEMS PRESENT")
    sys.exit(0 if all_ok else 1)


if __name__ == "__main__":
    main()
