from __future__ import annotations

import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent
PROJECT_ROOT = ROOT.parents[3]
OUT = ROOT / "PREFLIGHT-RESULT-v0.4.json"


def run(command: list[str]) -> dict[str, object]:
    completed = subprocess.run(command, cwd=PROJECT_ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace")
    return {"command": command, "exit_code": completed.returncode, "stdout": completed.stdout.strip(), "stderr": completed.stderr.strip()}


preflight = run([
    sys.executable, "-B", str(ROOT / "stage9_preflight.py"),
    "--rules", str(ROOT / "P5-GRADE-RULES-v0.4.json"),
    "--fixture", str(ROOT / "fixtures/injected-faults-v0.4.json"),
    "--grader-fixture", str(ROOT / "fixtures/grader-injected-faults-v0.4.json"),
    "--artifact-root", str(PROJECT_ROOT),
])
erasure = run([
    sys.executable, "-B", str(ROOT / "domain_erasure_v04.py"),
    "--project-root", str(PROJECT_ROOT),
    "--policy", str(ROOT / "DOMAIN-ERASURE-POLICY-v0.4.json"),
])
tests = [
    run([sys.executable, "-B", str(ROOT / "test_stage9_preflight.py")]),
    run([sys.executable, "-B", str(ROOT / "test_domain_erasure_v04.py")]),
    run([sys.executable, "-B", str(PROJECT_ROOT / "experiments/stage9/recorded-reality/test_lane_a_grounding_v04.py")]),
    run([sys.executable, "-B", str(PROJECT_ROOT / "experiments/stage9/recorded-reality/test_lane_b_inventory_v04.py")]),
    run([
        sys.executable, "-B", "-m", "unittest", "discover",
        "-s", str(ROOT / "fixtures/grader"), "-p", "synthetic_test.py", "-v",
    ]),
]
commands = [preflight, erasure, *tests]
if any(item["exit_code"] != 0 for item in commands):
    raise SystemExit(f"v0.4 preflight command failed: {[item['command'][-1] for item in commands if item['exit_code'] != 0]}")
preflight_doc = json.loads(str(preflight["stdout"]))
erasure_doc = json.loads(str(erasure["stdout"]))
test_counts = []
for item in tests:
    match = re.search(r"Ran (\d+) tests?", str(item["stderr"]) + "\n" + str(item["stdout"]))
    if not match:
        raise SystemExit("test count not found")
    test_counts.append(int(match.group(1)))
result = {
    "schema_version": "stage9-preflight-result-v0.4",
    "status": "PASS",
    "generic_faults_red": preflight_doc["fault_detector"]["named_red_checks"],
    "grader_cases": preflight_doc["grader"]["cases"],
    "grader_cases_matched": preflight_doc["grader"]["matched"],
    "domain_erasure": {
        "status": erasure_doc["status"],
        "forbidden_terms": erasure_doc["forbidden_terms"],
        "universal_contract_files_checked": erasure_doc["universal_contract_files_checked"],
        "declared_sample_population_files_checked": erasure_doc["declared_sample_population_files_checked"],
    },
    "test_counts": {
        "grader_preflight": test_counts[0],
        "domain_erasure": test_counts[1],
        "lane_a_grounding": test_counts[2],
        "lane_b_inventory": test_counts[3],
        "synthetic_positive": test_counts[4],
        "total": sum(test_counts),
    },
    "commands": [{"exit_code": item["exit_code"]} for item in commands],
    "required_red_reasons": sorted({
        check["observed"].get("reason_code") for check in preflight_doc["grader"]["checks"]
        if check["observed"].get("reason_code")
    }),
    "awarded_grades_in_positive_controls": sorted({
        check["observed"].get("grade") for check in preflight_doc["grader"]["checks"]
        if check["observed"].get("grade")
    }),
}
OUT.write_bytes((json.dumps(result, indent=2, sort_keys=True) + "\n").encode("utf-8"))
print(json.dumps({
    "status": result["status"],
    "tests": result["test_counts"]["total"],
    "grader_cases": result["grader_cases_matched"],
    "domain_erasure": result["domain_erasure"]["status"],
    "sha256": hashlib.sha256(OUT.read_bytes()).hexdigest().upper(),
}, sort_keys=True))
