"""Retained L0+L1 mutation driver v1.1 (C++ guards, per-case filter).

Usage:
  python fault_driver_l0.py case <ID>   run one registry case
  python fault_driver_l0.py finalize    clean rebuild + rerun, close receipt

Per case: byte-backup the target source, apply the mutation, rebuild the
editor module, run the 9 custody tests headless, classify, byte-restore the
source (sha-verified), append the result to the receipt. DETECTED iff the
mutated build compiled, all 9 tests completed (a crash/abort is never
detection), every expected test reported Result={Fail}, and no unexpected
test failed. All logs on D: only.
"""

from __future__ import annotations

import hashlib
import json
import re
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent          # .../ps8-experience/fault-injection-L0
PS8 = HERE.parent                               # .../ps8-experience
REGISTRY = HERE / "FAULT-REGISTRY-L0123-v1.2.json"
RECEIPT = HERE / "FAULT-RUN-RECEIPT-L0123-v1.2.json"
OUTPUTS = HERE / "outputs-v1.2"
SCRATCH = Path(r"D:\.tmp\ps8-l01-faults")

UPROJECT = PS8 / "NexaStool4D" / "NexaStool4D.uproject"
BUILD_BAT = Path(r"E:\dekstop application\software\UE_5.8\Engine\Build"
                 r"\BatchFiles\Build.bat")
EDITOR_CMD = Path(r"E:\dekstop application\software\UE_5.8\Engine\Binaries"
                  r"\Win64\UnrealEditor-Cmd.exe")

RESULT_RE = re.compile(
    r"Test Completed\. Result=\{(\w+)\} Name=\{(\w+)\}")


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def load_receipt() -> dict:
    if RECEIPT.exists():
        return json.loads(RECEIPT.read_text(encoding="utf-8"))
    return {"schema_version": "ps8-l0123-fault-run-receipt-v1.2",
            "registry_sha256": sha(REGISTRY.read_bytes()),
            "driver_sha256": sha(Path(__file__).read_bytes()),
            "cases": [], "clean_control": None}


def save_receipt(receipt: dict) -> None:
    receipt["utc_last_update"] = datetime.now(timezone.utc).isoformat()
    RECEIPT.write_text(json.dumps(receipt, indent=1), encoding="utf-8")


def build(log_name: str) -> tuple[bool, str]:
    log = SCRATCH / f"{log_name}-ubt.log"
    proc = subprocess.run(
        [str(BUILD_BAT), "NexaStool4DEditor", "Win64", "Development",
         f"-project={UPROJECT}", "-waitmutex", f"-Log={log}"],
        capture_output=True, text=True, timeout=1200)
    return proc.returncode == 0, proc.stdout[-600:]


def run_tests(log_name: str, test_filter: str) -> tuple[dict, Path]:
    log = SCRATCH / f"{log_name}-automation.log"
    subprocess.run(
        [str(EDITOR_CMD), str(UPROJECT),
         f"-ExecCmds=Automation RunTests {test_filter}; Quit",
         "-unattended", "-nosplash", "-nullrhi", "-nop4",
         f"-abslog={log}"],
        capture_output=True, text=True, timeout=1200)
    text = log.read_text(encoding="utf-8", errors="replace") \
        if log.exists() else ""
    results = {name: outcome for outcome, name in RESULT_RE.findall(text)}
    return results, log


def run_case(case_id: str) -> int:
    registry = json.loads(REGISTRY.read_text(encoding="utf-8"))
    case = next((c for c in registry["cases"] if c["id"] == case_id), None)
    if case is None:
        print(f"unknown case: {case_id}")
        return 2
    SCRATCH.mkdir(parents=True, exist_ok=True)
    OUTPUTS.mkdir(exist_ok=True)

    target = PS8 / case["file"]
    original = target.read_bytes()
    original_sha = sha(original)
    text = original.decode("utf-8")
    if case["old"] not in text:
        print(f"{case_id}: MUTATION_NO_OP (pattern not found)")
        return 1
    row = {"id": case_id, "claim": case["claim"], "file": case["file"],
           "source_sha256_before": original_sha}
    try:
        target.write_bytes(
            text.replace(case["old"], case["new"], 1).encode("utf-8"))
        row["source_sha256_mutated"] = sha(target.read_bytes())
        built, build_tail = build(case_id)
        row["build_succeeded"] = built
        if not built:
            row["outcome"] = "BUILD_FAILED"
            print(f"{case_id}: BUILD_FAILED\n{build_tail}")
        else:
            results, log = run_tests(case_id, case["filter"])
            out_copy = OUTPUTS / f"{case_id}.log"
            out_copy.write_text(
                log.read_text(encoding="utf-8", errors="replace"),
                encoding="utf-8")
            row["output_file"] = out_copy.name
            row["output_sha256"] = sha(out_copy.read_bytes())
            row["results"] = results
            expected = set(case["expected_fail_tests"])
            failed = {n for n, r in results.items() if r == "Fail"}
            total = case["total_tests"]
            problems = []
            if len(results) != total:
                problems.append(
                    f"only {len(results)}/{total} tests completed "
                    f"(crash/abort is never detection)")
            if not expected <= failed:
                problems.append(
                    f"expected tests did not fail: {sorted(expected - failed)}")
            unexpected = failed - expected
            if unexpected:
                problems.append(
                    f"unexpected failures (collateral, review): "
                    f"{sorted(unexpected)}")
            row["expected_fail_tests"] = sorted(expected)
            row["outcome"] = "DETECTED" if not problems else "NOT_DETECTED"
            if problems:
                row["problems"] = problems
            print(f"{case_id}: {row['outcome']}"
                  + (f" ({'; '.join(problems)})" if problems else
                     f" by {sorted(failed)}"))
    finally:
        target.write_bytes(original)
        row["source_restored"] = (sha(target.read_bytes()) == original_sha)
    receipt = load_receipt()
    receipt["cases"] = [c for c in receipt["cases"] if c["id"] != case_id]
    receipt["cases"].append(row)
    save_receipt(receipt)
    return 0 if row.get("outcome") == "DETECTED" and row["source_restored"] \
        else 1


def finalize() -> int:
    SCRATCH.mkdir(parents=True, exist_ok=True)
    built, build_tail = build("finalize")
    if not built:
        print("FINALIZE BUILD FAILED\n" + build_tail)
        return 1
    results, log = run_tests("finalize", "NexaStool4D")
    out_copy = OUTPUTS / "finalize-clean.log"
    out_copy.write_text(log.read_text(encoding="utf-8", errors="replace"),
                        encoding="utf-8")
    green = (len(results) == 21
             and all(r == "Success" for r in results.values()))
    receipt = load_receipt()
    receipt["clean_control"] = {
        "filter": "NexaStool4D",
        "tests_completed": len(results), "all_success": green,
        "results": results, "output_file": out_copy.name,
        "output_sha256": sha(out_copy.read_bytes())}
    receipt["all_detected"] = green and bool(receipt["cases"]) and all(
        c.get("outcome") == "DETECTED" and c.get("source_restored")
        for c in receipt["cases"])
    save_receipt(receipt)
    print(f"clean control: {len(results)}/21 completed, "
          f"all_success={green}")
    print("ALL DETECTED:", receipt["all_detected"])
    return 0 if receipt["all_detected"] else 1


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "case":
        sys.exit(run_case(sys.argv[2]))
    if len(sys.argv) >= 2 and sys.argv[1] == "finalize":
        sys.exit(finalize())
    print(__doc__)
    sys.exit(2)
