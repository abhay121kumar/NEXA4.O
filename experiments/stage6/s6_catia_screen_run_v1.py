"""Runner for the frozen Stage 6 CATIA ecosystem proof screen.

It verifies frozen hashes and source custody before the baseline run. It then creates
ten temporary D-drive producer variants, each with a single deliberate source mutation,
and requires the independent oracle to turn the matching row red without a crash.
"""

import hashlib
import importlib.util
import json
import sys
from pathlib import Path

ROOT = Path(r"D:\personal project\NEXA-4")
FIXTURE = ROOT / "experiments/stage6/fixtures/catia_ecosystem_screen_fixture_v1.json"
SPEC = ROOT / "docs/strategy/STAGE-6-CATIA-ECOSYSTEM-PROOF-SCREEN-SPEC-v0.1.md"
IMPL = ROOT / "experiments/stage6/s6_catia_screen_impl_v1.py"
FREEZE = ROOT / "experiments/stage6/fixtures/S6-CATIA-ECOSYSTEM-SCREEN-FREEZE-v1.md"
TMP = ROOT / ".tmp/stage6-mutations"
FREEZE_HASH = "7CFB9AC8CC9001BE79A8A99BBD9F8765368432C09B297E93A0F15FEBB2E5A92E"

FROZEN = {
    SPEC: "E3EBF13556388F5B228C1146ADFDF96ABFA775EDE04D7322CA17113E6F8E5D4E",
    FIXTURE: "A34C75AE0C1782EC7625A7F6BC521DA9C64CA9001DE7059B9863523ABD6366FE"
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_module(path, module_name):
    spec = importlib.util.spec_from_file_location(module_name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def verify_inputs(fixture):
    for path, expected in FROZEN.items():
        if digest(path) != expected:
            raise RuntimeError(f"frozen input mismatch: {path}")
    for source in fixture["sources"]:
        path = ROOT / source["artifact"]
        if digest(path) != source["sha256"]:
            raise RuntimeError(f"source mismatch: {source['id']}")
    if digest(FREEZE) != FREEZE_HASH:
        raise RuntimeError("freeze record mismatch")


def run_producer(path, fixture, name):
    return load_module(path, name).build_screen(fixture)


def main():
    fixture = json.loads(FIXTURE.read_text(encoding="utf-8"))
    verify_inputs(fixture)
    oracle = load_module(ROOT / "experiments/stage6/s6_catia_screen_oracle_v1.py", "s6_oracle")
    baseline = run_producer(IMPL, fixture, "s6_impl_baseline")
    checks = oracle.evaluate(fixture, baseline)
    if not all(checks.values()):
        raise RuntimeError(f"baseline failed: {checks}")

    source = IMPL.read_text(encoding="utf-8")
    faults = {
        "S6-01": ('fixture["initial_expression"]["kind"]', '"requirement"'),
        "S6-02": ('[probe["id"] for probe in fixture["probes"]]', '[]'),
        "S6-03": ('reaction["required_kind"]', '"requirement"'),
        "S6-04": ('fixture["capability"]["evaluation"]', '"satisfied"'),
        "S6-05": ('fixture["change"]["recorded_consequence"]', '"no recorded consequence"'),
        "S6-06": ('["T2", "T3", "T4", "T5", "T6"]', '["T5"]'),
        "S6-07": ('fixture["change"]["completeness"]', '"world-complete"'),
        "S6-08": ('fixture["capability"]["evaluator"]', 'fixture["capability"]["producer"]'),
        "S6-09": ('fixture["release"]["expected"]', '"approve"'),
        "S6-10": ('["answer", "reason", "standing goal/decision", "evidence", "assumption/calculation", "source"]', '["answer"]')
    }
    TMP.mkdir(parents=True, exist_ok=True)
    detections = {}
    for check_id, (before, after) in faults.items():
        if source.count(before) != 1:
            raise RuntimeError(f"ambiguous mutation target for {check_id}")
        variant = TMP / f"{check_id}.py"
        variant.write_text(source.replace(before, after, 1), encoding="utf-8")
        try:
            mutated = run_producer(variant, fixture, f"s6_impl_{check_id}")
            mutated_checks = oracle.evaluate(fixture, mutated)
            detections[check_id] = mutated_checks[check_id] is False
        except Exception as exc:
            raise RuntimeError(f"crash does not count as detection for {check_id}: {exc}") from exc
    if not all(detections.values()):
        raise RuntimeError(f"undetected mutations: {detections}")

    result = {
        "fixture_id": fixture["fixture_id"],
        "baseline": checks,
        "mutations": detections,
        "source_hashes_verified": len(fixture["sources"]),
        "result": "PASS"
    }
    print(json.dumps(result, sort_keys=True, separators=(",", ":")))


if __name__ == "__main__":
    main()
