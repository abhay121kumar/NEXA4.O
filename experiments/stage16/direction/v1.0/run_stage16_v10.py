"""Stage 16 direction run harness (frozen v1.0 route).

Fail-closed order: freeze verify -> input verify -> detection-suite gate ->
run-start receipt -> direction determination -> independent recomputation ->
outputs under ``run-v1.0/``. Executes Stage 16 and nothing else.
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
ROOT = HERE.parents[3]
FREEZE_PATH = HERE / "STAGE16-CONTROLS-FREEZE-v1.0.json"
CONTRACT_PATH = HERE / "DIRECTION-CONTRACT-v1.0.json"
RUN_DIR = HERE / "run-v1.0"


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def utc_now() -> str:
    return datetime.now(timezone.utc).isoformat().replace("+00:00", "Z")


def refuse(reason: str) -> None:
    print(f"RUN REFUSED (fail closed): {reason}")
    raise SystemExit(2)


def load_module(name: str):
    spec = importlib.util.spec_from_file_location(name, HERE / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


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
            refuse(f"frozen control differs: {row['path']}")
        aggregate += (row["path"].encode() + b"\x00" + str(len(data)).encode()
                      + b"\x00" + digest.encode() + b"\n")
    if hashlib.sha256(aggregate).hexdigest().upper() != freeze["aggregate_sha256"]:
        refuse("freeze aggregate mismatch")
    return freeze


def verify_inputs(contract: dict) -> dict:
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
         "-p", "test_direction_engine_v10.py", "-v"],
        capture_output=True, text=True, cwd=str(ROOT))
    combined = proc.stdout + proc.stderr
    ran_line = next((ln for ln in combined.splitlines() if ln.startswith("Ran ")), "")
    if proc.returncode != 0 or not combined.rstrip().endswith("OK"):
        refuse(f"detection suite did not pass cleanly: rc={proc.returncode}")
    return {"return_code": proc.returncode, "summary": ran_line, "status": "OK"}


def main() -> None:
    freeze = verify_freeze()
    freeze_file_sha = sha256_file(FREEZE_PATH)
    contract = json.loads(CONTRACT_PATH.read_text(encoding="utf-8"))
    inputs = verify_inputs(contract)
    suite = run_detection_suite()

    RUN_DIR.mkdir(exist_ok=False)

    start_receipt = {
        "schema_version": "stage16-run-start-receipt-v1.0",
        "run_start_utc": utc_now(),
        "authorization": "owner standing rule v2 (automatic sequential execution with stage boundaries)",
        "controls_freeze_file_sha256": freeze_file_sha,
        "controls_freeze_aggregate_sha256": freeze["aggregate_sha256"],
        "frozen_controls_verified": len(freeze["files"]),
        "contract_inputs_verified": len(inputs),
        "verification_failures": 0,
        "detection_suite": suite,
        "inputs": inputs,
    }
    start_path = RUN_DIR / "RUN-START-RECEIPT-v1.0.json"
    start_path.write_text(json.dumps(start_receipt, indent=2) + "\n", encoding="utf-8")

    engine = load_module("direction_engine_v10")
    verifier = load_module("verify_direction_v10")

    def read(name):
        return engine.load_json(ROOT / contract["inputs"][name]["path"])

    register = read("possibility_register")
    evidence = read("evidence_state")
    authority = read("authority_state")
    consequence = read("consequence_state")

    state = engine.determine(register, evidence, authority, consequence)

    diffs = verifier.verify_against(state, register, evidence, authority,
                                    consequence)
    if diffs:
        refuse("independent recomputation mismatch: " + "; ".join(diffs))

    state_out = {
        **state,
        "contract_sha256": sha256_file(CONTRACT_PATH),
        "controls_freeze_file_sha256": freeze_file_sha,
        "controls_freeze_aggregate_sha256": freeze["aggregate_sha256"],
        "run_start_receipt_sha256": sha256_file(start_path),
        "independent_recomputation": {"comparison_failures": 0, "status": "PASS"},
        "generated_at_utc": utc_now(),
    }
    state_path = RUN_DIR / "DIRECTION-STATE-v1.0.json"
    state_path.write_text(json.dumps(state_out, indent=2) + "\n", encoding="utf-8")

    manifest = {
        "schema_version": "stage16-run-manifest-v1.0",
        "completed_utc": utc_now(),
        "status": "RUN_COMPLETE",
        "run_start_receipt": {"sha256": sha256_file(start_path)},
        "direction_state": {
            "path": "experiments/stage16/direction/v1.0/run-v1.0/DIRECTION-STATE-v1.0.json",
            "bytes": state_path.stat().st_size,
            "sha256": sha256_file(state_path)},
        "result": state["direction"]["result"],
        "route_count": state["route_count"],
        "stage16_closed": False,
        "downstream_authorized": False,
    }
    (RUN_DIR / "RUN-MANIFEST-v1.0.json").write_text(
        json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    print("STAGE 16 RUN COMPLETE")
    print("RESULT:", state["direction"]["result"])
    if state["direction"]["result"] == "HOLD":
        print("reason:", state["direction"]["reason"])
    for route in state["routes"]:
        gates = "; ".join(
            g["gate"] + (f"({g.get('action_class', '')})"
                         if g.get("action_class") else "")
            for g in route["gates"]) or "none"
        print(f"  {route['possibility_id']} [{route['grade']}] "
              f"{route['state']}: {gates}")
    print("information requests:", len(state["information_requests"]))
    print("state sha256:", manifest["direction_state"]["sha256"])


if __name__ == "__main__":
    main()
