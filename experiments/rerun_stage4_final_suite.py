"""Rerun the seven authoritative Stage 4 scripts and detect regression.

Each script rewrites its historical output path. This runner verifies the script
and output hashes before execution, requires exit code zero, and requires the
output bytes to return to exactly the same approved hash afterward.
"""

from __future__ import annotations

from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys
from time import perf_counter


ROOT = Path(__file__).resolve().parents[1]

RUNS = [
    {
        "experiment": "E1",
        "script": "experiments/e1_representation_run3.py",
        "script_sha256": "c905780d719b86fa8133098b56128c4577128111dc86d4056083997375b9f02d",
        "output": "docs/experiments/runs/E1-RUN-3-output.txt",
        "output_sha256": "4f9726e1981f1a7eaa3b71a6754869d4b849aad0b3ef9d568110f3cf851604fd",
    },
    {
        "experiment": "E2",
        "script": "experiments/e2_conflicts_run3.py",
        "script_sha256": "b52d1ef12b5889c862cffac38ebe3e11a944905fdfc784c50864da8e3d3413bb",
        "output": "docs/experiments/runs/E2-RUN-3-output.txt",
        "output_sha256": "277d4eb2bb065696194327d8bb1b5cf79302fad7c0e492220e7200a20d248e31",
    },
    {
        "experiment": "E3",
        "script": "experiments/e3_epistemic_run3.py",
        "script_sha256": "185ca0c1d9329f3ffa4a4fb43ed2b8efa6caf17a0cd06c14133d55428c29cf0e",
        "output": "docs/experiments/runs/E3-RUN-3-output.txt",
        "output_sha256": "571fde8b3022056610cb109d7077acdd4dffee7970e0526ff3ea264ca4c39537",
    },
    {
        "experiment": "E4",
        "script": "experiments/e4_reconciliation_run4.py",
        "script_sha256": "33952aaaa9708d9b5b35098824dcc1eabb0c6038384061fcf335bc37eb31a388",
        "output": "docs/experiments/runs/E4-RUN-4-output.txt",
        "output_sha256": "a16c66096c0ac0f6b4294fc0ebef7056487ea0cc0ee69b4aec2cf86fa5a4bfb1",
    },
    {
        "experiment": "E5",
        "script": "experiments/e5_change_identity_run2.py",
        "script_sha256": "010ca1c1140cbe13f1297a1c9e29d176e7c3ecfd6c9178ab0d19ab6c65d89739",
        "output": "docs/experiments/runs/E5-RUN-2-output.txt",
        "output_sha256": "edd7c53cfa895912ad91895463fa8ff4334d29c2b507632d3bf2eaa1930c990e",
    },
    {
        "experiment": "E6",
        "script": "experiments/e6_interaction_run2.py",
        "script_sha256": "e1e09f3170ae87184a9804736fc7c115fbec804b8f0b0a6a26ed08df80fc5f23",
        "output": "docs/experiments/runs/E6-RUN-2-output.txt",
        "output_sha256": "d75a113a9113c445781e77129ae12e76d5b6ce84ff28768bca984cbebb628e10",
    },
    {
        "experiment": "E7",
        "script": "experiments/e7_capability_run2.py",
        "script_sha256": "cfbfe57f0d8e44fb2b9ecabe3c6a278174b6b5fc1346d92049e146410f73404f",
        "output": "docs/experiments/runs/E7-RUN-2-output.txt",
        "output_sha256": "0c51b4225112dad65d8468285ce81776571cff2edcedee93e0c93eb8777c0ce9",
    },
]


def digest(path: Path) -> str:
    h = sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def main() -> int:
    results = []
    for item in RUNS:
        script_path = ROOT / item["script"]
        output_path = ROOT / item["output"]
        script_before = digest(script_path)
        output_before = digest(output_path)
        started = perf_counter()
        completed = subprocess.run(
            [sys.executable, str(script_path)],
            cwd=ROOT,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
        elapsed_ms = round((perf_counter() - started) * 1000, 3)
        script_after = digest(script_path)
        output_after = digest(output_path)
        stdout_bytes = completed.stdout.encode("utf-8")
        stderr_bytes = completed.stderr.encode("utf-8")
        passed = (
            script_before == item["script_sha256"]
            and script_after == item["script_sha256"]
            and output_before == item["output_sha256"]
            and output_after == item["output_sha256"]
            and completed.returncode == 0
        )
        results.append({
            "experiment": item["experiment"],
            "pass": passed,
            "exit_code": completed.returncode,
            "script_sha256_before": script_before,
            "script_sha256_after": script_after,
            "script_expected_sha256": item["script_sha256"],
            "output_sha256_before": output_before,
            "output_sha256_after": output_after,
            "output_expected_sha256": item["output_sha256"],
            "historical_output_byte_identical": output_before == output_after == item["output_sha256"],
            "stdout_line_count": len(completed.stdout.splitlines()),
            "stdout_sha256": sha256(stdout_bytes).hexdigest(),
            "stderr_line_count": len(completed.stderr.splitlines()),
            "stderr_sha256": sha256(stderr_bytes).hexdigest(),
            "elapsed_ms": elapsed_ms,
        })
    overall = all(result["pass"] for result in results)
    print(json.dumps({
        "suite": "stage4-authoritative-regression-rerun",
        "date": "2026-08-08",
        "overall_pass": overall,
        "results": results,
        "interpretation": "All seven bounded verdicts reproduced only if every row passes; no global claim follows.",
    }, indent=2, sort_keys=True))
    return 0 if overall else 1


if __name__ == "__main__":
    raise SystemExit(main())
