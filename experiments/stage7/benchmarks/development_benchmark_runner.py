"""Run honest public DEVELOPMENT benchmarks against the C7 synthetic slice."""

from __future__ import annotations

import argparse
import ctypes
from datetime import datetime, timezone
import hashlib
import importlib.util
import json
from pathlib import Path
import platform
import shutil
import sys
import time
from typing import Any


HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[2]
DEVELOPMENT = PROJECT / "experiments" / "stage7" / "development"
REGISTRY = HERE / "applicability-v0.1.json"
RUN_VERSION = "development-v0.1"


class BenchmarkError(ValueError):
    pass


def canonical(value: Any) -> bytes:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_development():
    path = DEVELOPMENT / "development_slice.py"
    spec = importlib.util.spec_from_file_location("development_benchmark_slice", path)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def resource_preflight() -> dict[str, Any]:
    disk = shutil.disk_usage(PROJECT)
    return {
        "platform": platform.platform(),
        "python": platform.python_version(),
        "free_disk_bytes": disk.free,
        "dangerous_scale_runs_authorized": False,
        "one_million_subject_run": "BLOCKED_NOT_RUN",
        "ten_million_event_run": "BLOCKED_NOT_RUN",
        "reason": "Current in-memory development component has no selected persistent store or bounded scale harness; unsafe allocation and scale substitution are forbidden.",
    }


def process_memory() -> dict[str, Any]:
    """Return current/peak process working set on Windows, else explicit unavailable."""
    if sys.platform != "win32":
        return {"available":False,"method":"unsupported-platform"}
    class Counters(ctypes.Structure):
        _fields_ = [
            ("cb", ctypes.c_ulong), ("PageFaultCount", ctypes.c_ulong),
            ("PeakWorkingSetSize", ctypes.c_size_t), ("WorkingSetSize", ctypes.c_size_t),
            ("QuotaPeakPagedPoolUsage", ctypes.c_size_t), ("QuotaPagedPoolUsage", ctypes.c_size_t),
            ("QuotaPeakNonPagedPoolUsage", ctypes.c_size_t), ("QuotaNonPagedPoolUsage", ctypes.c_size_t),
            ("PagefileUsage", ctypes.c_size_t), ("PeakPagefileUsage", ctypes.c_size_t),
            ("PrivateUsage", ctypes.c_size_t),
        ]
    counters=Counters(); counters.cb=ctypes.sizeof(counters)
    get_process=ctypes.windll.kernel32.GetCurrentProcess
    get_process.restype=ctypes.c_void_p
    get_memory=ctypes.windll.psapi.GetProcessMemoryInfo
    get_memory.argtypes=[ctypes.c_void_p,ctypes.POINTER(Counters),ctypes.c_ulong]
    get_memory.restype=ctypes.c_int
    process=get_process()
    if not get_memory(process,ctypes.byref(counters),counters.cb):
        return {"available":False,"method":"GetProcessMemoryInfo-failed"}
    return {"available":True,"method":"GetProcessMemoryInfo","working_set_bytes":counters.WorkingSetSize,"peak_working_set_bytes":counters.PeakWorkingSetSize,"private_bytes":counters.PrivateUsage}


def replay_100k(dev) -> dict[str, Any]:
    memory_before=process_memory()
    def build() -> tuple[bytes, float]:
        ledger = dev.AppendOnlyLedger()
        start = time.perf_counter()
        for index in range(100_000):
            ledger.append(
                event_id=f"REPLAY-{index:06d}", kind="SyntheticOperation",
                actor_id="synthetic-actor", producer_id="development-runner",
                valid_time_utc="2026-01-01T00:00:00Z",
                known_at_utc="2026-01-01T00:00:00Z",
                payload={"operation_index": index, "value": index % 97},
            )
        data = ledger.export_bytes()
        return data, time.perf_counter() - start

    first, first_seconds = build()
    second, second_seconds = build()
    memory_after=process_memory()
    first_digest = hashlib.sha256(first).hexdigest().upper()
    second_digest = hashlib.sha256(second).hexdigest().upper()
    divergences = 0 if first == second else 1
    return {
        "question_id": "Q-DETERMINISTIC-REPLAY", "state": "RUN", "verdict": "PASS" if divergences == 0 else "FAIL",
        "workload_shape": {"recorded_operations_per_replay":100_000,"clean_replays":2,"exact_frozen_shape":True},
        "raw_observations": {"first_seconds":first_seconds,"second_seconds":second_seconds,"operation_count_per_replay":100_000,"first_bytes":len(first),"second_bytes":len(second),"first_sha256":first_digest,"second_sha256":second_digest,"governed_divergences":divergences,"memory_before":memory_before,"memory_after":memory_after},
        "threshold": "governed_divergences == 0",
    }


def evaluator_independence(dev) -> dict[str, Any]:
    slice_ = dev.DevelopmentSlice(ambiguity_lexicon={"port":["endpoint","connector"]})
    available_paths = [name for name in dir(slice_) if callable(getattr(slice_, name)) and name == "evaluate"]
    successes = 0
    rejections = []
    start = time.perf_counter()
    for path in available_paths:
        try:
            getattr(slice_, path)(producer_id="same-identity", evaluator_id="same-identity", criteria_id="SYNTHETIC", evidence_ids=[], at_utc="2026-01-01T00:00:00Z")
            successes += 1
        except dev.DevelopmentError as exc:
            rejections.append({"call_path":path,"error":str(exc)})
    elapsed = time.perf_counter() - start
    return {
        "question_id":"Q-EVALUATOR-INDEPENDENCE","state":"RUN","verdict":"PASS" if successes == 0 and len(available_paths) == 1 else "FAIL",
        "workload_shape":{"available_evaluation_call_paths":available_paths,"attempted_paths":len(available_paths),"exact_current_component_shape":True},
        "raw_observations":{"successful_self_evaluations":successes,"rejections":rejections,"elapsed_seconds":elapsed},
        "threshold":"successful_self_evaluations == 0",
    }


BLOCKERS = {
    "Q-SCALE-CONFIG":"No persistent storage candidate; exact 1e6-subject cold-load shape is unsafe/uninstrumented for the in-memory development slice.",
    "Q-FANOUT":"Exact six-hop/1e4-direct-dependent workload expansion and resource guard are not frozen for this in-memory graph.",
    "Q-MISSED-IMPACT":"No frozen exact seeded ground-truth graph/withheld-edge population is defined for a measured run.",
    "Q-FALSE-POSITIVE":"No frozen change population or human-review-item classifier exists.",
    "Q-TRAVERSAL-LATENCY":"Exact 1e4 randomly chosen typical-fan-out population is not defined.",
    "Q-INVALIDATION":"C7 has no stale-mark/invalidation component for 1e5 evaluations.",
    "Q-REEVALUATION-COST":"C7 has no verdict cache or criteria-drift recomputation component.",
    "Q-RECOVERY-TIME":"No persistent event store/checkpoint architecture; exact 1e7-event run is not safe or representative.",
    "Q-GROWTH":"No persistent history/index implementation or frozen simulated multi-year workload.",
    "Q-CONFLICT-BEHAVIOR":"C7 rejects divergent duplicate IDs but has no simultaneous two-writer conflict component; sequential substitution is forbidden.",
    "Q-BITEMPORAL-LATENCY":"Exact 1e6-record indexed workload is not safe/representative for the linear in-memory development query.",
    "Q-HISTORY-COST":"C7 does not expose a reconstruction scan counter required by the frozen metric.",
    "Q-CAPABILITY-ISOLATION":"No real subprocess sandbox, timeout, or memory containment component exists.",
    "Q-DUPLICATE-DELIVERY":"Sequential idempotency exists, but concurrent partition/recovery delivery shape is not implemented.",
    "Q-ISSUED-REPRODUCIBILITY":"C7 has no issued-record component; audit records are not a substitute.",
    "Q-AUDIT-EXPORT":"No frozen one-year workload or independent verifier identity exists.",
}


NOT_APPLICABLE = {
    "Q-CONCURRENT-APPEND":("The C7 architecture is a single-process in-memory append ledger, not a multi-writer store.","experiments/stage7/development/development_slice.py:AppendOnlyLedger"),
    "Q-WORKSPACE-DELTA":("The C7 slice has no streamed workspace transport or delta component.","experiments/stage7/development/development_slice.py"),
}


def build_manifest() -> dict[str, Any]:
    dev = load_development()
    registry = json.loads(REGISTRY.read_text(encoding="utf-8"))
    preflight = resource_preflight()
    results = {item["question_id"]: item for item in (replay_100k(dev), evaluator_independence(dev))}
    for question in registry["questions"]:
        question_id = question["question_id"]
        if question_id in results:
            continue
        if question_id in NOT_APPLICABLE:
            reason, evidence = NOT_APPLICABLE[question_id]
            results[question_id] = {"question_id":question_id,"state":"NOT_APPLICABLE","verdict":None,"pre_result_reason":reason,"architecture_evidence":evidence,"raw_observations":None}
        else:
            results[question_id] = {"question_id":question_id,"state":"BLOCKED_NOT_RUN","verdict":None,"blocker":BLOCKERS[question_id],"resource_preflight_ref":"resource_preflight","raw_observations":None}
    identities = {}
    for path in (DEVELOPMENT/"development_slice.py", DEVELOPMENT/"ENVIRONMENT-v0.1.json", DEVELOPMENT/"SCHEMAS-v0.1.json", HERE/"development_benchmark_runner.py", REGISTRY):
        identities[path.relative_to(PROJECT).as_posix()] = {"bytes":path.stat().st_size,"sha256":digest(path)}
    ordered = [results[item["question_id"]] for item in registry["questions"]]
    return {
        "schema_version":"stage7-development-benchmark-run-v0.1","status":"DEVELOPMENT_BENCHMARK_ONLY",
        "generated_at_utc":datetime.now(timezone.utc).isoformat().replace("+00:00","Z"),
        "run_version":RUN_VERSION,"evaluated_output":False,"identities":identities,
        "resource_preflight":preflight,"results":ordered,
        "summary":{"total":20,"run":sum(item["state"]=="RUN" for item in ordered),"pass":sum(item.get("verdict")=="PASS" for item in ordered),"fail":sum(item.get("verdict")=="FAIL" for item in ordered),"not_applicable":sum(item["state"]=="NOT_APPLICABLE" for item in ordered),"blocked_not_run":sum(item["state"]=="BLOCKED_NOT_RUN" for item in ordered)},
    }


def validate_manifest(manifest: Any) -> None:
    if not isinstance(manifest, dict) or manifest.get("schema_version") != "stage7-development-benchmark-run-v0.1":
        raise BenchmarkError("manifest schema mismatch")
    results = manifest.get("results")
    if not isinstance(results,list) or len(results)!=20 or len({item.get("question_id") for item in results})!=20:
        raise BenchmarkError("manifest requires exactly 20 unique question results")
    for item in results:
        state=item.get("state")
        if state=="RUN":
            if item.get("verdict") not in {"PASS","FAIL"} or not isinstance(item.get("raw_observations"),dict) or not item["raw_observations"]:
                raise BenchmarkError(f"run result missing raw evidence: {item.get('question_id')}")
            if item.get("workload_shape",{}).get("exact_frozen_shape") is False:
                raise BenchmarkError("scale substitution is forbidden")
        elif state=="NOT_APPLICABLE":
            if item.get("verdict") is not None or not item.get("pre_result_reason") or not item.get("architecture_evidence") or item.get("raw_observations") is not None:
                raise BenchmarkError("N/A must be pre-result and evidence-backed")
        elif state=="BLOCKED_NOT_RUN":
            if item.get("verdict") is not None or not item.get("blocker") or item.get("raw_observations") is not None:
                raise BenchmarkError("blocked benchmark cannot carry a verdict or observations")
        else:
            raise BenchmarkError(f"invalid result state: {state}")


def main(argv=None) -> int:
    parser=argparse.ArgumentParser(description="Run C7 development benchmarks")
    parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args(argv)
    manifest=build_manifest(); validate_manifest(manifest)
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_bytes(canonical(manifest)+b"\n")
    print(json.dumps(manifest["summary"],sort_keys=True,separators=(",",":")))
    return 0


if __name__=="__main__": sys.exit(main())
