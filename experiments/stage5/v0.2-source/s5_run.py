"""Stage 5 formal runner.

Process gate, carried forward from the Stage 4 corrections (R11/C10):
  * the aggregate suite runs twice and the ORIGINAL stdout byte streams must match;
  * BOTH exit codes must be 0 and BOTH stderr streams must be empty;
  * the detection-power check must report every fault detected by a red check with
    zero crashes;
  * the locked charter and roadmap hashes must be unchanged.

Writes only inside the project directory.
"""

from __future__ import annotations

from hashlib import sha256
import json
import os
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
STAGE5 = ROOT / "experiments" / "stage5"
OUT = ROOT / "docs" / "architecture" / "stage-5" / "v0.2"

LOCKED = (
    ("docs/charter/FOUNDING-CHARTER.md",
     "3B6483B467B88D9CB061D252E6B19B2261C7067174BFD189B135713E8901F8D1"),
    ("docs/charter/EXECUTION-ROADMAP.md",
     "A369ADAA0C3B1C0B10262153B5B7489638FDCA88D51EC9B710C5099365EC4095"),
)


def digest_bytes(payload: bytes) -> str:
    return sha256(payload).hexdigest().upper()


def digest_file(path: Path) -> str:
    return digest_bytes(path.read_bytes())


def run(script: str):
    env = dict(os.environ)
    project_tmp = ROOT / ".tmp"
    project_tmp.mkdir(parents=True, exist_ok=True)
    env["TEMP"] = str(project_tmp)
    env["TMP"] = str(project_tmp)
    return subprocess.run([sys.executable, str(STAGE5 / script)], cwd=STAGE5,
                          capture_output=True, check=False, env=env)


def source_fingerprints() -> dict:
    return {path.name: digest_file(path) for path in sorted(STAGE5.glob("*.py"))}


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)

    locked_before = {relative: {"expected": expected,
                                "actual": digest_file(ROOT / relative),
                                "matches": digest_file(ROOT / relative) == expected}
                     for relative, expected in LOCKED}
    source_before = source_fingerprints()

    first = run("s5_all.py")
    second = run("s5_all.py")
    exit_codes = [first.returncode, second.returncode]
    stderr_lengths = [len(first.stderr), len(second.stderr)]
    byte_identical = first.stdout == second.stdout

    faults = run("s5_faults.py")
    try:
        fault_document = json.loads(faults.stdout.decode("utf-8"))
    except (json.JSONDecodeError, UnicodeDecodeError):
        fault_document = {"error": "detection-power output was not JSON"}
    detection_ok = (faults.returncode == 0 and len(faults.stderr) == 0
                    and fault_document.get("faults_injected", 0) > 0
                    and fault_document.get("faults_detected")
                    == fault_document.get("faults_injected")
                    and not fault_document.get("faults_that_crashed")
                    and not fault_document.get("undetected_faults"))

    try:
        result = json.loads(first.stdout.decode("utf-8"))
        gates = result["gates"]
        all_gates = result["all_gates_passed"]
    except (json.JSONDecodeError, UnicodeDecodeError, KeyError):
        gates, all_gates = None, False

    links = run("s5_verify_links.py")
    try:
        link_document = json.loads(links.stdout.decode("utf-8"))
    except (json.JSONDecodeError, UnicodeDecodeError):
        link_document = {"verification_passed": False,
                         "error": "link-verification output was not JSON"}
    links_ok = links.returncode == 0 and not links.stderr and link_document.get("verification_passed")

    source_after = source_fingerprints()
    sources_unchanged = source_before == source_after
    locked_after = {relative: {"expected": expected,
                               "actual": digest_file(ROOT / relative),
                               "matches": digest_file(ROOT / relative) == expected}
                    for relative, expected in LOCKED}
    locked_ok = all(row["matches"] for row in locked_before.values()) \
        and all(row["matches"] for row in locked_after.values())

    if exit_codes != [0, 0] or stderr_lengths != [0, 0]:
        verdict = "invalid"
        reason = ("process gate failed: exit codes %s, stderr byte counts %s"
                  % (exit_codes, stderr_lengths))
    elif not byte_identical:
        verdict = "invalid"
        reason = "two runs were not byte-identical over the original stdout streams"
    elif not detection_ok:
        verdict = "invalid"
        reason = "detection-power gate failed; every fault must turn a named check red"
    elif not sources_unchanged:
        verdict = "invalid"
        reason = "Stage 5 source changed while the run was executing"
    elif not locked_ok:
        verdict = "invalid"
        reason = "a locked charter or roadmap SHA-256 did not match its pinned value"
    elif not links_ok:
        verdict = "invalid"
        reason = "relative-link and locked-file verification failed"
    elif all_gates:
        verdict = "pass"
        reason = "every Stage 5 gate passed and the checks were shown able to fail"
    else:
        verdict = "fail"
        reason = "at least one Stage 5 gate did not pass"

    package = {
        "stage": "stage-5",
        "run_verdict": verdict,
        "reason": reason,
        "baseline": "v0.2-corrective",
        "locked_files_before": locked_before,
        "locked_files_after": locked_after,
        "locked_files_unchanged_during_run": locked_before == locked_after,
        "source_sha256_before": source_before,
        "source_sha256_after": source_after,
        "source_unchanged_during_run": sources_unchanged,
        "process_gate": {"runs": 2, "exit_codes": exit_codes,
                         "both_exit_zero": exit_codes == [0, 0],
                         "stderr_byte_counts": stderr_lengths,
                         "both_stderr_empty": stderr_lengths == [0, 0]},
        "determinism": {"basis": "original stdout byte stream, text mode disabled",
                        "byte_identical": byte_identical,
                        "first_sha256": digest_bytes(first.stdout),
                        "second_sha256": digest_bytes(second.stdout)},
        "gates": gates,
        "detection_power": {
            "gate_passed": detection_ok,
            "faults_injected": fault_document.get("faults_injected"),
            "faults_detected": fault_document.get("faults_detected"),
            "crashed": fault_document.get("faults_that_crashed"),
            "undetected": fault_document.get("undetected_faults"),
            "families_covered": fault_document.get("families_covered"),
        },
        "link_verification": {"passed": bool(links_ok),
                              "exit_code": links.returncode,
                              "stderr_bytes": len(links.stderr),
                              "document": link_document},
        "artifacts": {
            "machine_result": "docs/architecture/stage-5/v0.2/STAGE-5-MACHINE-RESULT.json",
            "detection_power": "docs/architecture/stage-5/v0.2/STAGE-5-DETECTION-POWER.json",
            "link_verification": "docs/architecture/stage-5/v0.2/STAGE-5-LINK-VERIFY.json",
        },
        "bounded_interpretation":
            "A pass records that the Stage 5 specification is internally consistent, "
            "fully traced, and checkable. It selects no technology or domain, "
            "implements nothing, and establishes no human, scale, concurrency, "
            "certification or exchange property.",
    }

    # v0.1 artifacts are historical and never overwritten by a corrective run.
    (OUT / "STAGE-5-MACHINE-RESULT.json").write_bytes(first.stdout)
    (OUT / "STAGE-5-DETECTION-POWER.json").write_bytes(faults.stdout)
    (OUT / "STAGE-5-LINK-VERIFY.json").write_bytes(links.stdout)
    (OUT / "STAGE-5-RUN-PACKAGE.json").write_text(
        json.dumps(package, indent=2, sort_keys=True), encoding="utf-8", newline="\n")

    # Generated baseline documents are part of the run, not a manual afterthought.
    # The emitter reads the just-written machine result and package, then links are
    # checked again over the emitted documents as well as the retained history.
    emitted = run("s5_emit.py")
    completion = run("s5_completion_audit.py")
    (OUT / "STAGE-5-COMPLETION-AUDIT.json").write_bytes(completion.stdout)
    links_after_emit = run("s5_verify_links.py")
    try:
        link_document_after_emit = json.loads(links_after_emit.stdout.decode("utf-8"))
    except (json.JSONDecodeError, UnicodeDecodeError):
        link_document_after_emit = {"verification_passed": False,
                                    "error": "post-emission link output was not JSON"}
    emission_ok = emitted.returncode == 0 and not emitted.stderr
    links_after_emit_ok = (links_after_emit.returncode == 0 and not links_after_emit.stderr
                           and link_document_after_emit.get("verification_passed"))
    try:
        completion_document = json.loads(completion.stdout.decode("utf-8"))
    except (json.JSONDecodeError, UnicodeDecodeError):
        completion_document = {"all_passed": False,
                               "error": "completion-audit output was not JSON"}
    completion_ok = (completion.returncode == 0 and not completion.stderr
                     and completion_document.get("all_passed"))
    source_final = source_fingerprints()
    sources_unchanged_through_emission = source_before == source_final
    if verdict == "pass" and not sources_unchanged_through_emission:
        verdict, reason = "invalid", "Stage 5 source changed before document emission completed"
    elif verdict == "pass" and not emission_ok:
        verdict, reason = "invalid", "machine-result document emission failed"
    elif verdict == "pass" and not links_after_emit_ok:
        verdict, reason = "invalid", "post-emission relative-link verification failed"
    elif verdict == "pass" and not completion_ok:
        verdict, reason = "invalid", "current-baseline completion audit failed"
    package["run_verdict"] = verdict
    package["reason"] = reason
    package["source_sha256_after"] = source_final
    package["source_unchanged_during_run"] = sources_unchanged_through_emission
    package["document_emission"] = {"passed": bool(emission_ok),
                                    "exit_code": emitted.returncode,
                                    "stderr_bytes": len(emitted.stderr)}
    package["link_verification"] = {"passed": bool(links_after_emit_ok),
                                    "exit_code": links_after_emit.returncode,
                                    "stderr_bytes": len(links_after_emit.stderr),
                                    "document": link_document_after_emit}
    package["completion_audit"] = {"passed": bool(completion_ok),
                                    "exit_code": completion.returncode,
                                    "stderr_bytes": len(completion.stderr),
                                    "document": completion_document}
    package["artifacts"]["completion_audit"] = \
        "docs/architecture/stage-5/v0.2/STAGE-5-COMPLETION-AUDIT.json"
    (OUT / "STAGE-5-LINK-VERIFY.json").write_bytes(links_after_emit.stdout)
    (OUT / "STAGE-5-COMPLETION-AUDIT.json").write_bytes(completion.stdout)
    (OUT / "STAGE-5-RUN-PACKAGE.json").write_text(
        json.dumps(package, indent=2, sort_keys=True), encoding="utf-8", newline="\n")
    print(json.dumps({k: package[k] for k in
                      ("run_verdict", "reason", "process_gate", "determinism",
                       "gates", "detection_power", "locked_files_after",
                       "source_unchanged_during_run", "document_emission",
                       "link_verification", "completion_audit")},
                     indent=2, sort_keys=True))
    return 0 if verdict == "pass" else 1


if __name__ == "__main__":
    raise SystemExit(main())
