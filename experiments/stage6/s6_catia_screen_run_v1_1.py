"""Runner for frozen Stage 6 CATIA ecosystem proof screen v1.1."""

import hashlib
import importlib.util
import json
from pathlib import Path

ROOT = Path(r"D:\personal project\NEXA-4")
SPEC = ROOT / "docs/strategy/STAGE-6-CATIA-ECOSYSTEM-PROOF-SCREEN-SPEC-v1.1.md"
FIXTURE = ROOT / "experiments/stage6/fixtures/catia_ecosystem_screen_fixture_v1_1.json"
FREEZE = ROOT / "experiments/stage6/fixtures/S6-CATIA-ECOSYSTEM-SCREEN-FREEZE-v1.1.md"
IMPL = ROOT / "experiments/stage6/s6_catia_screen_impl_v1_1.py"
ORACLE = ROOT / "experiments/stage6/s6_catia_screen_oracle_v1_1.py"
TMP = ROOT / ".tmp/stage6-v1_1-mutations"
INPUT_HASHES = {
    SPEC: "FA74BC124B1739EE5D8A56A7411CE4299410A614FECDB7EA680FC3CE825A1F55",
    FIXTURE: "5514E6085D8F0D636C574A11C228AD76DA7695F660D83CB866F3F8FDBF4C2736",
    FREEZE: "5BC7CA0B59D597BADA8E650FE16509BEA8E1A4A8EC7A8943CA2C2B229D093413"
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def module(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    loaded = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(loaded)
    return loaded


def verify(fixture):
    for path, expected in INPUT_HASHES.items():
        if digest(path) != expected:
            raise RuntimeError(f"frozen input mismatch: {path}")
    for source_id, source in fixture["sources"].items():
        if digest(ROOT / source["artifact"]) != source["sha256"]:
            raise RuntimeError(f"source mismatch: {source_id}")


def produce(path, fixture, name):
    return module(path, name).build_screen(fixture)


def main():
    fixture = json.loads(FIXTURE.read_text(encoding="utf-8"))
    verify(fixture)
    oracle = module(ORACLE, "s6_oracle_v1_1")
    baseline = produce(IMPL, fixture, "s6_impl_v1_1_baseline")
    baseline_checks = oracle.evaluate(fixture, baseline)
    if not all(baseline_checks.values()):
        raise RuntimeError(f"baseline failed: {baseline_checks}")

    original = IMPL.read_text(encoding="utf-8")
    mutations = {
        "S6-01": ('fixture["initial_expression"]["kind"]', '"requirement"'),
        "S6-02": ('list(fixture["probes"])', '["P-1", "P-2"]'),
        "S6-03": ('dict(fixture["reactions"])', '{"RX-1": "preference"}'),
        "S6-04": ('fixture["capability"]["evaluation"]', '"satisfied"'),
        "S6-05": ('["understanding", "unknowns", "probes", "warning", "candidate"]', '["understanding", "unknowns", "probes", "candidate", "warning"]'),
        "S6-06": ('fixture["track_bindings"].items()', '{"T5": ["SRC-SIMJEB"]}.items()'),
        "S6-07": ('list(fixture["change"]["affected"])', '[]'),
        "S6-08": ('fixture["capability"]["evaluator"]', 'fixture["capability"]["producer"]'),
        "S6-09": ('dict(fixture["release"])', '{"grant": None, "gate": "blocked", "decision": "approve", "issued_baseline": False}'),
        "S6-10": ('list(fixture["why_chain"])', '["answer"]')
    }
    TMP.mkdir(parents=True, exist_ok=True)
    detection = {}
    for check_id, (before, after) in mutations.items():
        if original.count(before) != 1:
            raise RuntimeError(f"ambiguous mutation target: {check_id}")
        variant = TMP / f"{check_id}.py"
        variant.write_text(original.replace(before, after, 1), encoding="utf-8")
        try:
            variant_checks = oracle.evaluate(fixture, produce(variant, fixture, f"s6_impl_v1_1_{check_id}"))
            detection[check_id] = variant_checks[check_id] is False
        except Exception as exc:
            raise RuntimeError(f"crash does not count for {check_id}: {exc}") from exc
    if not all(detection.values()):
        raise RuntimeError(f"undetected source mutations: {detection}")
    print(json.dumps({"fixture_id": fixture["fixture_id"], "baseline": baseline_checks, "mutations": detection, "source_hashes_verified": len(fixture["sources"]), "result": "PASS"}, sort_keys=True, separators=(",", ":")))


if __name__ == "__main__":
    main()
