"""Formal frozen runner for the final bounded Stage 4 supplemental v1.3."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "docs" / "experiments" / "runs"
EXPECTED = {
    "docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.3-SPEC.md": "A8DFE1380C3702C6975FD3977E1975CB8D17233EB83F759D00C56F4A28E1136B",
    "experiments/supp_impl_v1_3.py": "4FEA3C0312153BCCB2661FDD7EFBEC80AA368D54061CF83D97444E6D7F20BE00",
    "experiments/supp_suite_v1_3.py": "E94A0EA160DEB6C833F85335E87816917D1676C522366C95F971CBF1AD9A20FA",
    "experiments/supp_diagnose_v1_3.py": "2920A62909804776C421D8401780301F630CD2420447DE1FB2F1FB11CDF0E198",
    "experiments/supp_impl_v1_2.py": "65BEE8C8F09CD7A579FE0E5C161D8E7FD355A32113770E0A217F254982712778",
    "experiments/supp_suite_v1_2.py": "49E854DA4B66261DAD500DF6241B8538B8971D15FA8B09C4B721B008F6C5EE00",
    "experiments/supp_suite_v1_1.py": "40AE5BBF7F892CD544F10CF23160268D392A75C47486ACBDFC54088B5D463E16",
    "experiments/rerun_stage4_final_suite.py": "BA13546DC9E369B219DA144F9070C52DAB41ED06DD00EE87EA9C99AD05624706",
}
V12_STDOUT = "B16A1501AF68EC7B052053833A4800A3B70D8CA9C13B7B2F786B71D9386815F7"
V11_STDOUT = "95E60377250976BFEFD1CFF75CA2014DAB299E17B71ECAC5BB9DF0DAB060FC0F"


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


def execute(script):
    env = dict(os.environ)
    env.update({"PYTHONDONTWRITEBYTECODE": "1",
                "TEMP": str(ROOT / ".tmp" / "stage4-v1.3"),
                "TMP": str(ROOT / ".tmp" / "stage4-v1.3")})
    Path(env["TEMP"]).mkdir(parents=True, exist_ok=True)
    return subprocess.run([sys.executable, str(ROOT / "experiments" / script)],
                          cwd=str(ROOT), env=env, capture_output=True, check=False)


def process(run):
    return {"returncode": run.returncode, "stderr_bytes": len(run.stderr),
            "stdout_bytes": len(run.stdout), "stdout_sha256": sha(run.stdout),
            "gate_passed": run.returncode == 0 and run.stderr == b""}


def parse(name, run, errors):
    try:
        return json.loads(run.stdout.decode("utf-8"))
    except Exception as exc:
        errors[name] = {"type": type(exc).__name__, "message": str(exc)}
        return None


def main():
    RUNS.mkdir(parents=True, exist_ok=True)
    hashes = {}
    for relative, expected in EXPECTED.items():
        actual = sha((ROOT / relative).read_bytes())
        hashes[relative] = {"expected": expected, "actual": actual, "match": expected == actual}

    first = execute("supp_suite_v1_3.py")
    second = execute("supp_suite_v1_3.py")
    v12 = execute("supp_suite_v1_2.py")
    v11 = execute("supp_suite_v1_1.py")
    detection = execute("supp_diagnose_v1_3.py")
    regression = execute("rerun_stage4_final_suite.py")
    errors = {}
    first_json = parse("first", first, errors)
    detection_json = parse("detection", detection, errors)
    regression_json = parse("regression", regression, errors)

    gates = {
        "source_hashes": all(item["match"] for item in hashes.values()),
        "v1_3_process_and_19_assertions": (
            first.returncode == second.returncode == 0 and first.stderr == second.stderr == b""
            and first_json is not None and first_json["totals"] == {"rows": 19, "passed": 19, "failed": 0}),
        "v1_3_original_stdout_byte_identical": first.stdout == second.stdout,
        "v1_2_exact_stdout_reproduced": (
            v12.returncode == 0 and v12.stderr == b"" and sha(v12.stdout) == V12_STDOUT),
        "v1_1_exact_stdout_reproduced": (
            v11.returncode == 0 and v11.stderr == b"" and sha(v11.stdout) == V11_STDOUT),
        "detection_power_6_of_6_zero_crashes": (
            detection.returncode == 0 and detection.stderr == b"" and detection_json is not None
            and detection_json["gate_passed"] is True
            and detection_json["totals"] == {"faults": 6, "detected": 6,
                                               "undetected": 0, "crashes": 0}),
        "authoritative_e1_e7_unchanged_7_of_7": (
            regression.returncode == 0 and regression.stderr == b"" and regression_json is not None
            and regression_json["overall_pass"] is True
            and len(regression_json["results"]) == 7
            and all(item["historical_output_byte_identical"] for item in regression_json["results"])),
    }
    overall = all(gates.values()) and not errors
    (RUNS / "SUPP-RUN-4-output.json").write_bytes(first.stdout)
    (RUNS / "SUPP-RUN-4-detection-power.json").write_bytes(detection.stdout)
    package = {
        "run": "SUPP-RUN-4", "specification": "docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.3-SPEC.md",
        "source_hashes": hashes, "runner_sha256": sha(Path(__file__).read_bytes()),
        "processes": {"suite_first": process(first), "suite_second": process(second),
                      "v1_2_carry_forward": process(v12), "v1_1_carry_forward": process(v11),
                      "detection": process(detection), "authoritative_regression": process(regression)},
        "gates": gates, "parse_errors": errors,
        "v1_3_totals": None if first_json is None else first_json["totals"],
        "detection_totals": None if detection_json is None else detection_json["totals"],
        "authoritative_regression": None if regression_json is None else {
            "overall_pass": regression_json["overall_pass"],
            "experiments": [{"experiment": item["experiment"], "pass": item["pass"],
                             "historical_output_byte_identical": item["historical_output_byte_identical"]}
                            for item in regression_json["results"]]},
        "overall_pass": overall,
        "boundary": "Bounded apparatus hardening only; no design adequacy, human, scale, physical, compliance, certification or airworthiness claim.",
    }
    data = (json.dumps(package, indent=2, sort_keys=True) + "\n").encode("utf-8")
    (RUNS / "SUPP-RUN-4-package.json").write_bytes(data)
    print(data.decode("utf-8"), end="")
    return 0 if overall else 1


if __name__ == "__main__":
    raise SystemExit(main())
