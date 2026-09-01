"""Retained fault-injection driver v1.4.

Supersedes fault_driver_v13, whose classifier accepted a mixed crash: an
expected assertion FAIL alongside an UNRELATED test ERROR in the same suite
was classified DETECTED (review 2026-08-31, fourth pass). The retained v1.3
receipt survives the stricter rule (all 8 cases had error_count == 0), but
the classifier claim did not.

v1.4 classification — DETECTED iff ALL of:
  1. mutation applied (pattern found);
  2. target file hash changed;
  3. target-suite exit code != 0;
  4. the suite's TOTAL error_count == 0 (any ERROR anywhere = crash, never
     detection);
  5. every expected named test ran;
  6. every expected named test appears as an assertion FAIL;
  7. no test was skipped (skip_count == 0).

The receipt additionally retains output_sha256 for every case log.
Consumes FAULT-REGISTRY-v1.3.json unchanged.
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
SRC = HERE.parent
SCRATCH = Path(r"D:\.tmp\v14-faults")
REGISTRY = HERE / "FAULT-REGISTRY-v1.7.json"
RECEIPT = HERE / "FAULT-RUN-RECEIPT-v1.8.json"
OUTPUTS = HERE / "outputs-v1.8"

SUITES = ["ps2-article/test_ps2_article_v13.py",
          "ps6-possibility/test_ps6_possibility_v13.py",
          "ps7-proposal/test_ps7_proposal_v13.py",
          "ps9-interaction/test_ps9_interaction.py",
          "ps10-explanation/test_ps10_explanation.py",
          "ps9-interaction/test_ps9_interaction_v11.py",
          "ps10-explanation/test_ps10_explanation_v11.py",
          "ps9-interaction/test_ps9_interaction_v12.py",
          "ps10-explanation/test_ps10_explanation_v12.py"]
# every run-* directory stays (the PS9 live ledgers and PS10's live-open-act
# checks read them) and build-receipts stays (the real session capture the
# ingest test consumes) — a skipped or erroring test never counts as green
IGNORE = shutil.ignore_patterns("_test_tmp*", "__pycache__",
                                "NexaStool4D",
                                "fault-injection", "fault-injection-L0",
                                "outputs-*")

FAIL_RE = re.compile(r"^FAIL: (test_\w+)", re.MULTILINE)
ERROR_RE = re.compile(r"^ERROR: (test_\w+)", re.MULTILINE)
RAN_RE = re.compile(r"^(test_\w+) \(", re.MULTILINE)
SKIP_RE = re.compile(r"skipped[=\s]+(\d+)")


def sha_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest().upper()


def sha_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest().upper()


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


def classify(case: dict, before_sha: str, after_sha: str, code: int,
             stats: dict) -> tuple[str, list[str]]:
    problems: list[str] = []
    if after_sha == before_sha:
        problems.append("target hash unchanged")
    if code == 0:
        problems.append("suite exit code 0 (mutation survived)")
    if stats["error_count"] != 0:
        problems.append(f"suite error_count {stats['error_count']} != 0 — "
                        f"a crash is present, never detection "
                        f"({stats['errored']})")
    if stats["skip_count"] != 0:
        problems.append(f"skipped tests present: {stats['skip_count']}")
    expected = set(case["expected_red_tests"])
    ran = set(stats["ran"])
    failed = set(stats["failed"])
    if not expected <= ran:
        problems.append(f"expected tests did not run: "
                        f"{sorted(expected - ran)}")
    if not expected <= failed:
        problems.append(f"expected tests did not FAIL by assertion: "
                        f"{sorted(expected - failed)}")
    return ("DETECTED" if not problems else "NOT_DETECTED"), problems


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
        "schema_version": "ps001-fault-run-receipt-v1.8",
        "utc": datetime.now(timezone.utc).isoformat(),
        "registry_sha256": sha_file(REGISTRY),
        "driver_sha256": sha_file(Path(__file__)),
        "suite_sha256": {s: sha_file(SRC / s) for s in SUITES},
        "scratch_root": str(SCRATCH),
        "classifier_contract": "DETECTED iff mutation applied AND target "
                               "hash changed AND exit!=0 AND total "
                               "error_count==0 AND skip_count==0 AND every "
                               "expected test ran AND failed by assertion",
        "clean_control": {},
        "cases": [],
    }

    clean = make_copy("clean-control")
    clean_green = True
    for suite in SUITES:
        code, out = run_suite(clean, suite)
        stats = suite_stats(out)
        receipt["clean_control"][suite] = {
            "exit_code": code, "output_sha256": sha_text(out), **stats}
        clean_green &= (code == 0 and stats["error_count"] == 0
                        and stats["fail_count"] == 0
                        and stats["skip_count"] == 0)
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
            after_sha = sha_file(target)
            suite = case["target_suite"]
            code, out = run_suite(copy_dir, suite)
            out_file = OUTPUTS / f"{case['id']}.log"
            out_file.write_text(out, encoding="utf-8")
            stats = suite_stats(out)
            outcome, problems = classify(case, before_sha, after_sha, code,
                                         stats)
            row.update({"target_sha256_after": after_sha,
                        "target_suite": suite, "exit_code": code,
                        "output_file": out_file.name,
                        "output_sha256": sha_text(out),
                        "expected_red_tests": sorted(
                            case["expected_red_tests"]),
                        "outcome": outcome,
                        **{k: stats[k] for k in
                           ("pass_count", "fail_count", "error_count",
                            "skip_count", "failed", "errored")}})
            if problems:
                row["problems"] = problems
                all_ok = False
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
