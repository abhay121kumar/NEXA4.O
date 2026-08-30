"""Stage 10 gap run harness for the frozen v1.1 route.

Owner-authorized execution (29 August 2026). This harness contains no gap
semantics of its own: every outcome comes from the frozen ``gap_engine_v11.py``
driven by the frozen ``GAP-CONTRACT-v1.1.json``. Before running it:

1. reverifies every frozen control file against ``STAGE10-CONTROLS-FREEZE-v1.1.json``
   (per-file bytes + SHA-256 and the aggregate recipe), failing closed;
2. reverifies every contract input file (bytes + SHA-256), failing closed;
3. runs the frozen detection suite and requires every test to pass;
4. writes a run-start receipt binding the freeze hash before any engine call.

Outputs land in ``run-v1.1/`` as new files only. Nothing frozen is modified.
"""

from __future__ import annotations

import hashlib
import importlib.util
import json
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]  # repository root: D:\personal project\NEXA-4
FREEZE_PATH = HERE / "STAGE10-CONTROLS-FREEZE-v1.1.json"
CONTRACT_PATH = HERE / "GAP-CONTRACT-v1.1.json"
ENGINE_PATH = HERE / "gap_engine_v11.py"
RUN_DIR = HERE / "run-v1.1"


class RunRefused(SystemExit):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def utc_now() -> str:
    return datetime.now(timezone.utc).isoformat().replace("+00:00", "Z")


def refuse(reason: str) -> None:
    print(f"RUN REFUSED (fail closed): {reason}")
    raise RunRefused(2)


def verify_freeze() -> dict:
    freeze = json.loads(FREEZE_PATH.read_text(encoding="utf-8"))
    aggregate = b""
    for row in freeze["files"]:
        path = ROOT / row["path"]
        if not path.is_file():
            refuse(f"frozen control missing: {row['path']}")
        data = path.read_bytes()
        digest = hashlib.sha256(data).hexdigest().upper()
        if len(data) != row["bytes"] or digest != row["sha256"]:
            refuse(f"frozen control differs from freeze manifest: {row['path']}")
        aggregate += (row["path"].encode() + b"\x00" + str(len(data)).encode()
                      + b"\x00" + digest.encode() + b"\n")
    if hashlib.sha256(aggregate).hexdigest().upper() != freeze["aggregate_sha256"]:
        refuse("freeze aggregate mismatch")
    return freeze


def verify_inputs(contract: dict) -> dict[str, dict]:
    verified = {}
    for name, spec in contract["inputs"].items():
        path = ROOT / spec["path"]
        if not path.is_file():
            refuse(f"contract input missing: {spec['path']}")
        data = path.read_bytes()
        digest = hashlib.sha256(data).hexdigest().upper()
        if len(data) != spec["bytes"] or digest != spec["sha256"]:
            refuse(f"contract input differs from frozen hash: {spec['path']}")
        verified[name] = {"path": spec["path"], "bytes": len(data), "sha256": digest}
    return verified


def run_detection_suite() -> dict:
    proc = subprocess.run(
        [sys.executable, "-B", "-m", "unittest", "discover", "-s", str(HERE),
         "-p", "test_gap_engine_v11.py", "-v"],
        capture_output=True, text=True, cwd=str(ROOT))
    combined = proc.stdout + proc.stderr
    ran_line = next((ln for ln in combined.splitlines() if ln.startswith("Ran ")), "")
    ok = proc.returncode == 0 and combined.rstrip().endswith("OK")
    if not ok:
        refuse(f"detection suite did not pass cleanly: rc={proc.returncode}")
    return {"return_code": proc.returncode, "summary": ran_line, "status": "OK"}


def main() -> None:
    freeze = verify_freeze()
    freeze_file_sha = sha256_file(FREEZE_PATH)
    contract = json.loads(CONTRACT_PATH.read_text(encoding="utf-8"))
    inputs = verify_inputs(contract)
    suite = run_detection_suite()

    RUN_DIR.mkdir(exist_ok=False)  # a rerun must be a new versioned route, not a overwrite

    start_receipt = {
        "schema_version": "stage10-run-start-receipt-v1.1",
        "run_start_utc": utc_now(),
        "authorization": "owner authorization of 29 August 2026: AUTHORIZE STAGE 10 EXECUTION (frozen v1.1 route only)",
        "controls_freeze_path": "experiments/stage10/gap/v1.1/STAGE10-CONTROLS-FREEZE-v1.1.json",
        "controls_freeze_file_sha256": freeze_file_sha,
        "controls_freeze_aggregate_sha256": freeze["aggregate_sha256"],
        "frozen_controls_verified": len(freeze["files"]),
        "contract_inputs_verified": len(inputs),
        "verification_failures": 0,
        "detection_suite": suite,
        "runner_sha256": sha256_file(Path(__file__).resolve()),
        "inputs": inputs,
    }
    start_path = RUN_DIR / "RUN-START-RECEIPT-v1.1.json"
    start_path.write_text(json.dumps(start_receipt, indent=2) + "\n", encoding="utf-8")

    spec = importlib.util.spec_from_file_location("gap_engine_v11", ENGINE_PATH)
    engine = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(engine)

    reality = engine.load_json(ROOT / contract["inputs"]["run2_typed_reality"]["path"])
    capability = engine.load_json(ROOT / contract["inputs"]["capability_reality_v06"]["path"])

    outcome = engine.run(contract, reality, capability)

    state = {
        "schema_version": "stage10-gap-state-v1.1",
        "generated_at_utc": utc_now(),
        "contract_sha256": sha256_file(CONTRACT_PATH),
        "engine_sha256": sha256_file(ENGINE_PATH),
        "controls_freeze_file_sha256": freeze_file_sha,
        "controls_freeze_aggregate_sha256": freeze["aggregate_sha256"],
        "run_start_receipt_sha256": sha256_file(start_path),
        "promoted_reality_input": inputs["run2_typed_reality"],
        "results": outcome["results"],
        "outcome_counts": outcome["outcome_counts"],
        "boundaries": [
            "every result is bounded to the frozen contract mapping and admitted inputs",
            "no reality dimension may or did produce GAP_ESTABLISHED",
            "R2A-009, R2A-010 and R2A-011 remain undetermined states, not absence claims",
            "no downstream stage is started by this run",
        ],
    }
    state_path = RUN_DIR / "GAP-STATE-v1.1.json"
    state_path.write_text(json.dumps(state, indent=2) + "\n", encoding="utf-8")

    manifest = {
        "schema_version": "stage10-run-manifest-v1.1",
        "completed_utc": utc_now(),
        "status": "RUN_COMPLETE",
        "run_start_receipt": {"path": "experiments/stage10/gap/v1.1/run-v1.1/RUN-START-RECEIPT-v1.1.json",
                              "sha256": sha256_file(start_path)},
        "gap_state": {"path": "experiments/stage10/gap/v1.1/run-v1.1/GAP-STATE-v1.1.json",
                      "bytes": state_path.stat().st_size,
                      "sha256": sha256_file(state_path)},
        "outcome_counts": outcome["outcome_counts"],
        "stage10_closed": False,
        "downstream_authorized": False,
    }
    manifest_path = RUN_DIR / "RUN-MANIFEST-v1.1.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    print("STAGE 10 RUN COMPLETE")
    print(json.dumps(outcome["outcome_counts"], indent=1))
    for did, row in outcome["results"].items():
        print(f"{did}: {row['outcome']} -- {row['reason']}")
    print("gap state sha256:", manifest["gap_state"]["sha256"])


if __name__ == "__main__":
    main()
