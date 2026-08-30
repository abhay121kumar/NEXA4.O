"""Stage 11 possibility-discovery run harness (frozen v1.0 route).

Implements the owner's standing machine-execution rule of 29 August 2026 for one
stage only. Before generating anything it: reverifies every frozen control against
STAGE11-CONTROLS-FREEZE-v1.0.json (per-file + aggregate), reverifies both contract
inputs, runs the frozen detection suite, and writes a run-start receipt binding the
freeze hash. After generation it independently recomputes the register with the
separate verifier implementation and fails closed on any difference. Outputs are
new files only under ``run-v1.0/``. It executes Stage 11 and nothing else.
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
FREEZE_PATH = HERE / "STAGE11-CONTROLS-FREEZE-v1.0.json"
CONTRACT_PATH = HERE / "POSSIBILITY-CONTRACT-v1.0.json"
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
            refuse(f"frozen control differs from freeze manifest: {row['path']}")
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
         "-p", "test_possibility_engine_v10.py", "-v"],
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

    RUN_DIR.mkdir(exist_ok=False)  # a rerun must be a new versioned route

    start_receipt = {
        "schema_version": "stage11-run-start-receipt-v1.0",
        "run_start_utc": utc_now(),
        "authorization": "owner standing machine-execution rule of 29 August 2026 plus the owner's go for this single stage",
        "controls_freeze_path": "experiments/stage11/possibility/v1.0/STAGE11-CONTROLS-FREEZE-v1.0.json",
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

    engine = load_module("possibility_engine_v10")
    verifier = load_module("verify_possibility_v10")

    gap_state = engine.load_json(ROOT / contract["inputs"]["gap_state_v11"]["path"])
    reality = engine.load_json(ROOT / contract["inputs"]["run2_typed_reality"]["path"])

    register = engine.generate(contract, gap_state, reality)

    diffs = verifier.verify_against(register, contract, gap_state, reality)
    if diffs:
        refuse("independent recomputation mismatch: " + "; ".join(diffs[:5]))

    register_out = {
        **register,
        "contract_sha256": sha256_file(CONTRACT_PATH),
        "controls_freeze_file_sha256": freeze_file_sha,
        "controls_freeze_aggregate_sha256": freeze["aggregate_sha256"],
        "run_start_receipt_sha256": sha256_file(start_path),
        "independent_recomputation": {"comparison_failures": 0, "status": "PASS"},
        "generated_at_utc": utc_now(),
    }
    register_path = RUN_DIR / "POSSIBILITY-REGISTER-v1.0.json"
    register_path.write_text(json.dumps(register_out, indent=2) + "\n",
                             encoding="utf-8")

    manifest = {
        "schema_version": "stage11-run-manifest-v1.0",
        "completed_utc": utc_now(),
        "status": "RUN_COMPLETE",
        "run_start_receipt": {
            "path": "experiments/stage11/possibility/v1.0/run-v1.0/RUN-START-RECEIPT-v1.0.json",
            "sha256": sha256_file(start_path)},
        "possibility_register": {
            "path": "experiments/stage11/possibility/v1.0/run-v1.0/POSSIBILITY-REGISTER-v1.0.json",
            "bytes": register_path.stat().st_size,
            "sha256": sha256_file(register_path)},
        "possibility_count": register["possibility_count"],
        "coverage_achieved": register["coverage_achieved"],
        "stage11_closed": False,
        "downstream_authorized": False,
    }
    (RUN_DIR / "RUN-MANIFEST-v1.0.json").write_text(
        json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    print("STAGE 11 RUN COMPLETE")
    print("possibilities:", register["possibility_count"],
          "| coverage:", ",".join(register["coverage_achieved"]))
    for p in register["possibilities"]:
        print(f"  {p['possibility_id']} [{p['role']}]")
    print("register sha256:", manifest["possibility_register"]["sha256"])


if __name__ == "__main__":
    main()
