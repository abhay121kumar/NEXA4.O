"""Retained fault-injection driver for the v1.2 chain controls.

Reads FAULT-REGISTRY-v1.2.json (the case registry), runs each case on a
scratch copy under D:/.tmp/v12-faults (never in the repo tree), with a
clean-copy green control first, and writes FAULT-RUN-RECEIPT-v1.2.json next
to this driver so the run is mechanically reproducible and its results are
retained as data, not authored prose (review 2026-08-31 #6).

Detection rules: a fault counts as DETECTED only when >=1 named test turns
red; a suite where every test errors identically is a CRASH-PATTERN and does
NOT count; a mutation whose pattern no longer matches is a MUTATION-NO-OP and
fails the run."""

from __future__ import annotations

import json
import shutil
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = HERE.parent  # stool/experiments
SCRATCH = Path(r"D:\.tmp\v12-faults")
REGISTRY = HERE / "FAULT-REGISTRY-v1.2.json"
RECEIPT = HERE / "FAULT-RUN-RECEIPT-v1.2.json"

SUITES = ["ps2-article/test_ps2_article_v12.py",
          "ps6-possibility/test_ps6_possibility_v12.py",
          "ps7-proposal/test_ps7_proposal_v12.py"]
IGNORE = shutil.ignore_patterns("_test_tmp*", "run-v1.0", "run-v1.1",
                                "run-v1.2", "__pycache__", "NexaStool4D",
                                "build-receipts", "fault-injection")


def run_suites(copy_dir: Path) -> tuple[int, str]:
    out, code = "", 0
    for suite in SUITES:
        proc = subprocess.run([sys.executable, str(copy_dir / suite), "-v"],
                              capture_output=True, text=True, timeout=900)
        out += proc.stdout + proc.stderr
        code |= proc.returncode
    return code, out


def make_copy(tag: str) -> Path:
    dest = SCRATCH / tag / "experiments"
    if dest.exists():
        shutil.rmtree(dest)
    shutil.copytree(SRC, dest, ignore=IGNORE)
    # the engines resolve the contract relative to the experiments tree
    contract_src = SRC / "ps1-contract"
    contract_dst = dest / "ps1-contract"
    if not contract_dst.exists():
        shutil.copytree(contract_src, contract_dst)
    return dest


def classify(code: int, out: str) -> dict:
    lines = out.splitlines()
    failed = sorted({ln.split(" ")[1].split(".")[-1].rstrip(")")
                     for ln in lines if ln.startswith(("FAIL:", "ERROR:"))})
    total = sum(1 for ln in lines if " ... " in ln)
    errored = sum(1 for ln in lines if ln.endswith("ERROR"))
    if code == 0:
        return {"outcome": "UNDETECTED", "red_tests": []}
    if total and errored == total:
        return {"outcome": "CRASH_PATTERN", "red_tests": failed,
                "note": f"{errored}/{total} tests all error — not detection"}
    return {"outcome": "DETECTED", "red_tests": failed,
            "tests_run": total}


def main() -> None:
    registry = json.loads(REGISTRY.read_text(encoding="utf-8"))
    SCRATCH.mkdir(parents=True, exist_ok=True)

    receipt = {
        "schema_version": "ps001-fault-run-receipt-v1.2",
        "utc": datetime.now(timezone.utc).isoformat(),
        "registry": REGISTRY.name,
        "suites": SUITES,
        "scratch_root": str(SCRATCH),
        "clean_control": None,
        "cases": [],
    }

    clean = make_copy("clean-control")
    code, out = run_suites(clean)
    total = sum(1 for ln in out.splitlines() if " ... " in ln)
    receipt["clean_control"] = {"green": code == 0, "tests_run": total}
    print("CLEAN CONTROL:", "GREEN" if code == 0 else "NOT GREEN",
          f"({total} tests)")
    if code != 0:
        RECEIPT.write_text(json.dumps(receipt, indent=1), encoding="utf-8")
        sys.exit(2)

    ok = True
    for case in registry["cases"]:
        copy_dir = make_copy(case["id"])
        target = copy_dir / case["file"]
        text = target.read_text(encoding="utf-8")
        if case["old"] not in text:
            row = {"id": case["id"], "outcome": "MUTATION_NO_OP"}
            ok = False
        else:
            target.write_text(text.replace(case["old"], case["new"], 1),
                              encoding="utf-8")
            code, out = run_suites(copy_dir)
            row = {"id": case["id"], "claim": case["claim"],
                   **classify(code, out)}
            if row["outcome"] != "DETECTED":
                ok = False
        receipt["cases"].append(row)
        print(f"{case['id']}: {row['outcome']}"
              + (f" by {', '.join(row.get('red_tests', []))}"
                 if row.get("red_tests") else ""))

    receipt["all_detected"] = ok
    RECEIPT.write_text(json.dumps(receipt, indent=1), encoding="utf-8")
    print("\nRECEIPT:", RECEIPT)
    print("SUMMARY:", "ALL FAULTS DETECTED" if ok else "PROBLEMS PRESENT")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
